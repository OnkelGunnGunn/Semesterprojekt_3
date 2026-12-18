
#ifndef AUDIOPLAYER_H
#define AUDIOPLAYER_H

#include <string>
#include "DTMFEncoder.h"
#include <portaudio.h>

class AudioPlayer
{
private:
    bool ready;
    PaStream* outputStream;

    const int SAMPLE_RATE = 48000;
    const double AMPLITUDE = 0.2;
    const double DURATION = 0.2;

public:
    AudioPlayer();
    ~AudioPlayer();

    void initialize();
    void playTone(int lowFreq, int highFreq);
    void playSequence(const std::string& data, const DTMFEncoder& encoder);
};

#endif
