
#ifndef DTMF_DECODER_H
#define DTMF_DECODER_H

#include <string>
#include <vector>
#include <stdint.h>
#include "portaudio.h"

class DTMFDecoder
{
public:
    DTMFDecoder();
    ~DTMFDecoder();

    bool initialize(int deviceIndex = -1);

    void listInputDevices();

    char readKey();

    bool waitForSequence(
        const std::string& expected,
        int timeoutMs
    );

    void close();

private:
    static constexpr int SAMPLE_RATE = 44100;
    static constexpr int N = 512;

    PaStream* stream;

    float samples[N];
    int silenceCount;
    char candidateKey;
    char previousKey;
    int candidateCount;

    double goertzel(
        const double* signal,
        double frequency
    );

    int strongest(double* powers, int start);

    char detectDTMF();

    bool initialized;
};

#endif
