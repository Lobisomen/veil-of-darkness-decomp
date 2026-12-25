/* options: -mm -O -zCSOUND_TEXT */
/* PC speaker and the Tandy sound chip. */
#include <dos.h>
#include "engine.h"
#include "sound.h"

u8 speaker_up; /* 9b96 */
u8 pitch_wait; /* 9b97 */
u8 pitch_left; /* 9b98 */
u8 speaker_high; /* 9b99 */
u8 speaker_low; /* 9b9a */
u8 speaker_busy; /* 9b9b */

int speaker_notes[84] = {
    37, 37, 37, 39, 41, 44, 47, 49, 52, 55, 58, 62, 65, 69, 74, 78, 82, 87, 93, 98, 104, 110, 117, 123, 131,
    139, 149, 156, 165, 175, 185, 196, 208, 220, 233, 247, 262, 277, 294, 311, 330, 349, 370, 392, 415, 440,
    466, 494, 523, 554, 587, 622, 659, 698, 740, 784, 831, 881, 932, 988, 1046, 1109, 1175, 1245, 1319, 1397,
    1480, 1568, 1661, 1760, 1857, 1976, 2093, 2217, 2349, 2489, 2637, 2794, 2960, 3136, 3322, 3520, 3714, 3952
};
int tandy_notes[84] = {
    1017, 1017, 1017, 1017, 1017, 1017, 1017, 1017, 1017, 1017, 1017, 1017, 1017, 1017, 1017, 1017, 1017,
    1017, 1017, 1017, 1017, 1017, 956, 909, 854, 805, 751, 717, 678, 639, 605, 571, 538, 508, 480, 453, 427,
    404, 380, 360, 339, 320, 302, 285, 270, 254, 240, 226, 214, 202, 191, 180, 170, 160, 151, 143, 135, 127,
    120, 113, 107, 101, 95, 90, 85, 80, 76, 71, 67, 64, 60, 57, 53, 50, 48, 45, 42, 40, 38, 36, 34, 32, 30, 28
};
u8 speaker_steps_most = 5;
u8 speaker_wait_most = 4;
u8 speaker_step = 1;
u8 speaker_hold = 0;

/* CODE.2 172f:0b4c */
void speaker_note(int note)
{
    speaker_play(speaker_notes[note]);
}

/* CODE.2 172f:0b60 */
void speaker_click(int note)
{
    int frequency;
    long count;
    u8 high;
    u8 low;

    frequency = speaker_notes[note - 12];
    count = 1190000L / frequency;
    low = count % 256;
    high = count / 256;
    outportb(0x43, 0xb6);
    outportb(0x42, low);
    outportb(0x42, high);
    outportb(0x61, 0x4f);
    speaker_hold = 10;
}

/* CODE.2 172f:0bd1 */
void speaker_tick(void)
{
    int step;

    if (speaker_hold)
        speaker_hold--;
    else if (speaker_busy)
        if (!--pitch_wait) {
            step = speaker_step;
            if (speaker_up == 1 || speaker_up == 2)
                step = -step;
            _AH = speaker_high;
            _AL = speaker_low;
            _AX += step;
            speaker_high = _AH;
            speaker_low = _AL;
            outportb(0x42, speaker_low);
            outportb(0x42, speaker_high);
            if (!--pitch_left) {
                pitch_left = speaker_steps_most;
                speaker_up = speaker_up & 3;
                speaker_up++;
            }
            pitch_wait = speaker_wait_most;
        }
}

/* CODE.2 172f:0c4b */
void speaker_play(int frequency)
{
    long count;

    count = 1190000L / frequency;
    speaker_low = count % 256;
    speaker_high = count / 256;
    outportb(0x43, 0xb6);
    outportb(0x42, speaker_low);
    outportb(0x42, speaker_high);
    outportb(0x61, 0x4f);
    speaker_busy = 1;
    pitch_left = speaker_steps_most;
    speaker_up = 0;
    pitch_wait = speaker_wait_most;
    speaker_hold = 0;
}

/* CODE.2 172f:0cc5 */
void speaker_start(void)
{
    int gate;

    outportb(0x43, 0xb6);
    gate = inportb(0x61);
    outportb(0x61, gate);
    speaker_busy = 0;
}

/* CODE.2 172f:0ce4 */
void speaker_quiet(void)
{
    u8 gate;

    gate = inportb(0x61);
    gate &= 0xfc;
    outportb(0x61, gate);
}

/* CODE.2 172f:0cfc */
void tandy_volume(int channel, int quiet)
{
    int value;

    value = 0x90 | channel << 5 | quiet;
    outportb(0xc0, value);
}

/* CODE.2 172f:0d1b */
void tandy_start(void)
{
    int value;

    value = inportb(0x61);
    value |= 0x60;
    outportb(0x61, value);
    tandy_volume(0, 15);
    tandy_volume(1, 15);
    tandy_volume(2, 15);
    tandy_volume(3, 15);
}

/* CODE.2 172f:0d6d */
void tandy_note(int channel, int note)
{
    tandy_frequency(channel, tandy_notes[note - 12]);
    tandy_volume(channel, 4);
}

/* CODE.2 172f:0d95 */
void tandy_frequency(int channel, int value)
{
    int high;
    int low;

    low = value & 15;
    low |= 0x80;
    low |= channel << 5;
    outportb(0xc0, low);
    high = value >> 4;
    outportb(0xc0, high);
}

/* CODE.2 172f:0dcb */
void tandy_quiet(u8 channel)
{
    u8 value;

    value = channel << 5 | 0x9f;
    outportb(0xc0, value);
}
