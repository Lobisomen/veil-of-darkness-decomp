/* options: -mm -O -Z -zCGAME2_TEXT */
/* The copy protection: five pictures of objects from the manual. */
#include <stdlib.h>
#include "engine.h"
#include "game.h"

int code_given[5]; /* 93b6 */
int code_right[5]; /* 93c0 */

int code_pictures[12] = {
    56, 10, 11, 43, 22, 29, 58, 4, 49, 30, 20, 28
};
int code_order[12] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 };

/* CODE.2 0dd5:3dbc */
int code_check(void)
{
    int i;

    for (i = 0; i < 5; i++) {
        if (i == 2)
            game.story[COUNTDOWN] = 0;
        if (code_given[i] != code_right[i])
            return 0;
    }
    config->code_known = 1;
    return 1;
}

/* CODE.2 0dd5:3df5 */
void near pascal code_make(int seed)
{
    int a;
    int i;
    int b;

    a = seed + 0x65;
    for (i = 1; i <= 5; i++) {
        b = (i + seed + 100) % 5;
        code_given[i - 1] = (a * b * b * b + b * 0x45 + a * 0x2f) % 0x8b % 12;
    }
}

/* CODE.2 0dd5:3e64 */
void near code_shuffle(void)
{
    int kept;
    int i;
    int j;

    for (i = 0; i < 12; i++) {
        j = rand() % 12;
        kept = code_order[j];
        code_order[j] = code_order[i];
        code_order[i] = kept;
    }
}

/* CODE.2 0dd5:3eaf */
void near pascal code_draw(int fade, int number)
{
    register int i;
    register int j;

    sprite_mirror(0, resource_get(first_numbers.panel_pictures + 0x16));
    resource_lock(first_numbers.panel_pictures + 0x16);
    code_shuffle();
    if (fade)
        palette_fade_out(palette_game, 0, 0xff, 0, 0, 0);
    split_set(game.split_now = 200);
    page_draw_set(1);
    view_limits_set(0, 0, 0xc7, 0x13f);
    for (i = 0; i < 7; i++)
        for (j = 0; j < 5; j++) {
            sprite_draw_cut_id(0, i << 5, j << 6, first_numbers.floor_pictures + 11);
            sprite_draw_cut_id(0, (i << 5) - 0x10, (j << 6) + 0x20, first_numbers.floor_pictures + 11);
        }
    i = text_width(text_get(0xe3), 1) + text_width(text_get(0xe4), 1) + text_width(int_text(number + 1), 1);
    text_place_set(4, 0xa0 - i / 2);
    text_draw(text_get(0xe3), 1);
    text_draw(int_text(number + 1), 1);
    text_draw(text_get(0xe4), 1);
    text_draw_middle(14, 0, 0x140, text_get(0xe5), 1);
    for (i = 0; i < 12; i++)
        sprite_draw_id(0, i / 6 * 0x34 + 0x18, i % 6 * 0x32 + 8, code_pictures[code_order[i]] + first_numbers.panel_pictures);
    frame_draw(0x8b, 10, 0x32, 0xfc, 0x18, 0, 0);
    sprite_draw_id(7, 0x9c, 0x116, 2);
    rect_copy(3, 0, 0, 0, 0, 200, 0x140);
    page_show_set(1);
    screen_hook_set(0);
    palette_fade_in(palette_game, 0, 0xff, 0, 0, 0);
    cursor_blink(0);
}

/* CODE.2 0dd5:4122 */
void code_frame_draw(int n, int color)
{
    frame_draw(n / 6 * 0x34 + 0x17, n % 6 * 0x32 + 8, 0x32, 0x30, 0xff, color, 0);
}

/* CODE.2 0dd5:4163 */
void code_frame_restore(int n)
{
    int row;
    int column;

    row = n / 6 * 0x34 + 0x17;
    column = n % 6 * 0x32 + 8;
    page_push(3);
    rect_copy(1, row, column, row, column, 0x32, 0x30);
    page_pop();
}

