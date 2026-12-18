// Same DTMF detector as Goertzel.m.
// Press Enter, record 100 ms from the default microphone, print the key.
//
// Build: g++ -std=c++17 -O2 -o goertzel Goertzel.cpp

#include <cmath>
#include <cstdint>
#include <iostream>
#include <cstdio>
#include <string>
#include <vector>

namespace {

constexpr double PI = 3.14159265358979323846;
constexpr double FS = 8000.0;
constexpr int N = 800;             // 100 ms at 8 kHz
constexpr double THRESHOLD = 0.01; // same magnitude threshold as Goertzel.m

const double FREQUENCIES[8] = {
    697, 770, 852, 941,
    1209, 1336, 1477, 1633
};

const char KEYPAD[4][4] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};

bool record_window(std::vector<double>& samples)
{
    // 16-bit mono, default input device. -s stops after exactly N samples.
    FILE* pipe = popen(
        "arecord -q -f S16_LE -c 1 -r 8000 -t raw -s 800",
        "r");

    if (!pipe) {
        std::cerr << "Could not start arecord.\n";
        return false;
    }

    std::vector<int16_t> raw(N);
    size_t got = std::fread(raw.data(), sizeof(int16_t), N, pipe);
    int status = pclose(pipe);

    if (got != static_cast<size_t>(N) || status != 0) {
        std::cerr << "Recording failed (got " << got
                  << " of " << N << " samples).\n";
        return false;
    }

    // audiorecorder(..., 16) + getaudiodata(..., 'double') scales by 32768.
    samples.resize(N);
    for (int i = 0; i < N; i++) {
        samples[i] = static_cast<double>(raw[i]) / 32768.0;
    }

    return true;
}

// MATLAB hann(N) is the symmetric window: 0 at both ends.
void remove_dc_and_apply_hann(std::vector<double>& x)
{
    double mean = 0.0;
    for (double sample : x) {
        mean += sample;
    }
    mean /= N;

    for (int n = 0; n < N; n++) {
        double hann = 0.5 * (1.0 - std::cos(2.0 * PI * n / (N - 1)));
        x[n] = (x[n] - mean) * hann;
    }
}

// Generalized Goertzel at an arbitrary frequency.
// magnitude = sqrt(s1^2 + s2^2 - coeff*s1*s2), same as Goertzel.m.
double goertzel_magnitude(const std::vector<double>& x, double frequency)
{
    double omega = 2.0 * PI * frequency / FS;
    double coeff = 2.0 * std::cos(omega);

    double s1 = 0.0;
    double s2 = 0.0;

    for (int n = 0; n < N; n++) {
        double s0 = x[n] + coeff * s1 - s2;
        s2 = s1;
        s1 = s0;
    }

    double power = s1 * s1 + s2 * s2 - coeff * s1 * s2;
    if (power < 0.0) {
        power = 0.0;
    }

    return std::sqrt(power);
}

int strongest(const double* magnitudes, int start)
{
    int best = start;
    for (int i = start + 1; i < start + 4; i++) {
        if (magnitudes[i] > magnitudes[best]) {
            best = i;
        }
    }
    return best;
}

}  // namespace

int main()
{
    std::cout << "Press Enter to record 100 ms from the default microphone.\n";
    std::string line;
    if (!std::getline(std::cin, line)) {
        return 1;
    }

    std::cout << "Recording...\n";

    std::vector<double> samples;
    if (!record_window(samples)) {
        return 1;
    }

    std::cout << "Recording finished.\n";

    remove_dc_and_apply_hann(samples);

    double magnitudes[8];
    for (int i = 0; i < 8; i++) {
        magnitudes[i] = goertzel_magnitude(samples, FREQUENCIES[i]);
    }

    int low_index = strongest(magnitudes, 0);
    int high_index = strongest(magnitudes, 4);
    double low_peak = magnitudes[low_index];
    double high_peak = magnitudes[high_index];

    std::cout << "\nGoertzel frequency analysis:\n";
    for (int i = 0; i < 8; i++) {
        std::printf("%4.0f Hz: %.6f\n", FREQUENCIES[i], magnitudes[i]);
    }

    if (low_peak > THRESHOLD && high_peak > THRESHOLD) {
        char key = KEYPAD[low_index][high_index - 4];

        std::printf("\nDetected low frequency:  %.0f Hz\n", FREQUENCIES[low_index]);
        std::printf("Detected high frequency: %.0f Hz\n", FREQUENCIES[high_index]);
        std::printf("Detected DTMF key: %c\n", key);
    } else {
        std::cout << "\nNo DTMF tone detected (threshold not met).\n";
    }

    return 0;
}
