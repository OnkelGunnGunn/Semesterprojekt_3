
#ifndef COMMUNICATION_PROTOCOL_H
#define COMMUNICATION_PROTOCOL_H

#include <string>
#include "DTMFReceiver.h"

class CommunicationProtocol
{
public:
    void sendChecksum(const std::string& data) const;
    // Calculate checksum
    int calculateChecksum(const std::string& data) const;

    // Verify received checksum
    bool verifyChecksum(const std::string& data, int receivedChecksum) const;
    bool verifyRobotChecksum(const std::string& data, DTMFReceiver& receiver);
};


#endif

 