/* CODE.2 0dd5:41b8 */
void near pascal code_choose(int place, int n)
{
    void far *sprites;

    sprites = sprites_scale(0, 0, 1, 1, resource_get(code_pictures[code_order[n]] + first_numbers.panel_pictures));
    sprite_recolor(0, colors_moved, sprites);
    pointer_free();
    code_right[place] = code_order[n];
    sprite_draw(0, 0x8c, place * 0x32 + 12, sprites);
    sprites_free(sprites);
    pointer_keep_in_view(0);
}

/* CODE.2 0dd5:4256 */
void near pascal code_forget(int place)
{
    int column;

    column = place * 0x32 + 12;
    pointer_free();
    code_right[place] = 0;
    page_push(3);
    rect_copy(1, 0x8c, column, 0x8c, column, 0x30, 0x30);
    page_pop();
    pointer_keep_in_view(0);
}

/* CODE.2 0dd5:42ac */
void code_ask(int fade)
{
    int key;
    int number;
    int count;
    int by_key;
    int tries;
    register int now;
    register int next;

    palette_shift_set(0x10);
    number = rand() % 50;
    code_make(number);
    code_draw(fade, number);
    pointer_keep_in_view(0);
    if (pointer_switched_on)
        now = -1;
    else
        code_frame_draw(now = 0, 0);
    count = 0;
    tries = 0;
    for (;;) {
        next = now;
        key = 0;
        by_key = 0;
        cursor_blink(1);
        if (pointer_switched_on) {
            pointer_follow();
            if (pointer_at_row >= 0x18 && pointer_at_row < 0x7c && pointer_at_column >= 8 && pointer_at_column < 0x134) {
                next = (pointer_at_row - 0x18) / 0x34 * 6;
                next += (pointer_at_column - 8) / 0x32;
                by_key = 0;
                if (pointer_buttons_held & 1)
                    key = 13;
            } else if (pointer_at_row >= 0x9c && pointer_at_row < 0xac && pointer_at_column >= 0x116 && pointer_at_column < 0x126) {
                if (pointer_buttons_held & 1)
                    key = 8;
            } else
                next = -1;
            if (pointer_buttons_held & 2)
                key = 8;
            if (key)
                mouse_release_wait();
        }
        if (key || key_pressed()) {
            if (!key) {
                key = key_wait();
                key_last_clear();
                key_repeat();
                by_key = 1;
            }
            switch (key) {
            case 0x148:
                if (now >= 6)
                    next = now - 6;
                break;
            case 0x150:
                if (now < 6)
                    next = now + 6;
                break;
            case 0x14d:
                if (now < 11)
                    next = now + 1;
                break;
            case 0x14b:
                if (now > 0)
                    next = now - 1;
                break;
            case 0x147:
            case 0x149:
                if (now)
                    next = 0;
                break;
            case 0x14f:
            case 0x151:
                if (now != 11)
                    next = 11;
                break;
            case 8:
                if (count > 0) {
                    code_forget(--count);
                }
                break;
            case 13:
                if (now != -1) {
                    code_choose(count, now);
                    if (++count == 5) {
                        ticks_wait(0x12, 3);
                        if (code_check())
                            goto end;
                        if (++tries == 3) {
                            palette_fade_out(palette_game, 0, 0xff, 0, 0, 0);
                            engine_leave(1);
                        }
                        code_forget(4);
                        code_forget(3);
                        code_forget(2);
                        code_forget(1);
                        code_forget(0);
                        count = 0;
                    }
                }
                break;
            }
        }
        if (now != next) {
            pointer_free();
            if (now != -1)
                code_frame_restore(now);
            now = next;
            if (now != -1)
                code_frame_draw(now, by_key);
            pointer_keep_in_view(0);
        }
    }
end:
    pointer_free();
    palette_fade_out(palette_game, 0, 0xff, 0, 0, 0);
    page_show_set(0);
    resource_unlock(first_numbers.panel_pictures + 0x16);
}
