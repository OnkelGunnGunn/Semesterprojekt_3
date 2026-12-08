
#include "CommunicationProtocol.h"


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
