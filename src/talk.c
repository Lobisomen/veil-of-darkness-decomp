/* options: -mm -O -Z -zCGAME_TEXT */
/* Conversations, people, printing and scripts. */
#include <dos.h>
#include <io.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"
#include "game.h"

char word_file_text[40]; /* 8b30 */
char *cursor_brightness; /* 8b58 */
u8 cursor_blink_wait; /* 8b5a */
char cursor_blink_direction; /* 8b5b */
char typed[0x28]; /* 8b5c */
void far *zoom_kept[4]; /* 8b84 */
answer_t answer_table[10]; /* 8b94 */
int answers_file; /* 8bf8 */
u8 talk_looks; /* 8bfa */
char blank_length; /* 8bfb */
person_t *person_there; /* 8bfc */
int printer_file; /* 8bfe */
u8 quit_is_free; /* 8c00 */
zoom_t face_reply[4]; /* 8c01 */
zoom_t zoom_input[4]; /* 8c21 */
zoom_t face_player[4]; /* 8c41 */
zoom_t zoom_person[4]; /* 8c61 */
char *known_words; /* 8c81 */
creature_t *talk_creature; /* 8c83 */
int script_begin; /* 8c85 */
talk_data_t far *talk_written; /* 8c87 */
char first_folder[80]; /* 8c8b */
int talk_window; /* 8cdb */
char folder_saves[80]; /* 8cdd */
u8 file_list_kind; /* 8d2d */
int split_height; /* 8d2e */
u8 file_list_top; /* 8d30 */
u8 load_from_talk; /* 8d31 */
char recorded_text[0x32]; /* 8d32 */
int keywords_known; /* 8d64 */
u8 player_is_alone; /* 8d66 */
u8 talk_must_stop; /* 8d67 */
int answers_possible; /* 8d68 */

char print_name[40] = "CONVERSE.TXT";

/* CODE.2 0050:7365 */
int printer_ready(void)
{
    u8 state;

    _AH = 2;
    _DX = 0;
    geninterrupt(0x17);
    state = _AH;
    if (state & 0x80 && !(state & 0x20) && state & 0x10 && !(state & 8))
        return 1;
    return 0;
}

/* CODE.2 0050:7397 */
void printer_message()
{
    message_show(text_get(0x70), 0);
}

/* CODE.2 0050:73ad */
void near pascal window_top_draw(int row, int column, int width, void far *sprites)
{
    int n;
    int at;

    for (n = 0, at = column; n < 4; n++, at += 8) {
        sprite_draw(n, row, at, sprites);
        sprite_mirror(n, sprites);
    }
    n = 3;
    at = (width << 3) + column - 0x20;
    for (; n >= 0; n--, at += 8) {
        sprite_draw(n, row, at, sprites);
        sprite_mirror(n, sprites);
    }
    at = column;
    at += 0x20;
    for (; width > 8; width--, at += 8)
        sprite_draw(rand() % 7 + 4, row, at, sprites);
}

/* CODE.2 0050:745d */
void near pascal window_side_draw(int row, int column, int height, void far *sprites)
{
    int n;
    int at;

    for (n = 11, at = row; n < 14; n++, at += 8) {
        sprite_draw(n, at, column, sprites);
        sprite_flip(n, sprites);
    }
    n = 13;
    at = (height << 3) + row - 0x18;
    for (; n >= 11; n--, at += 8) {
        sprite_draw(n, at, column, sprites);
        sprite_flip(n, sprites);
    }
    at = row;
    at += 0x18;
    for (; height > 6; height--, at += 8)
        sprite_draw(rand() % 7 + 14, at, column, sprites);
}

/* CODE.2 0050:750f */
int talk_window_draw(int row, int column, int height, int width, int seed)
{
    void far *sprites;

    if (seed) {
        if (seed == 1) {
            seed = rand() % 0x62;
            seed += 2;
        }
        window_draw(row + 4, column + 4, (height << 3) - 8, (width << 3) - 8, 0x10, seed);
    } else
        random_start(1);
    sprites = resource_get(0x12);
    window_top_draw(row, column, width, sprites);
    sprites_pack(sprites);
    window_top_draw((height << 3) + row - 8, column, width, sprites);
    sprites_pack(sprites);
    window_side_draw(row + 8, column, height - 2, sprites);
    sprites_unpack(sprites);
    window_side_draw(row + 8, (width << 3) + column - 8, height - 2, sprites);
    sprites_unpack(sprites);
    if (!seed)
        random_start(0);
    return seed;
}

/* CODE.2 0050:7637 */
void people_load(void)
{
    int file;

    if ((file = file_open("NPC.")) == -1)
        fatal("Unable to open file NPC.");
    file_read(&game.people_count, 2, file);
    file_read(game.people, game.people_count * sizeof(person_t), file);
    file_close(file);
    strcpy(first_folder, folder_get());
    strcpy(folder_saves, first_folder);
    strcat(folder_saves, "\\");
    strcat(folder_saves, save_folder);
}

/* CODE.2 0050:76c2 */
void near pascal creature_drop(creature_t *creature, int kind)
{
    object_put(object_make(kind), creature->row + 0x16, creature->column + 12, 0);
}

/* CODE.2 0050:76ee */
void creature_drops(creature_t *creature)
{
    switch (creature->id) {
    case 0x49:
        creature_drop(creature, 0x22);
        break;
    case 0x4a:
        creature_drop(creature, 0x56);
        break;
    }
}

/* CODE.2 0050:771b */
int near pascal person_is_here(int id)
{
    switch (id) {
    case 0x03:
        if (!game.story[ANDREI_KNOWN] && (game.room == 0x0d && game.story[DEIRDRE_PLACE] == 0 || game.room == 0x11 && game.story[DEIRDRE_PLACE] == 1 || game.room == 0x12 && game.story[DEIRDRE_PLACE] == 2))
            break;
        return 0;
    case 0x0c:
        return game.story[WEREWOLF_SHOWN] == 0;
    case 0x0f:
        return game.story[PROPHECY_KNOWN] && !game.story[MUSICIAN_KILLED];
    case 0x11:
        return game.story[NATALIA] > 0 && game.story[NATALIA] < 3;
    case 0x1d:
        return game.story[TAVERN_NEWS] >= 6;
    case 0x18:
        return game.story[CURSED_MAN] == 0;
    case 0x19:
    case 0x28:
        return game.story[KREGORH_HANGED] == 0;
    case 0x2a:
    case 0x2b:
    case 0x2c:
    case 0x2d:
    case 0x2e:
    case 0x2f:
    case 0x30:
        return game.story[SOULS_FREE] == 0;
    case 0x31:
        return game.story[SERVANT_FREED] == 0;
    case 0x34:
    case 0x35:
        return game.story[KREGORH_HANGED] != 0;
    case 0x36:
        return game.story[CUP] && game.story[CURSED_MAN] < 4;
    case 0x37:
        return game.story[CURSED_MAN] == 4;
    case 0x42:
        return game.story[CELL_KEY_GIVEN] == 1;
    case 0x46:
        return game.story[WEREWOLF_SHOWN];
    case 0x47:
        if (game.room == 0x7d)
            return game.story[KAIRN_LOSSES] >= 3;
        return game.story[KAIRN_LOSSES] < 3;
    }
    return 1;
}

/* CODE.2 0050:7911 */
int near pascal creature_allowed(int id)
{
    int here;
    creature_t *creature;

    here = person_is_here(id);
    if (here) {
        if (!person_flag(id, 0x20) && game.people[id].poses >= 100) {
            creature = creature_find(id);
            if (creature)
                here = 0;
        } else if (game.rooms_seen[game.room])
            here = 0;
    }
    return here;
}

/* CODE.2 0050:796d */
creature_t *creature_make_really(int id, int row, int column)
{
    int n;
    person_t *person = &game.people[id];

    n = person->poses >= 100 ? person->poses : 8;
    n = creature_new(row, column, person->row, person->row, person->column + first_numbers.player_pictures, n, person->delay, id, 2);
    if (n) {
        if (person_flag(id, 2))
            game.creatures[n].health = 0;
        else {
            game.creatures[n].health = dice_throw(person->health_dice, 10) + person->health * 4;
            if (game.story[COMBAT] == 2)
                game.creatures[n].health = game.creatures[n].health / 2;
        }
        return &game.creatures[n];
    }
    return 0;
}

