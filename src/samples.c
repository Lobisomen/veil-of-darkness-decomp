/* options: -mm -O -zCSOUND_TEXT */
/* Recorded sounds, played by the sound driver (file S, interrupt 61h). */
#include <dos.h>
#include "engine.h"
#include "sound.h"

void (far *sound_driver)(void); /* a02a */

int sample_id = -1;

/* CODE.2 172f:1ddf */
int sample_is_playing(void)
{
    quit_check();
    return sample_id != -1;
}

/* CODE.2 172f:1df3 */
void sample_unlock(void)
{
    if (sample_id != -1) {
        resource_unlock(sample_id);
        sample_id = -1;
    }
}

/* CODE.2 172f:1e0b */
void sample_hook_set(void (far *hook)(void))
{
    if (config->sound_on) {
        _DX = FP_SEG(hook);
        _AX = FP_OFF(hook);
        _BX = 0x0d;
        (*sound_driver)();
    }
}

/* CODE.2 172f:1e28 */
void sound_driver_find(void)
{
    sound_driver = vector_get(0x61);
    if (!sound_driver)
        config->sound_on = 0;
    else
        sample_hook_set(sample_ended);
}

/* CODE.2 172f:1e5c */
void sound_port_set(int port)
{
    _BX = 1;
    _AX = port;
    (*sound_driver)();
}

/* CODE.2 172f:1e6b */
void sound_interrupt_set(int number)
{
    _BX = 2;
    _AX = number;
    (*sound_driver)();
}

/* CODE.2 172f:1e7a */
void sound_card_start(void)
{
    if (sound_driver) {
        _BX = 3;
        (*sound_driver)();
        if (!_AX) {
            config->sound_on = 1;
            sample_hook_set(sample_ended);
            speaker_set(1);
        }
    }
}

/* CODE.2 172f:1eb0 */
void speaker_set(u8 on)
{
    if (config->sound_on) {
        _BX = 4;
        _AL = on;
        (*sound_driver)();
    }
}

/* CODE.2 172f:1eca */
void sound_driver_version(int *first, int *second)
{
    u8 high;
    u8 low;

    *first = 0;
    *second = 0;
    if (config->sound_on) {
        _BX = 0;
        (*sound_driver)();
        high = _AH;
        low = _AL;
        *first = high;
        *second = low;
    }
}

/* CODE.2 172f:1f0d */
void sample_play(int id)
{
    sample_t far *sample;

    if (config->sound_on && music_sound_setting != 2) {
        sample = resource_get(id);
        _BX = 8;
        (*sound_driver)();
        sample_unlock();
        resource_lock(sample_id = id);
        _DI = sample->start + FP_OFF(sample);
        _ES = FP_SEG(sample);
        _BX = 6;
        (*sound_driver)();
    }
}

/* CODE.2 172f:1f6a */
void samples_stop(void)
{
    if (config->sound_on) {
        _BX = 8;
        (*sound_driver)();
        sample_unlock();
    }
}

/* CODE.2 172f:1f81 */
void sound_card_stop(void)
{
    if (config->sound_on) {
        _BX = 9;
        (*sound_driver)();
    }
}

/* CODE.2 172f:1f94 */
void sample_repeat_end(int value)
{
    if (config->sound_on) {
        _BX = 0x0c;
        _AX = value;
        (*sound_driver)();
    }
}

/* CODE.2 172f:1fae */
void far *sample_load(head_t *head, int file)
{
    u32 size;
    char far *sample;

    file_read(&size, 4, file);
    sample = mem_allocate(size);
    file_read_far(sample, size, file);
    return sample;
}

/* CODE.2 172f:1ff8 */
void sample_free(void far *sample)
{
    mem_free(sample);
}
