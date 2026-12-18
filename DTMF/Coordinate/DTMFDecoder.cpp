
#include "DTMFDecoder.h"

#include <iostream>
#include <cmath>
#include <chrono>
#include <algorithm>

namespace
{
    const double frequencies[8] = {
        697, 770, 852, 941,
        1209, 1336, 1477, 1633
    };

    const char keys[4][4] = {
        {'1', '2', '3', 'A'},
        {'4', '5', '6', 'B'},
        {'7', '8', '9', 'C'},
        {'*', '0', '#', 'D'}
    };

    constexpr double PI = 3.14159265358979323846;
}

DTMFDecoder::DTMFDecoder()
    : stream(nullptr),
      candidateKey('\0'),
      previousKey('\0'),
      candidateCount(0),
      silenceCount(0),
      initialized(false)
{
}

DTMFDecoder::~DTMFDecoder()
{
    close();
}

// --------------------------------
// Initialisering
// --------------------------------

bool DTMFDecoder::initialize(int deviceIndex)
{
    PaError error = Pa_Initialize();

    if (error != paNoError)
    {
        std::cerr << "PortAudio initialization failed: "
                  << Pa_GetErrorText(error) << std::endl;
        return false;
    }

    if (deviceIndex < 0)
    {
        deviceIndex = Pa_GetDefaultInputDevice();
    }

    if (deviceIndex == paNoDevice)
    {
        std::cerr << "No microphone found!" << std::endl;
        Pa_Terminate();
        return false;
    }

    const PaDeviceInfo* deviceInfo =
        Pa_GetDeviceInfo(deviceIndex);

    if (deviceInfo == nullptr ||
        deviceInfo->maxInputChannels < 1)
    {
        std::cerr << "Invalid microphone device!" << std::endl;
        Pa_Terminate();
        return false;
    }

    PaStreamParameters inputParameters{};

    inputParameters.device = deviceIndex;
    inputParameters.channelCount = 1;
    inputParameters.sampleFormat = paFloat32;
    inputParameters.suggestedLatency =
        deviceInfo->defaultLowInputLatency;
    inputParameters.hostApiSpecificStreamInfo = nullptr;

    error = Pa_OpenStream(
        &stream,
        &inputParameters,
        nullptr,
        SAMPLE_RATE,
        N,
        paClipOff,
        nullptr,
        nullptr
    );

    if (error != paNoError)
    {
        std::cerr << "Could not open microphone: "
                  << Pa_GetErrorText(error) << std::endl;

        stream = nullptr;
        Pa_Terminate();
        return false;
    }

    error = Pa_StartStream(stream);

    if (error != paNoError)
    {
        std::cerr << "Could not start microphone: "
                  << Pa_GetErrorText(error) << std::endl;

        close();
        return false;
    }

    initialized = true;

    return true;
}

// --------------------------------
// Vis tilgængelige mikrofoner
// --------------------------------

void DTMFDecoder::listInputDevices()
{
    Pa_Initialize();

    int count = Pa_GetDeviceCount();

    std::cout << "\nAvailable microphones:\n";

    for (int i = 0; i < count; i++)
    {
        const PaDeviceInfo* info = Pa_GetDeviceInfo(i);

        if (info && info->maxInputChannels > 0)
        {
            std::cout << i << ": "
                      << info->name << std::endl;
        }
    }

    std::cout << std::endl;

    Pa_Terminate();
}

// --------------------------------
// Goertzel
// --------------------------------

double DTMFDecoder::goertzel(
    const double* signal,
    double frequency)
{
    double omega =
        2.0 * PI * frequency / SAMPLE_RATE;

    double coeff = 2.0 * cos(omega);

    double q0 = 0.0;
    double q1 = 0.0;
    double q2 = 0.0;

    for (int i = 0; i < N; i++)
    {
        q0 = coeff * q1 - q2 + signal[i];

        q2 = q1;
        q1 = q0;
    }

    return q1 * q1 + q2 * q2 -
           coeff * q1 * q2;
}

