/* options: -mm -zCINTRO_TEXT */
/* The intro and the story, first part (program CODE.1). */
#include <stdlib.h>
#include <string.h>
#include "engine.h"
#include "intro.h"

int globe_map_column; /* 2824 */
int scene; /* 2826 */
void far *bat_views[4]; /* 2828 */
char line_text[256]; /* 2838 */
void far *intro_image; /* 2938 */
u8 waves_roll; /* 293c */
bat_t bat_places[4]; /* 293d */
void far *figure_table[5]; /* 297d */

char *company_lines[3] = {
#include "0b08.tab" /* 3 x t */
};
char *company_name = "Lord Nikolae";
char *company_word = "1562";
char *story_texts[20] = {
#include "0b12.tab" /* 20 x t */
};
int bat_widths[4] = { 216, 248, 320, 320 };
int bat_heights[4] = { 51, 71, 0, 0 };
int bat_speeds[4] = { 30, 30, 80, 80 };
int box_rest_row = 154;
int box_rest_column = 72;
int box_to_row = 154;
int box_to_column = 72;
int box_row = 154;
int box_column = 72;
int box_speed = 5;
void far *figure_first = 0;
u8 box_on = 0;
int back_column = 0;
int back_row = 0;
int scroll_rows = 0;
int box_front = -1;
int box_back = -1;
int sea_speed = 3;
actor_t actors[3] = {
    { 38, 167, 80, 103, 0, 0, 1, 40 },
    { 30, 193, 70, 77, 0, 0, 0, 40 },
    { 35, 240, 65, 30, 0, 0, 1, 40 }
};
int actors_wait = 10;
place_t hand_places[5] = {
    { 99, 121 },
    { 92, 121 },
    { 82, 121 },
    { 66, 121 },
    { 40, 121 }
};
candle_t candles[10] = {
    { -75, 3, 0 },
    { -60, 26, 2 },
    { -25, 40, 3 },
    { 25, 40, 4 },
    { 60, 26, 6 },
    { 75, 3, 0 },
    { 60, -26, 2 },
    { 25, -40, 3 },
    { -25, -40, 4 },
    { -60, -26, 6 }
};
place_t hand_middles[5] = {
    { 12, 100 },
    { 19, 100 },
    { 29, 100 },
    { 45, 100 },
    { 71, 100 }
};
int hand_sizes[5] = { 14, 22, 34, 52, 82 };
int cloud_wait = 0;
place_t window_clouds[3] = {
    { 140, 280 },
    { 145, 185 },
    { 170, 280 }
};
int sea_wait = 0;
int sea_scroll = 0;
bat_t globe_bats[4] = { 0 };
place_t drops[2] = { { 60, 256 }, { 59, 258 } };
u8 drops_under[2] = { 0, 0 };
u8 drops_colors[2] = { 0x50, 0x4a };
u8 splash_step = 0;
u8 blink_on = 1;
u32 blink_time = 0;
u8 flame_colors[16][3] = {
#include "0c65.tab" /* 16 x bbb */
};
int castle_row = 0;
int castle_wait = 8;
int sea_row = 0;
int sailor_pose = 0;
int sailor_turned = 0;
storm_t storms[3] = {
    { 8, 8, 192, 9, 263, 250, 0, 0 },
    { 1, 4, 192, 8, 263, 240, 0, 0 },
    { 8, 14, 192, 8, 263, 240, 0, 0 }
};
int water_scroll = 0;
int unused_intro = 0;
place_t clouds[6] = { { -1, -1 }, { -1, -1 }, { -1, -1 }, { -1, -1 }, { -1, -1 }, { -1, -1 } };
int storm_step = 0;
u8 storm_moves = 0;
u8 storm_starts = 1;
u8 storm_now = 2;
wave_t waves[14] = {
    { 1, 1, 12, 0, 0, 130, 218, 119, 218, 121, 222, 124, 224, 130, 224, 136, 224, 140, 222, 142, 218, 140,
        214, 136, 212, 130, 212, 124, 213, 121, 215 },
    { 0, 2, 10, 5, 5, 170, 101, 181, 96, 173, 93, 163, 92, 156, 94, 152, 98, 152, 104, 156, 108, 163, 110,
        172, 109, 180, 106 },
    { 1, 0xff, 10, 0, 0, 167, 175, 178, 184, 183, 178, 183, 172, 178, 166, 167, 165, 157, 167, 151, 171, 151,
        179, 157, 183, 167, 185 },
    { 1, 1, 16, 0, 0, 205, 55, 218, 56, 217, 52, 214, 50, 210, 49, 206, 48, 201, 48, 196, 49, 192, 51, 190,
        55, 192, 59, 196, 61, 201, 62, 206, 62, 210, 62, 214, 61, 217, 59 },
    { 1, 0xff, 11, 0, 0, 227, 101, 240, 101, 237, 96, 231, 95, 224, 95, 217, 96, 214, 101, 217, 106, 224, 107,
        231, 106, 237, 106, 239, 104 },
    { 0, 1, 7, 3, 3, 222, 174, 216, 167, 214, 169, 212, 171, 212, 174, 212, 176, 214, 176, 216, 180 },
    { 0, 254, 7, 3, 3, 232, 174, 238, 167, 240, 169, 242, 171, 242, 173, 242, 176, 240, 176, 238, 180 },
    { 1, 2, 10, 0, 0, 257, 28, 245, 21, 242, 27, 245, 34, 253, 27, 262, 37, 270, 35, 273, 28, 270, 22, 262,
        19, 253, 19 },
    { 1, 1, 10, 0, 0, 257, 56, 245, 49, 242, 55, 245, 62, 253, 55, 262, 65, 270, 63, 273, 56, 270, 50, 262,
        27, 253, 27 },
    { 1, 0xff, 11, 0, 0, 302, 30, 291, 30, 293, 34, 297, 36, 302, 37, 308, 36, 312, 34, 312, 27, 308, 24, 302,
        23, 297, 24, 293, 27 },
    { 1, 1, 11, 0, 0, 302, 55, 291, 55, 293, 59, 297, 65, 302, 66, 308, 65, 312, 59, 312, 52, 308, 49, 302,
        48, 297, 49, 293, 52 },
    { 1, 1, 12, 0, 0, 293, 99, 283, 99, 285, 103, 289, 105, 293, 106, 299, 105, 303, 103, 304, 99, 303, 96,
        299, 94, 293, 93, 289, 94, 285, 96 },
    { 1, 2, 12, 0, 0, 293, 120, 283, 120, 285, 124, 289, 126, 293, 127, 299, 126, 303, 124, 304, 120, 303,
        117, 299, 115, 293, 114, 289, 115, 285, 117 },
    { 1, 0xff, 12, 0, 0, 293, 141, 283, 141, 285, 145, 289, 147, 293, 146, 299, 147, 303, 145, 304, 141, 303,
        138, 299, 136, 293, 135, 289, 136, 285, 138 }
};

/* CODE.1 0053:1d84 */
void text_area_clear(void)
{
    rect_fill(0x158, 0, 0x38, 0x140, 0);
}

/* CODE.1 0053:1d9f */
void story_text_draw(char *text)
{
    int i;
    int width;
    char *lines[8];
    char *word;
    register char *at;
    register int count;

    strcpy(line_text, text);
    at = line_text;
    count = 0;
    for (;;) {
        lines[count] = at;
        width = 0;
        while (width < 300) {
            word = at;
            while (*at && *at != ' ') {
                width += letter_width(*at, 0);
                at++;
            }
            if (!*at)
                break;
            width += letter_width(*at, 0);
            at++;
            if (width > 320) {
                at = word;
                break;
            }
        }
        if (!*at)
            break;
        at--;
        *at = 0;
        at++;
        count++;
    }
    count++;
    for (i = 0; i < count; i++)
        text_draw_middle((i << 4) + 0x15c, 0, 0x140, lines[i], 0);
}

/* CODE.1 0053:1e66 */
void figures_load(void)
{
    char far *memory;
    void far *picture;

    bat_views[0] = resource_get(picture_first + 1);
    figure_table[1] = sprites_scale(0, 0, 1, 4, bat_views[0]);
    resource_lock(picture_first + 1);
    bat_views[1] = resource_get(picture_first + 2);
    figure_table[2] = sprites_scale(0, 0, 1, 4, bat_views[1]);
    resource_lock(picture_first + 2);
    figure_first = resource_get(picture_first);
    figure_table[0] = sprites_scale(0, 0, 1, 4, figure_first);
    resource_lock(picture_first);
    sprite_mirror(0, figure_first);
    sprite_mirror(0, figure_table[0]);
    memory = mem_allocate(24000L);
    picture = resource_get(picture_first + 4);
    mem_free(memory);
    figure_table[3] = sprites_scale(1, 0, 1, 4, picture);
    resource_unload(picture_first + 4);
    memory = mem_allocate(24000L);
    picture = resource_get(picture_first + 0x10);
    mem_free(memory);
    figure_table[4] = sprites_scale(1, 0, 1, 4, picture);
    resource_unload(picture_first + 0x10);
}

