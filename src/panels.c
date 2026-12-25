/* options: -mm -O -Z -zCGAME_TEXT */
/* The panel below the picture, and using objects. */
#include <stdlib.h>
#include <string.h>
#include "engine.h"
#include "game.h"

u8 map_kept; /* 8d6a */

/* The characters that stand for the parts of the map on paper. */
u8 print_tiles[41] = {
    0xda, 0xc4, 0xbf, 0xb3, 0xc0, 0xd9, 0xc2, 0xc3, 0xb4, 0xc1, 0xc5, 0xc4, 0xc4, 0xb3, 0xb3, 0, 0xd8, 0xd7,
    0xd8, 0xd7, 0xd8, 0xd7, 0, 0xf8, 0xf8, 0xa9, 0xaa, '.', '.', '.', '.', 'P', 'P', 'D', 'X', 'R', 't', 'v',
    0xdf, '.', 'S'
};
u8 prophecy_sounds[23] = {
    0, 0, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 0, 48, 49, 50
};
u8 prophecy_waits[23] = {
    2, 6, 2, 6, 2, 6, 2, 6, 2, 6, 2, 6, 2, 6, 2, 6, 2, 6, 6, 6, 2, 2, 6
};

/* CODE.2 0050:b54d */
void map_tile_hide(void)
{
    u8 *tile;

    map_kept = 0;
    if ((game.room == 0x41 || game.room == 0xb9) && !game.story[SOULS_FREE]) {
        tile = &game.map[11][23];
        map_kept = *tile;
        *tile = 1;
    }
}

/* CODE.2 0050:b575 */
void map_tile_show(void)
{
    if (map_kept) {
        game.map[11][23] = map_kept;
        map_kept = 0;
    }
}

/* CODE.2 0050:b588 */
char *room_name(void)
{
    int number = game.room;

    if (number == 0x41)
        number = 0xb9;
    return text_get(number + 13);
}

/* CODE.2 0050:b5a6 */
void near map_print(void)
{
    int column;
    u8 *flags;
    u8 tile;
    char *line = "\r\n";
    char space = ' ';
    char dot = 0xfa;
    char *name;
    register int row;
    register u8 *at;

    pointer_hide();
    sprite_draw_id(0, 0x156, 0xbe, 0x32);
    if (printer_ready()) {
        map_tile_hide();
        name = room_name();
        file_write(name, strlen(name), 4);
        file_write(line, 2, 4);
        for (row = 0; game.map_rows > row; row++) {
            for (column = 0, at = &game.map[row][0], flags = &game.map_flags[row][0]; game.map_columns > column; column++, at++, flags++) {
                if (*flags & 0x80) {
                    tile = *at;
                    if (tile >= 0x32 && tile <= 0x4f) {
                        if (tile % 10 < 5)
                            tile = 1;
                        else
                            tile = 3;
                    }
                    if (tile <= 0x15)
                        file_write(&print_tiles[tile], 1, 4);
                    else if (*at >= 0x1b && *at <= 0x1e)
                        file_write(&dot, 1, 4);
                    else
                        file_write(&space, 1, 4);
                } else
                    file_write(&space, 1, 4);
            }
            file_write(line, 2, 4);
        }
        file_write(line, 2, 4);
        map_tile_show();
    } else
        printer_message();
    sprite_draw_id(0, 0x156, 0xbe, 0x31);
    pointer_moved(0, -1);
}

/* CODE.2 0050:b745 */
void near map_inside_draw(void)
{
    int i;
    int row;
    int column;
    u8 *flags;
    u8 tile;
    register int n;
    register u8 *at;

    map_tile_hide();
    n = game.room;
    if (n == 0x41)
        n = 0xb9;
    sprite_draw_id(0, 5, 0x49, n - 0x8a);
    for (n = 0; game.map_rows > n; n++) {
        row = (n << 1) + 0x28;
        column = 0xa3 - (n << 1);
        for (i = 0, at = &game.map[n][0], flags = &game.map_flags[n][0]; game.map_columns > i; i++, at++, flags++, row += 2, column += 2)
            if (*flags & 0x80) {
                if (*at <= 0x15)
                    sprite_draw_id(*at + 4, row, column, 0x2a);
                else if (*at >= 0x32 && *at <= 0x4f) {
                    if (*at % 10 < 5)
                        tile = 1;
                    else
                        tile = 3;
                    sprite_draw_id(tile + 4, row, column, 0x2a);
                } else if (*at >= 0x1b && *at <= 0x1e)
                    sprite_draw_id(0x1a, row, column, 0x2a);
            }
    }
    if (game.room == 0x41) {
        row = 14;
        column = 0x17;
    } else {
        row = game.creatures[0].row;
        column = game.creatures[0].column;
        map_point(&row, &column);
    }
    n = row;
    n <<= 1;
    n += column << 1;
    n += 0x24;
    i = 0xa2 - (row << 1) + (column << 1);
    sprite_draw_id(0, n, i, 0x2a);
    sprite_draw_id(1, n + 4, i, 0x2a);
    sprite_draw_id(2, n + 8, i, 0x2a);
    sprite_draw_id(3, n + 12, i, 0x2a);
    map_tile_show();
}

