
#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <portaudio.h>

// ========================================
// SETTINGS - SAME AS WORKING MATLAB VERSION
// ========================================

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

// ========================================
// REMOVE DC AND APPLY HANN
// ========================================

void remove_dc_and_apply_hann(std::vector<double>& x)
{
    double mean = 0.0;

    for (double sample : x)
    {
        mean += sample;
    }

    mean /= N;

    for (int n = 0; n < N; n++)
    {
        double hann =
            0.5 * (1.0 - cos(2.0 * PI * n / (N - 1)));

        x[n] = (x[n] - mean) * hann;
    }
}

// ========================================
// GOERTZEL - SAME AS WORKING VERSION
// ========================================

double goertzel_magnitude(
    const std::vector<double>& x,
    double frequency)
{
    double omega = 2.0 * PI * frequency / FS;
    double coeff = 2.0 * cos(omega);

    double s1 = 0.0;
    double s2 = 0.0;

    for (int n = 0; n < N; n++)
    {
        double s0 = x[n] + coeff * s1 - s2;

        s2 = s1;
        s1 = s0;
    }

    double power =
        s1 * s1 + s2 * s2 - coeff * s1 * s2;

    if (power < 0.0)
        power = 0.0;

    return sqrt(power);
}

// ========================================
// STRONGEST FREQUENCY
// ========================================

int strongest(const double* magnitudes, int start)
{
    int best = start;

    for (int i = start + 1; i < start + 4; i++)
    {
        if (magnitudes[i] > magnitudes[best])
            best = i;
    }

    return best;
}

// ========================================
// DTMF DETECTION
// ========================================

char detectDTMF(const float* input)
{
    std::vector<double> samples(N);

    // PortAudio float samples are already normalized
    for (int i = 0; i < N; i++)
    {
        samples[i] = static_cast<double>(input[i]);
    }

    remove_dc_and_apply_hann(samples);

    double magnitudes[8];

    for (int i = 0; i < 8; i++)
    {
        magnitudes[i] =
            goertzel_magnitude(samples, FREQUENCIES[i]);
    }

    int low_index = strongest(magnitudes, 0);
    int high_index = strongest(magnitudes, 4);

    double low_peak = magnitudes[low_index];
    double high_peak = magnitudes[high_index];

    // Same threshold as the working MATLAB version
    if (low_peak > THRESHOLD &&
        high_peak > THRESHOLD)
    {
        return KEYPAD[low_index][high_index - 4];
    }

    return '\0';
}

// ========================================
// MAIN
// ========================================

int main()
{
    PaError error = Pa_Initialize();

    if (error != paNoError)
    {
        std::cerr << "PortAudio error: "
                  << Pa_GetErrorText(error) << std::endl;
        return 1;
    }

    PaDeviceIndex device = Pa_GetDefaultInputDevice();

    if (device == paNoDevice)
    {
        std::cerr << "No microphone found!" << std::endl;
        Pa_Terminate();
        return 1;
    }

    const PaDeviceInfo* info = Pa_GetDeviceInfo(device);

    std::cout << "Using microphone: "
              << info->name << std::endl;

    PaStreamParameters input{};

    input.device = device;
    input.channelCount = 1;
    input.sampleFormat = paFloat32;
    input.suggestedLatency = info->defaultLowInputLatency;
    input.hostApiSpecificStreamInfo = nullptr;

    PaStream* stream = nullptr;

    error = Pa_OpenStream(
        &stream,
        &input,
        nullptr,
        static_cast<double>(FS),
        N,
        paNoFlag,
        nullptr,
        nullptr
    );

    if (error != paNoError)
    {
        std::cerr << "Could not open microphone: "
                  << Pa_GetErrorText(error) << std::endl;

        Pa_Terminate();
        return 1;
    }

    error = Pa_StartStream(stream);

    if (error != paNoError)
    {
        std::cerr << "Could not start microphone: "
                  << Pa_GetErrorText(error) << std::endl;

        Pa_CloseStream(stream);
        Pa_Terminate();
        return 1;
    }

    std::cout << "\nDTMF RECEIVER READY\n";
    std::cout << "Sampling rate: " << FS << " Hz\n";
    std::cout << "Window: " << N << " samples (100 ms)\n";
    std::cout << "Listening...\n\n";

    float samples[N];

    char previousKey = '\0';
    int silenceCount = 0;

    while (true)
    {
        error = Pa_ReadStream(stream, samples, N);

        if (error != paNoError &&
            error != paInputOverflowed)
        {
            std::cerr << "Microphone error: "
                      << Pa_GetErrorText(error) << std::endl;
            break;
        }

        char key = detectDTMF(samples);

        if (key == '\0')
        {
            silenceCount++;

            if (silenceCount >= 1)
                previousKey = '\0';

            continue;
        }

        silenceCount = 0;

        if (key != previousKey)
        {
            std::cout << "DETECTED: " << key << std::endl;
            previousKey = key;
        }
    }

    Pa_StopStream(stream);
    Pa_CloseStream(stream);
    Pa_Terminate();

    return 0;
}