/* CODE.1 0053:2026 */
void figures_free(void)
{
    resource_unlock(picture_first + 1);
    resource_unlock(picture_first + 2);
    resource_unlock(picture_first);
    resource_unload(picture_first + 1);
    resource_unload(picture_first + 2);
    resource_unload(picture_first);
    sprites_free(figure_table[1]);
    sprites_free(figure_table[2]);
    sprites_free(figure_table[0]);
    sprites_free(figure_table[3]);
    sprites_free(figure_table[4]);
}

/* CODE.1 0053:20b4 */
void hall_load(int part)
{
    int i;

    resource_load(picture_first + 0x1e);
    resource_load(picture_first + 0x1f);
    resource_load(picture_first + 0x20);
    resource_load(picture_first + 0x21);
    resource_load(picture_first + 0x22);
    resource_load(picture_first + 0x34);
    resource_load(picture_first + 0x68);
    for (i = 0; i < 3; i++)
        resource_load(picture_first + i + 0x26);
    switch (part) {
    case 1:
        resource_load(picture_first + 0x23);
        resource_load(picture_first + 0x33);
        resource_load(picture_first + 0x2d);
        for (i = 0; i < 5; i++)
            resource_load(picture_first + i + 0x2e);
        resource_load(picture_first + 0x2c);
        resource_load(picture_first + 0x66);
        break;
    case 2:
        resource_load(picture_first + 0x23);
        resource_load(picture_first + 0x33);
        resource_load(picture_first + 0x2d);
        for (i = 0; i < 5; i++)
            resource_load(picture_first + i + 0x2e);
        resource_load(picture_first + 0x2b);
        resource_load(picture_first + 0x67);
        resource_load(picture_first + 0x2a);
        resource_load(picture_first + 0x65);
        resource_load(picture_first + 0x24);
        resource_load(picture_first + 0x25);
        break;
    case 3:
        resource_load(picture_first + 0x2a);
        resource_load(picture_first + 0x65);
        resource_load(picture_first + 0x28);
        resource_load(picture_first + 0x29);
        resource_load(picture_first + 0x35);
        resource_load(picture_first + 0x36);
        break;
    }
}

/* CODE.1 0053:2284 */
void globe_draw(int figure)
{
    int height;
    int i;
    register int j;
    register int width;

    view_limits_set(0x60, 0xb4, 0xed, 0x107);
    height = 0x14;
    width = 0x28;
    for (i = 0; i < 11; i++)
        for (j = 0; j < 3; j++)
            sprite_draw_cut(0, i * height + 0x60, width * j + globe_map_column + 0xb4, figure_table[0]);
    globe_map_column -= 4;
    if (-width >= globe_map_column)
        globe_map_column = 0;
    for (j = 0; j < 2; j++)
        if (globe_bats[j].kind)
            sprite_draw_cut(0, globe_bats[j].row + 0x60, globe_bats[j].column + 0xb4, figure_table[globe_bats[j].kind]);
    sprite_draw_cut(0, 0xa7 - height / 2, 0xdd - width / 2, figure_table[figure]);
    for (j = 2; j < 4; j++)
        if (globe_bats[j].kind)
            sprite_draw_cut(0, globe_bats[j].row + 0x60, globe_bats[j].column + 0xb4, figure_table[globe_bats[j].kind]);
    for (j = 0; j < 4; j++) {
        if (figure == 4) {
            globe_bats[j].row += 4;
            if (globe_bats[j].row > 0xed)
                globe_bats[j].kind = 0;
        }
        if (globe_bats[j].kind) {
            globe_bats[j].column -= 8;
            if (globe_bats[j].column <= -0x38)
                globe_bats[j].kind = 0;
        }
        if (!globe_bats[j].kind) {
            globe_bats[j].row = rand() % 0x82;
            globe_bats[j].column = (rand() % 5 << 2) + 0x54;
            globe_bats[j].kind = rand() % 2 + 1;
        }
    }
    view_limits_set(0x38, 0, 0x157, 0x13f);
}

/* CODE.1 0053:24bf */
void candles_draw(int n)
{
    void far *copy;
    int size;
    int row;
    int column;
    int half_height;
    int half_width;
    int i;

    if (n == 4)
        for (i = 0; i < 10; i++) {
            row = candles[i].row + hand_places[n].row + hand_middles[n].row - 0x19;
            column = candles[i].column + hand_places[n].column + hand_middles[n].column - 0x10;
            sprite_draw_id(candles[i].step, row + 0x38, column, picture_first + 0x2d);
            candles[i].step = (candles[i].step + 1) % 8;
        }
    else {
        size = hand_sizes[n];
        half_width = ((size << 4) + 0x29) / 0x52;
        half_height = (size * 0x19 + 0x29) / 0x52;
        for (i = 0; i < 10; i++) {
            row = (candles[i].row * size + 0x29) / 0x52;
            column = (candles[i].column * size + 0x29) / 0x52;
            row += hand_places[n].row + hand_middles[n].row - half_height;
            column += hand_places[n].column + hand_middles[n].column - half_width;
            copy = sprites_scale(0, candles[i].step, size, 0x52, resource_get(picture_first + 0x2d));
            sprite_draw(0, row + 0x38, column, copy);
            sprites_free(copy);
            candles[i].step = (candles[i].step + 1) % 8;
        }
    }
}

/* CODE.1 0053:26b5 */
void window_draw(void)
{
    int i;

    view_limits_set(0xba, 0xe8, 0x1cc, 0x13f);
    sprite_draw_cut(0, 0xf3, 0xe8 - sea_scroll, resource_get(picture_first + 0x20));
    sprite_draw_cut(0, 0xf3, 0x140 - sea_scroll, resource_get(picture_first + 0x20));
    for (i = 0; i < 3; i++)
        sprite_draw_cut(0, window_clouds[i].row + 0x38, window_clouds[i].column, resource_get(i / 2 + picture_first + 0x21));
    view_limits_set(0x38, 0, 0x157, 0x13f);
    sprite_draw(0, 0x6e, 0xe8, resource_get(picture_first + 0x34));
    if (sea_speed != -1) {
        sea_wait = (sea_wait + 1) % sea_speed;
        if (sea_wait == 0)
            sea_scroll = (sea_scroll + 1) % 0x58;
        cloud_wait = (cloud_wait + 1) % 30;
        if (cloud_wait == 0)
            for (i = 0; i < 3; i++)
                window_clouds[i].column--;
    }
}

/* CODE.1 0053:27ec */
void actor_step(int n)
{
    actor_t *actor = &actors[n];
    int i;

    if (actor->column >= 0x10e) {
        if (actor->busy > 0x14)
            actor->busy -= 4;
        else if (actor->busy > 10)
            actor->busy -= 2;
        else
            actor->busy--;
    } else
        for (i = 0; i < 6; i++) {
            actor->sum += actor->rows;
            actor->column++;
            if (actor->sum >= actor->columns) {
                actor->sum -= actor->columns;
                actor->row++;
            }
            if (actor->column >= 0x10e)
                break;
        }
}

/* CODE.1 0053:2853 */
void actors_draw(void)
{
    int right;
    register int i;
    register int down;

    if (actors_wait)
        actors_wait--;
    for (i = 2; i >= 0; i--)
        if (actors[i].busy) {
            actors[i].look ^= 1;
            if (!actors_wait)
                actor_step(i);
            if (actors[i].busy)
                if (!actors[i].look) {
                    down = ((1 - rand() % 3 + 14) * actors[i].busy + 0x14) / 0x28;
                    right = ((1 - rand() % 3 + 0x20) * actors[i].busy + 0x14) / 0x28;
                    sprites_draw_scaled(0, actors[i].busy, 0x28, resource_get(picture_first + 0x24), actors[i].row + 0x38 - down, actors[i].column - right);
                } else {
                    down = ((1 - rand() % 3 + 3) * actors[i].busy + 0x14) / 0x28;
                    right = ((1 - rand() % 3 + 0x10) * actors[i].busy + 0x14) / 0x28;
                    sprites_draw_scaled(0, actors[i].busy, 0x28, resource_get(picture_first + 0x25), actors[i].row + 0x38 - down, actors[i].column - right);
                }
        }
}

