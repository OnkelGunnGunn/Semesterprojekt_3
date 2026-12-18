
#include <iostream>
#include <string>
#include <sstream>
#include <vector>

#include "DTMFDecoder.h"
#include "DTMFReceiver.h"
#include "CommunicationProtocol.h"
#include "Palle.h"
#include "Coordinate.h"

int main()
{
    DTMFDecoder decode;
    DTMFReceiver receiver;
    CommunicationProtocol protocol;
    //Palle motor;
    AudioPlayer audioPlayer;
    DTMFEncoder encoder;


    audioPlayer.initialize();
    Coordinate position(22.2222, 22.2222, 67);

    std::string fattyyy = "123456777777";
    std::string PosToString = position.toString();
    std::string EncodedData = encoder.encode(PosToString);
    audioPlayer.playSequence(fattyyy, encoder);
    //audioPlayer.playSequence(EncodedData, encoder);

    decode.listInputDevices();

    if (!receiver.initialize(7))
    {
        std::cerr << "Microphone initialization failed!"
                  << std::endl;
        return 1;
    }

    //if (!motor.initialize())
    //{
    //    std::cerr << "Motor initialization failed!"
    //              << std::endl;
    //    return 1;
    //}

    std::cout << "Robot started and listening..."
              << std::endl;

    while (true)
    {
        // 1. Wait for handshake
        std::cout << "\nWaiting for handshake DD..."
                  << std::endl;

        receiver.listenForHandshake();

        std::cout << "Handshake completed!"
                  << std::endl;

        // 2. Receive complete message:
        // X#Y#ANGLE#ACTION

        std::cout << "Receiving complete message..."
                  << std::endl;

        std::string receivedData =
            receiver.listenForCoordinates();

        std::cout << "Received message: "
                  << receivedData << std::endl;

        // 3. Calculate checksum of the ENTIRE message
        Pa_Sleep(1000);
        bool sent = protocol.sendChecksum(
            receivedData, receiver
        );

        if (!sent)
        {
            std::cout << "Invalid data. Restarting handshake..."
                      << std::endl;
            continue;
        }

        // 4. Wait for checksum confirmation
        std::cout << "Waiting for checksum confirmation..."
                  << std::endl;

        char response = receiver.waitForChecksumResponse(10);

        if (response != 'C')
        {
            std::cout << "Checksum not accepted. Restarting handshake..."
                      << std::endl;
            continue;
        }

        std::cout << "Checksum accepted!"
                  << std::endl;

        // 5. Split message using #
        std::stringstream ss(receivedData);
        std::string field;
        std::vector<std::string> values;

        while (std::getline(ss, field, '#'))
        {
            values.push_back(field);
        }

        if (values.size() != 4)
        {
            std::cout << "Invalid message format. "
                      << "Expected X#Y#ANGLE#ACTION."
                      << std::endl;
            continue;
        }

        // 6. Extract message fields
        std::string x = values[0];
        std::string y = values[1];
        std::string angle = values[2];
        std::string action = values[3];

        if (action != "11" && action != "99")
        {
            std::cout << "Invalid action received."
                      << std::endl;
            continue;
        }

        std::cout << "\nMessage contents:"
                  << std::endl;

        std::cout << "X: " << x << std::endl;
        std::cout << "Y: " << y << std::endl;
        std::cout << "Angle: " << angle << std::endl;
        std::cout << "Action: " << action << std::endl;

        // 7. Drive robot to received coordinates
        //
        // INSERT YOUR NAVIGATION CODE HERE.
        //
        // Use x, y and angle as the destination.
        // Wait until the robot has reached its destination
        // before continuing.

        std::cout << "Waiting for robot to reach destination..."
                  << std::endl;

        // 8. Execute stored action AFTER navigation
        if (action == "11")
        {
            std::cout << "Action 11: OPEN"
                      << std::endl;

            //motor.rotateReverse(5000, 1);
        }
        else if (action == "99")
        {
            std::cout << "Action 99: CLOSE"
                      << std::endl;

            //motor.rotateForward(5000, 1);
        }

        std::cout << "Message completed."
                  << std::endl;
    }

    return 0;
}
