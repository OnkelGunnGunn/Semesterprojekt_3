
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

    bool initialize(int deviceIndex = -1);

    void listInputDevices();

    char listenForDigit();
    int listenForChecksum(int timeoutSeconds = 5);
    char waitForChecksumResponse(int timeoutSeconds = 5);

    void sendSequence(const std::string& data);

    void listenForHandshake();
    void monitorDTMF();

    bool waitForDDConfirmation(int timeoutSeconds);

    std::string listenForCoordinates();
};

#endif
