
#include "CommunicationProtocol.h"
#include "DTMFReceiver.h"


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


bool CommunicationProtocol::verifyChecksum(const std::string& data, int receivedChecksum) const
{
    int calculated = calculateChecksum(data);

    if (calculated == -1)
        return false;

    return calculated == receivedChecksum;
}

bool CommunicationProtocol::verifyRobotChecksum(
    const std::string& data,
    DTMFReceiver& receiver)
{
    int expectedChecksum = calculateChecksum(data);

    if (expectedChecksum == -1)
        return false;

    std::string response = receiver.listenForChecksum();

    try
    {
        int robotChecksum = std::stoi(response);
        return expectedChecksum == robotChecksum;
    }
    catch (...)
    {
        return false;
    }
}
void CommunicationProtocol::sendChecksum(const std::string& data)
{
    int checksum = calculateChecksum(data);

    if (checksum == -1)
    {
        std::cout << "Invalid data!" << std::endl;
        return;
    }

    std::string checksumString = std::to_string(checksum);

    // Ensure checksum always contains two digits
    if (checksumString.length() < 2)
        checksumString = "0" + checksumString;

    std::cout << "Sending checksum: " << checksumString << std::endl;

    audioPlayer.playSequence(checksumString, encoder);
}