/* CODE.2 0050:7a53 */
creature_t *creature_make(int id, int row, int column)
{
    if (creature_allowed(id))
        return creature_make_really(id, row, column);
}

/* CODE.2 0050:7a71 */
void creatures_keep(void)
{
    int i;
    int most;
    register creature_t *from;
    register creature_t *to;

    if (game.rooms_kept[game.room].first == -1 || game.rooms_kept[game.room].count == 0) {
        game.rooms_kept[game.room].first = game.creatures_kept_count;
        to = &game.creatures_kept[game.creatures_kept_count];
        most = 1000;
    } else {
        to = &game.creatures_kept[game.rooms_kept[game.room].first];
        most = game.rooms_kept[game.room].count;
    }
    game.rooms_kept[game.room].count = 0;
    for (i = 1, from = &game.creatures[1]; game.creature_count > i; i++, from++) {
        if (creature_is(from, 2) && from->id < 0xff) {
            if (creature_is_fixed(from) && !person_flag(from->id, 0x20)) {
                game.people[from->id].delay = from->delay;
                game.people[from->id].row = from->pose;
            } else {
                memcpy(to, from, sizeof(creature_t));
                if (most == 1000)
                    game.creatures_kept_count++;
                if (game.creatures_kept_count >= 200)
                    fatal("No more room to save monster info");
                game.rooms_kept[game.room].count++;
                if (game.rooms_kept[game.room].count > most)
                    fatal("Monster info overflow into next monsters");
                to++;
            }
        }
    }
    game.creature_count = 1;
}

/* CODE.2 0050:7be5 */
void creatures_return(void)
{
    int i;
    creature_t *to;
    creature_t *from;

    if (game.rooms_kept[game.room].count) {
        for (i = 0, to = &game.creatures[game.creature_count], from = &game.creatures_kept[game.rooms_kept[game.room].first]; game.rooms_kept[game.room].count > i; i++, to++, from++, game.creature_count++)
            memcpy(to, from, sizeof(creature_t));
    }
    if (game.room == 0x7d && person_is_here(0x47) && !creature_find(0x47))
        creature_make_really(0x47, 0x43, 0xa8);
}

/* CODE.2 0050:7c98 */
int person_armor(int id)
{
    return game.people[id].armor;
}

/* CODE.2 0050:7caa */
int person_flag(int id, int mask)
{
    return game.people[id].flags & mask;
}

/* CODE.2 0050:7cbd */
int person_poses(int id)
{
    return game.people[id].poses;
}

/* CODE.2 0050:7ccf */
int person_poisons(int id)
{
    if (rand() % 10 <= 2)
        return game.people[id].flags & 0x80;
    return 0;
}

/* CODE.2 0050:7cf6 */
int person_weakens(int id)
{
    if (rand() % 10 <= 2)
        return game.people[id].flags & 0x200;
    return 0;
}

/* CODE.2 0050:7d1d */
int person_ages(int id)
{
    if (rand() % 10 <= 2)
        return game.people[id].flags & 0x400;
    return 0;
}

/* CODE.2 0050:7d44 */
int person_infects(int id)
{
    int most;

    if (game.story[PROTECTION])
        most = 0;
    else
        most = 2;
    if (rand() % 10 <= most)
        return game.people[id].flags & 0x100;
    return 0;
}

/* CODE.2 0050:7d7a */
int person_throw(int id)
{
    return dice_throw_packed(game.people[id].damage_dice);
}

/* CODE.2 0050:7d93 */
int person_attack(int id)
{
    return game.people[id].attack;
}

/* CODE.2 0050:7da5 */
void near pascal creature_place_get(int looks, int *row, int *column)
{
    creature_t *creature;
    int i;

    *row = 0;
    *column = 0;
    for (i = 1, creature = &game.creatures[1]; game.creature_count > i; creature++, i++)
        if (creature_is(creature, 2) && game.people[creature->id].looks == looks) {
            *row = creature->row;
            *column = creature->column;
            break;
        }
}

/* CODE.2 0050:7e0b */
void talk_prepare(void)
{
    int count;
    int file;

    file = file_open("interact.");
    file_read(&count, 2, file);
    file_read(&script_begin, 2, file);
    close(file);
    blank_length = letter_width(' ', 1);
}

/* CODE.2 0050:7e5d */
void near talk_open(void)
{
    int count;
    char word[0x28];
    char *to;
    int i;
    int *starts;

    file_read(&count, 2, answers_file = file_open("A"));
    starts = malloc(count << 1);
    file_read(starts, count << 1, answers_file);
    known_words = malloc(count * 5);
    for (i = 0, to = known_words; count - 1 > i; i++, to += 5) {
        file_read(word, starts[i + 1] - starts[i], answers_file);
        strncpy(to, word, 5);
    }
    free(starts);
    keywords_known = count - 1;
}

/* CODE.2 0050:7f0f */
void near talk_close(void)
{
    file_close(answers_file);
    free(known_words);
    known_words = 0;
}

/* CODE.2 0050:7f2a */
int word_differs(char *a, char *b)
{
    return strnicmp(a, b, 5);
}

/* CODE.2 0050:7f40 */
int word_find(char *text)
{
    char letter;
    char word[6];
    char *to;
    int i;

    memset(word, 0, 5);
    for (i = 0, to = word; i < 5; i++, to++) {
        letter = text[i];
        if (letter == ' ' || letter != '\'' && ispunct(letter)) {
            *to = 0;
            break;
        }
        *to = letter;
    }
    to = bsearch(word, known_words, keywords_known, 5, word_differs);
    if (!to)
        return -1;
    return (to - known_words) / 5;
}

/* CODE.2 0050:7fce */
char *word_get(int n)
{
    int place[2];
    int size;

    file_seek((n + 1) << 1, 0, answers_file);
    file_read(place, 4, answers_file);
    file_seek(place[0], 0, answers_file);
    size = place[1];
    size -= place[0];
    file_read(word_file_text, size, answers_file);
    return word_file_text;
}

/* CODE.2 0050:8035 */
void answers_clear(void)
{
    answers_possible = 0;
}

/* CODE.2 0050:803c */
void answer_add(char *text, int row, int column, int width)
{
    answer_table[answers_possible].text = text;
    answer_table[answers_possible].row = row;
    answer_table[answers_possible].column = column;
    answer_table[answers_possible].height = 10;
    answer_table[answers_possible].width = width;
    if (++answers_possible >= 10)
        fatal("Too many underlined words!");
}

/* CODE.2 0050:80b3 */
int answer_at(int row, int column)
{
    int i;

    for (i = 0; i < answers_possible; i++)
        if (answer_table[i].row <= row && answer_table[i].row + answer_table[i].height > row && answer_table[i].column <= column
            && answer_table[i].column + answer_table[i].width > column)
            return i + 0x13b;
    return 0;
}

/* CODE.2 0050:8137 */
int answer_by_letter(int letter)
{
    int i;

    for (i = 0; i < answers_possible; i++)
        if (toupper(*answer_table[i].text) == letter)
            return i;
    return -1;
}

/* CODE.2 0050:816c */
char *text_word(char *text, char *word, int size, char **start, int *marked, int marks)
{
    char *to;
    char *name;

    memset(word, 0, size);
    *marked = 0;
    while (*text == ' ')
        text++;
    if (*text) {
        if (marks && *text == '*') {
            text++;
            if (marked)
                *marked = 1;
        }
        if (start)
            *start = text;
        for (to = word; *text != ' ' && *text; to++, text++) {
            name = 0;
            if (*text == '@')
                name = player.name;
            else if (*text == '#' && (text[1] == '0' || text[1] == '1')) {
                if (text[1] == '0')
                    name = print_places[game.story[PRINT_TO_FILE]];
                else
                    name = print_name;
                text++;
            }
            if (!name)
                *to = *text;
            else {
                strcpy(to, name);
                to += strlen(name) - 1;
            }
        }
    }
    return text;
}

