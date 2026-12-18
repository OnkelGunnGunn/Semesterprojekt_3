
#ifndef DTMFDECODER_H
#define DTMFDECODER_H

#include <string>
#include <cstdint>
#include <portaudio.h>

// --------------------------------
// DTMF DECODER CONFIGURATION
// --------------------------------

constexpr int SAMPLE_RATE = 8000;
constexpr int N = 205;


class DTMFDecoder
{
private:

    // --------------------------------
    // MICROPHONE
    // --------------------------------

    // PortAudio input stream
    PaStream* microphone;

    bool portAudioInitialized;

    // Microphone input buffer, scaled to -1..1
    double samples[N];


    // --------------------------------
    // DTMF DETECTION STATE
    // --------------------------------

    char candidateKey;
    char previousKey;

    int candidateCount;
    int silenceCount;

    bool initialized;


    // --------------------------------
    // INTERNAL FUNCTIONS
    // --------------------------------

    double goertzel(
        const double* signal,
        double frequency
    );

    int strongest(
        double* powers,
        int start
    );

    char detectDTMF();


public:

    // --------------------------------
    // CONSTRUCTOR / DESTRUCTOR
    // --------------------------------

    DTMFDecoder();

    ~DTMFDecoder();


    // --------------------------------
    // MICROPHONE
    // --------------------------------

    bool initialize(int deviceIndex = -1);

    void close();

    void listInputDevices();


    // --------------------------------
    // DTMF READING
    // --------------------------------

    char readKey();

    bool waitForSequence(
        const std::string& expected,
        int timeoutMs
    );
};

#endif
