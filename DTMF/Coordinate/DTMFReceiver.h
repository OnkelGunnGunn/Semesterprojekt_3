
#ifndef DTMFRECEIVER_H
#define DTMFRECEIVER_H

#include <string>
#include <vector>
#include <iostream>
#include <portaudio.h>
#include "AudioPlayer.h"

class DTMFReceiver
{
private:
    PaStream* stream;
    AudioPlayer audioPlayer;

    static constexpr int SAMPLE_RATE = 44100;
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

    double goertzel(
        const std::vector<float>& samples,
        double frequency);

    char detectDigit(
        const std::vector<float>& samples);

public:
    DTMFReceiver();
    ~DTMFReceiver();
    void listInputDevices();

    bool initialize(int deviceIndex);

    char listenForDigit();
    int listenForChecksum();

    void waitForSilence();
    void listenForHandshake();
    void monitorDTMF();

    bool waitForDDConfirmation(int timeoutSeconds);

    std::string listenForCoordinates();
};

#endif
