
#include <iostream>
#include <string>

#include "Coordinate/Coordinate.h"
#include "Coordinate/DTMFEncoder.h"
#include "Coordinate/AudioPlayer.h"
#include "Coordinate/DTMFReceiver.h"

int main()
{
    DTMFEncoder encoder;
    AudioPlayer player;
    DTMFReceiver receiver;

    // 1. Create coordinates
    Coordinate position(22.1111, 22.2222, 67);

    std::string PosToString = position.toString();
    std::string EncodedData = encoder.encode(PosToString);

    // 2. Initialize audio player
    player.initialize();

    // 3. Initialize microphone receiver
    if (!receiver.initialize())
    {
        std::cerr << "Microphone initialization failed!" << std::endl;
        return 1;
    }

    std::cout << "Computer started." << std::endl;

    // 4. Handshake
    bool confirmed = false;

    while (!confirmed)
    {
        std::cout << "\nSending DD..." << std::endl;

        // Send DD to robot
        player.playSequence("DD", encoder);

        std::cout << "Waiting 5 seconds for confirmation..." << std::endl;

        // Wait for DD response
        confirmed = receiver.waitForDDConfirmation(5);

        if (!confirmed)
        {
            std::cout << "No DD received. Retrying handshake..." << std::endl;
        }
    }

    // 5. Send coordinates after confirmation
    std::cout << "\nRobot confirmed! Sending coordinates..." << std::endl;

    player.playSequence(EncodedData, encoder);

    std::cout << "Coordinates sent!" << std::endl;

    return 0;
}
