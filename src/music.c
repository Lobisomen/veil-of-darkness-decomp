/* options: -mm -O -zCSOUND_TEXT */
/* Music: the player of the game's songs. */
#include <dos.h>
#include "engine.h"
#include "sound.h"

int song_resource_id; /* 9b18 */
char song_first_voice; /* 9b1a */
char song_second_voice; /* 9b1b */
char tandy_third_voice; /* 9b1c */
u16 music_event_wait; /* 9b1d */
u8 speaker_used_alone; /* 9b1f */
char music_sound_setting; /* 9b20 */
char loudness_of_channel[11]; /* 9b21 */
u8 adlib_on; /* 9b2c */
u8 clock_on; /* 9b2d */
u8 music_off; /* 9b2e */
u8 tandy_on; /* 9b2f */
u8 fade_speed; /* 9b30 */
u8 far *event_byte; /* 9b31 */
u8 event_type; /* 9b35 */
char lead_voice; /* 9b36 */
char next_voice; /* 9b37 */
u8 roland_on; /* 9b38 */
int beeper_time; /* 9b39 */
u8 channel_on[16]; /* 9b3b */
int sounds_used[29]; /* 9b4b */
u32 song_total; /* 9b85 */
song_t far *song_played; /* 9b89 */
char music_going; /* 9b8d */
u8 music_volume; /* 9b8e */
long music_ticks; /* 9b8f */
u8 music_loops; /* 9b93 */
u8 volume_kept; /* 9b94 */

/* CODE.2 172f:0001 */
void far *song_load(head_t *head, int file)
{
    register u16 size;
    song_t *from;
    song_t far *loaded;
    u8 far *memory;

    from = (song_t *)head->extra;
    size = from->instrument_count * 0x3a + 0x20;
    loaded = (song_t far *)(memory = mem_allocate(size + from->size));
    far_copy(loaded, from, 0x18);
    loaded->instruments = memory + 0x20;
    loaded->events = memory + size;
    file_read_far(loaded->instruments, loaded->instrument_count * 0x3a, file);
    file_read_far(loaded->events, loaded->size, file);
    return loaded;
}

/* CODE.2 172f:00c6 */
void song_free(void far *song)
{
    mem_free(song);
}

/* CODE.2 172f:00d8 */
void music_devices_stop(void)
{
    if (clock_on) {
        timer_stop();
        clock_on = 0;
    }
    if (roland_on)
        midi_command(0xff);
}

/* CODE.2 172f:00fb */
void song_start(song_t far *song)
{
    int i;

    if (music_going)
        music_stop();
    event_byte = song->events;
    music_ticks = 0;
    for (i = 0; i < 11; i++)
        loudness_of_channel[i] = 0;
    adlib_drums_set(song->drums);
    bend_range_set(song->bend_range);
    tempo_set(song->tempo, song->beats);
    timer_count_set(0);
    music_event_wait = *event_byte;
    event_byte++;
    music_going = 1;
    volume_set(music_volume);
    fade_speed = 0;
    timer_count_set(music_event_wait > 1 ? music_event_wait : 1);
}

/* CODE.2 172f:01b4 */
void tempo_set(u16 tempo, u16 beats)
{
    int count;
    long total;
    long rate;

    total = (long)beats * tempo;
    rate = total / 60;
    if (!rate)
        count = 0;
    else {
        rate = rate < 0x13UL ? 0x13UL : rate;
        count = 0x1234dc / rate;
    }
    timer_rate_set(count);
}

/* CODE.2 172f:0236 */
void instrument_get(int n, void *to)
{
    u8 far *from = song_played->instruments + n * 0x3a;

    far_copy(to, from, 0x3a);
}

