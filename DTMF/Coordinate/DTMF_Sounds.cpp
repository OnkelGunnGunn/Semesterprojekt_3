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
Coordinate position(22.1111, 22.2222, 67);

std::string PosToString = position.toString();
std::string EncodedData = encoder.encode(PosToString);
audioPlayer.playSequence(EncodedData, encoder);
}
