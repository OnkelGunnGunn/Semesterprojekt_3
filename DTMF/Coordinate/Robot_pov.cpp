#include <iostream>
#include <string>

#include "DTMFReceiver.h"
#include "CommunicationProtocol.h"


int main()
{
    DTMFReceiver receiver;
    CommunicationProtocol protocol;

    if (!receiver.initialize(7))
    {
        std::cerr << "Microphone initialization failed!" << std::endl;
        return 1;
    }
    /*
    
    AudioPlayer audioPlayer;
    DTMFEncoder encoder;
    audioPlayer.initialize();
    audioPlayer.playSequence("ABCD", encoder);
    Pa_Sleep(5000);
    */
    std::cout << "Robot started and listening..." << std::endl;

    while (true)
    {
        // 1. Wait for DD and send DD confirmation
        std::cout << "\nWaiting for handshake DD..." << std::endl;

        receiver.listenForHandshake();

        std::cout << "Handshake completed!" << std::endl;

        // 2. Receive coordinates
        std::string receivedData = receiver.listenForCoordinates();

        std::cout << "Received data: "
                  << receivedData << std::endl;

        // 3. Calculate and send checksum
        protocol.sendChecksum(receivedData);

        std::cout << "Checksum sent!" << std::endl;

        // 4. Wait for next handshake
        std::cout << "Waiting for next handshake..." << std::endl;
    }

    return 0;
}