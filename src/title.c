/* options: -mm -zCINTRO_TEXT */
/* The start of the intro, and the titles (program CODE.1). */
#include <stdlib.h>
#include <string.h>
#include "engine.h"
#include "intro.h"

void far *credit_pictures[10]; /* 27b6 */
int first_sample; /* 27de */
int first_songs; /* 27e0 */
int title_picture; /* 27e2 */
char title_colors[2][30]; /* 27e4 */
int picture_first; /* 2820 */
int frame_pictures; /* 2822 */

char palette_intro[0x301] = { 0xff };
char palette_next[0x301] = { 0xff };
char palette_work[0x301] = { 0xff };
int page_hidden = 1;
int title_look = 0;
u8 leave_text = 0;
u32 lights_time = 0;
u32 look_time = 0;
int title_color_now = 0;

/* CODE.1 0053:0004 */
void title_lights(void)
{
    if (ticks_now() > lights_time) {
        if (rand() % 2 != title_color_now) {
            title_color_now ^= 1;
            palette_set(0x40, 7, title_colors[title_color_now]);
            palette_set(0x13, 1, title_colors[title_color_now] + 21);
            palette_set(0x58, 1, title_colors[title_color_now] + 24);
            palette_set(0x60, 1, title_colors[title_color_now] + 27);
        }
        lights_time = ticks_now() + 1;
    }
    if (ticks_now() > look_time) {
        if (title_look == 0x13)
            title_look = 0;
        else if (look_time && rand() % 0x14 < 10)
            title_look = 0x13 - title_look;
        look_time = ticks_now() + 0x24;
    }
}

/* CODE.1 0053:010e */
void palette_fade_part(char *palette, int first, int last, int red, int green, int blue)
{
    u8 color[3];
    register int step;
    int from;

    from = first;
    color[0] = red;
    color[1] = green;
    color[2] = blue;
    last = last - from + 1;
    palette_copy(palette_work + 1, 0, palette + 1, 0, 0x100);
    for (step = 0x3f; step >= 0; step--) {
        palette_mix(palette_work + 1, from, last, step, 6, color);
        palette_send(palette_work);
        palette_copy(palette_work + 1, from, palette + 1, from, last);
    }
}

