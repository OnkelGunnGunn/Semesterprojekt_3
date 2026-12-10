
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

        if (key == '\0')
            continue;

        // Håndter D-toner, også efter handshake
        if (key == 'D' && !receiver.isSequenceComplete())
        {
            uint32_t now =
                to_ms_since_boot(get_absolute_time());

            if (dCount == 0 || (now - lastDTime) > 1500)
            {
                dCount = 1;
            }
            else
            {
                dCount++;
            }

            lastDTime = now;

            printf("D count: %d\n", dCount);
            fflush(stdout);

            if (dCount >= 2)
            {
                handshakeConfirmed = true;

                printf("DD\n");
                printf("Handshake confirmed!\n");
                fflush(stdout);

                dCount = 0;
            }

            continue;
        }

        // Andre taster nulstiller D-tælleren
        dCount = 0;

        if (!handshakeConfirmed)
            continue;

        printf("KEY:%c\n", key);
        fflush(stdout);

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