/* CODE.2 0050:b91e */
void near map_inside_show(void)
{
    register int key;

    video_start(3);
    message_look_set(message_font, 0, 0xcf);
    text_size = 0x10;
    palette_load(palette_game + 1, 0, 0x60, "COLORS.", 0x100);
    sprites_draw_id(0, 0, 0x28);
    sprites_draw_id(200, 0, 0x29);
    sprite_draw_id(0, 0x156, 0xbe, 0x31);
    map_inside_draw();
    palette_fade_in(palette_game, 0, 0xff, 0, 0, 0);
    mouse_rows_limit(0, 0x18f);
    mouse_move(200, 0xa0);
    pointer_moved(0, -1);
    for (;;) {
        pointer_follow();
        if (key_pressed()) {
            key = key_wait();
            if (key != 0x13b)
                break;
            map_print();
        }
        if (pointer_buttons_held & 1) {
            if (pointer_at_row >= 0x156 && pointer_at_row < 0x17e && pointer_at_column >= 0xbe && pointer_at_column < 0x10e)
                map_print();
        } else if (pointer_buttons_held & 2)
            break;
    }
    pointer_hide();
    pointer_to_middle();
    palette_fade_out(palette_game, 0, 0xff, 0, 0, 0);
    mouse_rows_limit(0, 199);
}

/* CODE.2 0050:ba5e */
void panel_add(u8 bit)
{
    game.panel_bits |= 1L << bit;
}

/* CODE.2 0050:ba7f */
void near pascal panel_picture_draw(int n)
{
    sprites_draw_id(panel_positions[n].row, panel_positions[n].column, first_numbers.panel_row + n + 2);
}

/* CODE.2 0050:baaf */
void near pascal strip_restore(strip_t *strip)
{
    if (strip->row != -1) {
        rect_put(strip->memory, strip->row, 0, 0x12, 0x140);
        strip->row = -1;
    }
}

/* CODE.2 0050:badc */
void near pascal panel_name_draw(strip_t *strip, int n, int move)
{
    char *name;
    sprites_t far *picture;
    register int row;
    register int column;

    picture = resource_get(first_numbers.panel_row + n + 1 + 1);
    name = text_get(n + 0x30);
    row = panel_positions[n].row - 0x12;
    column = panel_positions[n].column + (picture->width << 3) / 2 - text_width(name, 0) / 2;
    if (move)
        mouse_move(panel_positions[n].row, panel_positions[n].column + (picture->width << 3) / 2);
    if (column < 0x20)
        column = 0x20;
    strip->row = row;
    rect_get(strip->memory, row, 0, 0x12, 0x140);
    text_place_set(row, column);
    text_draw(name, 0);
}

/* CODE.2 0050:bbd3 */
int picture_rows(sprites_t far *picture)
{
    if (picture->height == 1)
        return picture->count;
    return picture->height;
}

/* CODE.2 0050:bbf1 */
void near pascal panel_point(strip_t *strip, u8 *now)
{
    int i;
    sprites_t far *picture;
    register int row;
    register int column;

    for (i = 0; count_of_panels > i; i++)
        if (game.panel_bits & 1L << i) {
            row = panel_positions[i].row;
            column = panel_positions[i].column;
            if (pointer_at_row >= row && pointer_at_column >= column) {
                picture = resource_get(first_numbers.panel_row + i + 1 + 1);
                if (picture_rows(picture) + row > pointer_at_row && (picture->width << 3) + column > pointer_at_column) {
                    if (*now != i) {
                        pointer_hide();
                        if (*now != 0xff)
                            strip_restore(strip);
                        panel_name_draw(strip, *now = i, 0);
                        pointer_moved(0, -1);
                    }
                    return;
                }
            }
        }
    if (*now != 0xff) {
        *now = 0xff;
        pointer_hide();
        strip_restore(strip);
        pointer_moved(0, -1);
    }
}

/* CODE.2 0050:bcf1 */
int near pascal panel_above(int from)
{
    int i;
    int distance;
    int best;
    int found;

    found = -1;
    best = 0x140;
    for (i = 0; count_of_panels > i; i++)
        if (game.panel_bits & 1L << i && from != i && panel_positions[i].row < panel_positions[from].row) {
            distance = abs(panel_positions[i].row - panel_positions[from].row);
            if (distance < best) {
                found = i;
                best = distance;
            }
        }
    if (found == -1)
        found = from;
    return found;
}

