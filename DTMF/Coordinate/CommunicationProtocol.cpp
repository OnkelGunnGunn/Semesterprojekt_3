
#include "CommunicationProtocol.h"
#include "DTMFReceiver.h"
#include <iostream>

// Calculate checksum
int CommunicationProtocol::calculateChecksum(
    const std::string& data) const
{
    int sum = 0;

    for (int i = 0; i < data.length(); i++)
    {
        int value;

        if (data[i] >= '0' && data[i] <= '9')
        {
            value = data[i] - '0';
        }
        else if (data[i] == '*')
        {
            value = 10;
        }
        else if (data[i] == '#')
        {
            value = 11;
        }
        else
        {
            return -1;
        }

        sum += (i + 1) * value;
    }

    return sum % 99;
}

// Verify checksum
bool CommunicationProtocol::verifyChecksum(
    const std::string& data,
    int receivedChecksum) const
{
    int calculated = calculateChecksum(data);

    if (calculated == -1)
        return false;

    return calculated == receivedChecksum;
}

// Calculate checksum and compare with robot's response
bool CommunicationProtocol::verifyRobotChecksum(
    const std::string& data,
    DTMFReceiver& receiver)
{
    int expectedChecksum = calculateChecksum(data);

    if (expectedChecksum == -1)
    {
        std::cout << "Invalid data!" << std::endl;
        return false;
    }

    std::cout << "Expected checksum: "
              << expectedChecksum << std::endl;

    int robotChecksum = receiver.listenForChecksum();

    if (robotChecksum == -1)
    {
        std::cout << "Could not receive checksum!" << std::endl;
        return false;
    }

    std::cout << "Robot checksum: "
              << robotChecksum << std::endl;

    return expectedChecksum == robotChecksum;
}

// Send checksum through DTMF
void CommunicationProtocol::sendChecksum(
    const std::string& data)
{
    int checksum = calculateChecksum(data);

    if (checksum == -1)
    {
        std::cout << "Invalid data!" << std::endl;
        return;
    }

    std::string checksumString = std::to_string(checksum);

    // Always send two digits
    if (checksumString.length() < 2)
        checksumString = "0" + checksumString;

    std::cout << "Sending checksum: "
              << checksumString << std::endl;

    audioPlayer.playSequence(checksumString, encoder);
}
