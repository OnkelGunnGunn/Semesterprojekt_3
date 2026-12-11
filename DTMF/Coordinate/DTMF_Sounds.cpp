#include <iostream>
#include <string>

#include "DTMFReceiver.h"
#include "CommunicationProtocol.h"

int main()
{
DTMFReceiver Receiver;
CommunicationProtocol protocol;

AudioPlayer audioPlayer;
DTMFEncoder encoder;


audioPlayer.initialize();
audioPlayer.playSequence("ABCDABCDABCDABCD123123123123123", encoder);
}