/* CODE.1 0053:2a43 */
void hall_draw(int a, int b, int c, int n, int with_globe, int figure, int kind, int with_colors)
{
    char color[3] = { 0, 0, 0 };
    int i;

    sprite_draw(0, 0x38, 0, resource_get(picture_first + 0x1e));
    sprite_draw(0, 200, 0, resource_get(picture_first + 0x1f));
    if (kind) {
        i = rand() % 0x63 / 0x21;
        if (i)
            sprite_draw(0, 0xd4, 0, resource_get(picture_first + i + 0x25));
        if (kind == 1)
            sprite_draw(0, 0x38, 0x9f, resource_get(picture_first + 0x23));
    }
    window_draw();
    if (a)
        if (a >= 2)
            sprite_draw(0, 0x9b, 0x82, resource_get(picture_first + 0x2b));
        else
            sprite_draw(0, 0x9b, 0x82, resource_get(picture_first + 0x67));
    if (b)
        if (b >= 2)
            sprite_draw(0, 0xad, 0x49, resource_get(picture_first + 0x2c));
        else
            sprite_draw(0, 0xad, 0x49, resource_get(picture_first + 0x66));
    if (c) {
        if (c >= 2)
            sprite_draw(0, 0x64, 0x4f, resource_get(picture_first + 0x2a));
        else
            sprite_draw(0, 0x65, 0x54, resource_get(picture_first + 0x65));
    } else {
        if (ticks_now() > blink_time) {
            blink_on ^= 1;
            blink_time = ticks_now() + rand() % 5 * 0x12;
        }
        if (blink_on)
            sprite_draw(0, 0x66, 0x55, resource_get(picture_first + 0x68));
    }
    if (!kind) {
        actors_draw();
        if (with_colors) {
            palette_fill(palette_next + 1, 0x90, 0, 0, 0, 0x10);
            palette_set(0x90, 0x10, palette_next + 1 + 0x90 * 3);
        }
    } else if (n) {
        if (with_colors) {
            palette_copy(palette_next + 1, 0x90, palette_intro + 1, 0x90, 0x10);
            palette_mix(palette_next + 1, 0x90, 0x10, n + 3, 3, color);
            palette_set(0x90, 0x10, palette_next + 1 + 0x90 * 3);
        }
        n--;
        sprites_draw(hand_places[n].row + 0x38, hand_places[n].column, resource_get(picture_first + n + 0x2e));
        if (with_globe)
            globe_draw(figure);
        if (n == 4) {
            sprite_draw(0, 0x60, 0xac, resource_get(picture_first + 0x33));
            sprite_draw(1, 0x60, 0xe6, resource_get(picture_first + 0x33));
        }
        candles_draw(n);
    } else if (with_colors) {
        palette_fill(palette_next + 1, 0x90, 0, 0, 0, 0x10);
        palette_set(0x90, 0x10, palette_next + 1 + 0x90 * 3);
    }
}

/* CODE.1 0053:2de3 */
void drops_step(void)
{
    int i;

    for (i = 0; i < 2; i++)
        pixel_set(drops[i].row + 0x38, drops[i].column, drops_under[i]);
    if (drops[0].row > 0xf5) {
        if (splash_step < 3)
            if (splash_step & 1)
                sprite_draw(0, 0xe1, 0x107, resource_get(picture_first + 0x29));
            else
                sprite_draw(0, 0xe1, 0x107, resource_get(picture_first + 0x28));
        else
            rect_fill(0xe1, 0x107, 0x2d, 0x20, 100);
        splash_step++;
    } else {
        for (i = 0; i < 2; i++)
            drops[i].row += 5;
        if (drops[0].row % 10 == 0)
            for (i = 0; i < 2; i++)
                drops[i].column++;
        for (i = 0; i < 2; i++) {
            drops_under[i] = pixel_get(drops[i].row + 0x38, drops[i].column);
            if (drops[0].row < 0xdc)
                pixel_set(drops[i].row + 0x38, drops[i].column, drops_colors[i]);
        }
    }
    window_draw();
}

/* CODE.1 0053:2f2a */
void pictures_load(void)
{
    int id;

    for (id = picture_first + 0x4e; picture_first + 0x5d >= id; id++)
        resource_load(id);
}

/* CODE.1 0053:2f48 */
void lightning_draw(void)
{
    sprites_t far *picture;
    sprites_t far *second;
    int column;
    int two;
    storm_t *storm;
    int row;

    storm = &storms[0];
    two = 0;
    second = resource_get(picture_first + 0x5d);
    if (storm_step == 0)
        picture = resource_get(storm->turn + picture_first + 0x58);
    else {
        if (storm_step < 4)
            picture = resource_get(picture_first + storm_step + 0x59);
        else if (storm_step < 7)
            picture = resource_get(picture_first + storm_step + 0x56);
        else if (storm->place.column < storms[1].place.column) {
            two = 1;
            picture = resource_get(picture_first + 0x5a);
        } else {
            two = 1;
            picture = resource_get(picture_first + 0x58);
        }
        if (storm_step < 9)
            two = 0;
    }
    row = storm->place.row;
    row += 0x38;
    row -= (picture->count * storm->size + 0x60) / 0xc0;
    column = storm->place.column;
    if (storm_step == 0) {
        sprites_draw_scaled(0, storm->size, 0xc0, picture, row, column);
        if (!storm_starts) {
            storm->place.column -= (storm->moves[storm->turn] * storm->size + 0x60) / 0xc0;
            storm->turn ^= 1;
        }
        if (storm->ends)
            storm->size -= (storm->by * storm->size + 0x60) / 0xc0 + 2;
        else if (storm->place.column <= 0x6e)
            storm_step = 1;
    } else {
        sprites_draw_scaled(0, storm->size, 0xc0, picture, row, column);
        if (two) {
            row += 0x24;
            sprites_draw_scaled(0, storm->size, 0xc0, second, row, column);
        }
        storm_step++;
        if (storm_step == 11)
            storm_moves = 1;
    }
    storm = &storms[storm_now];
    if (storm_now == 1)
        picture = resource_get(storm->turn + picture_first + 0x56);
    else
        picture = resource_get(storm->turn + picture_first + 0x5e);
    row = storm->place.row;
    row += 0x38;
    row -= (picture->count * storm->size + 0x60) / 0xc0;
    column = storm->place.column;
    sprites_draw_scaled(0, storm->size, 0xc0, picture, row, column);
    if (storm_moves) {
        storm->place.column -= (storm->moves[storm->turn] * storm->size + 0x60) / 0xc0;
        storm->turn ^= 1;
    }
    if (storm->place.column <= 0x82 && !storm->ends) {
        storm->ends = 1;
        storm_now = 1;
        storms[1].place = storms[2].place;
        storms[1].size = storms[2].size;
    }
    if (storm->ends) {
        storm->size -= (storm->by * storm->size + 0x60) / 0xc0 + 2;
        if (storm->size < 0xaa) {
            storms[0].ends = 1;
            storm_step = 0;
        }
        if (storm->size < 0x96 && storm_now != 2) {
            storm_now = 2;
            storms[2].place = storms[1].place;
            storms[2].size = storms[1].size;
        }
    }
}

/* CODE.1 0053:3254 */
void clouds_draw(void)
{
    int i;

    for (i = 0; i < 6; i++) {
        if (clouds[i].column < 0) {
            clouds[i].row = 5 - rand() % 11 + i / 2 * 10 + 5;
            clouds[i].column = rand() % 10 + 0x140;
        }
        sprite_draw_cut(0, clouds[i].row + 0x38, clouds[i].column, resource_get(i / 2 + picture_first + 0x50));
        clouds[i].column -= (i / 2 << 1) + 5;
    }
}

/* CODE.1 0053:330b */
void storm_sky_draw(void)
{
    sprite_draw(0, 0x38, 0, resource_get(picture_first + 0x4e));
    sprite_draw(0, 200, 0, resource_get(picture_first + 0x4f));
    view_limits_set(0x38, 0, 0x83, 0x13f);
    clouds_draw();
    sprite_draw(0, 0x38, 0, resource_get(picture_first + 0x53));
    view_limits_set(0xc5, 0x48, 0xf1, 0xf7);
    sprite_draw_cut(0, 0xcc, 0x37 - water_scroll, resource_get(picture_first + 0x55));
    sprite_draw_cut(0, 0xcc, 0x10f - water_scroll, resource_get(picture_first + 0x55));
    water_scroll = (water_scroll + 1) % 0xd8;
    view_limits_set(0x38, 0, 0x157, 0x13f);
    sprite_draw(0, 0xc5, 0x48, resource_get(picture_first + 0x54));
}

/* CODE.1 0053:3435 */
void box_pictures_set(int front, int back)
{
    if (box_front != -1) {
        resource_unlock(box_front);
        resource_unload(box_front);
    }
    if (box_back != -1) {
        resource_unlock(box_back);
        resource_unload(box_back);
    }
    box_front = front;
    if (box_front != -1) {
        resource_load(box_front);
        resource_lock(box_front);
    }
    box_back = back;
    if (box_back != -1) {
        resource_load(box_front);
        resource_lock(box_back);
    }
}

/* CODE.1 0053:34b2 */
void bats_start(void)
{
    int i;

    bat_views[2] = resource_get(picture_first + 3);
    bat_views[3] = sprites_copy(bat_views[2], 0);
    resource_lock(picture_first + 3);
    for (i = 0; i < 4; i++) {
        bat_places[i].kind = -1;
        if (scene == 1)
            bat_places[i].start = ticks_now() + i * 0xb4;
        else
            bat_places[i].start = ticks_now() + i * 0x24;
    }
}

/* CODE.1 0053:355d */
void bats_stop(void)
{
    int i;

    for (i = 0; i < 4; i++)
        if (bat_places[i].kind >= 2)
            bat_places[i].kind -= 2;
    resource_unlock(picture_first + 3);
    sprites_free(bat_views[3]);
    box_pictures_set(-1, -1);
}

