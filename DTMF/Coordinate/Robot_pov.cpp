
#include <iostream>
#include <string>

#include "DTMFReceiver.h"
#include "CommunicationProtocol.h"

int main()
{
    DTMFReceiver receiver;
    CommunicationProtocol protocol;

    DTMFEncoder encoder;
    AudioPlayer audioPlayer;
    std::string GYAT ="DD*#ABCD";
    audioPlayer.initialize();
    audioPlayer.playSequence(GYAT, encoder);

    if (!receiver.initialize(7))
    {
        std::cerr << "Microphone initialization failed!"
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
