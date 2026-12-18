
#include <iostream>
#include <portaudio.h>

int main()
{
    Pa_Initialize();

    int deviceCount = Pa_GetDeviceCount();

    std::cout << "Available audio devices:\n\n";

    for (int i = 0; i < deviceCount; i++)
    {
        const PaDeviceInfo* info = Pa_GetDeviceInfo(i);

        std::cout << "Device " << i << ": "
                  << info->name << "\n";

        std::cout << "  Input channels: "
                  << info->maxInputChannels << "\n";

        std::cout << "  Output channels: "
                  << info->maxOutputChannels << "\n\n";
    }

    Pa_Terminate();
    return 0;
}