char *print_places[2] = { "the printer", "disk" };

/* CODE.2 0050:823a */
void near pascal print_text(char *text)
{
    char *line = "\r\n";
    char *p;
    char space;
    int used;
    int length;
    int marked;
    int under;
    int marks;
    char underline[0x50];
    char word[0x32];
    register int n;
    register char *at;

    marks = game.story[PRINT_TO_FILE] == 0;
    if (*text == 0x7f) {
        text++;
        n = 0;
    } else
        n = player_is_alone;
    if (game.story[PRINTING] && !n) {
        if (text) {
            marked = 0;
            under = 0;
            memset(underline, ' ', 0x50);
            used = 0;
            p = text;
            while (*p) {
                p = text_word(p, word, 0x32, 0, &marked, marks);
                for (n = 0; n < 0x32; n++)
                    if (word[n] == '%')
                        word[n] = '"';
                if (!word[0])
                    break;
                if ((int)strlen(word) + used >= 0x50) {
                    if (under) {
                        file_write(line, 1, printer_file);
                        file_write(underline, 0x50, printer_file);
                        under = 0;
                        memset(underline, ' ', 0x50);
                    }
                    file_write(line, 2, printer_file);
                    used = 0;
                }
                if (printer_file == 4 && marked) {
                    for (at = word, n = used, length = strlen(word); !isalnum(*at); n++, length--, at++)
                        ;
                    for (at += strlen(at) - 1; !isalnum(*at); length--, at--)
                        ;
                    memset(underline + n, '_', length);
                    under = 1;
                }
                file_write(word, strlen(word), printer_file);
                used += strlen(word) + 1;
                space = ' ';
                file_write(&space, 1, printer_file);
            }
            if (under) {
                file_write(line, 1, printer_file);
                file_write(underline, 0x50, printer_file);
            }
        }
        file_write(line, 2, printer_file);
    }
}

/* CODE.2 0050:8481 */
void near print_start(void)
{
    print_text(text_get(0x13));
    print_text(text_get(0x14));
    print_text(text_get(0x15));
    print_text(text_get(0x17));
}

/* CODE.2 0050:84ba */
void near print_end(void)
{
    print_text(text_get(0x16));
    print_text(text_get(0x14));
    print_text(text_get(0x15));
    print_text(text_get(0x17));
}

/* CODE.2 0050:84f3 */
void near printer_open(void)
{
    if (!game.story[PRINT_TO_FILE]) {
        if (printer_ready())
            printer_file = 4;
        else {
            printer_message();
            game.story[PRINTING] = 0;
            talk_must_stop = 1;
            return;
        }
    } else {
        if (file_exists(print_name, 0)) {
            printer_file = file_open_change(print_name);
            file_seek(0L, 2, printer_file);
        } else
            printer_file = file_create(print_name);
        if (printer_file == -1) {
            printer_message("Unable to start disk log", 0);
            game.story[PRINTING] = 0;
            talk_must_stop = 1;
            return;
        }
    }
    print_start();
}

/* CODE.2 0050:8573 */
void near printer_close(void)
{
    if (!game.story[PRINT_TO_FILE]) {
        if (printer_ready())
            print_end();
    } else {
        print_end();
        file_close(printer_file);
    }
    printer_file = -1;
}

/* CODE.2 0050:859b */
void zoom_find(zoom_t *zoom, int row, int column, int to_row, int to_column, int height, int width)
{
    int space;
    int size;
    int right;

    zoom[3].row = to_row;
    zoom[3].column = to_column;
    zoom[3].width = 1;
    zoom[3].height = 1;
    if (large_memory) {
        zoom[0].row = row - (height + 4) / 8;
        zoom[0].column = column - (width + 4) / 8;
        zoom[0].width = 1;
        zoom[0].height = 8;
        zoom[1].height = width << 1;
        zoom[2].height = width << 1;
        space = to_column;
        space -= zoom[0].column;
        right = (width + 4) / 8 + column;
        size = (width << 1) + to_column - right;
        zoom[1].column = space / 3 + zoom[0].column;
        zoom[1].width = size / 3 + right - zoom[1].column;
        zoom[2].column = (space / 3 << 1) + zoom[0].column;
        zoom[2].width = (size / 3 << 1) + right - zoom[2].column;
        space = (to_row - zoom[0].row) / 3;
        zoom[1].row = zoom[0].row + space;
        zoom[2].row = (space << 1) + zoom[0].row;
    }
}

/* CODE.2 0050:8686 */
int near talk_begin(void)
{
    register int split;

    quit_is_free = 1;
    if (large_memory) {
        time_stop();
        message_add(0);
        pointer_hide();
        split = split_slide_to(split_most);
        room_show(1);
    }
    zoom_find(zoom_input, game.creatures[0].row - scroll_row + 8, game.creatures[0].column + 0x10 - scroll_x, 10, 0x6a, 0x24, 0x5c);
    zoom_find(face_player, game.creatures[0].row - scroll_row + 8, game.creatures[0].column + 0x10 - scroll_x, 0x30, 0x28, 0x24, 0x7c);
    if (talk_creature)
        zoom_find(face_reply, talk_creature->row - scroll_row + 8, talk_creature->column + 0x10 - scroll_x, 8, 0x18, 0x24, 0x84);
    else
        zoom_find(face_reply, 0x40, 0xa0, 8, 0x18, 0x24, 0x84);
    pointer_to_middle();
    page_push(2);
    rect_copy(3, 0, 0, 0, 0, 0x80, 0x140);
    return split;
}

/* CODE.2 0050:87ae */
void near pascal talk_end(int split)
{
    page_draw_set(2);
    rect_fill(0x80, 0, 1, 0x140, 0);
    page_pop();
    if (large_memory) {
        inventory_redraw(-5);
        time_skip();
        room_redraw();
        split_move_to(split);
        pointer_moved(0, object_picture(game.hand_object));
        message_add(0);
    } else
        pointer_moved(0, 2);
}

/* CODE.2 0050:882e */
int talk_key(int choose)
{
    int key;

    if (!answers_possible)
        choose = 0;
    pointer_keep_in_view(choose ? 0 : 10);
    for (;;) {
        pointer_follow();
        if (key_pressed())
            break;
        if (pointer_buttons_held & 1) {
            if (choose) {
                pointer_free();
                pointer_release_wait();
                key = answer_at(pointer_at_row, pointer_at_column);
                return key;
            }
            pointer_free();
            pointer_release_wait();
            return 0;
        }
        if (pointer_buttons_held & 2) {
            pointer_free();
            pointer_release_wait();
            if (quit_is_free)
                return 0x1b;
            return 0;
        }
    }
    pointer_free();
    key = key_wait();
    if (key == 0x1b && !quit_is_free && !key_shift_state(4))
        key = 13;
    return key;
}

/* CODE.2 0050:88e2 */
void pages_talk(void)
{
    view_draw(2, 0, 0);
    page_show_set(2);
    page_draw_set(1);
}

/* CODE.2 0050:8904 */
void pages_back(void)
{
    page_show_set(1);
    page_draw_set(2);
}

/* CODE.2 0050:8917 */
void page_top_copy(int from, int to)
{
    page_push(to);
    rect_copy(from, 0, 0, 0, 0, 0x80, 0x140);
    page_pop();
}

/* CODE.2 0050:8942 */
int text_lines(register char *text, int width, int width_last, int lines)
{
    int length;
    int line;
    int most;
    char word[0x32];
    int used;

    used = 0;
    line = used;
    most = width;
    while (*text) {
        text = text_word(text, word, 0x32, 0, 0, 0);
        if (!word[0])
            break;
        length = text_width(word, 1);
        if (used + length + blank_length > most) {
            line++;
            used = 0;
            if (line >= lines)
                most = width_last;
            else
                most = width;
        }
        used += blank_length + length;
    }
    return line + 1;
}

/* CODE.2 0050:89ce */
void quote_close(char *text)
{
    int last = strlen(text) - 1;

    if (text[last] == '"')
        text[last] = '%';
}