/* CODE.2 0050:bd86 */
int near pascal panel_below(int from)
{
    int i;
    int distance;
    int best;
    int found;

    found = -1;
    best = 0x140;
    for (i = 0; count_of_panels > i; i++)
        if (game.panel_bits & 1L << i && from != i && panel_positions[i].row > panel_positions[from].row) {
            distance = abs(panel_positions[i].row - panel_positions[from].row);
            if (distance < best) {
                found = i;
                best = distance;
            }
        }
    if (found == -1)
        found = from;
    return found;
}

/* CODE.2 0050:be1b */
int near pascal panel_left(int from)
{
    int i;
    int distance;
    int best;
    int found;

    found = -1;
    best = 0x140;
    for (i = 0; count_of_panels > i; i++)
        if (game.panel_bits & 1L << i && from != i && panel_positions[i].column < panel_positions[from].column) {
            distance = abs(panel_positions[i].column - panel_positions[from].column);
            if (distance < best) {
                found = i;
                best = distance;
            }
        }
    if (found == -1)
        found = from;
    return found;
}

/* CODE.2 0050:beb0 */
int near pascal panel_right(int from)
{
    int i;
    int distance;
    int best;
    int found;

    found = -1;
    best = 0x140;
    for (i = 0; count_of_panels > i; i++)
        if (game.panel_bits & 1L << i && from != i && panel_positions[i].column > panel_positions[from].column) {
            distance = abs(panel_positions[i].column - panel_positions[from].column);
            if (distance < best) {
                found = i;
                best = distance;
            }
        }
    if (found == -1)
        found = from;
    return found;
}

/* CODE.2 0050:bf45 */
void near map_outside_show(void)
{
    int key;
    u8 now;
    u8 moved;
    strip_t strip;

    strip.memory = malloc(0x1680);
    strip.row = -1;
    video_start(3);
    message_look_set(message_font, 0, 0xcf);
    text_size = 0x10;
    palette_load(palette_game + 1, 0, 0x10, "COLORS.", 0x100);
    sprites_draw_id(0, 0, first_numbers.panel_row);
    sprites_draw_id(200, 0, first_numbers.panel_row + 1);
    for (key = 0; count_of_panels > key; key++)
        if (game.panel_bits & 1L << key)
            panel_picture_draw(key);
    if (game.things_done & 8)
        panel_picture_draw(9);
    palette_fade_in(palette_game, 0, 0xff, 0, 0, 0);
    mouse_rows_limit(0, 0x18f);
    mouse_move(200, 0xa0);
    pointer_moved(0, -1);
    if (pointer_switched_on)
        now = 0xff;
    else
        panel_name_draw(&strip, now = panel_shown_last, 0);
    for (;;) {
        pointer_follow();
        if (pointer_switched_on)
            panel_point(&strip, &now);
        key = 0;
        moved = 0;
        if (key_pressed())
            key = key_wait();
        else if (pointer_buttons_held & 2)
            key = 0x1b;
        else if (pointer_buttons_held & 1)
            key = 13;
        if (key) {
            key_last_clear();
            key_repeat();
            if (key == 0x1b) {
                now = 0xff;
                break;
            }
            if (key == 13 && now != 0xff)
                break;
            moved = 1;
            switch (key) {
            case 0x148:
                key = panel_above(now);
                break;
            case 0x150:
                key = panel_below(now);
                break;
            case 0x14b:
                key = panel_left(now);
                break;
            case 0x14d:
                key = panel_right(now);
                break;
            default:
                key = now;
                break;
            }
            if (now != key) {
                pointer_hide();
                if (now != 0xff)
                    strip_restore(&strip);
                panel_name_draw(&strip, now = key, moved);
                if (moved)
                    pointer_moved(0, -1);
            }
        }
    }
    pointer_hide();
    if (now != 0xff && order_of_panels[now] != game.room) {
        panel_shown_last = now;
        room_load(order_of_panels[now], 0);
        player_enter(0);
        if (game.room == 8 && !game.story[MUSICIAN_KILLED]) {
            game.story[MUSICIAN_KILLED] = 1;
            game.story[TAVERN_NEWS] = 5;
            object_drop(object_make_full(4, 13, 13, 13, 13, 0x21, -1), 0x36, 0x82, 0xa4);
            object_drop(object_make(0x38), 0x36, 0x55, 0xa4);
        }
    }
    pointer_to_middle();
    palette_fade_out(palette_game, 0, 0xff, 0, 0, 0);
    free(strip.memory);
    mouse_rows_limit(0, 199);
}