// --------------------------------
// Find stærkeste frekvens
// --------------------------------

int DTMFDecoder::strongest(
    double* powers,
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

// --------------------------------
// DTMF detektion
// --------------------------------

char DTMFDecoder::detectDTMF()
{
    double signal[N];
    double powers[8];

    double mean = 0.0;

    for (int i = 0; i < N; i++)
    {
        mean += samples[i];
    }

    mean /= N;

    double energy = 0.0;

    for (int i = 0; i < N; i++)
    {
        signal[i] = samples[i] - mean;
        energy += signal[i] * signal[i];
    }

    double rms = sqrt(energy / N);
    //std::cout << "Microphone RMS: " << rms << std::endl;

    if (rms < 0.0003)
    {
        return '\0';
    }

    // Hann window
    for (int i = 0; i < N; i++)
    {
        double window =
            0.5 - 0.5 * cos(
                2.0 * PI * i / (N - 1)
            );

        signal[i] *= window;
    }

    for (int i = 0; i < 8; i++)
    {
        powers[i] = goertzel(signal, frequencies[i]);
    }

    int row = strongest(powers, 0);
    int col = strongest(powers, 4);

    /*std::cout << "RMS: " << rms
          << " | Low: " << frequencies[row]
          << " Hz | High: " << frequencies[col]
          << " Hz" << std::endl;*/

    double secondRow = 0.0;
    double secondCol = 0.0;

    for (int i = 0; i < 4; i++)
    {
        if (i != row)
        {
            secondRow = std::max(secondRow, powers[i]);
        }

        if (i != col - 4)
        {
            secondCol = std::max(secondCol, powers[i + 4]);
        }
    }

    if (powers[row] < secondRow * 2.0)
    {
        return '\0';
    }

    if (powers[col] < secondCol * 2.0)
    {
        return '\0';
    }

    double threshold =
        N * N * rms * rms * 0.015;

    if (powers[row] < threshold ||
        powers[col] < threshold)
    {
        return '\0';
    }

    return keys[row][col - 4];
}

// --------------------------------
// Læs én ny DTMF-tone
// --------------------------------




char DTMFDecoder::readKey()
{
    if (!initialized)
        return '\0';

    PaError error = Pa_ReadStream(stream, samples, N);

    if (error != paNoError &&
        error != paInputOverflowed)
    {
        return '\0';
    }

    char key = detectDTMF();

    if (key == '\0')
    {
        candidateKey = '\0';
        candidateCount = 0;

        silenceCount++;

        if (silenceCount >= 2)
        {
            previousKey = '\0';
        }

        return '\0';
    }

    silenceCount = 0;

    if (key != candidateKey)
    {
        candidateKey = key;
        candidateCount = 1;
    }
    else
    {
        candidateCount++;
    }

    if (candidateCount >= 2 && key != previousKey)
    {
        previousKey = key;
        return key;
    }

    return '\0';
}




// --------------------------------
// Vent på en bestemt sekvens
// --------------------------------

bool DTMFDecoder::waitForSequence(
    const std::string& expected,
    int timeoutMs)
{
    std::string received;

    auto deadline =
        std::chrono::steady_clock::now() +
        std::chrono::milliseconds(timeoutMs);

    while (std::chrono::steady_clock::now() < deadline)
    {
        char key = readKey();

        if (key != '\0')
        {
            std::cout << "Received: "
                      << key << std::endl;

            received += key;

            if (received.size() > expected.size())
            {
                received.erase(
                    0,
                    received.size() - expected.size()
                );
            }

            if (received == expected)
            {
                return true;
            }
        }
    }

    return false;
}

// --------------------------------
// Luk mikrofon
// --------------------------------

void DTMFDecoder::close()
{
    if (stream != nullptr)
    {
        Pa_StopStream(stream);
        Pa_CloseStream(stream);
        stream = nullptr;
    }

    if (initialized)
    {
        initialized = false;
        Pa_Terminate();
    }
}
