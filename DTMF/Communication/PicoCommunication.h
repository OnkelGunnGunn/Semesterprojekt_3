
#pragma once

#include <string>

class PicoCommunication
{
private:
    std::string portName;
    bool connected;

    std::string receiveBuffer;

#ifdef _WIN32
    void* serialHandle;
#else
    int serialHandle;
#endif

public:
    PicoCommunication(const std::string& port);
    ~PicoCommunication();

    bool connect();
    void disconnect();

    bool readLine(std::string& line, int timeoutMs);
    bool waitForMessage(const std::string& expected, int timeoutMs);
    bool readSequence(std::string& sequence);

    bool isConnected() const;
};
