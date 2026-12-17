
#include <iostream>
#include <string>
#include <chrono>

#include "Coordinate/Coordinate.h"
#include "Coordinate/DTMFEncoder.h"
#include "Coordinate/AudioPlayer.h"
#include "Coordinate/CommunicationProtocol.h"
#include "Communication/PicoCommunication.h"

int main()
{
    DTMFEncoder encoder;
    AudioPlayer player;
    PicoCommunication pico("COM12");
    CommunicationProtocol verify;


    // --------------------------------
    // 1. Initialisering
    // --------------------------------

    player.initialize();

    //player.playSequence("123456789CCCD#*", encoder);

    if (!pico.connect())
    {
        std::cerr << "Could not connect to Pico!" << std::endl;
        return 1;
    }

    std::cout << "\nDTMF SYSTEM READY!" << std::endl;

    // --------------------------------
    // 2. Opret koordinater
    // --------------------------------

    Coordinate position(1111.2222, 6677.8989, 123456789);

    std::string positionString = position.toString();

    std::string encodedData = encoder.encode(positionString);

    std::string originalData = encodedData;

    // Fjerner Start og slut kritirie A og B
    if (originalData.front() == 'A' &&
        originalData.back() == 'B')
    {
        originalData = originalData.substr(
            1, originalData.length() - 2
        );
    }

    // Beregn checksum ud fra de originale koordinater
    int expectedChecksum = verify.calculateChecksum(originalData);


    std::cout << "Coordinates: " << positionString << std::endl;
    std::cout << "Encoded data: " << encodedData << std::endl;
    std::cout << "Expected checksum: "<< expectedChecksum << std::endl;

    // --------------------------------
    // 3. Handshake
    // --------------------------------

    bool confirmed = false;

    while (!confirmed)
    {
        std::cout << "\nSending DD to robot..." << std::endl;

        // Afspil DD gennem højttalerne
        Pa_Sleep(500);
        player.playSequence("DD", encoder);

        std::cout << "Waiting for robot confirmation..." << std::endl;

        // Vent op til 5 sekunder på DD fra Pico
        confirmed = pico.waitForMessage("DD", 5000);

        if (confirmed)
        {
            std::cout << "Received DD from Pico!" << std::endl;
        }
        else
        {
            std::cout << "No DD received from Pico!" << std::endl;
        }
    }

    // --------------------------------
    // 4. Handshake gennemført
    // --------------------------------

    std::cout << "\nHANDSHAKE SUCCESSFUL!" << std::endl;

    Pa_Sleep(800);

    // --------------------------------
    // 5. Send koordinater
    // --------------------------------

    std::cout << "\nSending coordinates..." << std::endl;

    player.playSequence("C*", encoder);
    
    Pa_Sleep(6000);

    player.playSequence(encodedData, encoder);

    std::cout << "Coordinates sent!" << std::endl;

    // --------------------------------
    // 6. Vent på Picoens modtagne data
    // --------------------------------

    std::cout << "\nWaiting for received sequence..." << std::endl;

    std::string receivedSequence;
    int receivedChecksumInt;

    auto deadline =
        std::chrono::steady_clock::now() +
        std::chrono::seconds(30);

    bool received = false;

    while (std::chrono::steady_clock::now() < deadline)
    {
        if (pico.readSequence(receivedSequence))
        {
            received = true;
            receivedChecksumInt = std::stoi(receivedSequence);
            break;
        }
    }

    if (received)
    {
        std::cout << "\nPico received: "<< receivedSequence << std::endl;

        if (receivedChecksumInt == expectedChecksum)
        {
            std::cout << "COORDINATES SUCCESSFULLY RECEIVED!"<< std::endl;
            Pa_Sleep(300);
            player.playSequence("C", encoder);
        
        }
        else
        {
            std::cout << "WARNING: Received data differs from sent data."
                      << std::endl;
        }
    }
    else
    {
        std::cout << "No coordinate sequence received from Pico."
                  << std::endl;
    }

    return 0;
}