/* CODE.2 0050:89f0 */
void zoom_show(void far *picture, zoom_t *zoom, int back)
{
    int i;
    int from;
    int step;
    register int row;
    register int column;

    if (!back) {
        zoom_kept[3] = picture;
        for (i = 0; i < 3; i++) {
            if (player_is_alone)
                zoom_kept[i] = 0;
            else
                zoom_kept[i] = sprites_scale(0, 0, zoom[i].width, zoom[i].height, picture);
        }
    }
    page_top_copy(2, 3);
    view_limits_set(0, 0, 0x7f, 0x13f);
    if (back) {
        from = player_is_alone ? -1 : 2;
        step = -1;
    } else {
        from = player_is_alone ? 3 : 0;
        step = 1;
        page_top_copy(1, 3);
    }
    page_show_set(1);
    page_draw_set(2);
    for (i = from; step == 1 && i < 4 || step == -1 && i >= 0; i += step) {
        ticks_mark_set();
        row = zoom[i].row;
        column = zoom[i].column;
        sprite_draw_cut(0, row, column, zoom_kept[i]);
        rect_copy(1, 0, 0, 0, 0, 0x80, 0x140);
        if (i < 3) {
            page_push(3);
            rect_copy(2, 0, 0, 0, 0, 0x80, 0x140);
            page_pop();
            ticks_wait(1, 0);
        }
        if (key_shift_state(3))
            key_wait();
    }
    if (back == 1) {
        for (i = 0; i < 3; i++)
            if (zoom_kept[i])
                sprites_free(zoom_kept[i]);
        page_top_copy(1, 3);
    }
}

/* CODE.2 0050:8c11 */
void scene_show(int n)
{
    int key;

    if (n == 3 && !game.story[TRUE_NAME])
        game.story[TRUE_NAME] = rand() % 7 + 1;
    pages_talk();
    sprites_draw_id(0, 0, first_numbers.scene_pictures + n);
    if (n == 3)
        sprites_draw_id(0x2e, 0x48, game.story[TRUE_NAME] + first_numbers.scene_pictures + 6);
    pointer_release_wait();
    talk_window = -1;
    pages_back();
    while (key_peek())
        ;
    key = talk_key(0);
    if (key == 0x1b)
        talk_window = -2;
    page_top_copy(1, 3);
}

/* CODE.2 0050:8cad */
void talk_show(char *text)
{
    char *p;
    char *start;
    int column;
    int row;
    int right;
    int marked;
    int lines;
    int width;
    int height;
    char word[0x32];
    int seed;
    void far *picture;
    register int n;
    register char *at;

    if (talk_window == -2)
        return;
    pages_talk();
    answers_clear();
    row = 8;
    column = 0x41;
    right = column + 0xbe;
    rect_fill(0, 0, 0x80, 0x108, 0xfe);
    lines = text_lines(text, 0xbe, 0xeb, 5);
    if (lines <= 5) {
        seed = talk_window_draw(0, 0, height = 9, 0x21, 1);
    } else {
        seed = talk_window_draw(0, 0, height = ((lines - 5) * 10 + 5) / 8 + 9, 0x21, 1);
    }
    row += (height - 2 << 3) - lines * 10 >> 1;
    sprite_draw_mirrored(10, 12, talk_looks, 0);
    text_place_set(row, column);
    p = text;
    while (*p) {
        p = text_word(p, word, 0x32, &start, &marked, 1);
        if (!word[0])
            break;
        quote_close(word);
        width = text_width(word, 1);
        if (column + width + blank_length > right) {
            row += 10;
            if (row >= 0x3c)
                column = 0x14;
            else
                column = 0x41;
            text_place_set(row, column);
        }
        if (marked) {
            lines = text_row_get() + 8;
            n = text_column_get();
            at = word;
            while (!isalnum(*at)) {
                n += letter_width(*at, 1);
                width -= letter_width(*at, 1);
                at++;
            }
            answer_add(at - word + start, text_row_get() + 8, text_column_get() + 0x18, width);
            at += strlen(at) - 1;
            while (!isalnum(*at)) {
                width -= letter_width(*at, 1);
                at--;
            }
            noise_row(lines, n, width - 1, 0x37, seed + lines + n - 0x20);
        }
        text_draw(word, 1);
        letter_draw(' ', 1);
        column = text_column_get();
    }
    picture = sprite_grab(0, 0, height << 3, 0x108, 0xfe);
    zoom_show(picture, face_reply, 0);
    pointer_release_wait();
    print_text(text);
    print_text(0);
    talk_window = -1;
    n = talk_key(1);
    zoom_show(picture, face_reply, 1);
    sprites_free(picture);
    if (n >= 0x13b && answers_possible + 0x13b > n)
        talk_window = n - 0x13b;
    else if (n == 0x1b)
        talk_window = -2;
    else if (n >= 'A' && n <= 'Z')
        talk_window = answer_by_letter(n);
}

/* CODE.2 0050:8fcd */
void player_says(char *text, int looks)
{
    int row_there;
    int column_there;
    char *p;
    int row;
    int right;
    int width;
    char word[0x32];
    void far *picture;
    register int column;

    talk_window = -1;
    pages_talk();
    row = 12;
    column = 14;
    right = column + 0xb4;
    width = text_lines(text, 0xb4, 0xb4, 5);
    row += 0x19 - width * 5;
    rect_fill(0, 0, 0x48, 0xf8, 0xfe);
    talk_window_draw(0, 0, 9, 0x1f, 1);
    sprite_draw_mirrored(10, 0xbc, looks % 1000, looks >= 1000 ? 1 : 0);
    text_place_set(row, column);
    p = text;
    while (*p) {
        p = text_word(p, word, 0x32, 0, 0, 0);
        if (!word[0])
            break;
        quote_close(word);
        width = text_width(word, 1);
        if (column + width + blank_length > right) {
            row += 10;
            column = 14;
            text_place_set(row, column);
        }
        text_draw(word, 1);
        letter_draw(' ', 1);
        column = text_column_get();
    }
    if (looks == 0 || looks % 1000 >= 0x3b) {
        zoom_show(picture = sprite_grab(0, 0, 0x48, 0xf8, 0xfe), face_player, 0);
    } else {
        creature_place_get(looks % 1000, &row_there, &column_there);
        zoom_find(zoom_person, row_there - scroll_row + 8, column_there + 0x10 - scroll_x, 0x30, 0x28, 0x24, 0x7c);
        zoom_show(picture = sprite_grab(0, 0, 0x48, 0xf8, 0xfe), zoom_person, 0);
    }
    pointer_release_wait();
    print_text(text);
    print_text(0);
    if (talk_key(0) == 0x1b)
        talk_window = -2;
    if (looks == 0 || looks % 1000 >= 0x3b)
        zoom_show(picture, face_player, 1);
    else
        zoom_show(picture, zoom_person, 1);
    sprites_free(picture);
    page_top_copy(1, 3);
}

/* CODE.2 0050:9242 */
void frame_draw(int row, int column, int height, int width, int color, int with_pointer, int seed)
{
    register int n;

    if (color == 6) {
        n = seed;
        n += row;
        n += column;
        n += -0x7c;
        noise_row(row, column + 1, width - 2, 0x10, n + 1);
        noise_row(row + height - 1, column + 1, width - 2, 0x10, n + height);
        noise_column(row + 1, column, height - 2, 0x10, n + 1);
        noise_row(row + 1, column + 1, 1, 0x10, n + 2);
        noise_row(row + height - 2, column + 1, 1, 0x10, n + height - 1);
        noise_column(row + 1, column + width - 1, height - 2, 0x10, n + width);
        noise_row(row + 1, column + width - 2, 1, 0x10, n + width - 1);
        noise_row(row + height - 2, column + width - 2, 1, 0x10, n + height + width - 4);
    } else {
        row_fill(row, column + 1, width - 2, color);
        row_fill(row + height - 1, column + 1, width - 2, color);
        column_fill(row + 1, column, height - 2, color);
        column_fill(row + 1, column + width - 1, height - 2, color);
        pixel_set(row + 1, column + 1, color);
        pixel_set(row + height - 2, column + 1, color);
        pixel_set(row + 1, column + width - 2, color);
        pixel_set(row + height - 2, column + width - 2, color);
    }
    if (with_pointer)
        mouse_move(row + 9, column);
}

