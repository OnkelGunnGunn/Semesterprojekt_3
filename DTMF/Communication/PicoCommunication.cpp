
#include "PicoCommunication.h"

#include <iostream>

#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#include <termios.h>
#endif

PicoCommunication::PicoCommunication(const std::string& port)
    : portName(port), connected(false)
{
#ifdef _WIN32
    serialHandle = INVALID_HANDLE_VALUE;
#else
    serialHandle = -1;
#endif
}

PicoCommunication::~PicoCommunication()
{
    disconnect();
}

bool PicoCommunication::connect()
{
#ifdef _WIN32

    // Åbn den serielle port
    std::string fullPortName = "\\\\.\\" + portName;

    serialHandle = CreateFileA(
        fullPortName.c_str(),
        GENERIC_READ | GENERIC_WRITE,
        0,
        nullptr,
        OPEN_EXISTING,
        0,
        nullptr
    );

    if (serialHandle == INVALID_HANDLE_VALUE)
    {
        std::cerr << "Could not open Pico COM port!" << std::endl;
        std::cerr << "Windows error code: "
                  << GetLastError() << std::endl;
        return false;
    }

    HANDLE handle = static_cast<HANDLE>(serialHandle);

    // Opsæt seriel kommunikation
    DCB settings = {};
    settings.DCBlength = sizeof(settings);

    if (!GetCommState(handle, &settings))
    {
        std::cerr << "GetCommState failed: "
                  << GetLastError() << std::endl;
        disconnect();
        return false;
    }

    settings.BaudRate = CBR_115200;
    settings.ByteSize = 8;
    settings.StopBits = ONESTOPBIT;
    settings.Parity = NOPARITY;

    if (!SetCommState(handle, &settings))
    {
        std::cerr << "SetCommState failed: "
                  << GetLastError() << std::endl;
        disconnect();
        return false;
    }

    // Indstil timeout ved læsning
    COMMTIMEOUTS timeouts = {};
    timeouts.ReadIntervalTimeout = 50;
    timeouts.ReadTotalTimeoutConstant = 50;
    timeouts.ReadTotalTimeoutMultiplier = 10;

    if (!SetCommTimeouts(handle, &timeouts))
    {
        std::cerr << "SetCommTimeouts failed: "
                  << GetLastError() << std::endl;
        disconnect();
        return false;
    }

#else

    // Linux / Raspberry Pi
    serialHandle = open(portName.c_str(), O_RDONLY | O_NOCTTY);

    if (serialHandle < 0)
    {
        std::cerr << "Could not open Pico serial port!" << std::endl;
        return false;
    }

    termios settings{};

    if (tcgetattr(serialHandle, &settings) != 0)
    {
        std::cerr << "tcgetattr failed." << std::endl;
        disconnect();
        return false;
    }

    cfsetispeed(&settings, B115200);
    cfsetospeed(&settings, B115200);

    settings.c_cflag &= ~PARENB;
    settings.c_cflag &= ~CSTOPB;
    settings.c_cflag &= ~CSIZE;
    settings.c_cflag |= CS8;
    settings.c_cflag |= CLOCAL | CREAD;

    settings.c_lflag = 0;
    settings.c_iflag = 0;
    settings.c_oflag = 0;

    settings.c_cc[VMIN] = 0;
    settings.c_cc[VTIME] = 1;

    if (tcsetattr(serialHandle, TCSANOW, &settings) != 0)
    {
        std::cerr << "tcsetattr failed." << std::endl;
        disconnect();
        return false;
    }

#endif

    connected = true;

    std::cout << "Connected to Pico on "
              << portName << std::endl;

    return true;
}

bool PicoCommunication::readSequence(std::string& sequence)
{
    if (!connected)
        return false;

    char c;

    while (true)
    {
#ifdef _WIN32

        DWORD bytesRead = 0;

        if (!ReadFile(
            static_cast<HANDLE>(serialHandle),
            &c,
            1,
            &bytesRead,
            nullptr))
        {
            std::cerr << "ReadFile failed: "
                      << GetLastError() << std::endl;
            return false;
        }

        if (bytesRead == 0)
            return false;

#else

        int bytesRead = read(serialHandle, &c, 1);

        if (bytesRead <= 0)
            return false;

#endif

        if (c == '\n')
        {
            if (receiveBuffer.rfind("SEQ:", 0) == 0)
            {
                sequence = receiveBuffer.substr(4);
                receiveBuffer.clear();
                return true;
            }

            // Ignorer andre beskeder, f.eks. KEY:
            receiveBuffer.clear();
        }
        else if (c != '\r')
        {
            receiveBuffer += c;
        }
    }
}

void PicoCommunication::disconnect()
{
#ifdef _WIN32

    if (serialHandle != INVALID_HANDLE_VALUE)
    {
        CloseHandle(static_cast<HANDLE>(serialHandle));
        serialHandle = INVALID_HANDLE_VALUE;
    }

#else

    if (serialHandle >= 0)
    {
        close(serialHandle);
        serialHandle = -1;
    }

#endif

    connected = false;
    receiveBuffer.clear();
}

bool PicoCommunication::isConnected() const
{
    return connected;
}