/* CODE.1 0053:0198 */
void company_show(void)
{
    char color[3] = { 0, 0, 0 };
    void far *picture;
    int i;
    int step;

    page_push(page_shown);
    rect_fill(0, 0, 200, 0x140, 0);
    sprite_draw(0, 0x1d, 0x1f, resource_get(picture_first + 0x6a));
    memset(palette_next + 1, 0, 0x300);
    palette_copy(palette_next + 1, 0x20, palette_intro + 1, 0x20, 15);
    palette_copy(palette_next + 1, 0x30, palette_intro + 1, 0x20, 15);
    palette_send(palette_next);
    if (config->sound_on) {
        sample_play(first_sample + 0x36);
        ticks_keep();
        resource_load(first_sample + 0x35);
        ticks_wait(0x58, 0);
        sample_play(first_sample + 0x35);
        ticks_keep();
        resource_load(first_sample + 0x34);
        ticks_wait(0x3e, 0);
        sample_play(first_sample + 0x34);
        ticks_wait(0x51, 0);
    } else
        ticks_wait(0x90, 3);
    sample_play(first_sample + 10);
    palette_fade_part(palette_next, 0x30, 0x40, 0, 0, 0);
    page_draw_set(page_shown ^ 1);
    picture = sprite_grab(0x1e, 0, 0x3c, 0x140, 0xff);
    for (step = 0; step < 3; step++)
        text_draw_middle(step * 10 + 0x1e, 0, 0x140, company_lines[step], 1);
    text_place_set(0x46, 200);
    text_draw(company_name, 1);
    text_place_set(0x50, 200);
    text_draw(company_word, 1);
    memset(palette_next + 1, 0, 0x300);
    palette_copy(palette_next + 1, 0x20, palette_intro + 1, 0x20, 15);
    page_copy(page_shown);
    sprite_draw(0, 0x1e, 0, picture);
    sprites_free(picture);
    page_draw_set(page_shown);
    if (config->sound_on) {
        ticks_wait(0x12, 0);
        sample_play(first_sample + 0x30);
        ticks_keep();
        resource_load(first_sample + 0x31);
        ticks_wait(0x51, 0);
        sample_play(first_sample + 0x31);
        ticks_keep();
        resource_load(first_sample + 0x32);
        ticks_wait(0x3e, 0);
        sample_play(first_sample + 0x32);
        ticks_wait(0x90, 0);
    } else
        ticks_wait(0x90, 3);
    memset(palette_next + 1, 0, 0x300);
    palette_copy(palette_next + 1, 0x13, palette_intro + 1, 0x13, 1);
    palette_copy(palette_next + 1, 0x58, palette_intro + 1, 0x58, 1);
    palette_copy(palette_next + 1, 0x60, palette_intro + 1, 0x60, 1);
    palette_copy(palette_next + 1, 0x40, palette_intro + 1, 0x40, 7);
    palette_mix(palette_next + 1, 0, 0x100, 3, 3, color);
    resource_load(first_sample + 1);
    for (step = 0; step < 2; step++) {
        palette_set(0x40, 7, palette_next + 1 + 0x40 * 3);
        palette_set(0x13, 1, palette_next + 1 + 0x13 * 3);
        palette_set(0x58, 1, palette_next + 1 + 0x58 * 3);
        palette_set(0x60, 1, palette_next + 1 + 0x60 * 3);
        sample_play(first_sample + 1);
        ticks_wait(1, 0);
        palette_set(0x40, 7, palette_next + 1);
        palette_set(0x13, 1, palette_next + 1);
        palette_set(0x58, 1, palette_next + 1);
        palette_set(0x60, 1, palette_next + 1);
        ticks_wait(rand() % 30 + 10, 0);
    }
    for (step = 1; step <= 0x3f; step++) {
        palette_copy(palette_next + 1, 0, palette_intro + 1, 0, 0x100);
        for (i = 0; i < 0x100; i++)
            if (i >= 0x20 && i <= 0x2e) {
                if (step < 0x20)
                    palette_mix(palette_next + 1, i, 1, 0x3f - (step << 1), 6, color);
                else if (step == 0x20 && i == 0x20) {
                    page_draw_set(page_shown ^ 1);
                    page_copy(canvas_page ^ 1);
                    page_draw_set(canvas_page ^ 1);
                    page_pop();
                    palette_copy(palette_next + 1, 0x20, palette_intro + 1, 0x20, 15);
                }
            } else if (i == 0x13)
                palette_copy(palette_next + 1, i, title_colors[title_color_now], 7, 1);
            else if (i == 0x58)
                palette_copy(palette_next + 1, i, title_colors[title_color_now], 8, 1);
            else if (i == 0x60)
                palette_copy(palette_next + 1, i, title_colors[title_color_now], 9, 1);
            else if (i >= 0x40 && i <= 0x46)
                palette_copy(palette_next + 1, i, title_colors[title_color_now], i - 0x40, 1);
            else
                palette_mix(palette_next + 1, i, 1, step, 6, color);
        palette_send(palette_next);
        if (step == 1)
            sample_play(first_sample + 1);
        if (step == 2) {
            music_play(first_songs + 4, -1);
            music_length_set(0x20);
        }
        title_lights();
        quit_check();
    }
    palette_send(palette_intro);
}

/* CODE.1 0053:0817 */
void title_prepare(void)
{
    char color[3] = { 0, 0, 0 };
    int i;

    palette_load(palette_intro + 1, 0, 0x20, "COLORS.", 0x100);
    for (i = 0; i < 2; i++) {
        palette_copy(title_colors[i], 0, palette_intro + 1, 0x40, 7);
        palette_copy(title_colors[i], 7, palette_intro + 1, 0x13, 1);
        palette_copy(title_colors[i], 8, palette_intro + 1, 0x58, 1);
        palette_copy(title_colors[i], 9, palette_intro + 1, 0x60, 1);
        palette_mix(title_colors[i], 0, 10, (i << 2) + 0x3b, 6, color);
    }
    page_draw_set(page_hidden);
    page_show_set(page_hidden ^ 1);
    sprites_draw_id(0, 0, title_picture);
    sprites_draw_id(0x33, 0x108, title_picture + 0x10);
    page_copy(3);
    sprites_draw_id(0x5d, 0x40, title_picture + 1);
    page_copy(2);
    sprites_draw_id(0x34, 0x86, title_picture + 5);
    company_show();
    screen_hook_set(title_lights);
}