/* CODE.1 0053:35ac */
void box_draw(void)
{
    int i;

    i = back_row;
    if (back_row) {
        back_row %= 0x4e;
        back_row = 0x4e - back_row;
    }
    if (back_column == 0) {
        sprite_draw_id(0, back_row + 0x38, 0, picture_first);
        rect_copy(page_hidden, back_row + 0x38, 0, back_row + 0x38, 0xa0, 0x4e, 0xa0);
    } else {
        sprite_draw_id(0, back_row + 0x38, 0xa0 - back_column, picture_first);
        rect_copy(page_hidden, back_row + 0x38, 0xa0 - back_column, back_row + 0x38, 0x140 - back_column, 0x4e, back_column);
        rect_copy(page_hidden, back_row + 0x38, 0xa0, back_row + 0x38, 0, 0x4e, 0xa0 - back_column);
    }
    if (back_row)
        rect_copy(page_hidden, 0x86, 0, 0x38, 0, back_row, 0x140);
    back_row = i;
    for (i = 1; i < 4; i++)
        rect_copy(page_hidden, 0x38, 0, i * 0x4e + 0x38, 0, 0x4e, 0x140);
    rect_fill(0x158, 0, 0x38, 0x140, 0);
    rect_fill(0, 0, 0x38, 0x140, 0);
    back_column = (back_column + 4) % 0xa0;
}

/* CODE.1 0053:373d */
int bat_step(bat_t *bat)
{
    int way;

    bat->row += scroll_rows;
    if (-bat_heights[bat->kind] < bat->row) {
        switch (bat->kind) {
        case 0:
        case 1:
            sprite_draw_cut(0, bat->row, bat->column, bat_views[bat->kind]);
            way = 1;
            break;
        case 2:
        case 3:
            sprite_draw_cut(0, bat->row, bat->column, bat_views[bat->kind]);
            way = 2;
            break;
        }
        bat->column -= bat_speeds[bat->kind];
    }
    if (-bat_widths[bat->kind] > bat->column || -bat_heights[bat->kind] > bat->row) {
        bat->kind = -1;
        bat->time = ticks_now() + (rand() % 3 + 3) * 0x12;
    }
    return way;
}

/* CODE.1 0053:381c */
void box_move(void)
{
    int down;
    int right;

    if (scene != 4)
        if (box_row == box_to_row && box_column == box_to_column) {
            box_to_row = 3 - rand() % 7 + box_rest_row;
            box_to_column = 3 - rand() % 7 + box_rest_column;
        } else {
            down = abs(box_row - box_to_row);
            right = abs(box_column - box_to_column);
            if (down > right) {
                if (box_row > box_to_row)
                    box_row--;
                else
                    box_row++;
            } else if (down == right) {
                if (box_row > box_to_row)
                    box_row--;
                else
                    box_row++;
                if (box_column > box_to_column)
                    box_column--;
                else
                    box_column++;
            } else if (box_column > box_to_column)
                box_column--;
            else
                box_column++;
        }
    sprites_draw_below(box_row, box_column, resource_get(box_front));
    switch (box_speed) {
    case 0:
    case 1:
    case 2:
        sprite_draw_cut_id(box_speed, box_row + 0x19, box_column + 0x78, box_back);
        break;
    case 3:
        sprite_draw_cut_id(0, box_row + 0x4d, box_column + 0x6e, box_back);
        break;
    case 4:
        sprite_draw_cut_id(0, box_row + 0x1d, box_column + 0x6f, box_back);
    }
    if (scene == 4 && box_speed < 3)
        box_speed ^= 3;
}

/* CODE.1 0053:3989 */
int box_run(void)
{
    int pass;
    int left;
    bat_t *bat;
    int i;

    left = 8;
    for (i = 0; i < 4; i++) {
        if (i == 0 && box_on)
            continue;
        bat = &bat_places[i];
        if (bat->kind != -1 && bat->in_front == 0)
            left -= bat_step(bat);
    }
    if (scene != 2 && scene != 8)
        box_move();
    for (pass = 0; pass < 2; pass++)
        for (i = 0; i < 4; i++) {
            if (i == 0 && box_on)
                continue;
            bat = &bat_places[i];
            if (bat->kind != -1 && bat->in_front != 0)
                if (pass == 0 && bat->kind < 2 || pass != 0 && bat->kind >= 2)
                    left -= bat_step(bat);
        }
    for (i = 0; i < 4; i++) {
        if (i == 0 && box_on)
            continue;
        bat = &bat_places[i];
        if (bat->kind == -1 && ticks_now() >= bat->time && ticks_now() > bat->start) {
            if (scene == 1)
                bat->kind = rand() % 400 / 100;
            else
                bat->kind = rand() % 200 / 100;
            bat->column = 300;
            bat->row = 0x38;
            switch (bat->kind) {
            case 0:
            case 1:
                bat->in_front = rand() % 2;
                if (scene == 2 || scene == 8)
                    bat->in_front = 0;
                bat->row += rand() % 0xd9;
                break;
            case 2:
                bat->row += 0xb7;
            case 3:
                bat->in_front = 1;
                break;
            }
        }
    }
    return left;
}

/* CODE.1 0053:3b38 */
void box_start(int row, int column)
{
    box_on = 1;
    bat_places[0].kind = 1;
    bat_places[0].column = column;
    bat_places[0].row = row + 0x38;
    bat_places[0].in_front = 1;
}

/* CODE.1 0053:3b5d */
void box_stop(void)
{
    box_on = 0;
}

/* CODE.1 0053:3b63 */
int box_step(void)
{
    box_draw();
    return box_run();
}

/* CODE.1 0053:3b6e */
void bar_line_draw(int row, int column, int unused, int to_column, int n)
{
    int rows = n == 0 ? 6 : 4;
    int i;

    for (i = row; row + rows > i; i++)
        line_draw(i, column, i, to_column, 0x33);
    sprite_draw_id(n, row, to_column - 3, picture_first + 0x19);
}

/* CODE.1 0053:3bcb */
void bars_draw(int n)
{
    int i;

    bar_line_draw(castle_row + 0xbc, 0xe8, castle_row + 0xbc, 0xe8 - n * 0x19, 0);
    i = n > 8 ? 8 : n;
    bar_line_draw(castle_row + 0xd5, 0xf8, castle_row + 0xd5, 0xf8 - i * 0x19, 1);
    i = n > 7 ? 7 : n;
    bar_line_draw(castle_row + 0xdc, 0xf2, castle_row + 0xdc, 0xf2 - i * 0x19, 0);
    i = n > 8 ? 8 : n;
    bar_line_draw(castle_row + 0xe6, 0xf6, castle_row + 0xe6, 0xf6 - i * 0x19, 0);
    i = n > 6 ? 6 : n;
    bar_line_draw(castle_row + 0x106, 0x10a, castle_row + 0x106, 0x10a - i * 0x19, 0);
}

/* CODE.1 0053:3cd5 */
void after_bars(int unused)
{
}

/* CODE.1 0053:3cda */
void castle_load(int part)
{
    switch (part) {
    case 1:
        resource_load(picture_first + 0x12);
        resource_load(picture_first + 0x13);
        resource_load(picture_first + 0x14);
        resource_load(picture_first + 0x1d);
        break;
    case 2:
        resource_load(picture_first + 0x12);
        resource_load(picture_first + 0x13);
        resource_load(picture_first + 0x14);
        resource_load(picture_first + 0x15);
        resource_load(picture_first + 0x16);
        resource_load(picture_first + 0x60);
        resource_load(picture_first + 0x61);
        resource_load(picture_first + 0x17);
        resource_load(picture_first + 0x18);
        resource_load(picture_first + 0x19);
        resource_load(picture_first + 0x1a);
        break;
    }
}

/* CODE.1 0053:3db7 */
void castle_draw(int picture, int row, int column)
{
    sprite_draw_cut_id(0, castle_row + 0x38, 0, picture_first + 0x12);
    sprite_draw_cut_id(0, castle_row + 0xe5, 0, picture_first + 0x13);
    if (picture_first + 0x61 == picture)
        sprite_draw_cut_id(0, castle_row + 0xba, 0x3c, picture_first + 0x14);
    sprite_draw_cut_id(0, castle_row + row + 0x38, column, picture);
    if (picture_first + 0x14 == picture) {
        castle_wait--;
        if (castle_wait == 0) {
            castle_wait = 8;
            sprite_draw_cut_id(0, castle_row + row + 0x6e, column + 0x38, picture_first + 0x1d);
        }
    }
}

/* CODE.1 0053:3e77 */
void waves_load(void)
{
    int id;

    for (id = picture_first + 8; picture_first + 13 >= id; id++)
        resource_load(id);
    resource_load(picture_first + 0x62);
    intro_image = sprites_copy(resource_get(picture_first + 8), 1);
    quit_allow();
}

/* CODE.1 0053:3ec9 */
void intro_picture_free(void)
{
    sprites_free(intro_image);
}

/* CODE.1 0053:3ed9 */
void waves_draw(void)
{
    int i;
    wave_t *wave;

    for (i = 0; i < 14; i++) {
        wave = &waves[i];
        line_draw(wave->row + sea_row + 0x38, wave->column, wave->ends[wave->at].row + sea_row + 0x38, wave->ends[wave->at].column, 0xb8);
        if (waves_roll && (waves_roll == 2 || waves_roll == 1 && i == 2))
            switch (wave->turns) {
            case 1:
                if (wave->step < 0)
                    wave->step = wave->count + wave->step;
                wave->at = (wave->at + wave->step) % wave->count;
                break;
            case 0:
                wave->at += wave->step;
                if (wave->at < 0 || wave->at >= wave->count) {
                    wave->step = -wave->step;
                    wave->at += wave->step;
                }
                break;
            }
    }
}

