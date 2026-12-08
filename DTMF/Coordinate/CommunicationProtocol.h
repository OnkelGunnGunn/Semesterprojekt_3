
#ifndef COMMUNICATION_PROTOCOL_H
#define COMMUNICATION_PROTOCOL_H

#include <string>

class CommunicationProtocol
{
public:

    // Calculate checksum
    int calculateChecksum(const std::string& data) const;

    // Verify received checksum
    bool verifyChecksum(const std::string& data, int receivedChecksum) const;

};

#endif

 