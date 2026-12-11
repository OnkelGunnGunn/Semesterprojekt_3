
#include "AudioPlayer.h"

#include <iostream>
#include <cmath>

#define M_PI 3.14159265358979323846

AudioPlayer::AudioPlayer()
{
    stream = nullptr;
}

AudioPlayer::~AudioPlayer()
{
    if (stream != nullptr)
    {
        Pa_StopStream(stream);
        Pa_CloseStream(stream);
        stream = nullptr;
    }

    Pa_Terminate();
}

void AudioPlayer::initialize()
{
    PaError error = Pa_Initialize();

    if (error != paNoError)
    {
        std::cerr << "PortAudio initialization failed: "
                  << Pa_GetErrorText(error) << std::endl;
        return;
    }

    PaDeviceIndex outputDevice = Pa_GetDefaultOutputDevice();

    if (outputDevice == paNoDevice)
    {
        std::cerr << "No audio output device found!" << std::endl;
        return;
    }

    const PaDeviceInfo* info = Pa_GetDeviceInfo(outputDevice);

    std::cout << "Using speaker: " << info->name << std::endl;

    error = Pa_OpenDefaultStream(
        &stream,
        0,
        1,
        paFloat32,
        SAMPLE_RATE,
        paFramesPerBufferUnspecified,
        nullptr,
        nullptr
    );

    if (error != paNoError)
    {
        std::cerr << "Could not open speaker: "
                  << Pa_GetErrorText(error) << std::endl;
        stream = nullptr;
        return;
    }

    error = Pa_StartStream(stream);

    if (error != paNoError)
    {
        std::cerr << "Could not start speaker: "
                  << Pa_GetErrorText(error) << std::endl;

        Pa_CloseStream(stream);
        stream = nullptr;
        return;
    }

    std::cout << "Audio output ready!" << std::endl;
}



void AudioPlayer::playTone(int lowFreq, int highFreq)
{
    if (stream == nullptr)
    {
        std::cerr << "ERROR: Audio stream is not initialized!" << std::endl;
        return;
    }

    // Start streamen igen, hvis den er stoppet.
    if (Pa_IsStreamStopped(stream) == 1)
    {
        PaError err = Pa_StartStream(stream);

        if (err != paNoError)
        {
            std::cerr << "Could not start audio stream: "
                      << Pa_GetErrorText(err) << std::endl;
            return;
        }
    }

    const int N = SAMPLE_RATE * DURATION;
    std::vector<float> signal(N);

    // Generate DTMF signal
    for (int n = 0; n < N; n++)
    {
        double t = static_cast<double>(n) / SAMPLE_RATE;

        double low = sin(2 * M_PI * lowFreq * t);
        double high = sin(2 * M_PI * highFreq * t);

        signal[n] = (low + high) * AMPLITUDE;
    }

    // Play complete tone in one write.
    PaError err = Pa_WriteStream(stream, signal.data(), N);

    if (err != paNoError && err != paOutputUnderflowed)
    {
        std::cerr << "Audio playback error: "
                  << Pa_GetErrorText(err) << std::endl;
    }
    else
    {
        //std::cout << "Tone successfully written to audio output."
       //           << std::endl;
    }

    // Stop stream and let pending audio finish.
    err = Pa_StopStream(stream);

    if (err != paNoError)
    {
        std::cerr << "Could not stop audio stream: "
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

        Pa_Sleep(50);
    }
}