/* CODE.1 0053:3fb4 */
void sea_draw(void)
{
    int kept = back_column;

    box_draw();
    back_column = kept;
    rect_fill(sea_row + 0x9c, 0, 0x120 - (sea_row + 0x64), 0x140, 0);
    waves_draw();
    sprite_draw_cut_id(0, sea_row + 0x38, 0, picture_first + 6);
    sprite_draw_cut_id(0, sea_row + 0xd6, 0, picture_first + 7);
    rect_fill(0, 0, 0x38, 0x140, 0);
    rect_fill(0x158, 0, 0x38, 0x140, 0);
}

/* CODE.1 0053:4057 */
void sailor_draw(void)
{
    switch (sailor_pose) {
    case 0:
        sprite_draw_cut_id(0, sea_row + 0xc3, -0x10, picture_first + 8);
        sprite_draw_cut(0, sea_row + 0xc3, 0x8f, intro_image);
        break;
    case 1:
        if (sailor_turned) {
            sprite_mirror(0, resource_get(picture_first + 9));
            sprite_mirror(0, resource_get(picture_first + 10));
            sailor_turned = 0;
        }
        sprite_draw_cut_id(0, sea_row + 0xa2, -3, picture_first + 9);
        sprite_draw_cut_id(0, sea_row + 0x10b, -3, picture_first + 10);
        break;
    case 2:
        if (!sailor_turned) {
            sprite_mirror(0, resource_get(picture_first + 9));
            sprite_mirror(0, resource_get(picture_first + 10));
            sailor_turned = 1;
        }
        sprite_draw_cut_id(0, sea_row + 0xa2, -0x1e, picture_first + 9);
        sprite_draw_cut_id(0, sea_row + 0x10b, -0x1e, picture_first + 10);
        break;
    case 3:
        sprite_draw_cut_id(0, sea_row + 0xe3, 0xae, picture_first + 12);
        sprite_draw_cut_id(0, sea_row + 0xc3, -0x10, picture_first + 8);
        sprite_draw_cut_id(0, sea_row + 0xc3, 0x8c, picture_first + 11);
        break;
    case 4:
        sprite_draw_cut_id(0, sea_row + 0xce, 0xad, picture_first + 13);
        sprite_draw_cut_id(0, sea_row + 0xc3, -0x10, picture_first + 8);
        sprite_draw_cut_id(0, sea_row + 0xc3, 0x8c, picture_first + 11);
        break;
    case 5:
        sprite_draw_cut_id(0, sea_row + 0xd0, 0xc7, picture_first + 0x62);
        sprite_draw_cut_id(0, sea_row + 0xc3, -0x10, picture_first + 8);
        sprite_draw_cut_id(0, sea_row + 0xc3, 0x8c, picture_first + 11);
        break;
    }
}

/* CODE.1 0053:42be */
void play_load(int part)
{
    switch (part) {
    case 1:
        resource_load(picture_first + 0x37);
        resource_load(picture_first + 0x38);
        resource_load(picture_first + 0x3d);
        resource_load(picture_first + 0x39);
        resource_load(picture_first + 0x3a);
        resource_load(picture_first + 0x63);
        resource_load(picture_first + 0x64);
        break;
    case 2:
        resource_load(picture_first + 0x3e);
        resource_load(picture_first + 0x3c);
        resource_load(picture_first + 0x3b);
        resource_load(picture_first + 0x4d);
        break;
    case 3:
        resource_load(picture_first + 0x3f);
        resource_load(picture_first + 0x40);
        resource_load(picture_first + 0x48);
        resource_load(picture_first + 0x49);
        resource_load(picture_first + 0x4a);
        resource_load(picture_first + 0x4b);
        resource_load(picture_first + 0x4c);
        break;
    case 4:
        resource_load(picture_first + 0x41);
        resource_load(picture_first + 0x42);
        resource_load(picture_first + 0x43);
        resource_load(picture_first + 0x44);
        resource_load(picture_first + 0x45);
        resource_load(picture_first + 0x47);
        resource_load(picture_first + 0x46);
        break;
    }
}

/* CODE.1 0053:442f */
void scene_442f(void)
{
    int i;
    int row;
    int column;
    int down;
    int right;
    int extra;
    place_t moves[5] = { { 14, -4 }, { 20, -9 }, { -43, 26 }, { -39, 27 }, { 42, 17 } };
    register int n;
    register int size;

    play_load(1);
    row = 100;
    column = 0xda;
    extra = 0;
    n = 0;
    size = 0x19;
    for (i = 0; i < 0x17; i++) {
        ticks_keep();
        page_draw_set(page_hidden);
        sprite_draw_id(0, 0x38, 0, picture_first + 0x37);
        sprite_draw_id(0, 200, 0, picture_first + 0x38);
        if (i > 10 && n == 1 && extra != 3) {
            down = (moves[extra + 2].row * size + 0x32) / 100;
            right = (moves[extra + 2].column * size + 0x32) / 100;
            if (extra < 2)
                sprites_draw_scaled(0, size, 100, resource_get(picture_first + extra + 0x63), row + 0x38 - down, column - right);
            else
                sprites_draw_scaled(0, size, 100, resource_get(picture_first + n + 0x39), row + 0x38 - down, column - right);
            extra++;
        } else {
            down = (size * 0x2a + 0x32) / 100;
            right = (size * 0x11 + 0x32) / 100;
            sprites_draw_scaled(0, size, 100, resource_get(picture_first + n + 0x39), row + 0x38 - down, column - right);
            row += (moves[n].row * size + 0x32) / 100;
            column += (moves[n].column * size + 0x32) / 100;
            size = (((row - 100 << 1) + 100) * 0x19 + 0x32) / 100;
            if (size > 100)
                size = 100;
            n ^= 1;
        }
        sprite_draw_id(0, 0xd1, 0x1f, picture_first + 0x3d);
        rect_fill(0x158, 0, 0x38, 0x140, 0);
        story_text_draw(story_texts[9]);
        page_show_set(page_hidden);
        if (i == 0)
            palette_send(palette_intro);
        ticks_wait(rand() % 7 + 4, 0);
        page_hidden ^= 1;
    }
}

/* CODE.1 0053:46b5 */
void scene_46b5(void)
{
    int row;

    play_load(2);
    for (row = 0x8c; row >= 15; row -= 15) {
        ticks_keep();
        page_draw_set(page_hidden);
        sprite_draw_id(0, 0x38, 0, picture_first + 0x37);
        sprite_draw_id(0, 200, 0, picture_first + 0x38);
        sprite_draw_cut_id(0, row + 0x38, 0x56, picture_first + 0x3b);
        sprite_draw_id(0, 0xd1, 0x1f, picture_first + 0x3d);
        text_area_clear();
        page_show_set(page_hidden);
        quit_check();
        ticks_wait(3, 0);
        page_hidden ^= 1;
    }
    for (row = 0x95; row >= 0x1d; row -= 15) {
        ticks_keep();
        page_draw_set(page_hidden);
        sprite_draw_id(0, 0x38, 0, picture_first + 0x37);
        sprite_draw_id(0, 200, 0, picture_first + 0x38);
        sprites_draw_below(row + 0x38, 0x30, resource_get(picture_first + 0x3e));
        if (row == 0x2c)
            sprite_draw_id(0, 0x97, 0x37, picture_first + 0x4d);
        if (row == 0x3b)
            sprite_draw_id(0, 0xa2, 0x37, picture_first + 0x4d);
        sprite_draw_id(0, 0xd1, 0x1f, picture_first + 0x3d);
        sprite_draw_id(0, 0xaa, 0x2b, picture_first + 0x3c);
        text_area_clear();
        page_show_set(page_hidden);
        quit_check();
        ticks_wait(4, 0);
        page_hidden ^= 1;
    }
}

/* CODE.1 0053:487c */
void scene_487c(void)
{
    int i;

    play_load(3);
    resource_load(first_sample + 3);
    resource_load(first_sample + 9);
    for (i = 0; i < 0x19; i++) {
        ticks_keep();
        page_draw_set(page_hidden);
        sprite_draw_id(0, 0x38, 0, picture_first + 0x37);
        sprite_draw_id(0, 200, 0, picture_first + 0x38);
        if (i == 0)
            sprite_draw_id(0, 0x51, 0xa0, picture_first + 0x48);
        else
            sprite_draw_id(0, 0x51, 0xa0, rand() % 4 + picture_first + 0x49);
        sprite_draw_id(0, 0xd1, 0x1f, picture_first + 0x3d);
        if (i < 5)
            sprites_draw_id(0x55, 0x30, picture_first + 0x3e);
        else if (i < 15)
            sprites_draw_id(0x50, 0x33, picture_first + 0x3f);
        else
            sprite_draw_id(0, 0x92, 0x26, picture_first + 0x40);
        text_area_clear();
        story_text_draw(story_texts[10]);
        page_show_set(page_hidden);
        if (i == 0)
            sample_play(first_sample + 3);
        if (i == 15)
            sample_play(first_sample + 9);
        quit_check();
        ticks_wait(2, 0);
        page_hidden ^= 1;
    }
}

