/* options: -mm -O -zCENGINE_TEXT */
/* Clock and keyboard. */
#include <dos.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"

void interrupt (*old_key_interrupt)(void); /* 9452 */
u8 key_new; /* 9456 */
u8 key_port; /* 9457 */
void interrupt (*old_timer)(void); /* 9458 */
u32 tick_count; /* 945c */
void interrupt (*divide_before)(void); /* 9460 */
u8 last_key_code; /* 9464 */
u8 shift_keys_held; /* 9465 */

u8 interrupts_set = 0;
int key_codes[89] = {
    0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', 8, 9, 'Q', 'W', 'E', 'R', 'T', 'Y',
    'U', 'I', 'O', 'P', '[', ']', 13, 0x11d, 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ';', '\'', '`',
    0x12a, '\\', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', ',', '.', '/', 0x136, '*', 0x138, ' ', 0x13a, 0x13b,
    0x13c, 0x13d, 0x13e, 0x13f, 0x140, 0x141, 0x142, 0x143, 0x144, 0x145, 0x146, 0x147, 0x148, 0x149, 0x14a,
    0x14b, 0x14c, 0x14d, 0x14e, 0x14f, 0x150, 0x151, 0x152, 0x153, 0, 0x154, 0, 0x157, 0x158
};

/* CODE.2 122e:0f83 */
u32 ticks_now(void)
{
    return tick_count;
}

/* CODE.2 122e:0f8b */
void interrupt timer_tick(void)
{
    tick_count++;
    (*old_timer)();
}

/* CODE.2 122e:0fb2 */
void ticks_set(u32 value)
{
    disable();
    tick_count = value;
    ticks_mark_clear();
    enable();
}

/* CODE.2 122e:0fcb */
void interrupt keyboard_interrupt(void)
{
    register int code;

    code = inportb(0x60);
    key_port = inportb(0x61);
    if (key_port == 0x80) {
        key_port = inportb(0x61);
        key_port |= 0x80;
    }
    outportb(0x61, key_port | 0x80);
    outportb(0x61, key_port);
    disable();
    if (code > 0x80) {
        code &= 0x7f;
        if (code == 0x2a)
            shift_keys_held &= ~1;
        else if (code == 0x36)
            shift_keys_held &= ~2;
        else if (code == 0x38)
            shift_keys_held &= ~4;
        else if (code == 0x1d)
            shift_keys_held &= ~8;
        else if (code >= 0x47 && code <= 0x51)
            last_key_code = key_new = 0;
        else
            key_new = last_key_code;
    } else if (code == 0x2a)
        shift_keys_held |= 1;
    else if (code == 0x36)
        shift_keys_held |= 2;
    else if (code == 0x38)
        shift_keys_held |= 4;
    else if (code == 0x1d)
        shift_keys_held |= 8;
    else {
        if (code >= 0x47 && code <= 0x51)
            last_key_code = code;
        key_new = code;
    }
    if (key_new == 0x46 && (shift_keys_held & 12) == 12)
        geninterrupt(3);
    if (key_new == 0x53 && (shift_keys_held & 12) == 12) {
        outportb(0x20, 0x20);
        enable();
        computer_restart();
    }
    if (key_new == 0x10 && shift_keys_held & 4) {
        quit_key_flags |= 1;
        key_new = 0;
    } else if (key_new == 0x43) {
        music_switch();
        key_new = 0;
    }
    outportb(0x20, 0x20);
    enable();
}

/* CODE.2 122e:1107 */
int key_shift_state(int mask)
{
    return shift_keys_held & mask;
}

/* CODE.2 122e:1114 */
int key_pressed(void)
{
    quit_check();
    return key_new ? 1 : 0;
}

/* CODE.2 122e:1128 */
int key_wait(void)
{
    int key;

    while (!key_new)
        quit_check();
    key = key_codes[key_new];
    key_new = 0;
    return key;
}

/* CODE.2 122e:114d */
void key_last_clear(void)
{
    last_key_code = 0;
}

/* CODE.2 122e:1153 */
void key_repeat(void)
{
    key_new = last_key_code;
}

/* CODE.2 122e:115a */
int key_peek(void)
{
    quit_check();
    return key_codes[key_new];
}

/* CODE.2 122e:116d */
void interrupt divide_interrupt(void)
{
    int far *stack;
    char text[36];

    stack = MK_FP(_SS, _BP);
    video_start(0xff);
    itoa(stack[10] - getpsp() - 16, text, 16);
    print("Please record the following: ");
    print(strupr(text));
    print(":");
    itoa(stack[9], text, 16);
    print(strupr(text));
    print("\n\r");
    mouse_reset();
    sound_stop();
    ems_stop();
    setvect(9, old_key_interrupt);
    setvect(8, timer_tick);
    (*divide_before)();
}

/* CODE.2 122e:1252 */
void interrupts_start(void)
{
    if (!interrupts_set) {
        old_key_interrupt = vector_get(9);
        setvect(9, keyboard_interrupt);
        old_timer = vector_get(8);
        setvect(8, timer_tick);
        divide_before = vector_get(0);
        setvect(0, divide_interrupt);
        interrupts_set = 1;
    }
}

/* CODE.2 122e:12c3 */
void interrupts_restore(void)
{
    if (interrupts_set) {
        setvect(9, old_key_interrupt);
        setvect(8, old_timer);
        setvect(0, divide_before);
        interrupts_set = 0;
    }
}

/* CODE.2 122e:130b */
int interrupts_are_set(void)
{
    return interrupts_set;
}
