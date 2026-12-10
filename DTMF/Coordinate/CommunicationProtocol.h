#ifndef COMMUNICATION_PROTOCOL_H
#define COMMUNICATION_PROTOCOL_H

#include <string>
#include "DTMFReceiver.h"
#include "AudioPlayer.h"
#include "DTMFEncoder.h"

class CommunicationProtocol
{
private:
    AudioPlayer audioPlayer;
    DTMFEncoder encoder;

public:
    int calculateChecksum(const std::string& data) const;

    void sendChecksum(const std::string& data);

    bool verifyChecksum(
        const std::string& data,
        int receivedChecksum) const;

    bool verifyRobotChecksum(
        const std::string& data,
        DTMFReceiver& receiver);
};

#endif