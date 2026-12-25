/* options: -mm -O -zCENGINE_TEXT */
/* The palette. */
#include <string.h>
#include "engine.h"

char fade_state = -1;
char palette_now[0x300] = { 0 };

/* CODE.2 122e:35f7 */
void palette_brighten(u8 *palette)
{
    int i;
    int most;
    int more;
    int level;
    int j;
    u8 *color;

    level = config->brightness;
    if (level > 63)
        level = 63;
    if (level < 0)
        level = 0;
    if (level)
        for (i = 0; i <= 255; i++) {
            most = 0;
            color = i * 3 + palette;
            for (j = 0; j < 3; j++)
                if (color[j] > most)
                    most = color[j];
            more = 63 - most;
            more = (more * level + 31) / 63;
            more += most;
            for (j = 0; j < 3; j++)
                if (!more || !color[j])
                    color[j] = color[j];
                else
                    color[j] = (color[j] * more + (most >> 1)) / most;
        }
}

/* CODE.2 122e:36d0 */
void palette_fade_out(char *palette, int first, int last, int red, int green, int blue)
{
    u8 to[3];
    int step;

    if (colors_used == 0x100) {
        to[0] = red;
        to[1] = green;
        to[2] = blue;
        last = last - first + 1;
        palette_copy(palette_now, 0, palette + 1, 0, 0x100);
        for (step = 7; step >= 0; step--) {
            palette_mix(palette_now, first, last, step, 3, to);
            palette_send(&fade_state);
            palette_copy(palette_now, first, palette + 1, first, last);
        }
    } else
        palette_black();
    palette_changed();
}

/* CODE.2 122e:3771 */
void palette_fade_in(char *palette, int first, int last, int red, int green, int blue)
{
    u8 to[3];
    int step;

    if (colors_used == 0x100) {
        to[0] = red;
        to[1] = green;
        to[2] = blue;
        last = last - first + 1;
        palette_copy(palette_now, 0, palette + 1, 0, 0x100);
        for (step = 1; step <= 8; step++) {
            palette_mix(palette_now, first, last, step, 3, to);
            palette_send(&fade_state);
            palette_copy(palette_now, first, palette + 1, first, last);
        }
    } else
        palette_normal();
    quit_allow();
}

/* CODE.2 122e:3813 */
void palette_copy(char *to, int to_color, char *from, int from_color, int count)
{
    memcpy(to + to_color * 3, from + from_color * 3, count * 3);
}

/* CODE.2 122e:3840 */
void palette_fill(char *palette, int first, int red, int green, int blue, int count)
{
    char color[3];
    int i;

    color[0] = red;
    color[1] = green;
    color[2] = blue;
    palette += first * 3;
    for (i = 0; i < count; i++, palette += 3)
        memcpy(palette, color, 3);
}

/* CODE.2 122e:388b */
void palette_mix(u8 *palette, int first, int count, int step, int shift, u8 *to)
{
    int i;
    int j;

    palette += first * 3;
    for (i = 0; i < count; i++)
        for (j = 0; j < 3; j++, palette++)
            *palette = ((*palette - to[j]) * step >> shift) + to[j];
}

/* CODE.2 122e:38df */
void palette_clear(void)
{
    if (colors_used == 0x100) {
        palette_fill(palette_now, 0, 0, 0, 0, 0x100);
        palette_send(&fade_state);
    } else
        palette_black();
    palette_changed();
}

/* CODE.2 122e:3919 */
void palette_turn(char *palette, int first, int more, int count)
{
    char kept[3];
    char *from;

    if (count > 1) {
        from = first * 3 + palette;
        from += more * 3;
        from++;
        count = count * 3 - 3;
        memcpy(kept, from, 3);
        memcpy(from, from + 3, count);
        memcpy(from + count, kept, 3);
    }
}

/* CODE.2 122e:3989 */
int palette_file_open(char *name)
{
    int file = file_open(name);

    if (file == -1)
        fatal("Unable to open palette file");
    return file;
}

/* CODE.2 122e:39ac */
void palette_load(u8 *palette, int to, int row, char *name, int count)
{
    int file = palette_file_open(name);

    file_seek(row * 48 + 1, 1, file);
    file_read(palette + to * 3, count * 3, file);
    if (count == 0x100)
        palette_brighten(palette);
    file_close(file);
}
