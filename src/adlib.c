/* options: -mm -O -zCSOUND_TEXT */
/* The AdLib card. */
#include <dos.h>
#include "engine.h"
#include "sound.h"

int last_bend_octave; /* 9b9c */
int *frequencies_kept; /* 9b9e */
char octaves_of_notes[96]; /* 9ba0 */
char note_in_its_octave[96]; /* 9c00 */
u8 raised_voice_heard; /* 9c60 */
u8 adlib_deep_tremolo; /* 9c61 */
u8 adlib_split_select; /* 9c62 */
int adlib_address_port; /* 9c63 */
u8 adlib_vibrato_strong; /* 9c65 */
char voice_note[11]; /* 9c66 */
char drums_heard; /* 9c71 */
u16 bend_notes; /* 9c72 */
int frequencies[25][12]; /* 9c74 */
char operator_data[18][14]; /* 9ecc */
u8 drum_mode_on; /* 9fc8 */
char voice_plays[11]; /* 9fc9 */
int wave_select; /* 9fd4 */
int *voices_tuning[11]; /* 9fd6 */
char operator_volume[18]; /* 9fec */
char midi_note_down[20]; /* 9ffe */
int bend_step_most; /* a012 */
int voice_bent_by[11]; /* a014 */

char drum_bits[5] = { 16, 8, 4, 2, 1 };
char modulator_settings[14] = {
#include "1769.tab" /* 14 x b */
};
char carrier_settings[14] = {
#include "1777.tab" /* 14 x b */
};
char drum_settings[6][14] = {
#include "1785.tab" /* 6 x bbbbbbbbbbbbbb */
};
char voice_operators[9][2] = {
    { 0, 3 },
    { 1, 4 },
    { 2, 5 },
    { 6, 9 },
    { 7, 10 },
    { 8, 11 },
    { 12, 15 },
    { 13, 16 },
    { 14, 17 }
};
char drum_operators[5][2] = {
    { 12, 15 },
    { 16, 0 },
    { 14, 0 },
    { 17, 0 },
    { 13, 0 }
};
char operator_slot[18] = {
    0, 1, 2, 3, 4, 5, 8, 9, 10, 11, 12, 13, 16, 17, 18, 19, 20, 21
};
char operator_is_carrier[18] = {
    0, 0, 0, 1, 1, 1, 0, 0, 0, 1, 1, 1, 0, 0, 0, 1, 1, 1
};
char operator_voice[18] = {
    0, 1, 2, 0, 1, 2, 3, 4, 5, 3, 4, 5, 6, 7, 8, 6, 7, 8
};
char drum_notes[5] = { 0x24, 0x26, 0x2d, 0x31, 0x2c };
long bend_last = -1;

/* CODE.2 172f:0ec3 */
int adlib_start(int port)
{
    int found;

    adlib_address_port = port;
    found = adlib_find();
    if (found)
        adlib_defaults();
    return found;
}

/* CODE.2 172f:0ee2 */
void adlib_defaults(void)
{
    int i;

    operator_volumes_reset();
    frequencies_start();
    adlib_drums_set(0);
    adlib_effects_set(0, 0, 0);
    for (i = 0; i < 9; i++)
        adlib_voice_quiet(i);
    bend_range_set(1);
    adlib_waves_set(1);
}

/* CODE.2 172f:0f2e */
void adlib_drums_set(int on)
{
    drum_mode_on = on;
    drums_heard = 0;
    if (adlib_on) {
        if (on) {
            adlib_voice_quiet(6);
            adlib_voice_quiet(7);
            adlib_voice_quiet(8);
            voice_send(8, 24, 0);
            voice_send(7, 31, 0);
        }
        operators_default();
        adlib_drums_send();
    }
}

/* CODE.2 172f:0f97 */
void adlib_waves_set(int on)
{
    int i;

    wave_select = on ? 0x20 : 0;
    for (i = 0; i < 18; i++)
        adlib_send(operator_slot[i] + 0xe0, 0);
    adlib_send(1, wave_select);
}

/* CODE.2 172f:0fda */
void bend_range_set(u16 notes)
{
    if (notes > 12)
        notes = 12;
    if (notes < 1)
        notes = 1;
    bend_notes = notes;
    bend_step_most = bend_notes * 25;
}

/* CODE.2 172f:1003 */
void adlib_effects_set(u8 tremolo, u8 vibrato, u8 split)
{
    adlib_deep_tremolo = tremolo;
    adlib_vibrato_strong = vibrato;
    adlib_split_select = split;
    adlib_drums_send();
    adlib_split_send();
}