/* CODE.2 0050:9468 */
void window_noise_draw(int row, int column, int height, int width, int seed)
{
    window_draw(row, column, height, width, 0x10, seed + row + column - 0x7c);
}

/* CODE.2 0050:9491 */
void cursor_draw(int color, int seed)
{
    int row;
    int column;

    row = text_row_get();
    row++;
    column = text_column_get();
    column++;
    if (color == 6)
        window_noise_draw(row, column, 7, 8, seed);
    else
        rect_fill(row, column, 7, 3, color);
}

/* CODE.2 0050:94db */
void cursor_blink(int what)
{
    int i;

    switch (what) {
    case 0:
        cursor_brightness = palette_game + 1 + 0xff * 3;
        palette_fill(cursor_brightness, 0, 0, 0, 0, 1);
        palette_set(0xff, 1, cursor_brightness);
        cursor_blink_wait = 0x1f;
        cursor_blink_direction = 2;
        break;
    case 1:
        for (i = 2; i < 3; i++)
            cursor_brightness[i] += cursor_blink_direction;
        palette_set(0xff, 1, cursor_brightness);
        if (--cursor_blink_wait == 0) {
            cursor_blink_wait = 15;
            cursor_blink_direction = -cursor_blink_direction;
        }
        break;
    }
}

/* CODE.2 0050:956d */
char *talk_ask(int *list, int how)
{
    int i;
    int result;
    int key;
    int column;
    int row;
    int over;
    int widths[11];
    int used;
    int space;
    int seed;
    int bye;
    char *word;
    int length;
    int height;
    void far *picture;
    register int n;
    register int count;

    space = how ? 0x30 : 0;
    used = 0;
    bye = 0;
    if (talk_window >= 0 && (result = word_find(answer_table[talk_window].text)) >= 0)
        return answer_table[talk_window].text;
    if (talk_window == -2)
        return 0;
    cursor_blink(0);
    memset(typed, 0, 0x28);
    length = 0;
    for (count = 0, i = count; i < 10; i++)
        if (list[i] != -1)
            count++;
    pages_talk();
    rect_fill(0, 0, 0x80, 0xb8, 0xfe);
    if (count <= 3) {
        seed = talk_window_draw(0, 0, height = 9, 0x17, 1);
    } else {
        seed = talk_window_draw(0, 0, height = (count - 3) * 10 / 8 + 10, 0x17, 1);
    }
    sprite_draw_mirrored(10, 0x7d, 0, 0);
    column = 0x10;
    row = 0x11;
    for (count = 0, i = count; i < 10; i++)
        if (list[i] != -1) {
            text_place_set(count * 10 + row, column);
            word = word_get(list[i]);
            text_draw(word, 1);
            widths[count] = text_width(word, 1) + 2;
            count++;
        }
    if (!count) {
        text_place_set(row, column);
        word = "Bye";
        text_draw(word, 1);
        widths[count] = text_width(word, 1) + 2;
        count++;
        bye = 1;
    }
    widths[count] = space + 0x6c;
    zoom_show(picture = sprite_grab(0, 0, height << 3, 0xb8, 0xfe), zoom_input, 0);
    row += 10;
    column += 0x6a;
    n = 0;
    column--;
    over = 1;
    pages_back();
    page_draw_set(1);
    text_place_set(count * 10 + row, column + 2);
    frame_draw(n * 10 + row - 1, column, 11, widths[n], 0xff, 0, seed);
    cursor_draw(0xff, seed);
    pointer_release_wait();
    pointer_keep_in_view(0);
    result = 0;
    for (;;) {
        key = 0;
        pointer_follow();
        if (key_pressed())
            key = key_wait();
        else if (pointer_switched_on) {
            if (pointer_is_in(row, (count + 1) * 10 + row, column, 0x140)) {
                key = (pointer_at_row - row) / 10;
                if (widths[key] + column >= pointer_at_column) {
                    over = 1;
                    if (key != n) {
                        pointer_free();
                        frame_draw(n * 10 + row - 1, column, 11, widths[n], 6, 0, seed);
                        n = key;
                        frame_draw(n * 10 + row - 1, column, 11, widths[n], 0xff, 0, seed);
                        pointer_keep_in_view(0);
                    }
                } else
                    over = 0;
                key = 0;
            } else
                over = 0;
            if (pointer_buttons_held) {
                if (pointer_buttons_held & 1 && over && (n < count || typed[0]))
                    key = 13;
                else if (pointer_buttons_held & 2 && quit_is_free)
                    key = 0x1b;
            }
        }
        if (key) {
            pointer_free();
            if (key == 0x1b && quit_is_free) {
                result = -1;
                break;
            }
            if (key == 13) {
                if (n < count) {
                    result = n;
                    break;
                }
                if (!how && !stricmp(typed, "bye")) {
                    result = -1;
                    break;
                }
                if ((result = word_find(typed)) >= 0 || how) {
                    result = n;
                    break;
                }
                cursor_draw(6, seed);
                text_place_set(count * 10 + row, column + 2);
                window_noise_draw(text_row_get(), text_column_get(), 9, 0x60, seed);
                cursor_draw(0xff, seed);
                length = 0;
                memset(typed, 0, 20);
            } else if (key == 0x148 && n > 0) {
                frame_draw(n * 10 + row - 1, column, 11, widths[n], 6, 0, seed);
                n--;
                frame_draw(n * 10 + row - 1, column, 11, widths[n], 0xff, over, seed);
            } else if (key == 0x150 && n < count) {
                frame_draw(n * 10 + row - 1, column, 11, widths[n], 6, 0, seed);
                n++;
                frame_draw(n * 10 + row - 1, column, 11, widths[n], 0xff, over, seed);
            } else if (length < 0x27 && key >= 0x20 && key <= 0x7e && text_column_get() + letter_width(key, 1) - column < 0x60 - used + space) {
                if (n != count) {
                    frame_draw(n * 10 + row - 1, column, 11, widths[n], 6, 0, seed);
                    n = count;
                    frame_draw(n * 10 + row - 1, column, 11, widths[n], 0xff, over, seed);
                }
                if (isalpha(key) && !key_shift_state(3))
                    key = tolower(key);
                cursor_draw(6, seed);
                typed[length] = key;
                letter_draw(key, 1);
                length++;
                cursor_draw(0xff, seed);
            } else if (length > 0 && key == 8) {
                cursor_draw(6, seed);
                length--;
                text_place_set(text_row_get(), text_column_get() - letter_width(typed[length], 1));
                window_noise_draw(text_row_get(), text_column_get(), 9, 10, seed);
                typed[length] = 0;
                cursor_draw(0xff, seed);
            }
            key_last_clear();
            key_repeat();
            pointer_keep_in_view(0);
        }
        cursor_blink(1);
    }
    pointer_release_wait();
    zoom_show(picture, zoom_input, 1);
    sprites_free(picture);
    page_draw_set(2);
    page_top_copy(1, 3);
    if (result == count)
        return typed;
    if (!bye && result >= 0) {
        for (count = 0, i = count; i < 10; i++)
            if (list[i] != -1) {
                if (count == result)
                    return word_get(list[i]);
                count++;
            }
    }
    return 0;
}

/* CODE.2 0050:9ce5 */
void talk_data_free(void)
{
    mem_free((u32 far *)talk_written);
    talk_written = 0;
}

/* CODE.2 0050:9d01 */
void talk_data_make(int count)
{
    if (talk_written)
        talk_data_free();
    talk_written = mem_allocate((count - 1) * sizeof(talk_entry_t) + sizeof(talk_data_t));
    talk_written->count = 0;
    talk_written->used = 0;
}

