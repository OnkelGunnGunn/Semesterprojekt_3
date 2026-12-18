
#include "DTMFReceiver.h"
#include "DTMFEncoder.h"

#include <iostream>
#include <chrono>
#include <thread>

DTMFReceiver::DTMFReceiver()
{
}

DTMFReceiver::~DTMFReceiver()
{
    // Luk decoderens mikrofonstream først.
    // AudioPlayer lukker selv sin outputstream i sin destructor.
    decoder.close();
}

bool DTMFReceiver::initialize(int deviceIndex)
{
    // Start mikrofonen gennem din vens decoder.
    if (!decoder.initialize(deviceIndex))
    {
        std::cerr << "Microphone initialization failed!" << std::endl;
        return false;
    }

    // Start højttaleroutput.
    audioPlayer.initialize();

    std::cout << "DTMF receiver ready!" << std::endl;

    return true;
}

void DTMFReceiver::listInputDevices()
{
    decoder.listInputDevices();
}

// Modtag ét DTMF-tegn.
char DTMFReceiver::listenForDigit()
{
    while (true)
    {
        char key = decoder.readKey();

        if (key != '\0')
        {
            std::cout << "Received: " << key << std::endl;
            return key;
        }
    }
}

// Vent på handshake DD og send DD tilbage.
void DTMFReceiver::listenForHandshake()
{
    std::string received;

    std::cout << "Robot is listening for DD..." << std::endl;

    while (true)
    {
        char digit = listenForDigit();

        received += digit;

        // Behold kun de sidste to tegn.
        if (received.size() > 2)
        {
            received.erase(0, 1);
        }

        if (received == "DD")
        {
            std::cout << "DD received!" << std::endl;

            Pa_Sleep(500);

            DTMFEncoder encoder;
            audioPlayer.playSequence("DD", encoder);

            std::cout << "DD confirmation sent!" << std::endl;

            Pa_Sleep(500);

            return;
        }
    }
}

// Modtag koordinater mellem A og B.
std::string DTMFReceiver::listenForCoordinates()
{
    std::string receivedData;

    std::cout << "Waiting for A..." << std::endl;

    // Vent på startmarkør A.
    while (true)
    {
        char digit = listenForDigit();

        if (digit == 'A')
        {
            std::cout << "Start marker A received!" << std::endl;
            break;
        }
    }

    std::cout << "Receiving coordinates..." << std::endl;

    // Modtag data indtil stopmarkør B.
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

// Modtag checksum.

// Send DTMF-sekvens gennem receiverens AudioPlayer.
void DTMFReceiver::sendSequence(const std::string& data)
{
    DTMFEncoder encoder;
    audioPlayer.playSequence(data, encoder);
}

// Modtag checksum med timeout.

int DTMFReceiver::listenForChecksum(int timeoutSeconds)
{
    using clock = std::chrono::steady_clock;

    auto deadline = clock::now() +
                    std::chrono::seconds(timeoutSeconds);

    std::string received;
    bool startReceived = false;

    std::cout << "Waiting for checksum sequence A...B..."
              << std::endl;

    while (clock::now() < deadline)
    {
        char digit = decoder.readKey();

        if (digit == '\0')
            continue;

        std::cout << "Checksum key received: "
                  << digit << std::endl;

        // Vent på startmarkør A
        if (!startReceived)
        {
            if (digit == 'A')
            {
                startReceived = true;
            }

            continue;
        }

        // B afslutter checksummen
        if (digit == 'B')
        {
            if (received.empty())
                return -1;

            if (received.length() != 2)
                return -1;

            return std::stoi(received);
        }

        // Kun cifre er tilladt i checksummen
        if (digit < '0' || digit > '9')
        {
            return -1;
        }

        received += digit;

        // Checksummen skal altid bestå af præcis to cifre
        if (received.length() > 2)
        {
            return -1;
        }
    }

    std::cout << "Checksum timeout!" << std::endl;

    return -1;
}


// Vent på C eller D fra afsenderen.
char DTMFReceiver::waitForChecksumResponse(int timeoutSeconds)
{
    auto deadline =
        std::chrono::steady_clock::now() +
        std::chrono::seconds(timeoutSeconds);

    while (std::chrono::steady_clock::now() < deadline)
    {
        char key = decoder.readKey();

        if (key == 'C' || key == 'D')
        {
            return key;
        }
    }

    return '\0';
}

// Vent på DD-bekræftelse med timeout.
bool DTMFReceiver::waitForDDConfirmation(int timeoutSeconds)
{
    using clock = std::chrono::steady_clock;

    auto deadline = clock::now() +
                    std::chrono::seconds(timeoutSeconds);

    std::string received;

    std::cout << "Waiting for DD confirmation..." << std::endl;

    while (clock::now() < deadline)
    {
        char digit = decoder.readKey();

        if (digit == '\0')
        {
            // Behold tidligere modtagne tegn.
            // readKey() returnerer også '\0' mellem toneblokke.
            continue;
        }

        received += digit;

        if (received.size() > 2)
        {
            received.erase(0, 1);
        }

        if (received == "DD")
        {
            std::cout << "DD confirmation received!" << std::endl;
            return true;
        }
    }

    std::cout << "Timeout! No DD confirmation." << std::endl;

    return false;
}

// Kontinuerlig test af DTMF-modtagelse.
void DTMFReceiver::monitorDTMF()
{
    std::cout << "\nListening for DTMF tones...\n" << std::endl;

    while (true)
    {
        char digit = decoder.readKey();

        if (digit != '\0')
        {
            std::cout << "Detected DTMF: "
                      << digit << std::endl;
        }
    }
}
