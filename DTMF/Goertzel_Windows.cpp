// Windows version of the MATLAB-matching DTMF detector.
// Records exactly 100 ms (800 samples at 8 kHz) from the default microphone
// using PortAudio, then applies the same DC removal, Hann window and Goertzel
// magnitude calculation as the original arecord version.
//
// Build with MSYS2 UCRT64:
// g++ -std=c++17 -O2 Goertzel_Windows.cpp -o Goertzel_Windows.exe -lportaudio -lwinmm -lole32

#include <portaudio.h>

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

namespace {

constexpr double PI = 3.14159265358979323846;
constexpr double FS = 8000.0;
constexpr int N = 800;
constexpr double THRESHOLD = 0.01;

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
    PaError err = Pa_Initialize();
    if (err != paNoError) {
        std::cerr << "PortAudio initialization failed: " << Pa_GetErrorText(err) << '\n';
        return false;
    }

    PaStream* stream = nullptr;
    const PaDeviceIndex device = Pa_GetDefaultInputDevice();
    if (device == paNoDevice) {
        std::cerr << "No default microphone/input device was found.\n";
        Pa_Terminate();
        return false;
    }

    const PaDeviceInfo* deviceInfo = Pa_GetDeviceInfo(device);
    if (deviceInfo == nullptr) {
        std::cerr << "Could not get information about the default microphone.\n";
        Pa_Terminate();
        return false;
    }

    if (deviceInfo->maxInputChannels < 1) {
        std::cerr << "The default device has no input channels.\n";
        Pa_Terminate();
        return false;
    }

    PaStreamParameters inputParameters{};
    inputParameters.device = device;
    inputParameters.channelCount = 1;
    inputParameters.sampleFormat = paInt16;
    inputParameters.suggestedLatency = deviceInfo->defaultLowInputLatency;
    inputParameters.hostApiSpecificStreamInfo = nullptr;

    err = Pa_OpenStream(
        &stream,
        &inputParameters,
        nullptr,
        FS,
        paFramesPerBufferUnspecified,
        paNoFlag,
        nullptr,
        nullptr);

    if (err != paNoError) {
        std::cerr << "Could not open microphone at 8000 Hz: " << Pa_GetErrorText(err) << '\n';
        std::cerr << "The selected microphone/driver may not support 8000 Hz.\n";
        Pa_Terminate();
        return false;
    }

    std::cout << "Using microphone: " << deviceInfo->name << '\n';

    err = Pa_StartStream(stream);
    if (err != paNoError) {
        std::cerr << "Could not start microphone stream: " << Pa_GetErrorText(err) << '\n';
        Pa_CloseStream(stream);
        Pa_Terminate();
        return false;
    }

    std::array<int16_t, N> raw{};
    err = Pa_ReadStream(stream, raw.data(), N);

    // Stop/close even if reading reported an error.
    Pa_StopStream(stream);
    Pa_CloseStream(stream);
    Pa_Terminate();

    if (err != paNoError) {
        std::cerr << "Microphone recording failed: " << Pa_GetErrorText(err) << '\n';
        return false;
    }

    samples.resize(N);
    for (int i = 0; i < N; ++i) {
        samples[i] = static_cast<double>(raw[i]) / 32768.0;
    }

    return true;
}

void remove_dc_and_apply_hann(std::vector<double>& x)
{
    double mean = 0.0;
    for (double sample : x) {
        mean += sample;
    }
    mean /= N;

    for (int n = 0; n < N; ++n) {
        const double hann = 0.5 * (1.0 - std::cos(2.0 * PI * n / (N - 1)));
        x[n] = (x[n] - mean) * hann;
    }
}

double goertzel_magnitude(const std::vector<double>& x, double frequency)
{
    const double omega = 2.0 * PI * frequency / FS;
    const double coeff = 2.0 * std::cos(omega);

    double s1 = 0.0;
    double s2 = 0.0;

    for (int n = 0; n < N; ++n) {
        const double s0 = x[n] + coeff * s1 - s2;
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
    for (int i = start + 1; i < start + 4; ++i) {
        if (magnitudes[i] > magnitudes[best]) {
            best = i;
        }
    }
    return best;
}

} // namespace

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

    double magnitudes[8]{};
    for (int i = 0; i < 8; ++i) {
        magnitudes[i] = goertzel_magnitude(samples, FREQUENCIES[i]);
    }

    const int low_index = strongest(magnitudes, 0);
    const int high_index = strongest(magnitudes, 4);
    const double low_peak = magnitudes[low_index];
    const double high_peak = magnitudes[high_index];

    std::cout << "\nGoertzel frequency analysis:\n";
    for (int i = 0; i < 8; ++i) {
        std::printf("%4.0f Hz: %.6f\n", FREQUENCIES[i], magnitudes[i]);
    }

    if (low_peak > THRESHOLD && high_peak > THRESHOLD) {
        const char key = KEYPAD[low_index][high_index - 4];
        std::printf("\nDetected low frequency:  %.0f Hz\n", FREQUENCIES[low_index]);
        std::printf("Detected high frequency: %.0f Hz\n", FREQUENCIES[high_index]);
        std::printf("Detected DTMF key: %c\n", key);
    } else {
        std::cout << "\nNo DTMF tone detected (threshold not met).\n";
    }

    return 0;
}
