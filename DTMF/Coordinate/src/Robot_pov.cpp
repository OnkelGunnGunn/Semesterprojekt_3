
#include <iostream>
#include <string>
#include "DTMFDecoder.h"
#include "DTMFReceiver.h"
#include "CommunicationProtocol.h"
#include "Palle.h"

int main()
{
    DTMFDecoder decode;
    DTMFReceiver receiver;
    CommunicationProtocol protocol;
    Palle motor;
    decode.listInputDevices();

    if (!receiver.initialize(1))
    {
        std::cerr << "Microphone initialization failed!"
                  << std::endl;
        return 1;
    }

    if (!motor.initialize())
    {
        std::cerr << "Motor initialization failed!"
                  << std::endl;
        return 1;
    }

    std::cout << "Robot started and listening..." << std::endl;

    while (true)
    {
        // 1. Wait for handshake
        std::cout << "\nWaiting for handshake DD..." << std::endl;

        receiver.listenForHandshake();

        std::cout << "Handshake completed!" << std::endl;

        std::cout << "Waiting for motor command (C* up / C# down)..."
                  << std::endl;

        while (true)
        {
            char first = receiver.listenForDigit();

            if (first != 'C')
            {
                continue;
            }

            char second = receiver.listenForDigit();

            if (second == '*')
            {
                std::cout << "Motor command C* received: moving up."
                          << std::endl;
                motor.rotateReverse(5000, 1);
                break;
            }

            if (second == '#')
            {
                std::cout << "Motor command C# received: moving down."
                          << std::endl;
                motor.rotateForward(5000, 1);
                break;
            }
        }

        // 2. Receive coordinates
        std::string receivedData =
            receiver.listenForCoordinates();

        std::cout << "Received data: "
                  << receivedData << std::endl;
        Pa_Sleep(1000);
        // 3. Calculate and send checksum
        bool sent = protocol.sendChecksum(receivedData, receiver);

        if (!sent)
        {
            std::cout << "Invalid data. Restarting handshake..."
                      << std::endl;
            continue;
        }

        // 4. Wait for C or D
        std::cout << "Waiting for checksum confirmation..." << std::endl;

        char response = receiver.waitForChecksumResponse(10);

        if (response == 'C')
        {
            std::cout << "Checksum accepted! Data is valid."
                      << std::endl;
        }
        else if (response == 'D')
        {
            std::cout << "Checksum rejected! Restarting handshake..."
                      << std::endl;
        }
        else
        {
            std::cout << "No response received. Restarting handshake..."
                      << std::endl;
        }

        // Loop starts again and waits for DD
    }

    return 0;
}
