
#include "DTMFDecoder.h"

#include <iostream>
#include <cmath>
#include <chrono>
#include <algorithm>

namespace
{
    // Standard DTMF frequencies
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

    constexpr double PI = 3.14159265358979323846;

    // Detection settings
    constexpr double RMS_THRESHOLD = 0.01;
    constexpr double DOMINANCE_RATIO = 2.5;
    constexpr double MIN_FREQUENCY_RATIO = 0.04;

    // Require two consecutive detections
    constexpr int REQUIRED_DETECTIONS = 2;

    // Require two silent windows before accepting the same key again
    constexpr int REQUIRED_SILENCE = 2;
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
// INITIALIZATION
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

    std::cout << "Microphone initialized successfully."
              << std::endl;

    std::cout << "Sample rate: " << SAMPLE_RATE
              << " Hz" << std::endl;

    std::cout << "Window size: " << N
              << " samples" << std::endl;

    return true;
}


// --------------------------------
// LIST INPUT DEVICES
// --------------------------------

void DTMFDecoder::listInputDevices()
{
    PaError error = Pa_Initialize();

    if (error != paNoError)
    {
        std::cerr << "PortAudio initialization failed."
                  << std::endl;
        return;
    }

    int count = Pa_GetDeviceCount();

    std::cout << "\nAvailable microphones:\n";

    if (count < 0)
    {
        std::cerr << "Could not get device count."
                  << std::endl;
    }
    else
    {
        for (int i = 0; i < count; i++)
        {
            const PaDeviceInfo* info = Pa_GetDeviceInfo(i);

            if (info && info->maxInputChannels > 0)
            {
                std::cout << i << ": "
                          << info->name << std::endl;
            }
        }
    }

    std::cout << std::endl;

    Pa_Terminate();
}


// --------------------------------
// GOERTZEL ALGORITHM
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
        q0 = signal[i] + coeff * q1 - q2;

        q2 = q1;
        q1 = q0;
    }

    double power =
        q1 * q1 +
        q2 * q2 -
        coeff * q1 * q2;

    return std::max(0.0, power);
}


// --------------------------------
// FIND STRONGEST FREQUENCY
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
// DTMF DETECTION
// --------------------------------

char DTMFDecoder::detectDTMF()
{
    double signal[N];
    double powers[8];

    // --------------------------------
    // 1. Calculate DC offset
    // --------------------------------

    double mean = 0.0;

    for (int i = 0; i < N; i++)
    {
        mean += samples[i];
    }

    mean /= N;

    // --------------------------------
    // 2. Remove DC offset and calculate RMS
    // --------------------------------

    double energy = 0.0;

    for (int i = 0; i < N; i++)
    {
        signal[i] = static_cast<double>(samples[i]) - mean;

        energy += signal[i] * signal[i];
    }

    double rms = sqrt(energy / N);

    // Reject signals that are too weak
    if (rms < RMS_THRESHOLD)
    {
        return '\0';
    }

    // --------------------------------
    // 3. Apply Hann window
    // --------------------------------

    double windowEnergy = 0.0;

    for (int i = 0; i < N; i++)
    {
        double window =
            0.5 * (1.0 - cos(
                2.0 * PI * i / (N - 1)
            ));

        signal[i] *= window;

        windowEnergy += signal[i] * signal[i];
    }

    // --------------------------------
    // 4. Calculate Goertzel power
    // --------------------------------

    for (int i = 0; i < 8; i++)
    {
        powers[i] = goertzel(signal, frequencies[i]);
    }

    // --------------------------------
    // 5. Find strongest row and column
    // --------------------------------

    int row = strongest(powers, 0);
    int col = strongest(powers, 4);

    // --------------------------------
    // 6. Check frequency dominance
    // --------------------------------

    double secondRow = 0.0;
    double secondCol = 0.0;

    for (int i = 0; i < 4; i++)
    {
        if (i != row)
        {
            secondRow = std::max(
                secondRow,
                powers[i]
            );
        }

        if (i != col - 4)
        {
            secondCol = std::max(
                secondCol,
                powers[i + 4]
            );
        }
    }

    if (secondRow > 0.0 &&
        powers[row] < secondRow * DOMINANCE_RATIO)
    {
        return '\0';
    }

    if (secondCol > 0.0 &&
        powers[col] < secondCol * DOMINANCE_RATIO)
    {
        return '\0';
    }

    // --------------------------------
    // 7. Check that both frequencies
    //    contain sufficient energy
    // --------------------------------

    double minimumPower =
        N * windowEnergy * MIN_FREQUENCY_RATIO;

    if (powers[row] < minimumPower ||
        powers[col] < minimumPower)
    {
        return '\0';
    }

    // --------------------------------
    // 8. Return detected DTMF key
    // --------------------------------

    return keys[row][col - 4];
}


// --------------------------------
// READ ONE DTMF KEY
// --------------------------------

char DTMFDecoder::readKey()
{
    if (!initialized)
    {
        return '\0';
    }

    PaError error = Pa_ReadStream(
        stream,
        samples,
        N
    );

    if (error != paNoError &&
        error != paInputOverflowed)
    {
        std::cerr << "Microphone read error: "
                  << Pa_GetErrorText(error) << std::endl;

        return '\0';
    }

    char key = detectDTMF();

    // --------------------------------
    // No valid tone detected
    // --------------------------------

    if (key == '\0')
    {
        candidateKey = '\0';
        candidateCount = 0;

        silenceCount++;

        if (silenceCount >= REQUIRED_SILENCE)
        {
            previousKey = '\0';
        }

        return '\0';
    }

    silenceCount = 0;

    // --------------------------------
    // Check candidate key
    // --------------------------------

    if (key != candidateKey)
    {
        candidateKey = key;
        candidateCount = 1;
    }
    else
    {
        candidateCount++;
    }

    // --------------------------------
    // Accept stable key only once
    // --------------------------------

    if (candidateCount >= REQUIRED_DETECTIONS &&
        key != previousKey)
    {
        previousKey = key;

        return key;
    }

    return '\0';
}


// --------------------------------
// WAIT FOR A SEQUENCE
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
// CLOSE MICROPHONE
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