/* CODE.2 172f:026e */
int music_step(void)
{
    int channel;
    int value;
    int level;
    int bend;
    u16 tempo;
    int note;
    u8 byte;
    int instrument;
    int second;
    int first;
    int whole;
    int part;

    channel = 1;
    if (!music_going)
        return 1;
    if (!adlib_on && !roland_on && beeper_time > 0) {
        beeper_time--;
        speaker_tick();
        return 1;
    }
    if (fade_speed) {
        if (music_volume <= 0) {
            music_stop();
            return 0;
        }
        level = music_volume - fade_speed;
        if (level < 0)
            level = 0;
        volume_set(level);
    }
    music_ticks += music_event_wait;
    if (song_total && music_ticks >= song_total) {
        if (!adlib_on && !roland_on) {
            if (tandy_on) {
                tandy_quiet(0);
                tandy_quiet(1);
                tandy_quiet(2);
            }
            speaker_start();
            raised_voice_heard = 0;
        }
        event_byte = song_played->events;
        music_ticks = 0;
        music_event_wait = *event_byte;
        event_byte++;
        music_going = 1;
    }
    for (;;) {
        byte = *event_byte;
        if (byte == 0xf8) {
            event_byte++;
            music_event_wait = 0xf8;
            break;
        }
        if (byte == 0xfc) {
            if (song_total) {
                if (!adlib_on && !roland_on) {
                    if (tandy_on) {
                        tandy_quiet(0);
                        tandy_quiet(1);
                        tandy_quiet(2);
                    }
                    speaker_start();
                    raised_voice_heard = 0;
                }
                event_byte = song_played->events;
                music_ticks = 0;
                music_event_wait = *event_byte;
                event_byte++;
                music_going = 1;
                continue;
            }
            music_stop();
            return 0;
        }
        if (byte == 0xf0) {
            event_byte++;
            first = *event_byte;
            event_byte++;
            second = *event_byte;
            event_byte++;
            if (first != 0x7f || second != 0) {
                event_byte -= 2;
                while (*event_byte++ != 0xf7)
                    ;
            } else {
                whole = *event_byte;
                event_byte++;
                part = *event_byte;
                event_byte++;
                tempo = song_played->tempo;
                tempo = tempo * whole + ((long)tempo * part >> 7);
                tempo_set(tempo, song_played->beats);
                event_byte++;
            }
        } else {
            if (byte >= 0x80) {
                event_byte++;
                event_type = byte;
            }
            channel = event_type & 15;
            switch (event_type & 0xf0) {
            case 0x90:
                note = *event_byte;
                event_byte++;
                value = *event_byte;
                event_byte++;
                if (!value)
                    voice_end(channel);
                else {
                    if (loudness_of_channel[channel] != value)
                        channel_volume_set(channel, value);
                    voice_start(channel, note, value);
                }
                break;
            case 0x80:
                note = *event_byte;
                event_byte++;
                value = *event_byte;
                event_byte++;
                voice_end(channel, note);
                break;
            case 0xa0:
                channel_volume_set(channel, *event_byte);
                event_byte++;
                break;
            case 0xc0:
                instrument = *event_byte;
                event_byte++;
                instrument_get(instrument, sounds_used);
                instrument_send(channel, sounds_used);
                break;
            case 0xe0:
                bend = *event_byte;
                event_byte++;
                bend += *event_byte << 7;
                event_byte++;
                voice_bend(channel, bend);
                break;
            case 0xb0:
                event_byte += 2;
                break;
            case 0xd0:
                event_byte++;
                break;
            default:
                fatal("Bad MIDI status byte.");
            }
        }
        music_event_wait = *event_byte;
        event_byte++;
        if (music_event_wait)
            break;
    }
    if (music_event_wait == 0xf8) {
        music_event_wait = 0xf0;
        if (*event_byte != 0xf8) {
            music_event_wait += *event_byte;
            event_byte++;
        }
    }
    beeper_time = music_event_wait;
    return adlib_on || roland_on ? music_event_wait : 1;
}

/* CODE.2 172f:0623 */
void music_skip_data(void)
{
    while (*event_byte < 0x80)
        event_byte++;
    if (*event_byte != 0xf8)
        event_byte--;
}

/* CODE.2 172f:0642 */
void music_end(int repeat)
{
    register int i;

    if (music_going) {
        music_going = 0;
        i = music_volume;
        volume_set(0);
        music_volume = i;
        for (i = 0; i < 11; i++)
            voice_end(i);
        if (roland_on)
            midi_command(0xb9);
        tempo_set(0, 1);
        music_loops = repeat;
        if (!repeat)
            resource_unlock(song_resource_id);
    }
}

/* CODE.2 172f:06af */
void music_disable(void)
{
    music_off = 1;
    music_sound_setting = 2;
    if (config->sound_on)
        music_sound_setting = 1;
}

/* CODE.2 172f:06ca */
void music_stop(void)
{
    if (fade_speed) {
        fade_speed = 0;
        music_volume = volume_kept;
    }
    music_end(0);
}

/* CODE.2 172f:06e5 */
void music_repeat_check(void)
{
    if (!music_off && !music_sound_setting && music_loops) {
        music_loops = 0;
        song_start(song_played);
    }
}

/* CODE.2 172f:070e */
int sound_ready(void)
{
    return config->sound_on;
}

