
#include "DTMFReceiver.h"
#include "DTMFEncoder.h"
#include <iostream>
#include <cmath>
#include <algorithm>

DTMFReceiver::DTMFReceiver()
{
    stream = nullptr;
}

DTMFReceiver::~DTMFReceiver()
{
    if (stream != nullptr)
    {
        Pa_StopStream(stream);
        Pa_CloseStream(stream);
    }

    Pa_Terminate();
}

bool DTMFReceiver::initialize(int deviceIndex)
{
    PaError error = Pa_Initialize();

    if (error != paNoError)
    {
        std::cerr << "PortAudio initialization failed: "
                  << Pa_GetErrorText(error) << std::endl;
        return false;
    }

    if (deviceIndex < 0)
    {
        deviceIndex = Pa_GetDefaultInputDevice();
    }

    if (deviceIndex == paNoDevice)
    {
        std::cerr << "No microphone found!" << std::endl;
        return false;
    }

    const PaDeviceInfo* deviceInfo =
        Pa_GetDeviceInfo(deviceIndex);

    if (deviceInfo == nullptr ||
        deviceInfo->maxInputChannels < 1)
    {
        std::cerr << "Invalid microphone device!" << std::endl;
        return false;
    }

    std::cout << "Using microphone: "
              << deviceInfo->name << std::endl;

    PaStreamParameters inputParameters{};

    inputParameters.device = deviceIndex;
    inputParameters.channelCount = 1;
    inputParameters.sampleFormat = paFloat32;
    inputParameters.suggestedLatency =
        deviceInfo->defaultLowInputLatency;
    inputParameters.hostApiSpecificStreamInfo = nullptr;

    error = Pa_OpenStream(
        &stream,
        &inputParameters,
        nullptr,
        SAMPLE_RATE,
        N,
        paClipOff,
        nullptr,
        nullptr
    );

    if (error != paNoError)
    {
        std::cerr << "Could not open microphone: "
                  << Pa_GetErrorText(error) << std::endl;
        stream = nullptr;
        return false;
    }

    error = Pa_StartStream(stream);

if (error != paNoError)
{
    std::cerr << "Could not start microphone: "
              << Pa_GetErrorText(error) << std::endl;
    return false;
}

// Initialize speaker output
audioPlayer.initialize();

std::cout << "DTMF microphone ready!" << std::endl;

return true;
}


// Goertzel algorithm
double DTMFReceiver::goertzel(const std::vector<float>& samples,double frequency){
    double coeff = 2.0 * cos(2.0 * M_PI * frequency / SAMPLE_RATE);

    double s_prev = 0;
    double s_prev2 = 0;

    for (float sample : samples)
    {
        double s = sample + coeff * s_prev - s_prev2;

        s_prev2 = s_prev;
        s_prev = s;
    }

    return s_prev2 * s_prev2
         + s_prev * s_prev
         - coeff * s_prev * s_prev2;
}


// Detect DTMF digit
char DTMFReceiver::detectDigit(
    const std::vector<float>& samples)
{
    double powers[8];

    double rms = 0;

    for (float sample : samples)
        rms += sample * sample;

    rms = sqrt(rms / samples.size());

    // Reject background noise
    if (rms < 0.01)
        return '\0';

    for (int i = 0; i < 8; i++)
    {
        powers[i] = goertzel(samples, dtmf_freqs[i])
                    / (samples.size() * samples.size());
    }

    int lowIndex = 0;
    int highIndex = 4;

    for (int i = 1; i < 4; i++)
    {
        if (powers[i] > powers[lowIndex])
            lowIndex = i;
    }

    for (int i = 5; i < 8; i++)
    {
        if (powers[i] > powers[highIndex])
            highIndex = i;
    }

    // Check that the two frequencies are strong enough
    if (powers[lowIndex] < 0.00002 ||
        powers[highIndex] < 0.00002)
        return '\0';

    // Check frequency dominance
    double secondLow = 0;
    double secondHigh = 0;

    for (int i = 0; i < 4; i++)
        if (i != lowIndex)
            secondLow = std::max(secondLow, powers[i]);

    for (int i = 4; i < 8; i++)
        if (i != highIndex)
            secondHigh = std::max(secondHigh, powers[i]);

    if (powers[lowIndex] < secondLow * 2.5 ||
        powers[highIndex] < secondHigh * 2.5)
        return '\0';

    return dtmf_keys[lowIndex][highIndex - 4];
}


