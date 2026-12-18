#ifndef DTMFDECODER_H
#define DTMFDECODER_H

#include <cstdio>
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
    // MICROPHONE
    // --------------------------------

    // arecord pipe. Samples are read 205 at a time.
    FILE* microphone;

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

    // Goertzel magnitude, same formula as Goertzel.m.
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

    // deviceIndex is kept so existing calls still compile.
    // Recording uses the system default microphone.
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