/* CODE.2 172f:1024 */
void instrument_send(int voice, int *settings)
{
    if (roland_on) {
        if (drum_mode_on && voice < 6 || !drum_mode_on && voice < 8) {
            midi_command(0xd7);
            midi_send(voice + 1 | 0xc0);
            midi_send(*settings);
        }
    } else if (adlib_on)
        if (!drum_mode_on || voice < 6) {
            operator_set(voice_operators[voice][0], settings + 1, settings[27]);
            operator_set(voice_operators[voice][1], settings + 14, settings[28]);
        } else if (voice == 6) {
            operator_set(drum_operators[0][0], settings + 1, settings[27]);
            operator_set(drum_operators[0][1], settings + 14, settings[28]);
        } else
            operator_set(drum_operators[voice - 6][0], settings + 1, settings[27]);
}

/* CODE.2 172f:1116 */
void voice_volume_set(int voice, u16 value)
{
    int slot;

    if (!drum_mode_on || voice < 6)
        slot = voice_operators[voice][1];
    else
        slot = drum_operators[voice - 6][voice == 6 ? 1 : 0];
    if (value > 0x7f)
        value = 0x7f;
    operator_volume[slot] = value;
    operator_level_send(slot);
}

/* CODE.2 172f:1172 */
void midi_volume_set(u16 channel, int value)
{
    if (drum_mode_on && channel < 6 || !drum_mode_on && channel < 8) {
        midi_command(0xd7);
        midi_send(channel + 1 | 0xb0);
        midi_send(7);
        midi_send(value);
    }
}

/* CODE.2 172f:11be */
int volume_scaled(int value)
{
    return (u16)(music_volume * value) >> 7;
}

/* CODE.2 172f:11cf */
void channel_volume_set(int channel, int value)
{
    loudness_of_channel[channel] = value;
    value = volume_scaled(value);
    if (adlib_on)
        voice_volume_set(channel, value);
    else if (roland_on)
        midi_volume_set(channel, value);
}

/* CODE.2 172f:120f */
void volume_set(int value)
{
    int i;
    int count;

    if (value < 0)
        value = 0;
    if (value > 0x7f)
        value = 0x7f;
    music_volume = value;
    if (roland_on)
        count = 9;
    else if (adlib_on) {
        if (drum_mode_on)
            count = 11;
        else
            count = 9;
    } else
        count = 0;
    for (i = 0; i < count; i++)
        channel_volume_set(i, loudness_of_channel[i]);
}

/* CODE.2 172f:126b */
void voice_bend(u16 voice, u16 bend)
{
    if (!roland_on && adlib_on && (!drum_mode_on || voice <= 6)) {
        if (bend > 0x3fff)
            bend = 0x3fff;
        voice_bend_set(voice, bend);
        voice_send(voice, voice_note[voice], voice_plays[voice]);
    }
}

/* CODE.2 172f:12bb */
void voice_start(u16 voice, int note, int loud)
{
    int level;

    if (channel_on[voice]) {
        level = volume_scaled(loud);
        if (roland_on) {
            if (drum_mode_on && voice < 6 || !drum_mode_on && voice < 8) {
                midi_note_down[voice] = note;
                midi_command(0xd7);
                midi_send(voice + 1 | 0x90);
                midi_send(note);
                midi_send(level);
            } else if (drum_mode_on && voice >= 6) {
                level = volume_scaled(loud);
                midi_note_down[voice] = drum_notes[voice - 6];
                midi_command(0xd7);
                midi_send(0x99);
                midi_send(drum_notes[voice - 6]);
                midi_send(level);
            }
        } else {
            note -= 12;
            if (note < 0)
                note = 0;
            if (!adlib_on) {
                if (tandy_on)
                    if (song_first_voice == voice)
                        tandy_note(0, note);
                    else if (song_second_voice == voice)
                        tandy_note(1, note);
                    else if (tandy_third_voice == voice)
                        tandy_note(2, note);
                if (lead_voice == voice) {
                    speaker_note(note);
                    raised_voice_heard = 1;
                } else if (raised_voice_heard != 1 && next_voice == voice) {
                    speaker_note(note);
                    raised_voice_heard = 2;
                } else if (next_voice == voice)
                    speaker_click(note);
            } else if (voice < 6 || !drum_mode_on)
                voice_send(voice, note, 1);
            else if (channel_on[voice]) {
                if (voice == 6)
                    voice_send(6, note, 0);
                else if (voice == 8) {
                    voice_send(8, note, 0);
                    voice_send(7, note + 7, 0);
                }
                drums_heard |= drum_bits[voice - 6];
                adlib_drums_send();
            }
        }
    }
}

