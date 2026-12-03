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
    fflush(stdout);

    while (true)
    {
        char key = receiver.readKey();

        if (key != '\0')
        {
            printf("KEY:%c\n", key);
            printf("Recording: %d\n", receiver.isRecording());
            fflush(stdout);
        }

        if (receiver.isSequenceComplete())
        {
            printf("SEQUENCE COMPLETE!\n");
            printf("SEQ:%s\n", receiver.getReceivedSequence());
            printf("SEQ Length: %d\n", strlen(receiver.getReceivedSequence()));
            fflush(stdout);

            receiver.clearSequence();
        }
     }
}