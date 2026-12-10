
#ifndef DTMFRECEIVER_H
#define DTMFRECEIVER_H

#include <string>
#include <iostream>
#include "AudioPlayer.h"
#include <portaudio.h>
#include <vector>

class DTMFReceiver
{
private:
    PaStream* stream;
    AudioPlayer audioPlayer;

    static constexpr int SAMPLE_RATE = 8000;
    static constexpr int N = 410;

    const double dtmf_freqs[8] = {
        697, 770, 852, 941,
        1209, 1336, 1477, 1633
    };

    const char dtmf_keys[4][4] = {
        {'1', '2', '3', 'A'},
        {'4', '5', '6', 'B'},
        {'7', '8', '9', 'C'},
        {'*', '0', '#', 'D'}
    };

    double goertzel(const std::vector<float>& samples,
                    double frequency);

    char detectDigit(const std::vector<float>& samples);

public:
    int listenForChecksum();
    void monitorDTMF();
    DTMFReceiver();
    ~DTMFReceiver();
    void listenForHandshake();
    bool initialize();
    char listenForDigit();
    void waitForSilence();
    bool waitForDDConfirmation(int timeoutSeconds);    
    std::string listenForCoordinates();
};

#endif
