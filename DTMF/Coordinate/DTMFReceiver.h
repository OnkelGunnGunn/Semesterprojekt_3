
#ifndef DTMFRECEIVER_H
#define DTMFRECEIVER_H

#include <string>
#include "DTMFDecoder.h"
#include "AudioPlayer.h"

class DTMFReceiver
{
private:
    DTMFDecoder decoder;
    AudioPlayer audioPlayer;

public:
    DTMFReceiver();
    ~DTMFReceiver();

    void listInputDevices();

    bool initialize(int deviceIndex = -1);

    char listenForDigit();
    int listenForChecksum();

    void listenForHandshake();
    void monitorDTMF();

    bool waitForDDConfirmation(int timeoutSeconds);

    std::string listenForCoordinates();
};

#endif
