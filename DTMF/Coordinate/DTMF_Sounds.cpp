#include <iostream>
#include <string>
#include "Coordinate.h"
#include "DTMFReceiver.h"
#include "CommunicationProtocol.h"

int main()
{
DTMFReceiver Receiver;
CommunicationProtocol protocol;

AudioPlayer audioPlayer;
DTMFEncoder encoder;


audioPlayer.initialize();
Coordinate position(12.3456, 78.9222, 67);

std::string PosToString = position.toString();
std::string EncodedData = encoder.encode(PosToString);
audioPlayer.playSequence(EncodedData, encoder);
}