/* CODE.1 0053:09a4 */
void title_slide_in(void)
{
    int i;

    for (i = 0x140; i >= 0x107; i--) {
        ticks_keep();
        page_draw_set(2);
        rect_copy(page_hidden, 0x33, 0x108, 0x33, 0x108, 0x25, 0x38);
        page_draw_set(page_hidden);
        sprites_draw_below(0x33, i, resource_get((i == 0x107 ? 1 : 0) + title_picture + 0x11));
        sprites_draw_id(0x33, 0x108, title_picture + 0x10);
        page_show_set(page_hidden);
        page_hidden ^= 1;
        ticks_wait(3, 0);
    }
    ticks_wait(0x24, 3);
    for (i = 0; i < 5; i++) {
        ticks_keep();
        page_draw_set(2);
        rect_copy(page_hidden, 0x33, 0x108, 0x33, 0x108, 0x25, 0x38);
        page_draw_set(page_hidden);
        sprites_draw_id(0x33, 0x107, title_picture + i + 0x13);
        sprites_draw_id(0x33, 0x108, title_picture + 0x10);
        page_show_set(page_hidden);
        page_hidden ^= 1;
        ticks_wait(3, 0);
    }
}

/* CODE.1 0053:0af9 */
void title_fly_in(void)
{
    int picture;
    int i;
    int j;
    int to_row;
    int to_column;
    int down;
    int right;
    int sum;
    int column;
    int row;

    sum = 0;
    picture = 0;
    row = 0x3a;
    to_row = 0x2a;
    column = 0x118;
    to_column = 0xa0;
    for (i = 0; i < 10; i++) {
        ticks_keep();
        page_draw_set(2);
        page_copy(page_hidden);
        page_draw_set(page_hidden);
        sprites_draw_scaled(0, 0x118 - column + 0x14, 0x8c, resource_get(title_picture + picture + 2), row - ((0x118 - column + 0x14) * 0x51 + 0x46) / 0x8c / 2, column - ((0x118 - column + 0x14) * 0x70 + 0x46) / 0x8c / 2);
        sprites_draw_id(0x34, 0x86, title_picture + title_look + 5);
        picture ^= 1;
        page_show_set(page_hidden);
        page_hidden ^= 1;
        quit_check();
        ticks_wait(3, 0);
    }
    do {
        ticks_keep();
        page_draw_set(2);
        page_copy(page_hidden);
        page_draw_set(page_hidden);
        down = 5 - rand() % 10;
        right = 5 - rand() % 10;
        down = (abs(down) * (0x118 - column + 0x14) + 0x46) / 0x8c * sign(down);
        right = (abs(right) * (0x118 - column + 0x14) + 0x46) / 0x8c * sign(right);
        sprites_draw_scaled(0, 0x118 - column + 0x14, 0x8c, resource_get(title_picture + picture + 2), row - ((0x118 - column + 0x14) * 0x51 + 0x46) / 0x8c / 2 + down, column - ((0x118 - column + 0x14) * 0x70 + 0x46) / 0x8c / 2 + right);
        sprites_draw_id(0x34, 0x86, title_picture + title_look + 5);
        picture ^= 1;
        page_show_set(page_hidden);
        page_hidden ^= 1;
        quit_check();
        ticks_wait(3, 0);
        for (j = 0; j < 3; j++) {
            sum += 0x10;
            column--;
            if (sum >= 0x78) {
                sum -= 0x78;
                row--;
            }
            if (row == to_row && column == to_column)
                break;
        }
    } while (row != to_row && column != to_column);
    while (row < 0x9b) {
        ticks_keep();
        page_draw_set(2);
        page_copy(page_hidden);
        page_draw_set(page_hidden);
        sprites_draw_below(row - 0x28, column - 0x38, resource_get(title_picture + picture + 2));
        picture ^= 1;
        sprites_draw_id(0x5d, 0x40, title_picture + 1);
        sprites_draw_id(0x34, 0x86, title_picture + 5);
        page_show_set(page_hidden);
        page_hidden ^= 1;
        quit_check();
        ticks_wait(3, 0);
        row += 10;
    }
}