/* CODE.1 0053:49fa */
void place_step(int i, int *row, int *column, int *to_row, int *to_column, int *down, int *right, int *sum)
{
    if (row[i] < to_row[i] || column[i] < to_column[i])
        if (down[i] == 0)
            column[i]++;
        else if (right[i] == 0)
            row[i]++;
        else if (down[i] < right[i]) {
            sum[i] += down[i];
            column[i]++;
            while (sum[i] >= right[i]) {
                row[i]++;
                sum[i] -= right[i];
            }
        } else if (down[i] >= right[i]) {
            sum[i] += right[i];
            row[i]++;
            while (sum[i] >= down[i]) {
                column[i]++;
                sum[i] -= down[i];
            }
        }
}

/* CODE.1 0053:4b14 */
void scene_4b14(void)
{
    char color[3] = { 0, 0, 0 };
    int k;
    int row;
    sprites_t far *picture;
    int rows[2] = { -166, -162 };
    int to_rows[2] = { -10, -7 };
    int downs[2] = { 156, 155 };
    int columns[2] = { -132, 101 };
    int to_columns[2] = { -23, 101 };
    int rights[2] = { 109, 0 };
    int sums[2] = { 0, 0 };
    int i;
    int n;

    play_load(4);
    for (i = 0; i < 5; i++) {
        ticks_keep();
        picture = resource_get(picture_first + i + 0x41);
        row = 0x120 - picture->height;
        page_draw_set(page_hidden);
        sprite_draw_id(0, 0x38, 0, picture_first + 0x37);
        sprite_draw_id(0, 200, 0, picture_first + 0x38);
        sprite_draw_id(0, 0xd1, 0x1f, picture_first + 0x3d);
        sprite_draw_id(0, 0x51, 0xa0, rand() % 4 + picture_first + 0x49);
        sprite_draw_id(0, 0x92, 0x26, picture_first + 0x40);
        sprite_draw(0, row + 0x38, 0, picture);
        text_area_clear();
        story_text_draw(story_texts[11]);
        page_show_set(page_hidden);
        quit_check();
        ticks_wait(3, 0);
        page_hidden ^= 1;
    }
    for (i = 0; i <= 0x14; i++) {
        ticks_keep();
        page_draw_set(page_hidden);
        sprite_draw_id(0, 0x38, 0, picture_first + 0x37);
        sprite_draw_id(0, 200, 0, picture_first + 0x38);
        sprite_draw_id(0, 0xd1, 0x1f, picture_first + 0x3d);
        sprite_draw_id(0, 0x51, 0xa0, rand() % 4 + picture_first + 0x49);
        for (n = 0; n < 2; n++) {
            sprite_draw_cut_id(0, rows[n] + 0x38, columns[n], picture_first + n + 0x46);
            for (k = 0; k < 8; k++)
                place_step(n, rows, columns, to_rows, to_columns, downs, rights, sums);
        }
        sprite_draw_id(0, 0x92, 0x26, picture_first + 0x40);
        sprite_draw(0, row + 0x38, 0, picture);
        text_area_clear();
        story_text_draw(story_texts[12]);
        page_show_set(page_hidden);
        if (i >= 12) {
            palette_copy(palette_next + 1, 0, palette_intro + 1, 0, 0x100);
            palette_mix(palette_next + 1, 0, 0x100, 0x14 - i, 3, color);
            palette_send(palette_next);
        }
        quit_check();
        ticks_wait(4, 0);
        page_hidden ^= 1;
    }
}

u32 turn_time = 0;
int flame_step = 0;
int flame_wait = 0;

/* CODE.1 0053:4e7f */
void sky_colors_turn(void)
{
    if (ticks_now() >= turn_time) {
        palette_turn(palette_intro + 1, 0, 0xf0, 6);
        palette_set(0xf0, 6, palette_intro + 1 + 0xf0 * 3);
        turn_time = ticks_now() + 9;
    }
}

/* CODE.1 0053:4ed0 */
void scene_1(void)
{
    int i;

    scene = 1;
    box_speed = 5;
    font_colors_set(0, 0x60, -0x30);
    for (i = 0; i < 0x2d; i++) {
        ticks_keep();
        page_draw_set(page_hidden);
        box_step();
        text_area_clear();
        if (i >= 5 && i < 0x14)
            story_text_draw(story_texts[0]);
        if (i >= 0x19 && i < 0x2d)
            story_text_draw(story_texts[1]);
        page_show_set(page_hidden);
        ticks_wait(8, 0);
        page_hidden ^= 1;
    }
    bats_stop();
    screen_hook_set(0);
}

/* CODE.1 0053:4f66 */
void scene_2(void)
{
    int i;

    castle_load(1);
    scene = 2;
    for (i = 0; i < 30 && !key_pressed(); i++) {
        ticks_keep();
        page_draw_set(page_hidden);
        box_step();
        castle_draw(picture_first + 0x14, 0x82, 0x3c);
        if (castle_row > -0x3a) {
            castle_row -= 5;
            if (castle_row < -0x3a)
                castle_row = -0x3a;
        }
        text_area_clear();
        if (castle_row == -0x3a)
            story_text_draw(story_texts[2]);
        page_show_set(page_hidden);
        ticks_wait(7, 0);
        page_hidden ^= 1;
    }
}

/* CODE.1 0053:5002 */
void flames_step(void)
{
    int i;

    flame_wait = (flame_wait + 1) % 0x14;
    if (flame_wait == 0) {
        memmove(palette_next, palette_intro, 0x301);
        if (flame_step < 8)
            for (i = 0; i < 0x10; i++)
                palette_mix(palette_next + 1, i + 0x90, 1, flame_step + 1, 3, flame_colors[i]);
        else if (flame_step < 0x10)
            for (i = 0; i < 0x10; i++)
                palette_mix(palette_next + 1, i + 0x90, 1, 0x10 - flame_step, 3, flame_colors[i]);
        palette_set(0x90, 0x10, palette_next + 1 + 0x90 * 3);
        flame_step = (flame_step + 1) % 0x11;
    }
}

/* CODE.1 0053:50ce */
void scene_3(void)
{
    int i;

    hall_load(1);
    memmove(palette_next, palette_intro, 0x301);
    palette_fill(palette_next + 1, 0x90, 0, 0, 0, 0x10);
    palette_send(palette_next);
    scene = 0x63;
    for (i = 0; i < 0x32; i++) {
        ticks_keep();
        page_draw_set(page_hidden);
        if (i < 10)
            hall_draw(0, 0, 0, 0, 0, 0, 1, 1);
        else if (i < 15)
            hall_draw(0, 0, 0, i - 10, 0, 0, 1, 1);
        else if (i < 0x28)
            hall_draw(0, 0, 0, 5, 1, 3, 1, 1);
        else if (i < 0x2c)
            hall_draw(0, i - 0x28, 0, 5, 1, 3, 1, 0);
        else if (i < 0x30)
            hall_draw(0, 0x30 - i, 0, 5, 1, 3, 1, 0);
        else
            hall_draw(0, 0, 0, 5, 1, 3, 1, 1);
        text_area_clear();
        story_text_draw(story_texts[3]);
        if (i == 0)
            samples_stop();
        page_show_set(page_hidden);
        if (i == 0x28)
            screen_hook_set(flames_step);
        if (i == 0x30)
            screen_hook_set(0);
        ticks_wait(8, 0);
        page_hidden ^= 1;
    }
}

/* CODE.1 0053:528c */
void scene_3b(void)
{
    int i;

    scene = 3;
    waves_load();
    sailor_pose = 0;
    for (i = 0; i < 8; i++) {
        ticks_keep();
        if (i >= 3)
            sea_row -= 5;
        page_draw_set(page_hidden);
        sea_draw();
        back_row = (back_row + 0x4c) % 0x4e;
        sailor_draw();
        text_area_clear();
        if (i == 0)
            sample_play(first_sample + 2);
        page_show_set(page_hidden);
        if (i == 0)
            palette_send(palette_intro);
        quit_check();
        ticks_wait(8, 0);
        page_hidden ^= 1;
    }
    for (i = 0; i < 0x41; i++) {
        ticks_keep();
        switch (i / 5) {
        case 2:
            sailor_pose = 1;
            back_column = (back_column + 0x94) % 0xa0;
            break;
        case 3:
            sailor_pose = 0;
            break;
        case 4:
            sailor_pose = 2;
            back_column = (back_column + 12) % 0xa0;
            break;
        case 5:
            sailor_pose = 0;
            waves_roll = 1;
            break;
        case 7:
            if (i % 5 == 0 || i % 5 == 4)
                sailor_pose = 5;
            else {
                sailor_pose = (i - 0x23) % 2 + 3;
                if (i % 5 == 3)
                    waves_roll = 0;
            }
            break;
        case 8:
            sailor_pose = 0;
            waves_roll = 0;
            break;
        case 9:
            waves_roll = 2;
            break;
        }
        page_draw_set(page_hidden);
        sea_draw();
        back_row = (back_row + 0x4c) % 0x4e;
        sailor_draw();
        text_area_clear();
        if (i / 5 >= 5 && i / 5 <= 8)
            story_text_draw(story_texts[4]);
        if (i / 5 >= 9 && i / 5 <= 12)
            story_text_draw(story_texts[5]);
        page_show_set(page_hidden);
        quit_check();
        ticks_wait(8, 0);
        page_hidden ^= 1;
    }
    waves_roll = 0;
    for (i = 0; i < 14; i++)
        waves[i].at = waves[i].start;
    intro_picture_free();
}