/* CODE.2 0050:9d44 */
void talk_data_add(char *text, int kind, int number)
{
    char far *to;
    talk_entry_t far *entry;
    int size;

    size = strlen(text);
    size++;
    to = &talk_written->text[talk_written->used];
    entry = &talk_written->entries[talk_written->count];
    entry->kind = kind;
    entry->number = number;
    entry->at = talk_written->used;
    talk_written->count++;
    talk_written->used += size;
    far_copy(to, text, size);
}

/* CODE.2 0050:9dcc */
void near talk_panel_draw(void)
{
    page_push(0);
    panel_draw();
    page_pop();
}

/* CODE.2 0050:9de0 */
int files_list(int first, int how)
{
    int count;
    register int n;
    register char *name;

    talk_panel_draw();
    folder_set(folder_saves);
    if (!drive_ready()) {
        strcpy(folder_saves, first_folder);
        folder_set(first_folder);
    }
    file_list_top = first;
    file_list_kind = how;
    talk_data_make(200);
    talk_data_add(text_get(11), 0, 0);
    if (how)
        talk_data_add(text_get(12), 2, 0);
    if (strlen(folder_saves) != 3)
        talk_data_add(text_get(13), 3, 0);
    for (name = file_find("*.*", 0x10); name; name = file_find_next())
        if (*name != '.' && file_found_attribute() & 0x10)
            talk_data_add(name, 1, 0);
    count = talk_written->count;
    if (first)
        talk_data_add(text_get(14), 5, 0);
    n = 100;
    while (n > 0) {
        n = save_free_find(n - 1);
        if (n >= 0) {
            save_name_get(n, recorded_text);
            talk_data_add(recorded_text, 4, n);
        }
    }
    folder_set(first_folder);
    page_push(0);
    text_place_set(2, 5);
    text_draw("Save DIR ", 1);
    text_draw(folder_saves, 1);
    page_pop();
    if (talk_written->count == count)
        count = 0;
    return count;
}

/* CODE.2 0050:9f86 */
void drives_list(void)
{
    int count;
    char *name = "A:";
    int i;

    talk_data_make(200);
    count = drive_count();
    for (i = 0, *name = 'A'; i < count; i++, ++*name)
        talk_data_add(name, 6, 0);
}

/* CODE.2 0050:9fc6 */
void talk_record_get(talk_entry_t far *entry)
{
    char far *from = &talk_written->text[entry->at];

    far_copy(recorded_text, from, 0x32);
}

/* CODE.2 0050:9ff8 */
int save_find(char *name)
{
    char copy[0x32];
    talk_entry_t far *entry;
    char far *text;
    int i;

    for (i = 0; talk_written->count > i; i++) {
        entry = &talk_written->entries[i];
        if (entry->kind == 4) {
            text = &talk_written->text[entry->at];
            far_copy(copy, text, 0x32);
            if (!strcmp(name, copy))
                return entry->number + 1;
        }
    }
    return 0;
}

/* CODE.2 0050:a077 */
int files_draw(int title, int first, int seed)
{
    talk_entry_t far *entry;
    register int i;
    register int row;

    window_draw(12, 0x10, 0x68, 0x120, 0x10, seed);
    text_draw_middle(14, 0, 0x140, text_get(title), 1);
    if (first)
        sprite_draw_id(1, 13, 0x10c, 2);
    for (i = 0, row = 0x1e; i < 7 && talk_written->count > i + first; row += 12, i++) {
        entry = &talk_written->entries[i + first];
        sprite_draw_id(entry->kind, row, 0x18, 0x15);
        talk_record_get(entry);
        text_place_set(row + 3, 0x2a);
        text_draw(recorded_text, 1);
    }
    if (talk_written->count > i + first)
        sprite_draw_id(5, 13, 0x11e, 2);
    pages_back();
    return i;
}

/* CODE.2 0050:a191 */
void near pascal answer_draw(int line, int a, int b, int c)
{
    frame_draw(line * 12 + 0x1e, 0x28, 13, 0xc8, a, b, c + 0x60);
}

/* CODE.2 0050:a1c3 */
int near pascal file_choose(register int n, int number, register int *chosen)
{
    talk_entry_t far *entry;

    *chosen = number;
    entry = &talk_written->entries[n];
    switch (entry->kind) {
    case 4:
        return entry->number;
    case 5:
        return 1000;
    case 1:
        talk_record_get(entry);
        folder_set(folder_saves);
        folder_set(recorded_text);
        strcpy(folder_saves, folder_get());
        files_list(file_list_top, file_list_kind);
        break;
    case 3:
        folder_set(folder_saves);
        folder_set("..");
        strcpy(folder_saves, folder_get());
        files_list(file_list_top, file_list_kind);
        break;
    case 0:
        drives_list();
        *chosen = 10;
        break;
    case 6:
        drive_set(n);
        if (drive_get() == n && drive_ready()) {
            strcpy(folder_saves, folder_get());
            files_list(file_list_top, file_list_kind);
        } else
            *chosen = 10;
        break;
    }
    return -1;
}

/* CODE.2 0050:a2ab */
int near pascal files_show(int a, int b, int line, int c, int d)
{
    int count;

    page_draw_set(2);
    count = files_draw(a, b, c);
    rect_copy(1, 12, 16, 12, 16, 0x68, 0x120);
    page_draw_set(1);
    if (line >= count) {
        line = count;
        line--;
    }
    answer_draw(line, 0xff, d, c);
    pointer_release_wait();
    return count;
}

/* CODE.2 0050:a31d */
int file_ask(int first, int title, int *number)
{
    int count;
    int result;
    int seed;
    int over;
    int first_title;
    register int line;
    register int key;

    first_title = title;
    pages_talk();
    seed = talk_window_draw(4, 8, 15, 0x26, 1) + 8;
    cursor_blink(0);
    count = files_draw(title, first, seed);
    pointer_release_wait();
    line = 0;
    page_draw_set(1);
    answer_draw(0, 0xff, 0, seed);
    pointer_keep_in_view(0);
    over = 1;
    result = -1;
    for (;;) {
        key = 0;
        pointer_follow();
        if (key_pressed())
            key = key_wait();
        else if (pointer_switched_on) {
            if (pointer_is_in(0x1e, count * 12 + 0x1e, 0x28, 0xf0)) {
                key = (pointer_at_row - 0x1e) / 12;
                over = 1;
                if (key != line) {
                    pointer_free();
                    answer_draw(line, 6, 0, seed);
                    line = key;
                    answer_draw(line, 0xff, 0, seed);
                    pointer_keep_in_view(0);
                }
            } else
                over = 0;
            key = 0;
            if (pointer_buttons_held) {
                if (pointer_buttons_held & 1) {
                    if (pointer_is_in(13, 0x1d, 0x10c, 0x12e)) {
                        if (pointer_at_column >= 0x11e)
                            key = 0x151;
                        else
                            key = 0x149;
                    } else if (over)
                        key = 13;
                } else if (pointer_buttons_held & 2)
                    key = 0x1b;
            }
        }
        if (key) {
            pointer_free();
            if (key == 0x1b)
                break;
            if (key == 0x149 && first) {
                first -= 7;
                if (first < 0)
                    first = 0;
                line = 0;
                count = files_show(title, first, line, seed, over);
            } else if (key == 0x151 && talk_written->count > first + 7) {
                first += 7;
                line = 0;
                count = files_show(title, first, line, seed, over);
            } else if (key == 0x148 && line > 0) {
                answer_draw(line, 6, 0, seed);
                line--;
                answer_draw(line, 0xff, over, seed);
            } else if (key == 0x150 && count - 1 > line) {
                answer_draw(line, 6, 0, seed);
                line++;
                answer_draw(line, 0xff, over, seed);
            } else if (key == 13) {
                over = 0;
                key = file_choose(line + first, first_title, &title);
                if (key >= 0) {
                    *number = key;
                    if (key < 1000)
                        result = 4;
                    else
                        result = 5;
                    break;
                }
                first = 0;
                line = 0;
                if (pointer_switched_on && pointer_is_in(0x1e, 0x72, 0x28, 0xf0))
                    line = (pointer_at_row - 0x1e) / 12;
                count = files_show(title, first, line, seed, over);
                if (line >= count) {
                    line = count;
                    line--;
                }
            }
            key_last_clear();
            key_repeat();
            pointer_keep_in_view(0);
        }
        cursor_blink(1);
    }
    view_draw(2, 0, 0);
    page_top_copy(1, 3);
    talk_panel_draw();
    pointer_release_wait();
    return result;
}