/* CODE.1 0053:0e3e */
void title_letters_step(int row, int n, void far *left, void far *right, int *done)
{
    int i;
    int j;

    page_draw_set(page_hidden);
    ticks_keep();
    for (i = row, j = 0; row + 0x54 > i; i++, j++) {
        if (i < 0 || i > 199)
            continue;
        sprite_draw(j, i, 0, left);
        sprite_draw(j, i, 0xa0, right);
    }
    if (i < 200)
        rect_fill(i, 0, 200 - i, 0x140, 0);
    if (n == 0) {
        sprites_draw_id(0x5d, 0x40, title_picture + 1);
        sprites_draw_id(0x34, 0x86, title_picture + 5);
    } else if (n >= 5) {
        sprites_draw_id(0x34, 0x4c, title_picture + 10);
        if (!*done) {
            page_copy(2);
            *done = 1;
        }
        sprites_draw_id(0x67, 0x38, title_picture + 11);
    } else {
        sprites_draw_id(0x5d, 0x40, title_picture + 1);
        if (n <= 2) {
            sprites_draw_id(0x34, 0x86, title_picture + 6);
            if (n == 2)
                sprites_draw_id(0x4f, 0x94, title_picture + 9);
        } else
            sprites_draw_id(0x34, 0x86, title_picture + n + 4);
    }
    page_show_set(page_hidden);
    page_hidden ^= 1;
    quit_check();
    ticks_wait(5, 0);
}

/* CODE.1 0053:0fcd */
void title_step(int row)
{
    page_draw_set(2);
    rect_copy(page_hidden, 0x67, 0x38, 0x67, 0x38, 0x61, 0x48);
    page_draw_set(page_hidden);
    sprites_draw_on_screen(row, 0x38, resource_get(title_picture + 11));
    page_show_set(page_hidden);
    page_hidden ^= 1;
    quit_check();
}

/* CODE.1 0053:103a */
void title_letters_show(void)
{
    int step;
    int n;
    int done;
    char color[3] = { 0, 0, 0 };
    void far *copy;
    void far *picture;
    int row;
    int count;

    picture = resource_get(title_picture + 4);
    copy = sprites_copy(picture, 1);
    done = 0;
    for (row = 200, n = 0, count = 0; row > -0x54; row -= 8, count++) {
        title_letters_step(row, n / 3, copy, picture, &done);
        if (count == 14)
            n = 3;
        if (count >= 0x14 && count < 0x1a)
            n = 6;
        if (count >= 0x1a)
            n++;
    }
    sprites_free(copy);
    page_draw_set(page_hidden ^ 1);
    page_copy(page_hidden);
    page_draw_set(page_hidden);
    for (row = 0x68; row <= 200; row += (row - 0x68) / 4 + 4)
        title_step(row);
    screen_hook_set(0);
    palette_copy(palette_next + 1, 0, palette_intro + 1, 0, 0x100);
    palette_mix(palette_next + 1, 1, 5, 0, 3, color);
    palette_send(palette_next);
    page_draw_set(page_hidden ^ 1);
    page_copy(page_hidden);
    page_copy(2);
    page_draw_set(page_hidden);
    picture = resource_get(title_picture + 12);
    copy = sprites_copy(picture, 1);
    for (row = -0x50; row <= 0x50; row += 0x10) {
        ticks_keep();
        page_draw_set(2);
        page_copy(page_hidden);
        page_draw_set(page_hidden);
        sprites_draw_below(0x35, row, copy);
        sprites_draw_below(0x1c, 0xa0 - row, picture);
        if (row >= 0) {
            palette_copy(palette_next + 1, 0, palette_intro + 1, 0, 0x100);
            palette_mix(palette_next + 1, 0, 0x100, 8 - row / 10, 3, color);
        }
        page_show_set(page_hidden);
        if (row >= 0)
            palette_send(palette_next);
        page_hidden ^= 1;
        if (row == -0x50)
            for (step = 1; step <= 8; step++) {
                palette_copy(palette_next + 1, 0, palette_intro + 1, 0, 0x100);
                palette_mix(palette_next + 1, 1, 6, step, 3, color);
                palette_send(palette_next);
            }
        quit_check();
        ticks_wait(4, 0);
    }
    sprites_free(copy);
    pages_clear();
}

char turn_way = 1;
char turn_count = 0;

/* CODE.1 0053:1313 */
void title_show(void)
{
    int i;

    video_start(1);
    message_font_set(1, 0x2f, 9);
    font_colors_set(1, 0x10, 0x10);
    title_prepare();
    for (i = 1; i < 26; i++)
        resource_load(title_picture + i);
    title_slide_in();
    title_fly_in();
    title_letters_show();
}

