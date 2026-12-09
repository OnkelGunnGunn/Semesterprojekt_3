
#ifndef PICOCOMMUNICATION_H
#define PICOCOMMUNICATION_H

#include <string>

class PicoCommunication
{
private:
    std::string portName;
    std::string receiveBuffer;
    bool connected;

#ifdef _WIN32
    void* serialHandle;
#else
    int serialHandle;
#endif

    bool readLine(std::string& line, int timeoutMs);

public:
    PicoCommunication(const std::string& port = "COM12");
    ~PicoCommunication();

    bool connect();

    bool waitForMessage(const std::string& expected, int timeoutMs);

    bool readSequence(std::string& sequence);

    void disconnect();

    bool isConnected() const;
};

#endif