/* CODE.2 172f:0719 */
void music_switch(void)
{
    if (!music_off || config->sound_on) {
        music_sound_setting = (music_sound_setting + 1) % 3;
        if (!sound_ready() && music_sound_setting == 1)
            music_sound_setting = 2;
        if (music_sound_setting && music_going)
            music_end(1);
        if (music_sound_setting == 2)
            samples_stop();
        if (music_off && config->sound_on == 1 && music_sound_setting == 0)
            music_sound_setting = 1;
        config->sound_mode = music_sound_setting + 1;
        if (!music_sound_setting && song_total)
            music_repeat_check();
    }
}

/* CODE.2 172f:07b4 */
void channels_set(int mask)
{
    int bit;
    int i;

    for (bit = 1, i = 0; bit; bit <<= 1, i++)
        channel_on[i] = (mask & bit) != 0;
}

/* CODE.2 172f:07db */
void music_start(void)
{
    int i;
    int kind;

    kind = config->music_kind;
    adlib_delay_find();
    if (config->sound_mode)
        music_sound_setting = config->sound_mode - 1;
    else
        config->sound_mode = music_sound_setting + 1;
    if (!music_off) {
        roland_on = 0;
        tandy_on = 0;
        speaker_used_alone = 0;
        adlib_on = 0;
        if (kind == -1) {
            adlib_on = 1;
            if (!adlib_start(0x388)) {
                adlib_on = 0;
                speaker_used_alone = 1;
            }
            if (midi_start()) {
                roland_on = 1;
                speaker_used_alone = 0;
                adlib_on = 0;
            }
        } else
            switch (kind) {
            case 0:
                speaker_used_alone = 1;
                break;
            case 1:
            case 4:
                adlib_on = 1;
                if (!adlib_start(0x388)) {
                    adlib_on = 0;
                    speaker_used_alone = 1;
                }
                break;
            case 2:
                tandy_on = 1;
                tandy_start();
                break;
            case 3:
                if (midi_start()) {
                    roland_on = 1;
                    for (i = 5; i <= 8; i++) {
                        midi_command(0xd7);
                        midi_send(0xb0 | i);
                        midi_send(10);
                        midi_send(0x40);
                    }
                } else
                    speaker_used_alone = 1;
                break;
            }
        clock_on = 1;
        timer_start();
        channels_set(0xffff);
        volume_set(0x7f);
    }
}

/* CODE.2 172f:0920 */
void sound_stop(void)
{
    samples_stop();
    if (!music_off) {
        music_stop();
        music_close();
    }
}

/* CODE.2 172f:0936 */
void music_play(int id, int tempo)
{
    if (!music_off) {
        song_played = resource_get(id);
        resource_lock(song_resource_id = id);
        lead_voice = song_played->lead_voice;
        next_voice = song_played->next_voice;
        song_first_voice = song_played->first_voice;
        song_second_voice = song_played->second_voice;
        tandy_third_voice = song_played->tandy_voice;
        if (tempo > 0)
            song_played->tempo = tempo;
        song_total = 0;
        if (!music_sound_setting)
            song_start(song_played);
        else
            music_loops = 1;
    }
}

/* CODE.2 172f:09d2 */
void music_fade_out(void)
{
    int i;

    if (music_going) {
        volume_kept = music_volume;
        if (adlib_on || roland_on)
            for (i = music_volume; i >= 0; i -= 3) {
                volume_set(i);
                ticks_wait(1, 0);
            }
        music_stop();
        music_volume = volume_kept;
    }
}

/* CODE.2 172f:0a1f */
void music_fade_in(int id, int tempo)
{
    int i;

    if (!music_off)
        if (adlib_on || roland_on) {
            volume_kept = 0x7f;
            volume_set(i = 0);
            music_play(id, tempo);
            for (; volume_kept > i; i += 3) {
                volume_set(i);
                ticks_wait(1, 0);
            }
            volume_set(volume_kept);
        } else
            music_play(id, tempo);
}

/* CODE.2 172f:0a94 */
void music_fade(void)
{
    if (music_going)
        if (adlib_on || roland_on) {
            if (!fade_speed)
                volume_kept = music_volume;
            fade_speed = 3;
        } else
            music_stop();
}

/* CODE.2 172f:0ac2 */
void music_close(void)
{
    if (!music_off) {
        if (!roland_on && !adlib_on)
            speaker_quiet();
        music_devices_stop();
    }
}

/* CODE.2 172f:0ae1 */
int music_bars(void)
{
    return music_ticks / (song_played->ticks_per_beat * song_played->beats);
}

/* CODE.2 172f:0b07 */
void music_length_set(u16 bars)
{
    song_total = bars * (u32)song_played->ticks_per_beat * (u32)song_played->beats - 1;
}

/* CODE.2 172f:0b47 */
int music_is_playing(void)
{
    return music_going;
}
