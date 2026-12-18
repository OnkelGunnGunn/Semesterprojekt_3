// Listens for DTMF the same way as DTMFDecoder in the Coordinate project:
// keep reading short microphone windows, and print a key only when the
// same tone is strong enough twice in a row.
//
// The frequency measurement is the Goertzel magnitude from Goertzel.m.
//
// Build: g++ -std=c++17 -O2 -o goertzel Goertzel.cpp

#include <cmath>
#include <cstdint>
#include <iostream>
#include <cstdio>

const double PI = 3.14159265358979323846;
const double FS = 8000.0;      // samples per second
const int N = 205;             // about 26 ms, same window as DTMFDecoder

// Same acceptance rules as DTMFDecoder.
const double RMS_THRESHOLD = 0.01;
const double DOMINANCE_RATIO = 2.5;
const double MIN_FREQUENCY_RATIO = 0.04;
const int REQUIRED_DETECTIONS = 2;
const int REQUIRED_SILENCE = 2;

const double FREQUENCIES[8] = {
    697, 770, 852, 941,          // low group  (row)
    1209, 1336, 1477, 1633       // high group (column)
};

const char KEYPAD[4][4] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};

// How strong this frequency is in x[].
// magnitude = sqrt(s1^2 + s2^2 - coeff*s1*s2), same as Goertzel.m.
double goertzel_magnitude(const double x[N], double frequency)
{
    double omega = 2.0 * PI * frequency / FS;
    double coeff = 2.0 * std::cos(omega);

    double s0 = 0.0;
    double s1 = 0.0;
    double s2 = 0.0;

    for (int n = 0; n < N; n++) {
        s0 = x[n] + coeff * s1 - s2;
        s2 = s1;
        s1 = s0;
    }

    double power = s1 * s1 + s2 * s2 - coeff * s1 * s2;
    if (power < 0.0) {
        power = 0.0;
    }

    return std::sqrt(power);
}

// Index of the largest value in a group of 4, starting at start.
int strongest(const double values[], int start)
{
    int best = start;

    for (int i = start + 1; i < start + 4; i++) {
        if (values[i] > values[best]) {
            best = i;
        }
    }

    return best;
}

// One microphone window. Returns the key, or '\0' when the window is
// silence or not a clear DTMF pair.
char detect_key(const double samples[N])
{
    double x[N];

    double mean = 0.0;
    for (int i = 0; i < N; i++) {
        mean += samples[i];
    }
    mean = mean / N;

    double energy = 0.0;
    for (int i = 0; i < N; i++) {
        x[i] = samples[i] - mean;
        energy += x[i] * x[i];
    }

    double rms = std::sqrt(energy / N);
    if (rms < RMS_THRESHOLD) {
        return '\0';
    }

    // Same Hann window as MATLAB hann(N): 0 at both ends, 1 in the middle.
    double window_energy = 0.0;
    for (int n = 0; n < N; n++) {
        double hann = 0.5 * (1.0 - std::cos(2.0 * PI * n / (N - 1)));
        x[n] = x[n] * hann;
        window_energy += x[n] * x[n];
    }

    // Goertzel magnitude, then square it. DTMFDecoder compares that power.
    double powers[8];
    for (int i = 0; i < 8; i++) {
        double magnitude = goertzel_magnitude(x, FREQUENCIES[i]);
        powers[i] = magnitude * magnitude;
    }

    int low_index = strongest(powers, 0);
    int high_index = strongest(powers, 4);

    double second_low = 0.0;
    double second_high = 0.0;
    for (int i = 0; i < 4; i++) {
        if (i != low_index && powers[i] > second_low) {
            second_low = powers[i];
        }
        if (i != high_index - 4 && powers[i + 4] > second_high) {
            second_high = powers[i + 4];
        }
    }

    if (second_low > 0.0 && powers[low_index] < second_low * DOMINANCE_RATIO) {
        return '\0';
    }
    if (second_high > 0.0 && powers[high_index] < second_high * DOMINANCE_RATIO) {
        return '\0';
    }

    double minimum_power = N * window_energy * MIN_FREQUENCY_RATIO;
    if (powers[low_index] < minimum_power || powers[high_index] < minimum_power) {
        return '\0';
    }

    return KEYPAD[low_index][high_index - 4];
}

FILE* open_microphone()
{
    // 16-bit, mono, 8000 Hz. A short buffer so each window arrives quickly.
    return popen(
        "arecord -q -f S16_LE -c 1 -r 8000 -t raw --period-size=205 --buffer-size=820",
        "r");
}

bool read_window(FILE* pipe, double samples[N])
{
    int16_t raw[N];
    size_t got = fread(raw, sizeof(int16_t), N, pipe);
    if (got != N) {
        return false;
    }

    for (int i = 0; i < N; i++) {
        samples[i] = raw[i] / 32768.0;
    }

    return true;
}

int main()
{
    FILE* pipe = open_microphone();
    if (pipe == nullptr) {
        std::cerr << "Could not start arecord.\n";
        return 1;
    }

    std::cout << "Listening for DTMF tones...\n";
    std::cout << "Press Ctrl+C to stop.\n";

    char candidate_key = '\0';
    char previous_key = '\0';
    int candidate_count = 0;
    int silence_count = 0;

    double samples[N];

    while (read_window(pipe, samples)) {
        char key = detect_key(samples);

        if (key == '\0') {
            candidate_key = '\0';
            candidate_count = 0;
            silence_count++;

            if (silence_count >= REQUIRED_SILENCE) {
                previous_key = '\0';
            }
            continue;
        }

        silence_count = 0;

        if (key != candidate_key) {
            candidate_key = key;
            candidate_count = 1;
        } else {
            candidate_count++;
        }

        // Print the key once. The next print of the same key has to wait
        // until a couple of quiet windows have passed.
        if (candidate_count >= REQUIRED_DETECTIONS && key != previous_key) {
            previous_key = key;
            std::cout << "Detected DTMF: " << key << "\n";
        }
    }

    std::cerr << "Recording stopped.\n";
    pclose(pipe);
    return 1;
}
