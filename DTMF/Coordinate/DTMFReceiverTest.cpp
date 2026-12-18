
#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <portaudio.h>

// ========================================
// SETTINGS
// ========================================

constexpr int SAMPLE_RATE = 48000;
constexpr int FRAME_SIZE = 2048;

constexpr double PI = 3.14159265358979323846;

// DTMF frequencies
const double frequencies[8] = {
    697, 770, 852, 941,
    1209, 1336, 1477, 1633
};

// DTMF keypad
const char keys[4][4] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};

// ========================================
// GOERTZEL ALGORITHM
// ========================================

double goertzel(
    const std::vector<double>& signal,
    double frequency)
{
    double omega =
        2.0 * PI * frequency / SAMPLE_RATE;

    double coeff = 2.0 * cos(omega);

    double q0 = 0.0;
    double q1 = 0.0;
    double q2 = 0.0;

    for (double sample : signal)
    {
        q0 = coeff * q1 - q2 + sample;

        q2 = q1;
        q1 = q0;
    }

    return q1 * q1 + q2 * q2
           - coeff * q1 * q2;
}

// ========================================
// FIND STRONGEST FREQUENCY
// ========================================

int strongest(
    const double powers[8],
    int start)
{
    int best = start;

    for (int i = start + 1; i < start + 4; i++)
    {
        if (powers[i] > powers[best])
        {
            best = i;
        }
    }

    return best;
}

// ========================================
// DTMF DETECTION
// ========================================

char detectDTMF(const float* samples)
{
    std::vector<double> signal(FRAME_SIZE);

    double mean = 0.0;

    // Remove DC offset
    for (int i = 0; i < FRAME_SIZE; i++)
    {
        mean += samples[i];
    }

    mean /= FRAME_SIZE;

    double energy = 0.0;

    // Remove DC and apply Hann window
    for (int i = 0; i < FRAME_SIZE; i++)
    {
        double value = samples[i] - mean;

        double window =
            0.5 - 0.5 * cos(
                2.0 * PI * i / (FRAME_SIZE - 1)
            );

        signal[i] = value * window;

        energy += signal[i] * signal[i];
    }

    double rms = sqrt(energy / FRAME_SIZE);

    // Reject very weak signals
    if (rms < 0.00015)
    {
        return '\0';
    }

    // Calculate energy at all DTMF frequencies
    double powers[8];

    for (int i = 0; i < 8; i++)
    {
        powers[i] = goertzel(signal, frequencies[i]);
    }

    // Find strongest low and high frequencies
    int row = strongest(powers, 0);
    int col = strongest(powers, 4);

    // Find second strongest frequencies
    double secondRow = 0.0;
    double secondCol = 0.0;

    for (int i = 0; i < 4; i++)
    {
        if (i != row)
        {
            secondRow =
                std::max(secondRow, powers[i]);
        }

        if (i != col - 4)
        {
            secondCol =
                std::max(secondCol, powers[i + 4]);
        }
    }

    // Both frequencies must be clearly dominant
    if (powers[row] < secondRow * 2.0)
    {
        return '\0';
    }

    if (powers[col] < secondCol * 2.0)
    {
        return '\0';
    }

    // Both frequencies must contain enough energy
    if (powers[row] < energy * 5.0 ||
        powers[col] < energy * 5.0)
    {
        return '\0';
    }

    // Check relative strength (DTMF twist)
    double ratio = powers[row] / powers[col];

    if (ratio < 0.1 || ratio > 10.0)
    {
        return '\0';
    }

    return keys[row][col - 4];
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
        SAMPLE_RATE,
        FRAME_SIZE,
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

    std::cout << "\n================================\n";
    std::cout << " DTMF RECEIVER TEST READY\n";
    std::cout << " Listening for DTMF tones...\n";
    std::cout << " Press CTRL+C to stop.\n";
    std::cout << "================================\n\n";

    float samples[FRAME_SIZE];

    char candidate = '\0';
    char previous = '\0';

    int candidateCount = 0;
    int silenceCount = 0;

    while (true)
    {
        error = Pa_ReadStream(
            stream,
            samples,
            FRAME_SIZE
        );

        if (error != paNoError &&
            error != paInputOverflowed)
        {
            std::cerr << "Microphone read error: "
                      << Pa_GetErrorText(error) << std::endl;

            break;
        }

        char detected = detectDTMF(samples);

        if (detected == '\0')
        {
            candidate = '\0';
            candidateCount = 0;

            silenceCount++;

            // Allow the same key to be detected again
            if (silenceCount >= 2)
            {
                previous = '\0';
            }

            continue;
        }

        silenceCount = 0;

        if (detected != candidate)
        {
            candidate = detected;
            candidateCount = 1;
        }
        else
        {
            candidateCount++;
        }

        // Require two consecutive detections
        if (candidateCount >= 2 &&
            detected != previous)
        {
            std::cout << "DETECTED: "
                      << detected << std::endl;

            previous = detected;
        }
    }

    Pa_StopStream(stream);
    Pa_CloseStream(stream);
    Pa_Terminate();

    return 0;
}
