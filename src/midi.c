/* options: -mm -O -zCSOUND_TEXT */
/* The MIDI interface (MPU-401, ports 330h and 331h). */
#include <dos.h>
#include "engine.h"
#include "sound.h"

/* CODE.2 172f:0de6 */
void midi_send(u8 value)
{
    while (inportb(0x331) & 0x40)
        ;
    outportb(0x330, value);
}

/* CODE.2 172f:0dfa */
int midi_receive(void)
{
    int value;

    while (inportb(0x331) & 0x80)
        ;
    value = inportb(0x330);
    return value;
}

/* CODE.2 172f:0e0f */
void midi_command(int value)
{
    int answer;

    while (inportb(0x331) & 0x40)
        ;
    disable();
    outportb(0x331, value);
    do {
        while (inportb(0x331) & 0x80)
            ;
        answer = inportb(0x330);
    } while (answer != 0xfe);
    enable();
}

/* CODE.2 172f:0e3d */
int midi_start(void)
{
    int i;
    int ready;
    int value;
    int found;

    found = 0;
    ready = 0;
    if (!(inportb(0x331) & 0x80))
        inportb(0x330);
    for (i = 0; i < 5000; i++)
        if (!(inportb(0x331) & 0x40)) {
            found = 1;
            break;
        }
    if (found) {
        outportb(0x331, 0xff);
        for (i = 0; i < 3; i++) {
            for (i = 0; i < 5000; i++)
                if (!(inportb(0x331) & 0x80)) {
                    ready = 1;
                    break;
                }
            if (ready) {
                value = inportb(0x330);
                if (value == 0xfe)
                    return 1;
                ready = 0;
            }
        }
    }
    return 0;
}
