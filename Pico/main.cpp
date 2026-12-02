
#include <iostream>
#include <string>
#include <stdio.h>

#include "../DTMF/Coordinate/Coordinate.h"
#include "../DTMF/Coordinate/DTMFEncoder.h"
#include "../DTMF/Coordinate/AudioPlayer.h"
#include "../DTMF/Coordinate/AudioReceiver.h"

#include "pico/stdlib.h"
#include "DTMFReceiver.h"

int main()
{
    stdio_init_all();
    sleep_ms(2000);

    DTMFEncoder encoder;
    AudioPlayer player;

    DTMFReceiver receiver;

    receiver.begin();

    printf("DTMF Receiver started\n");
    printf("Press A to start recording\n\n");

    player.initialize();

    while (true)
    {
        char key = receiver.readKey();

        if (key != '\0')
        {
            printf("Tone received: %c\n", key);
        }

        // Sekvensen er afsluttet
        if (receiver.isSequenceComplete())
        {
            printf("\n========================\n");
            printf("Sequence received: %s\n",
                   receiver.getReceivedSequence());
            printf("========================\n\n");

            // Afspil den modtagne sekvens igen
            printf("Playing received sequence...\n");

            player.playSequence(
                receiver.getReceivedSequence(),
                encoder
            );

            printf("Playback finished!\n\n");

            // Nulstil modtageren til næste sekvens
            receiver.clearSequence();

            // Vent på næste A
        }

        sleep_ms(1);
    }

    return 0;
}
