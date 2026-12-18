
#ifndef DTMFDECODER_H
#define DTMFDECODER_H

#include <portaudio.h>
#include <string>

// --------------------------------
// DTMF DECODER CONFIGURATION
// --------------------------------

// Audio sample rate
constexpr int SAMPLE_RATE = 8000;

// Number of samples per detection window
constexpr int N = 205;


class DTMFDecoder
{
private:

    // --------------------------------
    // PORTAUDIO
    // --------------------------------

    PaStream* stream;

    // Microphone input buffer
    float samples[N];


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