/* CODE.1 0053:136f */
int credit_lines_draw(int top, int bottom)
{
    int i;

    resource_load(title_picture + 0x1b);
    music_stop();
    music_play(first_songs + 2, -1);
    for (i = 0; i < 0x140; i++) {
        sprite_draw_cut_id(0, top - 7, i, title_picture + 0x1a);
        if (i < 0x120)
            sprite_draw_cut_id(1, bottom - 7, 0x13f - i - 0x10, title_picture + 0x1a);
        else if (i == 0x120)
            sprites_draw_part(0x3c, 0x11, 0, 0x1e, resource_get(title_picture + 0x1b));
        else if (i == 0x131)
            sprites_draw_part(0x2f, 9, 0x1e, -1, resource_get(title_picture + 0x1b));
        if (!(i & 3))
            page_show_set(page_hidden);
        quit_check();
        if (escape_pressed())
            return 1;
    }
    return 0;
}

/* CODE.1 0053:146f */
void credit_first(void)
{
    sprites_t far *sprites = resource_get(title_picture + 0x1d);

    palette_fade_out(palette_intro, 0, 0xff, 0, 0, 0);
    pages_clear();
    sprites_draw(200 - (sprites->count >> 1), 0xa0 - (sprites->width << 3) / 2, sprites);
    palette_fade_in(palette_intro, 0, 0xff, 0, 0, 0);
    ticks_wait(0x36, 3);
}

/* CODE.1 0053:1510 */
void credit_second(void)
{
    sprites_t far *sprites;

    palette_load(palette_next + 1, 0, 0x30, "COLORS.", 0x100);
    sprites = resource_get(title_picture + 0x1e);
    palette_fade_out(palette_intro, 0, 0xff, 0, 0, 0);
    pages_clear();
    sprites_draw(200 - (sprites->count >> 1), 0xa0 - (sprites->width << 3) / 2, sprites);
    palette_fade_in(palette_next, 0, 0xff, 0, 0, 0);
    ticks_wait(0x36, 3);
}

/* CODE.1 0053:15cc */
void credit_third(void)
{
    sprites_t far *sprites = resource_get(title_picture + 0x20);

    palette_fade_out(palette_next, 0, 0xff, 0, 0, 0);
    pages_clear();
    sprites_draw(200 - (sprites->count >> 1), 0xa0 - (sprites->width << 3) / 2, sprites);
    palette_fade_in(palette_intro, 0, 0xff, 0, 0, 0);
    ticks_wait(0x7e, 7);
    palette_fade_out(palette_intro, 0, 0xff, 0, 0, 0);
    music_fade_out();
    music_stop();
}

/* CODE.1 0053:1693 */
void title_colors_turn(void)
{
    char color[3];
    char *first = palette_next + 1 + 0xd0 * 3;
    char *second = palette_next + 1 + 0xd1 * 3;
    char *last = palette_next + 1 + 0xff * 3;

    if (turn_way == 1) {
        memmove(color, first, 3);
        memmove(first, second, 0x8d);
        memmove(last, color, 3);
        palette_set(0xd0, 0x30, first);
    } else {
        memmove(color, last, 3);
        memmove(second, first, 0x8d);
        memmove(first, color, 3);
        palette_set(0xd0, 0x30, first);
    }
    turn_count += turn_way;
    if (abs(turn_count) == 0x30) {
        turn_way = -turn_way;
        turn_count = 0;
    }
}

/* CODE.1 0053:175d */
void credit_zoom(void)
{
    int row;
    void far *picture;
    register int i;
    register int way;

    memmove(palette_next, palette_intro, 0x301);
    page_hidden = canvas_page ^ 1;
    picture = resource_get(title_picture + 0x1f);
    for (i = 0; i < 10; i++) {
        page_draw_set(page_hidden);
        rect_fill(0, 0, 400, 0x140, 0);
        row = (i * 0x5f + 5) / 10;
        if (i == 9)
            sprites_draw(row + 0x23, 0, picture);
        else
            sprite_draw(0, row + 0x23, 0, credit_pictures[i]);
        page_show_set(page_hidden);
        title_colors_turn();
        page_hidden ^= 1;
        quit_check();
    }
    for (i = 0; i < 10; i++)
        sprites_free(credit_pictures[i]);
    way = turn_way;
    for (i = 0; i < 3 && !key_pressed();) {
        title_colors_turn();
        ticks_wait(1, 0);
        if (turn_way != way) {
            way = turn_way;
            i++;
        }
    }
}

