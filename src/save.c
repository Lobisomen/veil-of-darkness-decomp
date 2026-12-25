/* options: -mm -O -Z -zCGAME_TEXT */
/* Saved games. */
#include <dos.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"
#include "game.h"

u8 loading; /* 93ca */
char save_path[81]; /* 93cb */

char *save_line = "\r\n";
char *save_stop = "\032";
char *save_ending = "d200.sav";

/* CODE.2 0050:d341 */
char *save_name(int number)
{
    register int tens;

    if (number == -3000) {
        save_ending[2] = 'E';
        save_ending[3] = 'E';
    } else {
        tens = number / 10;
        save_ending[2] = tens + '0';
        number -= tens * 10;
        save_ending[3] = number + '0';
    }
    strcpy(save_path, folder_saves);
    if (*(save_path + strlen(save_path) - 1) != '\\')
        strcat(save_path, "\\");
    strcat(save_path, save_ending);
    return save_path;
}

/* CODE.2 0050:d3c9 */
void saves_close_gaps(void)
{
    char from[0x50];
    int to;
    int i;
    register char *name;

    for (i = 0, to = i; i <= 99; i++) {
        name = save_name(i);
        if (file_exists(name, 0)) {
            if (i != to) {
                strcpy(from, name);
                name = save_name(to);
                rename(from, name);
            }
            to++;
        }
    }
}

/* CODE.2 0050:d425 */
int save_free_find(int last)
{
    int n;

    for (n = last; n >= 0; n--)
        if (file_exists(save_name(n), 0))
            break;
    if (n == 99) {
        saves_close_gaps();
        for (n = last; n > 0; n--)
            if (file_exists(save_name(n), 0))
                break;
    }
    return n;
}

/* CODE.2 0050:d475 */
void save_name_get(int number, char *to)
{
    char *name;
    int file;

    name = save_name(number);
    file = file_open(name);
    if (file != -1) {
        file_seek(0x100L, 0, file);
        file_read(to, 0x32, file);
        file_close(file);
    } else
        strcpy(to, "(not a save)");
}

/* CODE.2 0050:d4d0 */
void rooms_seen_clear(void)
{
    memset(game.rooms_seen, 0, 0x100);
}

/* CODE.2 0050:d4e4 */
long save_size(void)
{
    return 23624;
}

/* CODE.2 0050:d4ea */
u32 disk_free(u8 drive)
{
    u16 sectors;
    u16 clusters;
    u16 bytes;
    u32 total;

    _DL = drive - 0x40;
    _AH = 0x36;
    geninterrupt(0x21);
    sectors = _AX;
    clusters = _BX;
    bytes = _CX;
    total = (u32)bytes * sectors * clusters;
    return total;
}

/* CODE.2 0050:d525 */
int save_fits(char *name)
{
    u32 space;
    u32 size;
    u32 old;

    old = 0;
    if (file_exists(name, 0))
        old = file_size(name);
    space = disk_free(*name) + old;
    size = save_size();
    if (space > size)
        return 1;
    return 0;
}

/* CODE.2 0050:d590 */
void save_delete(int number)
{
    char *name = save_name(number);

    file_delete(name);
}

/* CODE.2 0050:d5a8 */
int game_load(int number)
{
    u8 was_printing;
    u8 was_place;
    register char *name;
    register int file;

    name = save_name(number);
    file = file_open(name);
    if (file != -1) {
        was_printing = game.story[PRINTING];
        was_place = game.story[PRINT_TO_FILE];
        if (large_memory)
            room_draw_all();
        split_move_to(0);
        loading = 1;
        map_changes_undo();
        file_seek(0x132L, 0, file);
        file_read(&game, sizeof(game), file);
        file_read(&player, sizeof(player), file);
        file_read(all_things, 0xa8c, file);
        file_close(file);
        game.story[PRINTING] = was_printing;
        game.story[PRINT_TO_FILE] = was_place;
        game.split_now = 0;
        room_load(game.room, 1);
        room_find();
        screen_redraw();
        split_slide_to(split_most);
        ticks_set(game.saved_time);
        world_ticks = ticks_now();
        loading = 0;
        message_add(0);
        game.story[COUNTDOWN] = 0;
        return 1;
    }
    return 0;
}

/* CODE.2 0050:d6b6 */
int save_name_set(int number, char *from)
{
    char *name;
    int file;

    name = save_name(number);
    file = file_open_change(name);
    if (file != -1) {
        file_seek(0x100L, 0, file);
        file_write(from, 0x32, file);
        file_close(file);
        return 1;
    }
    return 0;
}

/* CODE.2 0050:d708 */
int game_save(int number, char *name)
{
    char *path;
    char *text;
    int i;
    long size;
    register int file;
    register char *buffer;

    path = save_name(number);
    if (!save_fits(path))
        return -1;
    file_delete(path);
    file = file_create(path);
    if (file != -1) {
        size = save_size();
        file_seek(size, 0, file);
        file_write(0, 0, file);
        file_seek(0L, 0, file);
        map_changes_undo();
        buffer = malloc(0x100);
        memset(buffer, 0, 0x100);
        for (i = 0; i < 4; i++) {
            text = text_get(i + 2);
            strcat(buffer, text);
            strcat(buffer, save_line);
        }
        strcat(buffer, save_stop);
        file_write(buffer, 0x100, file);
        free(buffer);
        file_write(name, 0x32, file);
        game.saved_time = ticks_now();
        file_write(&game, sizeof(game), file);
        file_write(&player, sizeof(player), file);
        file_write(all_things, 0xa8c, file);
        file_close(file);
        room_find();
        return 1;
    }
    return 0;
}

char *unused_name = "JAZ.";
