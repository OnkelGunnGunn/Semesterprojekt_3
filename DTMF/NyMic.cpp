
#include <iostream>
#include "Coordinate/DTMFDecoder.h"

int main()
{
    DTMFDecoder decoder;

    // Vis tilgængelige mikrofoner
    //decoder.listInputDevices();

    // Brug standardmikrofonen
    if (!decoder.initialize(1))
    {
        std::cerr << "Microphone initialization failed!"
                  << std::endl;
        return 1;
    }

    std::cout << "\nListening for DTMF tones...\n";

    while (true)
    {
        char key = decoder.readKey();

        if (key != '\0')
        {
            std::cout << "Detected key: "
                      << key << std::endl;
        }
    }

    return 0;
}
