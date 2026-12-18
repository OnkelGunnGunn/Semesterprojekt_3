#ifndef AUDIOPLAYER_H
#define AUDIOPLAYER_H

#include <string>
#include "DTMFEncoder.h"

class AudioPlayer
{
private:
    bool ready;

    const int SAMPLE_RATE = 48000;
    const double AMPLITUDE = 0.2;
    const double DURATION = 0.05;

public:
    AudioPlayer();
    ~AudioPlayer();
    void initialize();
    void playTone(int lowFreq, int highFreq);
    void playSequence(const std::string& data, const DTMFEncoder& encoder);
};

#endif
