#include <iostream>
#include <string>

#include "Coordinate/DTMFEncoder.h"
#include "Coordinate/AudioPlayer.h"
#include "Communication/PicoCommunication.h"

int main()
{
    DTMFEncoder encoder;
    AudioPlayer player;
    PicoCommunication pico("COM12");

    // Initialiser lyd
    player.initialize();

    // Forbind til Pico
    if (!pico.connect())
    {
        std::cout << "Could not connect to Pico!" << std::endl;
        return 1;
    }

    std::cout << "DTMF System ready!" << std::endl;
    std::cout << "Waiting for sequence...\n" << std::endl;

    std::string sequence;

    while (true)
    {
        if (pico.readSequence(sequence))
        {
            std::cout << "\nReceived sequence: "<< sequence << std::endl;

            Pa_Sleep(1000);

            player.playSequence(sequence, encoder);
        }
    }

    return 0;
}