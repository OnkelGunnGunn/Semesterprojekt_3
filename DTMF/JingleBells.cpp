
#include <iostream>
#include <vector>
#include <cmath>
#include <portaudio.h>

constexpr int SAMPLE_RATE = 44100;
constexpr double PI = 3.14159265358979323846;

struct Note
{
    double frequency;
    double duration;
};

// Frekvenser for tonerne
const double C4 = 261.63;
const double D4 = 293.66;
const double E4 = 329.63;
const double F4 = 349.23;
const double G4 = 392.00;

void playNote(PaStream* stream, double frequency, double duration)
{
    int sampleCount = static_cast<int>(SAMPLE_RATE * duration);

    std::vector<float> samples(sampleCount);

    double phase = 0.0;

    for (int i = 0; i < sampleCount; i++)
    {
        double t = static_cast<double>(i) / SAMPLE_RATE;

        double envelope = 1.0;

        // Blød start og afslutning
        double fadeTime = 0.02;

        if (t < fadeTime)
            envelope = t / fadeTime;

        if (duration - t < fadeTime)
            envelope = (duration - t) / fadeTime;

        double value = 0.0;

        if (frequency > 0)
        {
            value = sin(phase);

            phase += 2.0 * PI * frequency / SAMPLE_RATE;
        }

        samples[i] = static_cast<float>(
            value * envelope * 0.35
        );
    }

    Pa_WriteStream(stream, samples.data(), sampleCount);
}

int main()
{
    Pa_Initialize();

    PaStream* stream;

    Pa_OpenDefaultStream(
        &stream,
        0,
        1,
        paFloat32,
        SAMPLE_RATE,
        256,
        nullptr,
        nullptr
    );

    Pa_StartStream(stream);

    // Jingle Bells - omkvædet
    std::vector<Note> melody =
    {
        {E4, 0.25}, {E4, 0.25}, {E4, 0.50},
        {E4, 0.25}, {E4, 0.25}, {E4, 0.50},

        {E4, 0.25}, {G4, 0.25}, {C4, 0.35},
        {D4, 0.15}, {E4, 0.75},

        {F4, 0.25}, {F4, 0.25}, {F4, 0.35},
        {F4, 0.25}, {F4, 0.25}, {E4, 0.25},
        {E4, 0.25}, {E4, 0.25}, {E4, 0.25},

        {E4, 0.25}, {D4, 0.25}, {D4, 0.25},
        {E4, 0.25}, {D4, 0.50}, {G4, 0.50},

        {E4, 0.25}, {E4, 0.25}, {E4, 0.50},
        {E4, 0.25}, {E4, 0.25}, {E4, 0.50},

        {E4, 0.25}, {G4, 0.25}, {C4, 0.35},
        {D4, 0.15}, {E4, 0.75},

        {F4, 0.25}, {F4, 0.25}, {F4, 0.25},
        {F4, 0.25}, {F4, 0.25}, {E4, 0.25},
        {E4, 0.25}, {E4, 0.25}, {E4, 0.25},

        {G4, 0.25}, {G4, 0.25}, {F4, 0.25},
        {D4, 0.25}, {C4, 0.75}
    };

    std::cout << "Playing Jingle Bells!" << std::endl;

    for (const Note& note : melody)
    {
        playNote(stream, note.frequency, note.duration);
    }

    Pa_StopStream(stream);
    Pa_CloseStream(stream);
    Pa_Terminate();

    std::cout << "Merry Christmas!" << std::endl;

    return 0;
}