// Listen for one digit
char DTMFReceiver::listenForDigit()
{
    std::vector<float> samples(N);

    // Vent på at den forrige tone slipper
    waitForSilence();

    int detectionCount = 0;
    char detectedDigit = '\0';

    while (true)
    {
        PaError err = Pa_ReadStream(
            stream,
            samples.data(),
            N
        );

        if (err != paNoError)
            continue;

        char digit = detectDigit(samples);

        if (digit != '\0' && digit == detectedDigit)
        {
            detectionCount++;
        }
        else if (digit != '\0')
        {
            detectedDigit = digit;
            detectionCount = 1;
        }
        else
        {
            detectedDigit = '\0';
            detectionCount = 0;
        }

        // Kræv to ens målinger før accept
        if (detectionCount >= 2)
        {
            std::cout << "Received: " << detectedDigit << std::endl;

            waitForSilence();

            return detectedDigit;
        }
    }
}

// Wait until tone stops
void DTMFReceiver::waitForSilence()
{
    std::vector<float> samples(N);

    int silenceCounter = 0;

    while (silenceCounter < 3)
    {
        PaError err = Pa_ReadStream(
            stream,
            samples.data(),
            N
        );

        if (err != paNoError)
            continue;

        double rms = 0;

        for (float sample : samples)
            rms += sample * sample;

        rms = sqrt(rms / N);

        if (rms < 0.01)
            silenceCounter++;
        else
            silenceCounter = 0;
    }
}

void DTMFReceiver::listenForHandshake()
{
    std::string received;

    std::cout << "Robot is listening for DD..." << std::endl;

    while (true)
    {
        char digit = listenForDigit();

        received += digit;

        if (received.size() > 2)
            received.erase(0, 1);

        if (received == "DD")
        {
            std::cout << "DD received!" << std::endl;
            Pa_Sleep(500);
            DTMFEncoder encoder;
            audioPlayer.playSequence("DD", encoder);

            std::cout << "DD confirmation sent!" << std::endl;

            return;
        }
    }
}
#include <chrono>
#include <thread>

bool DTMFReceiver::waitForDDConfirmation(int timeoutSeconds)
{
    using clock = std::chrono::steady_clock;

    auto deadline = clock::now() +
                    std::chrono::seconds(timeoutSeconds);

    std::vector<float> samples(N);
    std::string received;

    while (clock::now() < deadline)
    {
        PaError err = Pa_ReadStream(stream, samples.data(), N);

        if (err != paNoError)
            continue;

        char digit = detectDigit(samples);

        if (digit == '\0')
        {
            received.clear();
            continue;
        }

        received += digit;

        if (received.size() > 2)
            received.erase(0, 1);

        if (received == "DD")
        {
            std::cout << "DD confirmation received!" << std::endl;
            return true;
        }
    }

    std::cout << "Timeout! No DD confirmation." << std::endl;
    return false;
}




std::string DTMFReceiver::listenForCoordinates()
{
    std::string receivedData;

    std::cout << "Waiting for A..." << std::endl;

    // Wait for start marker A
    while (true)
    {
        char digit = listenForDigit();

        if (digit == 'A')
        {
            std::cout << "Start marker A received!" << std::endl;
            break;
        }
    }

    // Receive coordinates until B
    std::cout << "Receiving coordinates..." << std::endl;

    while (true)
    {
        char digit = listenForDigit();

        if (digit == 'B')
        {
            std::cout << "Stop marker B received!" << std::endl;
            break;
        }

        receivedData += digit;
    }

    std::cout << "Coordinate data received: "
              << receivedData << std::endl;

    return receivedData;
}

void DTMFReceiver::monitorDTMF()
{
    std::vector<float> samples(N);
    char lastDigit = '\0';

    std::cout << "\nListening for DTMF tones...\n" << std::endl;

    while (true)
    {
        PaError err = Pa_ReadStream(
            stream,
            samples.data(),
            N
        );

        if (err != paNoError)
            continue;

        char digit = detectDigit(samples);

        if (digit != '\0' && digit != lastDigit)
        {
            std::cout << "Detected DTMF: "
                      << digit << std::endl;
        }

        lastDigit = digit;
    }
}


int DTMFReceiver::listenForChecksum()
{
    std::string received;

    std::cout << "Waiting for checksum..." << std::endl;

    // Receive checksum until B
    while (true)
    {
        char digit = listenForDigit();

        if (digit == 'B')
            break;

        if (digit < '0' || digit > '9')
            return -1;

        received += digit;

        if (received.length() >= 2)
            break;
    }

    if (received.empty())
        return -1;

    return std::stoi(received);
}

void DTMFReceiver::listInputDevices()
{
    Pa_Initialize();

    int count = Pa_GetDeviceCount();

    std::cout << "\nAvailable microphones:\n";

    for (int i = 0; i < count; i++)
    {
        const PaDeviceInfo* info = Pa_GetDeviceInfo(i);

        if (info && info->maxInputChannels > 0)
        {
            std::cout << i << ": "
                      << info->name << std::endl;
        }
    }

    std::cout << std::endl;
}