
#include <iostream>
#include <string>
#include <thread>
#include <chrono>

#include "Coordinate/Coordinate.h"
#include "Coordinate/DTMFEncoder.h"
#include "Coordinate/CommunicationProtocol.h"
#include "Coordinate/DTMFReceiver.h"

int main()
{
    DTMFEncoder encoder;
    CommunicationProtocol verify;
    DTMFReceiver receiver;


    // --------------------------------
    // 1. Initialisering
    // --------------------------------

    //receiver.sendSequence("D");

    // Device 1 = Mikrofon (USB Audio Device)
    if (!receiver.initialize(1))
    {
        std::cerr << "Could not initialize audio system!"
                  << std::endl;
        return 1;
    }

    std::cout << "\nDTMF SYSTEM READY!" << std::endl;

    // --------------------------------
    // 2. Opret koordinater
    // --------------------------------

    Coordinate message(1111.2222, 6677.8989, 123456789, 11);

    std::string messageString = message.toString();
    std::string encodedData = encoder.encode(messageString);

    // Fjern A og B før checksum beregnes
    std::string originalData = encodedData;

    if (originalData.length() < 2 ||
        originalData.front() != 'A' ||
        originalData.back() != 'B')
    {
        std::cerr << "Invalid encoded coordinate sequence!"
                  << std::endl;
        return 1;
    }

    originalData = originalData.substr(
        1, originalData.length() - 2
    );

    int expectedChecksum =
        verify.calculateChecksum(originalData);

    if (expectedChecksum < 0)
    {
        std::cerr << "Could not calculate checksum!"
                  << std::endl;
        return 1;
    }

    std::cout << "Coordinates: " << messageString << std::endl;
    std::cout << "Encoded data: " << encodedData << std::endl;
    std::cout << "Expected checksum: "
              << expectedChecksum << std::endl;

    // --------------------------------
    // 3. Handshake
    // --------------------------------

    bool confirmed = false;

    while (!confirmed)
    {
       std::cout << "\nSending DD to robot..."
                  << std::endl;

        std::this_thread::sleep_for(
            std::chrono::milliseconds(500)
        );

        // Send DD gennem computerens højttalere
        receiver.sendSequence("DD");

        std::cout << "Waiting for robot confirmation..."
                  << std::endl;

        // Modtag DD gennem computerens mikrofon
        confirmed = receiver.waitForDDConfirmation(1000);

        if (confirmed)
        {
            std::cout << "Received DD from robot!"
                      << std::endl;
        }
        else
        {
            std::cout << "No DD received. Retrying..."
                      << std::endl;
        }
    }
        

    std::cout << "\nHANDSHAKE SUCCESSFUL!" << std::endl;

    std::this_thread::sleep_for(
        std::chrono::milliseconds(800)
    );

    // --------------------------------
    // 4. Send koordinater
    // --------------------------------

    std::cout << "\nSending coordinates..."
              << std::endl;

    // encodedData indeholder allerede A og B
    receiver.sendSequence(encodedData);

    std::cout << "Coordinates sent!" << std::endl;

    // --------------------------------
    // 5. Modtag checksum fra robotten
    // --------------------------------

    std::cout << "\nWaiting for robot checksum..."
              << std::endl;

    int receivedChecksum = receiver.listenForChecksum(30);

    if (receivedChecksum == -1)
    {
        std::cout << "Could not receive a valid checksum!"
                  << std::endl;

        return 1;
    }

    std::cout << "Received checksum: "
              << receivedChecksum << std::endl;

    // --------------------------------
    // 6. Sammenlign checksums
    // --------------------------------

    if (verify.verifyChecksum(originalData, receivedChecksum))
    {
        std::cout << "\nCHECKSUM MATCH!" << std::endl;
        std::cout << "COORDINATES SUCCESSFULLY RECEIVED!"
                  << std::endl;

        // Fortæl robotten, at checksummen er korrekt
        receiver.sendSequence("C");
    }
    else
    {
        std::cout << "\nCHECKSUM ERROR!" << std::endl;
        std::cout << "Coordinates were not received correctly."
                  << std::endl;

        // Fortæl robotten, at checksummen er forkert
        receiver.sendSequence("D");
    }

    std::cout << "\nDTMF communication finished."
              << std::endl;

    return 0;
}
