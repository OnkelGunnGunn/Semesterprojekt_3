
#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"
#include "DTMFReceiver.h"

int main()
{
    stdio_init_all();
    sleep_ms(2000);

    DTMFReceiver receiver;
    receiver.begin();

    printf("DTMF RECEIVER READY\n");
    printf("Waiting for handshake DD...\n");
    fflush(stdout);

    bool handshakeConfirmed = false;

    int dCount = 0;
    uint32_t lastDTime = 0;

    while (true)
    {
        char key = receiver.readKey();

        // --------------------------------
        // 1. Vent på handshake DD
        // --------------------------------

        if (!handshakeConfirmed)
        {
            if (key == 'D')
            {
                uint32_t now = to_ms_since_boot(get_absolute_time());

                // D-tonerne skal komme inden for 1,5 sekund
                if (dCount == 0 || (now - lastDTime) <= 1500)
                {
                    dCount++;
                }
                else
                {
                    dCount = 1;
                }

                lastDTime = now;

                if (dCount >= 2)
                {
                    handshakeConfirmed = true;

                    printf("DD\n");
                    fflush(stdout);

                    printf("Handshake confirmed!\n");
                    printf("Waiting for coordinates...\n");
                    fflush(stdout);
                }
            }
            else if (key != '\0')
            {
                dCount = 0;
            }

            continue;
        }

        // --------------------------------
        // 2. Modtag koordinatsekvens
        // --------------------------------

        if (key != '\0')
        {
            printf("KEY:%c\n", key);
            fflush(stdout);
        }

        // --------------------------------
        // 3. Sekvensen er afsluttet
        // --------------------------------

        if (receiver.isSequenceComplete())
        {
            printf("SEQUENCE COMPLETE!\n");
            printf("SEQ:%s\n", receiver.getReceivedSequence());
            printf("SEQ Length: %d\n",
                   strlen(receiver.getReceivedSequence()));

            fflush(stdout);

            receiver.clearSequence();
        }
    }
}
