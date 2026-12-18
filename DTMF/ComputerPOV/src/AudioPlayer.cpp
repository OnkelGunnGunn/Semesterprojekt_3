
#include "AudioPlayer.h"

#include <iostream>
#include <cmath>
#include <cstdint>
#include <vector>
#include <thread>
#include <chrono>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

AudioPlayer::AudioPlayer()
{
    ready = false;
    outputStream = nullptr;
}

AudioPlayer::~AudioPlayer()
{
    if (outputStream != nullptr)
    {
        Pa_StopStream(outputStream);
        Pa_CloseStream(outputStream);
        outputStream = nullptr;
    }
}

void AudioPlayer::initialize()
{
    PaError err = Pa_Initialize();

    if (err != paNoError)
    {
        std::cerr << "PortAudio initialization failed: "
                  << Pa_GetErrorText(err) << std::endl;
        return;
    }

    PaDeviceIndex device = Pa_GetDefaultOutputDevice();

    if (device == paNoDevice)
    {
        std::cerr << "No audio output device found!" << std::endl;
        Pa_Terminate();
        return;
    }

    const PaDeviceInfo* deviceInfo = Pa_GetDeviceInfo(device);

    std::cout << "Using speaker: "
              << deviceInfo->name << std::endl;

    PaStreamParameters outputParameters{};

    outputParameters.device = device;
    outputParameters.channelCount = 1;
    outputParameters.sampleFormat = paInt16;
    outputParameters.suggestedLatency =
        deviceInfo->defaultLowOutputLatency;
    outputParameters.hostApiSpecificStreamInfo = nullptr;

    err = Pa_OpenStream(
        &outputStream,
        nullptr,
        &outputParameters,
        SAMPLE_RATE,
        256,
        paClipOff,
        nullptr,
        nullptr
    );

    if (err != paNoError)
    {
        std::cerr << "Could not open audio stream: "
                  << Pa_GetErrorText(err) << std::endl;

        outputStream = nullptr;
        Pa_Terminate();
        return;
    }

    err = Pa_StartStream(outputStream);

    if (err != paNoError)
    {
        std::cerr << "Could not start audio stream: "
                  << Pa_GetErrorText(err) << std::endl;

        Pa_CloseStream(outputStream);
        outputStream = nullptr;
        Pa_Terminate();
        return;
    }

    ready = true;

    std::cout << "Audio output ready!" << std::endl;
}

void AudioPlayer::playTone(int lowFreq, int highFreq)
{
    if (!ready || outputStream == nullptr)
    {
        std::cerr << "ERROR: Audio stream is not initialized!"
                  << std::endl;
        return;
    }

    const int sampleCount =
        static_cast<int>(SAMPLE_RATE * DURATION);

    std::vector<int16_t> signal(sampleCount);

    for (int n = 0; n < sampleCount; n++)
    {
        double t = static_cast<double>(n) / SAMPLE_RATE;

        double low = std::sin(2 * M_PI * lowFreq * t);
        double high = std::sin(2 * M_PI * highFreq * t);

        double value = (low + high) * AMPLITUDE;

        if (value > 1.0)
            value = 1.0;

        if (value < -1.0)
            value = -1.0;

        signal[n] = static_cast<int16_t>(value * 32767);
    }

    PaError err = Pa_WriteStream(
        outputStream,
        signal.data(),
        sampleCount
    );

    if (err != paNoError)
    {
        std::cerr << "Audio playback error: "
                  << Pa_GetErrorText(err) << std::endl;
    }
}

void AudioPlayer::playSequence(
    const std::string& data,
    const DTMFEncoder& encoder)
{
    for (char c : data)
    {
        auto frequencies = encoder.getFrequency(c);

        std::cout << "Playing key: " << c << std::endl;

        playTone(frequencies.first, frequencies.second);

        std::this_thread::sleep_for(
            std::chrono::milliseconds(1000)
        );
    }
}