/* CODE.2 0050:a60e */
int name_ask(int title, char *name, int size, int how)
{
    int row;
    int column;
    int result;
    int key;
    register int seed;
    register int length;

    pages_talk();
    cursor_blink(0);
    memset(name, 0, size);
    pages_talk();
    seed = talk_window_draw(0x20, 0x28, 6, 0x1e, 1);
    text_draw_middle(0x2a, 0, 0x140, text_get(title), 1);
    seed = seed + 0x2c;
    column = 0x34;
    row = 0x3a;
    pages_back();
    page_draw_set(1);
    text_place_set(row, column);
    cursor_draw(0xff, seed);
    result = 0;
    length = 0;
    for (;;) {
        if (key_pressed()) {
            key = key_wait();
            if (how && key == 0x1b)
                break;
            if (key == 13) {
                if (how || *name) {
                    result = 1;
                    break;
                }
            } else if (size - 1 > length && key >= 0x20 && key <= 0x7e && text_column_get() + letter_width(key, 1) - column < 0xb4) {
                if (isalpha(key) && !key_shift_state(3))
                    key = tolower(key);
                cursor_draw(6, seed);
                name[length] = key;
                letter_draw(key, 1);
                length++;
                cursor_draw(0xff, seed);
            } else if (length > 0 && key == 8) {
                cursor_draw(6, seed);
                length--;
                text_place_set(text_row_get(), text_column_get() - letter_width(name[length], 1));
                window_noise_draw(text_row_get(), text_column_get(), 9, 10, seed);
                name[length] = 0;
                cursor_draw(0xff, seed);
            }
            key_last_clear();
            key_repeat();
        }
        cursor_blink(1);
    }
    page_draw_set(2);
    page_top_copy(1, 3);
    if (!*name)
        result = 0;
    return result;
}

/* CODE.2 0050:a81f */
void save_delete_ask(void)
{
    int number;
    int count;

    count = files_list(0, 0);
    if (file_ask(count, 6, &number) == 4) {
        save_delete(number);
        talk_show(text_get(script_begin + 14));
    }
    talk_data_free();
}

/* CODE.2 0050:a86c */
void save_rename_ask(void)
{
    int n;
    int number;
    int count;
    int text;

    count = files_list(0, 0);
    if (file_ask(count, 0x4f, &number) == 4) {
        count = name_ask(9, recorded_text, 0x32, 1);
        if (count) {
            text = 5;
            n = save_find(recorded_text);
            if (n > 0) {
                if (n - 1 != number)
                    text = 0x1b;
            } else if (!save_name_set(number, recorded_text))
                text = 6;
            talk_show(text_get(text + script_begin));
        }
    }
}

/* CODE.2 0050:a8fe */
void save_load_ask(void)
{
    int number;
    int count;

    load_from_talk = 0;
    count = files_list(0, 0);
    if (file_ask(count, 7, &number) == 4) {
        if (!game_load(number))
            talk_show(text_get(script_begin + 13));
        else
            split_height = split_most;
        talk_must_stop = 1;
        time_run();
        load_from_talk = 1;
    }
    talk_data_free();
}

/* CODE.2 0050:a96d */
void save_make_ask(void)
{
    int free;
    int number;
    int text;
    int done;

    if ((free = save_free_find(99) + 1) == 100)
        text = 15;
    else {
        done = files_list(1, text = 0);
        done = file_ask(done, 8, &number);
        if (done == 4) {
            save_name_get(number, recorded_text);
            save_delete(number);
            done = 1;
        } else if (done == 5) {
            done = name_ask(9, recorded_text, 0x32, 1);
            if (done && save_find(recorded_text)) {
                done = 0;
                text = 0x1b;
            }
        } else
            done = 0;
        if (done) {
            done = game_save(free, recorded_text);
            if (!done)
                text = 0x1a;
            else
                text = 12;
        }
    }
    if (text)
        talk_show(text_get(text + script_begin));
    message_add(0);
    talk_data_free();
}

/* CODE.2 0050:aa54 */
u16 *script_load(int n)
{
    char head[0x14];
    int size;
    char *script;
    register int file;
    u32 at;

    file = file_open("interact.");
    file_seek((n + 1) << 2, 0, file);
    file_read(&at, 4, file);
    file_seek(at, 0, file);
    file_read(head, 0x14, file);
    file_read(&size, 2, file);
    script = malloc(size + 0x15);
    memcpy(script, head, 0x14);
    file_read(script + 0x14, size, file);
    file_close(file);
    return (u16 *)script;
}

/* CODE.2 0050:ab05 */
u16 *script_next(u16 *p)
{
    if (*p == 0xfffe)
        p++;
    while (*p != 0xfffe && *p != 0xffff)
        p++;
    if (*p == 0xffff)
        return 0;
    return p;
}

/* CODE.2 0050:ab2b */
u16 *script_after(u16 *p)
{
    while (*p != 0xfffd)
        p++;
    return p + 1;
}

/* CODE.2 0050:ab42 */
void list_remove(int value, int *list)
{
    int i;

    for (i = 0; i < 10; i++)
        if (list[i] == value)
            list[i] = -1;
}

/* CODE.2 0050:ab6c */
void list_clear(int *list)
{
    memset(list, 0xff, 20);
}

/* CODE.2 0050:ab83 */
void list_add(int value, int *list, int *count)
{
    int i;

    list_remove(value, list);
    for (i = 0; i < 10; i++)
        if (list[i] == -1) {
            list[i] = value;
            return;
        }
    if (*count < 10) {
        list[*count] = value;
        ++*count;
    } else
        fatal("Too many keywords added!");
}

/* CODE.2 0050:abd9 */
u16 *script_find(u16 *script, int met, int start, char *word, int *list, int skip, char *first)
{
    u16 *p;
    int n;
    char line[0x1e];
    register u16 *at;
    register char *text;

    strcpy(line, "Q: *");
    n = 4;
    text = word;
    for (;;) {
        if (n == 0x1d || *text == ' ' || ispunct(*text) || !*text) {
            line[n] = 0;
            n = -1;
            if (word) {
                n = word_find(word);
                if (n == -1) {
                none:
                    talk_window = -1;
                nothing:
                    return 0;
                }
            }
            break;
        }
        line[n] = *text;
        n++;
        text++;
    }
    at = script + 10;
    for (; skip && at; skip--)
        at = script_next(at);
    while (at) {
        at++;
        switch (*at) {
        case 4:
            if (met)
                break;
        case 5:
            if (start)
                return script_after(at);
            break;
        case 6:
            p = at + 1;
            for (at++; *at != 0xfffc; at++) {
                if (*at == n) {
                    if (*first == 1) {
                        print_text(line);
                        *first = 0;
                    }
                    for (; *p != 0xfffc; p++)
                        list_remove(*p, list);
                    text = text_get(-n - 2);
                    if (*text)
                        player_says(text, 0);
                    return script_after(at);
                }
            }
            break;
        case 7:
            goto nothing;
        case 8:
            for (at++; *at != 0xfffc; at++)
                if (!inventory_count(*at))
                    break;
            if (*at == 0xfffc)
                return script_after(at);
            break;
        case 9:
            if (game.story[at[1]] > at[2])
                return script_after(at);
            break;
        case 10:
            if (game.story[at[1]] == at[2])
                return script_after(at);
            break;
        case 11:
            if (game.story[at[1]] < at[2])
                return script_after(at);
            break;
        case 12:
            if (game.people[at[1]].flags & 2)
                return script_after(at);
            break;
        case 13:
            if (player.health >= player.health_most)
                return script_after(at);
            break;
        case 14:
            if (inventory_count(at[1]) < at[2])
                return script_after(at);
            break;
        case 15:
            if (inventory_count(at[1]) == at[2])
                return script_after(at);
            break;
        case 16:
            if (inventory_count(at[1]) >= at[2])
                return script_after(at);
            break;
        case 17:
            if (object_in_slot(at[1]) == -1)
                return script_after(at);
            break;
        case 18:
            if (object_kind(object_in_slot(at[1])) == at[2])
                return script_after(at);
            break;
        case 19:
            return script_after(at);
        }
        at = script_next(at);
    }
    goto none;
}