/* CODE.1 0053:54c1 */
void scene_4(void)
{
    int i;

    scene = 4;
    box_speed = 1;
    bats_start();
    box_pictures_set(picture_first + 14, picture_first + 15);
    box_speed = 3;
    box_row -= 0x32;
    for (i = 0; i < 10; i++) {
        ticks_keep();
        scroll_rows = -8;
        back_row = i << 3;
        page_draw_set(page_hidden);
        box_step();
        text_area_clear();
        page_show_set(page_hidden);
        box_row += 5;
        ticks_wait(8, 0);
        page_hidden ^= 1;
    }
    scroll_rows = 0;
    back_row = 0;
    bats_stop();
}

/* CODE.1 0053:5558 */
void scene_5(void)
{
    int to_row;
    int i;
    int from_row;

    waves_load();
    scene = 6;
    sailor_pose = 0;
    for (i = 0; i < 3; i++) {
        ticks_keep();
        page_draw_set(page_hidden);
        sea_draw();
        back_row = (back_row + 0x46) % 0x4e;
        sailor_draw();
        text_area_clear();
        page_show_set(page_hidden);
        quit_check();
        ticks_wait(7, 0);
        page_hidden ^= 1;
    }
    from_row = sea_row;
    for (i = 0; i < 10; i++) {
        ticks_keep();
        page_draw_set(page_hidden);
        sea_row = from_row;
        sea_draw();
        sea_row += i * 3;
        back_row = (back_row + 0x3e) % 0x4e;
        to_row = sea_row;
        sailor_draw();
        text_area_clear();
        story_text_draw(story_texts[6]);
        page_show_set(page_hidden);
        quit_check();
        ticks_wait(7, 0);
        page_hidden ^= 1;
    }
    for (i = 0; i < 10; i++) {
        ticks_keep();
        page_draw_set(page_hidden);
        sea_row = from_row;
        sea_draw();
        sea_row = to_row;
        back_row = (back_row + 0x3e) % 0x4e;
        sailor_draw();
        text_area_clear();
        page_show_set(page_hidden);
        quit_check();
        ticks_wait(7, 0);
        page_hidden ^= 1;
    }
    sea_row = from_row;
    intro_picture_free();
}

/* CODE.1 0053:56b2 */
int actors_are_done(void)
{
    int i;
    int done;

    done = 1;
    for (i = 0; i < 3; i++)
        if (actors[i].busy)
            done = 0;
    return done;
}

/* CODE.1 0053:56da */
void scene_6(void)
{
    int i;

    scene = 0x62;
    hall_load(2);
    for (i = 0;; i++) {
        if (actors_are_done())
            break;
        ticks_keep();
        page_draw_set(page_hidden);
        if (i < 0x19)
            hall_draw(0, 0, 0, 5, 1, 4, 1, 1);
        else if (i < 0x1e)
            hall_draw(0, 0, 0, 0x1e - i, 0, 0, 1, 1);
        else if (i < 0x23)
            hall_draw(0, 0, 0, 0, 0, 0, 1, 1);
        else if (i < 0x28)
            hall_draw(0, 0, 1, 0, 0, 0, 1, 1);
        else if (i < 0x2d)
            hall_draw(0, 0, 2, 0, 0, 0, 0, 1);
        else if (i < 0x37)
            hall_draw(i - 0x2c, 0, 2, 0, 0, 0, 0, 1);
        else if (i < 0x41)
            hall_draw(0x40 - i, 0, 2, 0, 0, 0, 0, 1);
        else if (i < 0x46)
            hall_draw(0, 0, 1, 0, 0, 0, 0, 1);
        else
            hall_draw(0, 0, 0, 0, 0, 0, 0, 1);
        text_area_clear();
        if (i == 0)
            samples_stop();
        page_show_set(page_hidden);
        if (i < 0x1e)
            ticks_wait(8, 0);
        else
            ticks_wait(2, 0);
        page_hidden ^= 1;
    }
}

/* CODE.1 0053:58be */
void scene_7(void)
{
    int i;

    scene = 7;
    box_speed = 1;
    bats_start();
    box_pictures_set(picture_first + 4, picture_first + 5);
    box_row = 0x9a;
    back_row = 0;
    scroll_rows = 0;
    box_speed = 0;
    for (i = 0; i < 10; i++) {
        ticks_keep();
        page_draw_set(page_hidden);
        box_step();
        text_area_clear();
        if (i == 0)
            sample_play(first_sample + 2);
        page_show_set(page_hidden);
        ticks_wait(8, 0);
        page_hidden ^= 1;
    }
    bats_stop();
}

/* CODE.1 0053:5950 */
void scene_8(void)
{
    int i;

    scene = 8;
    castle_load(2);
    castle_row = -0x3a;
    for (i = 0; i < 3; i++) {
        ticks_keep();
        page_draw_set(page_hidden);
        box_step();
        if (i == 0)
            castle_draw(picture_first + 0x60, 0x78, 0x3a);
        if (i == 1)
            castle_draw(picture_first + 0x15, 0x80, 0x38);
        if (i == 2)
            castle_draw(picture_first + 0x61, 0x82, 0x52);
        text_area_clear();
        page_show_set(page_hidden);
        quit_check();
        ticks_wait(7, 0);
        page_hidden ^= 1;
    }
    page_draw_set(page_hidden);
    box_step();
    castle_draw(picture_first + 0x16, 0x6d, 0x32);
    sprites_draw_id(castle_row + 0x56, 0xe8, picture_first + 0x18);
    page_show_set(page_hidden);
    page_copy(page_hidden ^ 1);
    page_hidden ^= 1;
    for (i = 0; i < 10; i++) {
        ticks_keep();
        page_draw_set(page_hidden);
        bars_draw(i);
        after_bars(i);
        page_show_set(page_hidden);
        quit_check();
        ticks_wait(2, 0);
        page_hidden ^= 1;
    }
}

/* CODE.1 0053:5aa3 */
void scene_10(void)
{
    int i;

    scene = 10;
    bats_start();
    box_pictures_set(picture_first + 14, picture_first + 15);
    box_speed = 3;
    for (i = 0; i < 0x14; i++) {
        ticks_keep();
        page_draw_set(page_hidden);
        box_step();
        text_area_clear();
        if (i < 10)
            story_text_draw(story_texts[7]);
        else
            story_text_draw(story_texts[8]);
        page_show_set(page_hidden);
        box_row += 0x19;
        box_column -= 10;
        ticks_wait(8, 0);
        page_hidden ^= 1;
    }
    bats_stop();
}

/* CODE.1 0053:5b30 */
void scene_11(void)
{
    char far *memory;
    int i;

    scene = 0x61;
    sea_speed = -1;
    hall_load(3);
    memory = mem_allocate(0x8440L);
    page_draw_set(page_hidden);
    hall_draw(0, 0, 2, 0, 0, 0, 2, 1);
    drops_under[0] = pixel_get(drops[0].row + 0x38, drops[0].column);
    drops_under[1] = pixel_get(drops[1].row + 0x38, drops[1].column);
    text_area_clear();
    page_show_set(page_hidden);
    page_hidden ^= 1;
    resource_load(first_sample + 4);
    for (i = 0; splash_step != 4; i++) {
        ticks_keep();
        page_draw_set(page_hidden ^ 1);
        page_copy(page_hidden);
        page_draw_set(page_hidden);
        if (i == 10) {
            sample_repeat_end(1);
            sample_play(first_sample + 4);
        }
        drops_step();
        if (splash_step == 1)
            sample_play(first_sample + 3);
        page_show_set(page_hidden);
        quit_check();
        ticks_wait(2, 0);
        page_hidden ^= 1;
    }
    page_draw_set(page_hidden);
    hall_draw(0, 0, 1, 0, 0, 0, 2, 1);
    rect_get_cut(memory, 0x38, 0x3c, 0xb8, 0xb8);
    page_show_set(page_hidden);
    page_hidden ^= 1;
    sample_play(first_sample);
    for (i = 0; i < 14; i++) {
        ticks_keep();
        page_draw_set(page_hidden ^ 1);
        page_copy(page_hidden);
        page_draw_set(page_hidden);
        rect_put_cut(memory, 0x38, 0x3c, 0xb8, 0xb8);
        if (i % 2 == 0)
            sprite_draw_id(0, 0x68, 0x51, picture_first + 0x35);
        else
            sprite_draw_id(0, 0x38, 0x3c, picture_first + 0x36);
        page_show_set(page_hidden);
        quit_check();
        ticks_wait(3, 0);
        page_hidden ^= 1;
    }
    mem_free(memory);
    figures_free();
}

/* CODE.1 0053:5d93 */
void scene_play(void)
{
    scene_442f();
    scene_46b5();
    scene_487c();
    scene_4b14();
}

