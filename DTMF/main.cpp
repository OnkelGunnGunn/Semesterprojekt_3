
#include <iostream>
#include <string>

#include "Coordinate/Coordinate.h"
#include "Coordinate/DTMFEncoder.h"
#include "Coordinate/AudioPlayer.h"
#include "Coordinate/DTMFReceiver.h"
#include "Coordinate/CommunicationProtocol.h"

int main()
{
    DTMFEncoder encoder;
    AudioPlayer player;
    DTMFReceiver receiver;
    CommunicationProtocol protocol;

    // 1. Create coordinates
    Coordinate position(81, 22.1111, 22.2222, 67);

    std::string PosToString = position.toString();
    std::string EncodedData = encoder.encode(PosToString);

    player.initialize();

    if (!receiver.initialize())
    {
        std::cerr << "Microphone initialization failed!"
                  << std::endl;
        return 1;
    }

    std::cout << "Computer started." << std::endl;

    while (true)
    {
        // 1. Handshake
        bool confirmed = false;

        while (!confirmed)
        {
            std::cout << "\nSending DD..." << std::endl;

            player.playSequence("DD", encoder);

            confirmed = receiver.waitForDDConfirmation(5);

            if (!confirmed)
            {
                std::cout << "No DD received. Retrying handshake..."
                          << std::endl;
            }
        }

        // 2. Send coordinates
        std::cout << "\nRobot confirmed. Sending coordinates..."
                  << std::endl;

        player.playSequence(EncodedData, encoder);

        std::cout << "Coordinates sent!" << std::endl;

        // 3. Receive and verify checksum
        bool checksumCorrect =
            protocol.verifyRobotChecksum(EncodedData, receiver);

        // 4. Send response
        if (checksumCorrect)
        {
            std::cout << "Checksum correct. Sending C..."
                      << std::endl;

            player.playSequence("C", encoder);

            std::cout << "Transmission completed!" << std::endl;
        }
        else
        {
            std::cout << "Checksum incorrect. Sending D..."
                      << std::endl;

            player.playSequence("D", encoder);

            std::cout << "Restarting handshake..." << std::endl;
        }
    }

    return 0;
}
