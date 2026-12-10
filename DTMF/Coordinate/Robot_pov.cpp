
#include <iostream>
#include <string>

#include "DTMFReceiver.h"
#include "CommunicationProtocol.h"

int main()
{
    DTMFReceiver receiver;
    CommunicationProtocol protocol;

    // Initialize microphone
    if (!receiver.initialize())
    {
        std::cerr << "Microphone initialization failed!" << std::endl;
        return 1;
    }
    receiver.monitorDTMF();

    std::cout << "Robot started and listening..." << std::endl;

    while (true)
    {
        // 1. Wait for DD and send DD confirmation
        std::cout << "\nWaiting for handshake DD..." << std::endl;

        receiver.listenForHandshake();

        std::cout << "Handshake completed!" << std::endl;

        // 2. Wait for A and receive coordinates until B
        std::string receivedData = receiver.listenForCoordinates();

        std::cout << "Received data: "
                  << receivedData << std::endl;

        // 3. Checksum verification
        // Checksum extraction must match the encoder's format.
        std::cout << "Coordinate data received." << std::endl;

        // 4. Return to waiting for the next DD
        std::cout << "Waiting for next handshake..." << std::endl;
    }

    return 0;
}