/* CODE.1 0053:5da4 */
void scene_14(void)
{
    int i;

    storm_starts = 1;
    pictures_load();
    for (i = 0; i < 6; i++) {
        clouds[i].row = 5 - rand() % 11 + i / 2 * 0x14 + 10;
        clouds[i].column = rand() % 0x140;
    }
    scene = 14;
    for (i = 0; i < 0x46; i++) {
        if (i == 10)
            storm_starts = 0;
        ticks_keep();
        page_draw_set(page_hidden);
        storm_sky_draw();
        lightning_draw();
        text_area_clear();
        if (storm_step > 4 && storm_step < 13)
            story_text_draw(story_texts[13]);
        if (storms[1].ends)
            story_text_draw(story_texts[14]);
        page_show_set(page_hidden);
        if (i == 0)
            palette_send(palette_intro);
        quit_check();
        ticks_wait(5, 0);
        page_hidden ^= 1;
    }
    music_fade_out();
}

/* CODE.1 0053:5e93 */
void scene_15(void)
{
    char shown[7];
    int part;
    u32 left;
    int sum;
    int i;

    scene = 0x10;
    for (i = 1; i < res_size; i++)
        if (first_songs + 4 != i && first_sample + 2 != i) {
            resource_unlock(i);
            resource_unload(i);
        }
    memset(shown, 1, 7);
    left = memory_left();
    left += (long)ems_memory_on << 14;
    part = left / 93000L;
    if (part != 7) {
        sum = 3;
        for (i = 0; i < 7; i++) {
            sum += part;
            if (sum >= 7) {
                shown[i] = 1;
                sum -= 7;
            } else
                shown[i] = 0;
        }
    }
    for (i = 0; i < 7; i++)
        if (shown[i]) {
            resource_load((i << 1) + picture_first + 0x6b);
            quit_check();
            resource_load((i << 1) + picture_first + 0x6c);
            quit_check();
        }
    sum = 0;
    memset(palette_next + 1, 0, 0x300);
    palette_send(palette_next);
    palette_load(palette_intro + 1, 0, 0, "COLORS.", 0x100);
    for (i = 6; i >= 3; i--)
        if (shown[i]) {
            ticks_keep();
            page_draw_set(page_hidden);
            sprites_draw_id(0x38, 0, (i << 1) + picture_first + 0x6b);
            sprites_draw_id(200, 0, (i << 1) + picture_first + 0x6c);
            text_area_clear();
            story_text_draw(story_texts[15]);
            page_show_set(page_hidden);
            page_hidden ^= 1;
            if (sum == 0) {
                palette_fade_in(palette_intro, 0, 0x100, 0, 0, 0);
                ticks_wait(0x48, 3);
            }
            sum++;
            ticks_wait(5, 0);
        }
    for (i = 4; i < 7; i++)
        if (shown[i]) {
            ticks_keep();
            page_draw_set(page_hidden);
            sprites_draw_id(0x38, 0, (i << 1) + picture_first + 0x6b);
            sprites_draw_id(200, 0, (i << 1) + picture_first + 0x6c);
            text_area_clear();
            story_text_draw(story_texts[15]);
            page_show_set(page_hidden);
            ticks_wait(5, 0);
            page_hidden ^= 1;
        }
    for (i = 6; i >= 0; i--)
        if (shown[i]) {
            ticks_keep();
            page_draw_set(page_hidden);
            sprites_draw_id(0x38, 0, (i << 1) + picture_first + 0x6b);
            sprites_draw_id(200, 0, (i << 1) + picture_first + 0x6c);
            text_area_clear();
            story_text_draw(story_texts[15]);
            page_show_set(page_hidden);
            ticks_wait(5, 0);
            page_hidden ^= 1;
        }
    for (i = 0; i < 0x20; i++) {
        ticks_keep();
        page_draw_set(page_hidden);
        sprites_draw_id(0x38, 0, picture_first + 0x6b);
        sprites_draw_id(200, 0, picture_first + 0x6c);
        if (i % 8 == 0)
            sprite_draw_id(0, 0x92, 0x85, picture_first + 0x1b);
        if (i >= 0x10)
            sprite_draw_id(0, 0xaa, 0x7d, picture_first + 0x1c);
        text_area_clear();
        page_show_set(page_hidden);
        ticks_wait(5, 0);
        page_hidden ^= 1;
    }
}

/* CODE.1 0053:6230 */
void scene_0(void)
{
    void far *upper;
    void far *lower;
    int row;
    int rows;

    upper = resource_get(title_picture + 13);
    lower = resource_get(title_picture + 14);
    rows = 0x17c;
    for (row = rows; row >= 0x14; row -= 0x14) {
        ticks_keep();
        page_draw_set(page_hidden ^ 1);
        rect_copy(page_hidden, 0x14, 0, 0, 0, rows, 0x140);
        page_draw_set(page_hidden);
        sprites_draw_between(row, 0, 0x17c, 0x18f, upper);
        sprites_draw_between(row + 200, 0, 0x17c, 0x18f, lower);
        page_show_set(page_hidden);
        page_hidden ^= 1;
        quit_check();
        ticks_wait(2, 0);
    }
    page_draw_set(page_hidden);
    sprites_draw_between(0, 0, 0, 0x18f, upper);
    sprites_draw_between(200, 0, 0, 0x18f, lower);
    page_show_set(page_hidden);
    page_hidden ^= 1;
    resource_unload(title_picture + 13);
    resource_unload(title_picture + 14);
    figures_load();
    bats_start();
    box_pictures_set(picture_first + 4, picture_first + 5);
    screen_hook_set(sky_colors_turn);
    sample_play(first_sample + 2);
    for (row = rows; row >= -0x78; row -= 0x14) {
        ticks_keep();
        page_draw_set(page_hidden);
        box_step();
        page_draw_set(page_hidden ^ 1);
        if (row > 0)
            rect_copy(page_hidden, 0x14, 0, 0, 0, row, 0x140);
        page_draw_set(page_hidden);
        sprites_draw_between(row, 0, 0, 0x18f, resource_get(title_picture + 15));
        page_show_set(page_hidden);
        page_hidden ^= 1;
        quit_check();
        ticks_wait(8, 0);
    }
}

/* CODE.1 0053:644b */
void story_start(void)
{
    int id;

    palette_clear();
    palette_load(palette_intro + 1, 0, 0x40, "COLORS.", 0x100);
    video_start(3);
    for (id = 0; id < res_size; id++)
        if (first_songs + 4 != id && first_sample + 2 != id) {
            resource_unlock(id);
            resource_unload(id);
        }
    message_font_set(0, 0x2f, 0x10);
    font_colors_set(0, 0x10, 0x50);
    page_draw_set(1);
    page_show_set(0);
    page_hidden = 1;
    back_column = 0;
    palette_send(palette_intro);
    quit_allow();
}

/* CODE.1 0053:6502 */
void drink_show(void)
{
    char far *memory;
    int i;

    story_start();
    palette_clear();
    hall_load(3);
    memory = mem_allocate(0x8440L);
    page_draw_set(page_hidden);
    hall_draw(0, 0, 1, 0, 0, 0, 2, 1);
    sprite_draw(0, 0x92, 0xd4, resource_get(picture_first + 0x69));
    rect_get_cut(memory, 0x38, 0x3c, 0xb8, 0xb8);
    page_show_set(page_hidden);
    palette_fill(palette_intro + 1, 0x90, 0, 0, 0, 0x10);
    palette_fade_in(palette_intro, 0, 0xff, 0, 0, 0);
    page_hidden ^= 1;
    sample_play(first_sample);
    for (i = 0; i < 14; i++) {
        ticks_keep();
        page_draw_set(page_hidden ^ 1);
        page_copy(page_hidden);
        page_draw_set(page_hidden);
        rect_put_cut(memory, 0x38, 0x3c, 0xb8, 0xb8);
        if (i % 2 == 0)
            sprite_draw_id(0, 0x68, 0x51, picture_first + 0x35);
        else
            sprite_draw_id(0, 0x38, 0x3c, picture_first + 0x36);
        page_show_set(page_hidden);
        quit_check();
        ticks_wait(3, 0);
        page_hidden ^= 1;
    }
    ticks_wait(0x36, 0);
    palette_fade_out(palette_intro, 0, 0xff, 0, 0, 0);
    mem_free(memory);
}

/* CODE.1 0053:66e0 */
void scene_free(void)
{
    int id;

    for (id = 1; id < res_size; id++)
        if (first_songs + 4 != id && first_sample + 2 != id && picture_first + 1 != id && picture_first + 2 != id && id != picture_first) {
            resource_unlock(id);
            resource_unload(id);
        }
}

/* CODE.1 0053:6732 */
void story_show(void)
{
    story_start();
    view_limits_set(0x38, 0, 0x157, 0x13f);
    scene_0();
    scene_1();
    scene_free();
    scene_2();
    scene_free();
    scene_3();
    scene_free();
    scene_3b();
    scene_free();
    scene_4();
    scene_free();
    scene_5();
    scene_free();
    scene_6();
    scene_free();
    scene_7();
    scene_free();
    scene_8();
    scene_free();
    scene_10();
    scene_free();
    scene_11();
    scene_free();
    scene_play();
    scene_free();
    scene_14();
    scene_free();
    scene_15();
    music_fade_out();
    view_limits_set(0, 0, 0x18f, 0x13f);
}
