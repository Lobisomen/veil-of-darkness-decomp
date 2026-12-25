/* options: -mm -O -Z -zCGAME2_TEXT */
/* The texts of the game, from the file TEXT. */
#include <string.h>
#include "engine.h"
#include "game.h"

int text_file; /* 8dce */
int text_ids[30]; /* 8dd0 */
u32 text_uses[30]; /* 8e0c */
int text_ages[30]; /* 8e84 */
int text_length; /* 8ec0 */
int texts_clock; /* 8ec2 */
int text_count; /* 8ec4 */
char text_buffer[1001]; /* 8ec6 */
char small_texts[4][0x3c]; /* 92af */

char *text_file_name = "TEXT.";

/* CODE.2 0dd5:373b */
void text_file_name_set(char *name)
{
    text_file_name = name;
}

/* CODE.2 0dd5:3746 */
void near text_file_open(void)
{
    long count;
    int i;

    if ((text_file = file_open(text_file_name)) == -1)
        fatal("Unable to open Message Library");
    file_read(&count, 4, text_file);
    text_count = count;
    memset(text_buffer, 0, 1000);
    text_length = 0;
    for (i = 0; i < 30; i++) {
        text_ids[i] = -1;
        text_ages[i] = -1;
        text_uses[i] = 0;
    }
    texts_clock = 0;
}

/* CODE.2 0dd5:37d7 */
void text_file_close(void)
{
    file_close(text_file);
    text_file = 0;
}

/* CODE.2 0dd5:37e8 */
void near text_forget(void)
{
    int size;
    u32 time;
    register int i;
    register int oldest;

    if (!texts_clock)
        fatal("Internal Message Manager Error.");
    oldest = 0;
    time = text_uses[oldest];
    for (i = 1; i < texts_clock; i++)
        if (text_uses[i] < time) {
            oldest = i;
            time = text_uses[oldest];
        }
    size = strlen(text_buffer + text_ids[oldest]) + 1;
    memcpy(text_buffer + text_ids[oldest], text_buffer + text_ids[oldest] + size, 1000 - size - text_ids[oldest]);
    text_length -= size;
    for (i = oldest; texts_clock - 1 > i; i++) {
        text_ages[i] = text_ages[i + 1];
        text_ids[i] = text_ids[i + 1] - size;
        text_uses[i] = text_uses[i + 1];
    }
    texts_clock--;
    text_ids[texts_clock] = -1;
    text_ages[texts_clock] = -1;
    text_uses[texts_clock] = 0;
}

/* The texts are stored with all bits of 0xda turned over. */
/* CODE.2 0dd5:3929 */
void near pascal text_decode(u8 *text)
{
    for (; *text; text++)
        *text ^= 0xda;
}

/* CODE.2 0dd5:3940 */
char *text_get(int id)
{
    long place[2];
    int size;
    char *text;
    int i;

    if (!text_file)
        text_file_open();
    if (id >= 30000) {
        if (id < 30004)
            return small_texts[id - 30000];
        return "[Ins-out]";
    }
    if (id < 0)
        id += text_count;
    if (id < 0 || id >= text_count)
        return "[Out-Range]";
    if (text_count - 1 == id)
        return "END";
    for (i = 0; i < texts_clock; i++)
        if (text_ages[i] == id) {
            text_uses[i] = ticks_now();
            return text_buffer + text_ids[i];
        }
    file_seek(id + 1 << 2, 0, text_file);
    file_read(place, 8, text_file);
    file_seek(place[0], 0, text_file);
    size = place[1] - place[0];
    if (texts_clock >= 30)
        text_forget();
    while (1000 - text_length <= size)
        text_forget();
    text_uses[texts_clock] = ticks_now();
    text_ages[texts_clock] = id;
    text_ids[texts_clock] = text_length;
    text = text_buffer + text_length;
    file_read(text, size, text_file);
    text_decode(text);
    text_length += size;
    texts_clock++;
    return text;
}
