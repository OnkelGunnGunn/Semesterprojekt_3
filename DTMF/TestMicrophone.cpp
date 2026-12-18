
#include <iostream>
#include <cmath>
#include <portaudio.h>

int main()
{
    Pa_Initialize();

    int deviceIndex = 1;

    const PaDeviceInfo* device =
        Pa_GetDeviceInfo(deviceIndex);

    if (!device || device->maxInputChannels < 1)
    {
        std::cout << "Microphone not available!" << std::endl;
        Pa_Terminate();
        return 1;
    }

    std::cout << "Using: " << device->name << std::endl;

    PaStream* stream;

    PaStreamParameters inputParameters{};
    inputParameters.device = deviceIndex;
    inputParameters.channelCount = 1;
    inputParameters.sampleFormat = paFloat32;
    inputParameters.suggestedLatency =
        device->defaultLowInputLatency;

    PaError err = Pa_OpenStream(
        &stream,
        &inputParameters,
        nullptr,
        8000,
        200,
        paClipOff,
        nullptr,
        nullptr
    );

    if (err != paNoError)
    {
        std::cout << Pa_GetErrorText(err) << std::endl;
        Pa_Terminate();
        return 1;
    }

    Pa_StartStream(stream);

    float samples[200];

    std::cout << "Speak into microphone...\n";

    while (true)
    {
        err = Pa_ReadStream(stream, samples, 200);

        if (err != paNoError && err != paInputOverflowed)
            break;

        double sum = 0;

        for (float sample : samples)
            sum += sample * sample;

        double rms = sqrt(sum / 200);

        std::cout << "\rMicrophone level: "
                  << rms << "       " << std::flush;
    }

    Pa_StopStream(stream);
    Pa_CloseStream(stream);
    Pa_Terminate();

    return 0;
}