/* CODE.1 0053:1894 */
int credits_show(void)
{
    void far *picture;
    int i;

    picture = resource_get(title_picture + 0x1f);
    for (i = 10; i < 20; i++) {
        credit_pictures[i - 10] = sprites_scale(1, 0, i, 20, picture);
        sprites_free(credit_pictures[i - 10]);
    }
    for (i = 10; i < 20; i++)
        credit_pictures[i - 10] = sprites_scale(1, 0, i, 20, picture);
    resource_load(title_picture + 0x1a);
    resource_load(title_picture + 0x1b);
    resource_load(title_picture + 0x1c);
    video_start(3);
    message_font_set(0, 0x3c, 0x10);
    font_colors_set(0, 0x10, 0x40);
    pages_clear();
    picture = resource_get(title_picture + 0x1c);
    page_draw_set(page_hidden);
    page_show_set(page_hidden);
    palette_load(palette_intro + 1, 0, 0x70, "COLORS.", 0x100);
    palette_fill(palette_next + 1, 0, 0, 0, 0, 0x100);
    palette_copy(palette_next + 1, 0x50, palette_intro + 1, 0x50, 0x40);
    palette_send(palette_next);
    if (credit_lines_draw(0x154, 0x49)) {
        palette_fade_out(palette_next, 0, 0xff, 0, 0, 0);
        pages_clear();
        for (i = 0; i < 10; i++)
            sprites_free(credit_pictures[i]);
        return 0;
    }
    palette_copy(palette_next + 1, 0, palette_intro + 1, 0, 0x100);
    palette_fill(palette_next + 1, 0x90, 0, 0, 0, 0x40);
    sprites_draw_part(0x28, 0, 0, 0x46, picture);
    sprites_draw_part(0x154, 0, 0x46, 6, picture);
    page_draw_set(page_shown);
    rect_fill(0x6c, 0, 0xdc, 0x140, 0);
    palette_fade_in(palette_next, 0, 0x4f, 0, 0, 0);
    palette_send(palette_intro);
    credit_zoom();
    credit_first();
    credit_second();
    credit_third();
    palette_clear();
    return 1;
}

/* CODE.1 0053:1b42 */
int file_word_at(int at, int file)
{
    file_seek(at, 0, file);
    file_read(&file, 2, file);
    return file;
}

/* CODE.1 0053:1b71 */
void intro_start(int mode)
{
    int file;

    message_font_set(0, 0x2f, 0x10);
    font_colors_set(0, 0x10, 0x10);
    file = file_open("INIT");
    title_picture = file_word_at(0, file);
    first_songs = file_word_at(8, file);
    first_sample = file_word_at(0x28, file);
    picture_first = title_picture + 0x29;
    frame_pictures = title_picture + 0x21;
    file_close(file);
    video_start(mode);
    page_draw_set(1);
    page_show_set(0);
    page_hidden = 1;
}

/* CODE.1 0053:1c0d */
void intro_leave(int code, u8 how)
{
    screen_hook_set(0);
    config->kind = how;
    engine_stop();
    if (leave_text) {
        video_start(0xff);
        exit(1);
    } else
        exit(code);
}

/* CODE.1 0053:1c52 */
void main(int count)
{
    if (count == 2) {
        engine_start("RESOURCE.");
        if (config->kind == 0 || config->kind == 2 || config->kind == 3) {
            if (config->kind == 3) {
                intro_start(3);
                drink_show();
            }
            intro_start(0);
            resource_load(first_songs + 4);
            resource_lock(first_songs + 4);
            resource_load(first_sample + 2);
            resource_lock(first_sample + 2);
            if (config->kind == 0)
                credits_show();
            title_show();
            story_show();
            intro_leave(0, 1);
        } else if (config->kind == 1) {
            leave_text = 1;
            intro_start(3);
            intro_end();
        }
    } else if (count == 3) {
        leave_text = 1;
        engine_start("RESOURCE.");
        intro_start(3);
        intro_end();
    } else if (count == 4) {
        engine_start("RESOURCE.");
        intro_start(3);
        drink_show();
        intro_leave(10, 0);
    }
    print("Bad command or file name\n\r");
    exit(1);
}
