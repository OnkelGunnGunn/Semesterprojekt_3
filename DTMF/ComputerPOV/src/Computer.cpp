
#include <iostream>
#include <string>
#include <thread>
#include <chrono>

#include "Coordinate.h"
#include "DTMFEncoder.h"
#include "CommunicationProtocol.h"
#include "DTMFReceiver.h"

int main()
{
    DTMFEncoder encoder;
    CommunicationProtocol verify;
    DTMFReceiver receiver;

    // --------------------------------
    // 1. Initialisering
    // --------------------------------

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

    Coordinate message(1.11, 0.445, 0.000, 11);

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
    // 3. Handshake med automatisk retry
    // --------------------------------

    bool confirmed = false;
    int handshakeAttempt = 0;

    while (!confirmed)
    {
        handshakeAttempt++;

        std::cout << "\nHandshake attempt: "
                  << handshakeAttempt << std::endl;

        std::cout << "Sending DD to robot..."
                  << std::endl;

        receiver.sendSequence("DD");

        std::cout << "Waiting 5 seconds for DD confirmation..."
                  << std::endl;

        confirmed = receiver.waitForDDConfirmation(5);

        if (confirmed)
        {
            std::cout << "Received DD from robot!"
                      << std::endl;
        }
        else
        {
            std::cout << "No DD received. Retrying handshake..."
                      << std::endl;

            std::this_thread::sleep_for(
                std::chrono::milliseconds(500)
            );
        }
    }

    std::cout << "\nHANDSHAKE SUCCESSFUL!" << std::endl;

    std::this_thread::sleep_for(
        std::chrono::milliseconds(1500)
    );

    // --------------------------------
    // 4. Send koordinater og modtag checksum
    // --------------------------------

    bool checksumConfirmed = false;
    int transmissionAttempt = 0;

    while (!checksumConfirmed)
    {
        transmissionAttempt++;

        std::cout << "\n================================"
                  << std::endl;

        std::cout << "TRANSMISSION ATTEMPT: "
                  << transmissionAttempt << std::endl;

        std::cout << "================================"
                  << std::endl;

        // Send koordinater
        std::cout << "\nSending coordinates..."
                  << std::endl;

        receiver.sendSequence(encodedData);

        std::cout << "Coordinates sent!" << std::endl;

        // --------------------------------
        // 5. Vent på checksum
        // --------------------------------

        std::cout << "\nWaiting 10 seconds for robot checksum..."
                  << std::endl;

        int receivedChecksum = receiver.listenForChecksum(10);

        if (receivedChecksum == -1)
        {
            std::cout << "\nERROR: No valid checksum received!"
                      << std::endl;

            std::cout << "Resending coordinates..."
                      << std::endl;

            std::this_thread::sleep_for(
                std::chrono::milliseconds(500)
            );

            continue;
        }

        std::cout << "\nReceived checksum: "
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
            std::cout << "Sending C (confirmation)..."
                      << std::endl;


            Pa_Sleep(1000); // Vent 500 ms før afsendelse for at sikre, at robotten er klar til at modtage
            receiver.sendSequence("C");

            checksumConfirmed = true;
        }
        else
        {
            std::cout << "\nCHECKSUM ERROR!" << std::endl;

            std::cout << "Expected checksum: "
                      << expectedChecksum << std::endl;

            std::cout << "Received checksum: "
                      << receivedChecksum << std::endl;

            // Fortæl robotten, at checksummen er forkert
            std::cout << "Sending D (error)..."
                      << std::endl;

            receiver.sendSequence("D");

            std::cout << "Resending coordinates..."
                      << std::endl;

            std::this_thread::sleep_for(
                std::chrono::milliseconds(500)
            );
        }
    }

    // --------------------------------
    // 7. Kommunikation afsluttet
    // --------------------------------

    std::cout << "\n================================"
              << std::endl;

    std::cout << "DTMF COMMUNICATION SUCCESSFUL!"
              << std::endl;

    std::cout << "================================"
              << std::endl;

    return 0;
}