/* CODE.2 0050:c27c */
void screen_redraw(void)
{
    split_set(game.split_now);
    draw_page = 1;
    page_draw_set(0);
    inventory_start(0);
    page_draw_set(3);
    draw_page = 2;
    page_show_set(draw_page ^ 3);
    room_redraw();
}

/* CODE.2 0050:c2c1 */
void screen_return(void)
{
    video_start(5);
    message_look_set(message_font, 1, 0x3c);
    text_size = 9;
    palette_load(palette_game + 1, 0, 0, "COLORS.", 0x100);
    screen_redraw();
    palette_fade_in(palette_game, 0, 0xff, 0, 0, 0);
    screen_hook_set(colors_tick);
    pointer_moved(0, -1);
}

/* CODE.2 0050:c335 */
int map_is_allowed(void)
{
    if (game.story[MAP_KNOWN] && game.room != 0x41 && game.room != 9 && game.room != 0x91 && (game.room != 0x7d || game.story[KAIRN_LOSSES] < 3))
        return 1;
    return 0;
}

/* CODE.2 0050:c367 */
void map_show(int always)
{
    if (game.inside || always || map_is_allowed() || game.room == 0x41) {
        pointer_hide();
        screen_hook_set(0);
        palette_fade_out(palette_game, 0, 0xff, 0, 0, 0);
        if (!always && game.inside || game.room == 0x41)
            map_inside_show();
        else
            map_outside_show();
        screen_return();
    }
}

/* CODE.2 0050:c3cf */
int near prophecy_sounds_play(void)
{
    int n;
    int i;

    for (n = 0x50; n <= 0x66; n++) {
        i = n - 0x50;
        if (game.story[i] == 2) {
            sound_play(prophecy_sounds[i]);
            if (!sample_is_playing())
                return 1;
            while (sample_is_playing())
                ;
            ticks_wait(prophecy_waits[i], 0);
        }
    }
    return 0;
}

/* CODE.2 0050:c422 */
void near pascal color_fade_to(int color, int red, int green, int blue)
{
    int same;
    char to[3];
    int i;
    u8 *now;

    now = &palette_game[1] + color * 3;
    to[0] = red;
    to[1] = green;
    to[2] = blue;
    for (;;) {
        for (same = 0, i = 0; i < 3; i++) {
            if (now[i] < to[i])
                now[i]++;
            else if (now[i] > to[i])
                now[i]--;
            else
                same++;
        }
        if (same == 3)
            break;
        palette_set(color, 1, now);
        ticks_wait(1, 0);
    }
}

/* CODE.2 0050:c4a8 */
void near prophecy_page(void)
{
    int bright;
    register int n;
    register int row;

    video_start(3);
    message_look_set(message_font, 0, 0xcf);
    text_size = 0x10;
    palette_load(palette_game + 1, 0, 0x50, "COLORS.", 0x100);
    for (n = 0; n < 400; n++)
        sprite_draw_id(n >> 1, n, 0, 0x11);
    sprites_draw_id(0, 0, 0x1c);
    sprites_draw_id(0x15e, 0, 0x1d);
    sprites_draw_id(0x32, 0, 0x1e);
    sprites_draw_id(0x32, 0x130, 0x1f);
    bright = 0;
    for (row = 0x32, n = 0x50; n <= 0x66; n++, row += 13) {
        text_draw_middle(row, 0, 0x140, text_get(n), game.story[n - 0x50] + 0x17);
        if (game.story[n - 0x50] == 2)
            bright = 1;
    }
    palette_fade_in(palette_game, 0, 0xff, 0, 0, 0);
    if (bright) {
        color_fade_to(0xa0, 0x3f, 0, 0);
        color_fade_to(0xa0, 0x3f, 10, 0);
        if (prophecy_sounds_play())
            ticks_wait(0x36, 3);
        color_fade_to(0xa0, (u8)palette_game[0x1b1], (u8)palette_game[0x1b2], (u8)palette_game[0x1b3]);
    }
    mouse_rows_limit(0, 0x18f);
    mouse_move(200, 0xa0);
    pointer_moved(1, -1);
    for (;;) {
        pointer_follow();
        if (key_pressed()) {
            key_wait();
            break;
        }
        if (pointer_buttons_held) {
            mouse_release_wait();
            break;
        }
    }
    pointer_hide();
    pointer_to_middle();
    palette_fade_out(palette_game, 0, 0xff, 0, 0, 0);
    for (n = 0; n <= 0x16; n++)
        if (game.story[n] == 2)
            game.story[n]--;
}

/* CODE.2 0050:c692 */
void prophecy_show(void)
{
    if (game.story[PROPHECY_KNOWN]) {
        pointer_hide();
        time_stop();
        screen_hook_set(0);
        palette_fade_out(palette_game, 0, 0xff, 0, 0, 0);
        prophecy_page();
        time_skip();
        screen_return();
    }
}
