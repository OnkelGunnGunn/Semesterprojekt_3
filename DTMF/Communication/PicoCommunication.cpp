
#include "PicoCommunication.h"

#include <iostream>
#include <chrono>
#include <algorithm>

#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#include <termios.h>
#include <errno.h>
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
        std::cerr << "Could not open Pico COM port! Error: "
                  << GetLastError() << std::endl;
        return false;
    }

    HANDLE handle = static_cast<HANDLE>(serialHandle);

    DCB settings = {};
    settings.DCBlength = sizeof(settings);

    if (!GetCommState(handle, &settings))
    {
        disconnect();
        return false;
    }

    settings.BaudRate = CBR_115200;
    settings.ByteSize = 8;
    settings.StopBits = ONESTOPBIT;
    settings.Parity = NOPARITY;

    if (!SetCommState(handle, &settings))
    {
        disconnect();
        return false;
    }

    COMMTIMEOUTS timeouts = {};
    timeouts.ReadIntervalTimeout = 40;
    timeouts.ReadTotalTimeoutConstant = 40;
    timeouts.ReadTotalTimeoutMultiplier = 10;

    if (!SetCommTimeouts(handle, &timeouts))
    {
        disconnect();
        return false;
    }

#else

    serialHandle = open(portName.c_str(), O_RDONLY | O_NOCTTY);

    if (serialHandle < 0)
    {
        std::cerr << "Could not open Pico serial port!" << std::endl;
        return false;
    }

    termios settings{};

    if (tcgetattr(serialHandle, &settings) != 0)
    {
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
        disconnect();
        return false;
    }

#endif

    connected = true;

    std::cout << "Connected to Pico on "
              << portName << std::endl;

    return true;
}

// --------------------------------
// Læs én komplet linje fra Pico
// --------------------------------


bool PicoCommunication::readLine(
    std::string& line,
    int timeoutMs)
{
    if (!connected)
        return false;

    auto deadline =
        std::chrono::steady_clock::now() +
        std::chrono::milliseconds(timeoutMs);

    while (std::chrono::steady_clock::now() < deadline)
    {
        char c;
        DWORD bytesRead = 0;

#ifdef _WIN32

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

#else

        int result = read(serialHandle, &c, 1);

        if (result < 0)
        {
            if (errno == EINTR)
                continue;

            return false;
        }

        bytesRead = static_cast<DWORD>(result);

#endif

        if (bytesRead == 0)
            continue;

        if (c == '\n')
        {
            line = receiveBuffer;
            receiveBuffer.clear();

            std::cout << "[PICO -> PC] "
                      << line << std::endl;

            return true;
        }

        if (c != '\r')
            receiveBuffer += c;
    }

    return false;
}


// --------------------------------
// Vent på modtaget sekvens
// --------------------------------



bool PicoCommunication::waitForMessage(
    const std::string& expected,
    int timeoutMs)
{
    auto deadline =
        std::chrono::steady_clock::now() +
        std::chrono::milliseconds(timeoutMs);

    std::cout << "Looking for message: "
              << expected << std::endl;

    while (std::chrono::steady_clock::now() < deadline)
    {
        std::string line;

        if (readLine(line, 100))
        {
            if (line == expected)
            {
                std::cout << "Correct message received!"
                          << std::endl;
                return true;
            }
        }
    }

    std::cout << "Timeout waiting for: "
              << expected << std::endl;

    return false;
}


bool PicoCommunication::readSequence(std::string& sequence)
{
    std::string line;

    if (!readLine(line, 100))
        return false;

    if (line.rfind("SEQ:", 0) == 0)
    {
        sequence = line.substr(4);
        return true;
    }

    return false;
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
