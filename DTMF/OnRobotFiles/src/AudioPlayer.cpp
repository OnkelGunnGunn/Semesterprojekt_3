#include "AudioPlayer.h"

#include <iostream>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>
#include <thread>
#include <chrono>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

AudioPlayer::AudioPlayer()
{
    ready = false;
}

AudioPlayer::~AudioPlayer()
{
}

void AudioPlayer::initialize()
{
    ready = true;
    std::cout << "Audio output ready!" << std::endl;
}

void AudioPlayer::playTone(int lowFreq, int highFreq)
{
    if (!ready)
    {
        std::cerr << "ERROR: Audio stream is not initialized!" << std::endl;
        return;
    }

    const int sampleCount = static_cast<int>(SAMPLE_RATE * DURATION);
    std::vector<int16_t> signal(sampleCount);

    for (int n = 0; n < sampleCount; n++)
    {
        double t = static_cast<double>(n) / SAMPLE_RATE;

        double low = std::sin(2 * M_PI * lowFreq * t);
        double high = std::sin(2 * M_PI * highFreq * t);

        double value = (low + high) * AMPLITUDE;

        if (value > 1.0)
        {
            value = 1.0;
        }
        if (value < -1.0)
        {
            value = -1.0;
        }

        signal[n] = static_cast<int16_t>(value * 32767);
    }

    FILE* speaker = popen(
        "aplay -q -f S16_LE -c 1 -r 48000 -t raw",
        "w");

    if (speaker == nullptr)
    {
        std::cerr << "Could not start aplay." << std::endl;
        return;
    }

    size_t wrote = std::fwrite(
        signal.data(),
        sizeof(int16_t),
        signal.size(),
        speaker);

    int status = pclose(speaker);

    if (wrote != signal.size() || status != 0)
    {
        std::cerr << "Audio playback error." << std::endl;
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

        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }
}