/* CODE.2 172f:14b0 */
void voice_end(u16 voice)
{
    if (roland_on) {
        if (channel_on[voice])
            if (drum_mode_on && voice < 6 || !drum_mode_on && voice < 8) {
                midi_command(0xd7);
                midi_send(voice + 1 | 0x90);
                midi_send(midi_note_down[voice]);
                midi_send(0);
            } else if (drum_mode_on && voice >= 6) {
                midi_command(0xd7);
                midi_send(0x99);
                midi_send(drum_notes[voice - 6]);
                midi_send(0);
            }
    } else if (!adlib_on) {
        if (tandy_on)
            if (song_first_voice == voice)
                tandy_quiet(0);
            else if (song_second_voice == voice)
                tandy_quiet(1);
            else if (tandy_third_voice == voice)
                tandy_quiet(2);
        if (lead_voice == voice) {
            speaker_start();
            raised_voice_heard = 0;
        } else if (next_voice == voice && raised_voice_heard == 2) {
            speaker_start();
            raised_voice_heard = 0;
        }
    } else if (channel_on[voice])
        if (!drum_mode_on || voice < 6)
            voice_send(voice, voice_note[voice], 0);
        else {
            drums_heard &= ~drum_bits[voice - 6];
            adlib_drums_send();
        }
}

/* CODE.2 172f:15f5 */
void operators_default(void)
{
    int i;

    for (i = 0; i < 18; i++)
        if (operator_is_carrier[i])
            operator_set_small(i, carrier_settings, 0);
        else
            operator_set_small(i, modulator_settings, 0);
    if (drum_mode_on) {
        operator_set_small(12, drum_settings[0], 0);
        operator_set_small(15, drum_settings[1], 0);
        operator_set_small(16, drum_settings[2], 0);
        operator_set_small(14, drum_settings[3], 0);
        operator_set_small(17, drum_settings[4], 0);
        operator_set_small(13, drum_settings[5], 0);
    }
}

/* CODE.2 172f:16a4 */
void operator_volumes_reset(void)
{
    int i;

    for (i = 0; i < 0x12; i++)
        operator_volume[i] = 0x7f;
}

/* CODE.2 172f:16b6 */
long frequency_get(int part, int note)
{
    long number;
    long result;
    long base;

    base = note * 100;
    number = (part * 6 + base) * 0xcb78;
    number = number / (base * 25);
    result = number << 14;
    result = result * 9;
    result = result / 0x1b503;
    return result;
}

/* CODE.2 172f:1759 */
void frequencies_make(int *to, int part, int note)
{
    int i;
    long number;

    *to++ = (u16)(number = frequency_get(part, note)) + 4 >> 3;
    for (i = 1; i < 12; i++) {
        number *= 106;
        *to++ = (u16)(number /= 100) + 4 >> 3;
    }
}

/* CODE.2 172f:17cf */
void frequencies_start(void)
{
    int note;
    u16 i;
    u16 j;
    u16 k;
    int part;
    int step;

    step = 4;
    for (part = i = 0; i < 25; i++, part += step)
        frequencies_make(frequencies[i], part, 100);
    for (j = 0; j < 11; j++) {
        voices_tuning[j] = frequencies[0];
        voice_bent_by[j] = 0;
    }
    for (note = 0, j = 0; j < 8; j++)
        for (k = 0; k < 12; k++, note++) {
            octaves_of_notes[note] = j;
            note_in_its_octave[note] = k;
        }
}

/* CODE.2 172f:1867 */
void voice_bend_set(int voice, int bend)
{
    int step;
    int notes;
    int down;
    long total;

    total = (long)(bend - 0x2000) * bend_step_most;
    if (bend_last == total) {
        voices_tuning[voice] = frequencies_kept;
        voice_bent_by[voice] = last_bend_octave;
    } else {
        notes = total / 0x2000;
        if (notes < 0) {
            down = 24 - notes;
            last_bend_octave = voice_bent_by[voice] = -(down / 25);
            step = (down - 24) % 25;
            if (step)
                step = 25 - step;
        } else {
            last_bend_octave = voice_bent_by[voice] = notes / 25;
            step = notes % 25;
        }
        frequencies_kept = voices_tuning[voice] = frequencies[step];
        bend_last = total;
    }
}

/* CODE.2 172f:194e */
void operator_change(int slot, int setting, u8 value)
{
    operator_data[slot][setting] = value;
    operator_send(slot, setting);
}

/* CODE.2 172f:1976 */
void operator_set(int slot, int *settings, int wave)
{
    char *to;
    int i;

    for (i = 0, to = operator_data[slot]; i < 13; i++)
        *to++ = *settings++;
    *to = (wave &= 3);
    operator_send_all(slot);
}