/* CODE.2 0050:ae22 */
void near room_redraw_both(void)
{
    room_draw_all();
    room_draw(1, 0);
    page_push(2);
    rect_copy(3, 0, 0, 0, 0, 0x80, 0x140);
    page_pop();
}

/* CODE.2 0050:ae5f */
void player_receives(int object)
{
    if (!inventory_add(object)) {
        object_drop(object, game.room, game.creatures[0].row + 0x16, game.creatures[0].column + 12);
        room_redraw_both();
    }
}

/* CODE.2 0050:ae92 */
int script_run(u16 *script, int *list)
{
    char word[0x26];
    int kept;
    int count;
    int done;
    register u16 *at;
    register int object;

    at = script;
    count = 0;
    if (at) {
        done = 0;
        for (; *at != 0xfffc && !talk_must_stop && talk_window != -2 && !done; at++) {
            switch (*at) {
            case 0x14:
                at++;
                talk_show(text_get(*at + script_begin));
                break;
            case 0x15:
                at++;
                list_add(*at, list, &count);
                break;
            case 0x16:
                at++;
                inventory_use_up(*at);
                break;
            case 0x17:
                talk_must_stop = 1;
                break;
            case 0x18:
                game.story[at[1]] = at[2];
                at += 2;
                break;
            case 0x19:
                at++;
                game.story[*at]++;
                break;
            case 0x1a:
                at++;
                player_receives(object_make(*at));
                break;
            case 0x1b:
                creature_remove(talk_creature);
                break;
            case 0x1c:
                player.ailments &= ~1;
                player_health_change(3000, 0, 0, 0, 0);
                break;
            case 0x1d:
                list_clear(list);
                break;
            case 0x1e:
                at++;
                if (*at)
                    printer_open();
                else
                    printer_close();
                break;
            case 0x1f:
                at++;
                if (*at == 15) {
                    room_draw_all();
                    kept = game.creature_count;
                    game.creature_count = 1;
                    room_draw(2, 0);
                    movie_play(0, 1, 2, 0x1b - scroll_row, 0x6d - scroll_x, 15);
                    game.story[SOULS_FREE] = 1;
                    game.creature_count = kept;
                    room_redraw_both();
                } else if (*at == 4) {
                    room_draw_all();
                    room_draw(2, 0);
                    movie_play(0, 1, 2, 0x7fff, 0x7fff, 4);
                    room_redraw_both();
                } else if (*at == 14) {
                    room_draw_all();
                    room_draw(2, 0);
                    movie_play(0, 1, 2, 0 - scroll_row, 0xe9 - scroll_x, 14);
                    room_redraw_both();
                } else
                    movie_play(1, 1, 2, 0x7fff, 0x7fff, *at);
                if (*at == 0x16) {
                    time_run();
                    room_load(9, 1);
                    player_enter(0);
                } else if (*at == 0x18) {
                    time_run();
                    room_load(0xb4, 1);
                    creature_make(0x43, 0x50, 0xf8);
                    player_enter(1);
                } else {
                    page_top_copy(2, 3);
                    page_top_copy(1, 3);
                }
                if (*at == 0x12)
                    game_lost();
                break;
            case 0x20:
                game.people[talk_creature->id].flags &= ~8;
                break;
            case 0x23:
                game_leave(1);
                break;
            case 0x24:
                quit_ask();
                break;
            case 0x25:
                save_make_ask();
                break;
            case 0x26:
                save_load_ask();
                break;
            case 0x27:
                save_delete_ask();
                break;
            case 0x28:
                at++;
                talk_creature->pose = *at;
                talk_creature->direction = *at;
                game.people[talk_creature->id].row = *at;
                room_redraw_both();
                break;
            case 0x37:
                at++;
                talk_creature->stride = *at + 100;
                game.people[talk_creature->id].poses = *at + 100;
                break;
            case 0x38:
                at++;
                talk_creature->delay = *at;
                game.people[talk_creature->id].delay = *at;
                break;
            case 0x29:
                player_says(text_get(at[2] + script_begin), at[1]);
                at += 2;
                break;
            case 0x2a:
                return at[1];
            case 0x2b:
                at++;
                object = object_make(*at++);
                while (*at != 0xfffb) {
                    object_put_inside(object, object_make(*at));
                    at++;
                }
                player_receives(object);
                break;
            case 0x21:
            case 0x2d:
                at++;
                break;
            case 0x2e:
                at++;
                person_there->looks = talk_looks = *at;
                break;
            case 0x2f:
                leave_ask();
                break;
            case 0x30:
                save_rename_ask();
                break;
            case 0x31:
                name_ask(0x6c, player.name, 0x1e, 0);
                break;
            case 0x32:
                name_ask(0x6d, word, 0x28, 1);
                if (word[0]) {
                    strcpy(print_name, word);
                    strupr(print_name);
                }
                break;
            case 0x33:
                inventory_redraw(-3);
                break;
            case 0x35:
                quit_is_free = 0;
                break;
            case 0x34:
                quit_is_free = 1;
                break;
            case 0x36:
                at++;
                panel_add(*at);
                break;
            case 0x39:
                time_run();
                game.rooms_seen[game.room] = 0;
                creature_make(at[1], at[2], at[3]);
                game.rooms_seen[game.room] = 1;
                room_redraw_both();
                at += 3;
                break;
            case 0x3a:
                at++;
                scene_show(*at);
                break;
            case 0x3b:
                object_drop(object_make(at[1]), at[2], at[3], at[4]);
                if (at[2] == game.room)
                    room_draw_all();
                at += 4;
                break;
            }
        }
    }
    return -1;
}

/* CODE.2 0050:b37a */
void script_answer(u16 *script, int met, int start, char *said, int *list)
{
    u16 *place;
    char word[0x29];
    char first;
    char *text;
    int result;

    if (said) {
        strncpy(word, said, 0x28);
        word[0x28] = 0;
        text = word;
    } else
        text = 0;
    result = 0;
    first = 1;
    while (result != -1) {
        place = script_find(script, met, start, text, list, result, &first);
        result = script_run(place, list);
    }
}

/* CODE.2 0050:b3e1 */
void script_play(int n, int met)
{
    int list[10];
    char *said;
    u16 *script;

    print_text("--------------------");
    list_clear(list);
    script = script_load(n);
    script_answer(script, met, 1, 0, list);
    while (!talk_must_stop) {
        if (!(said = talk_ask(list, 0)))
            break;
        script_answer(script, met, 0, said, list);
    }
    free(script);
}

/* CODE.2 0050:b457 */
void person_talk(int id)
{
    if (id >= 0 && id < 130) {
        person_there = &game.people[id];
        talk_looks = person_there->looks;
        script_play(person_there->script, person_there->flags & 1);
        person_there->flags |= 1;
    }
}

/* CODE.2 0050:b49a */
void talk(int id, creature_t *creature)
{
    int song;

    song = 0;
    if (id == 0x13) {
        song = 1;
        music_fade_out();
        song_play(0x10, -1);
    }
    talk_creature = creature;
    talk_must_stop = 0;
    talk_window = -1;
    player_is_alone = id <= 1;
    talk_open();
    split_height = talk_begin();
    person_talk(id);
    talk_close();
    talk_end(split_height);
    player_is_alone = 0;
    game.story[GAME_OPTIONS] = 0;
    if (song) {
        music_fade_out();
        music_change_room();
    }
}

/* CODE.2 0050:b515 */
void message_wait(int id, creature_t *creature)
{
    int moved = 0;

    if (!pointer_is_shown()) {
        moved = 1;
        pointer_moved(0, 2);
    }
    talk(id, creature);
    if (moved)
        pointer_hide();
}