/* CODE.2 172f:19b6 */
void operator_set_small(int slot, char *settings, int wave)
{
    int wide[14];
    int i;

    for (i = 0; i < 13; i++)
        wide[i] = *settings++;
    operator_set(slot, wide, wave);
}

/* CODE.2 172f:19f1 */
void operator_send(int slot, int setting)
{
    switch (setting) {
    case 14:
    case 15:
    case 17:
        adlib_drums_send();
        break;
    case 16:
        adlib_split_send();
        break;
    case 0:
    case 8:
        operator_level_send(slot);
        break;
    case 2:
    case 12:
        operator_feedback_send(slot);
        break;
    case 3:
    case 6:
        operator_attack_send(slot);
        break;
    case 4:
    case 7:
        operator_sustain_send(slot);
        break;
    case 1:
    case 5:
    case 9:
    case 10:
    case 11:
        operator_flags_send(slot);
        break;
    case 13:
        operator_wave_send(slot);
    }
}

/* CODE.2 172f:1a72 */
void operator_send_all(int slot)
{
    adlib_drums_send();
    adlib_split_send();
    operator_level_send(slot);
    operator_feedback_send(slot);
    operator_attack_send(slot);
    operator_sustain_send(slot);
    operator_flags_send(slot);
    operator_wave_send(slot);
}

/* CODE.2 172f:1ab0 */
void operator_level_send(int slot)
{
    u16 level;

    level = 0x3f - (operator_data[slot][8] & 0x3f);
    level = operator_volume[slot] * level;
    level += level + 0x7f;
    level = 0x3f - level / 0xfe;
    level |= operator_data[slot][0] << 6;
    adlib_send(operator_slot[slot] + 0x40, level);
}

/* CODE.2 172f:1b17 */
void adlib_split_send(void)
{
    adlib_send(8, adlib_split_select ? 0x40 : 0);
}

/* CODE.2 172f:1b32 */
void operator_feedback_send(int slot)
{
    int value;

    if (!operator_is_carrier[slot]) {
        value = operator_data[slot][2] << 1;
        value |= operator_data[slot][12] ? 0 : 1;
        adlib_send(operator_voice[slot] + 0xc0, value);
    }
}

/* CODE.2 172f:1b81 */
void operator_attack_send(int slot)
{
    int value;

    value = operator_data[slot][3] << 4;
    value |= operator_data[slot][6] & 15;
    adlib_send(operator_slot[slot] + 0x60, value);
}

/* CODE.2 172f:1bc5 */
void operator_sustain_send(int slot)
{
    int value;

    value = operator_data[slot][4] << 4;
    value |= operator_data[slot][7] & 15;
    adlib_send(operator_slot[slot] + 0x80, value);
}

/* CODE.2 172f:1c09 */
void operator_flags_send(int slot)
{
    int value;

    value = operator_data[slot][9] ? 0x80 : 0;
    value += operator_data[slot][10] ? 0x40 : 0;
    value += operator_data[slot][5] ? 0x20 : 0;
    value += operator_data[slot][11] ? 0x10 : 0;
    value += operator_data[slot][1] & 15;
    adlib_send(operator_slot[slot] + 0x20, value);
}

/* CODE.2 172f:1c9b */
void adlib_drums_send(void)
{
    int value;

    value = adlib_deep_tremolo ? 0x80 : 0;
    value |= adlib_vibrato_strong ? 0x40 : 0;
    value |= drum_mode_on ? 0x20 : 0;
    value |= drums_heard;
    adlib_send(0xbd, value);
}

/* CODE.2 172f:1cde */
void operator_wave_send(int slot)
{
    int wave;

    if (wave_select)
        wave = operator_data[slot][13] & 3;
    else
        wave = 0;
    adlib_send(0xe0 + operator_slot[slot], wave);
}

/* CODE.2 172f:1d19 */
void voice_send(int voice, int note, int on)
{
    int value;
    int frequency;

    voice_plays[voice] = on;
    voice_note[voice] = note;
    note += voice_bent_by[voice];
    if (note > 0x5f)
        note = 0x5f;
    if (note < 0)
        note = 0;
    frequency = voices_tuning[voice][note_in_its_octave[note]];
    adlib_send(voice + 0xa0, frequency);
    value = on ? 0x20 : 0;
    value += (octaves_of_notes[note] << 2) + (((char *)&frequency)[1] & 3);
    adlib_send(voice + 0xb0, value);
}

/* CODE.2 172f:1db8 */
void adlib_voice_quiet(int voice)
{
    adlib_send(0xa0 + voice, 0);
    adlib_send(0xb0 + voice, 0);
}
