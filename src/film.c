/* options: -mm -zCINTRO_TEXT */
/* The film at the end of the intro, from the file RES1, and the credits (program CODE.1). */
#include <string.h>
#include "engine.h"
#include "intro.h"

int intro_file; /* 29ac */
char unused_end[8]; /* 29ae: nothing in the program refers to it */
void far *end_images[5]; /* 29b6 */
int name_column; /* 29ca */
int name_height; /* 29cc */
int name_columns; /* 29ce */

void far *intro_buffer = 0;
/* For the pictures from number 1 on. */
u8 film_waits[26] = {
    54, 9, 9, 36, 9, 36, 36, 4, 4, 4, 9, 27, 18, 18, 36, 9, 9, 9, 18, 4, 18, 9, 9, 9, 36, 90
};
int intro_running = 1;
int name_wait = 0;
int end_first_on = 0;
int end_second_on = 0;
int end_first_wait = 0;
int end_second_wait = 0;
int unused_film = 0;
int name_now = 0;
int name_size = 0;
void far *name_picture = 0;
name_t names[21] = {
#include "187a.tab" /* 21 x ittttt */
};

/* CODE.1 0053:6a67 */
void intro_file_open(void)
{
    if ((intro_file = file_open("RES1")) == -1)
        fatal("Cannot open resource file RES1.\n");
}

/* CODE.1 0053:6a84 */
void intro_file_close(void)
{
    file_close(intro_file);
}

/* CODE.1 0053:6a8f */
void film_load(int n)
{
    u32 at;

    file_seek((long)((n - 1) << 2) + 4, 0, intro_file);
    file_read(&at, 4, intro_file);
    file_seek(at, 0, intro_file);
    file_read(&at, 4, intro_file);
    intro_buffer = mem_allocate(at);
    file_read_far(intro_buffer, (int)at, intro_file);
}

/* CODE.1 0053:6b21 */
void intro_buffer_free(void)
{
    mem_free(intro_buffer);
}

/* CODE.1 0053:6b31 */
void film_step(int n)
{
    int far *film;

    ticks_keep();
    page_draw_set(page_hidden);
    film = intro_buffer;
    switch (*film) {
    case 0:
        sprites_draw_id(0x38, 0, frame_pictures + 6);
        sprites_draw_id(200, 0, frame_pictures + 7);
        break;
    case 1:
        page_draw_set(page_hidden ^ 1);
        page_copy(page_hidden);
        page_draw_set(page_hidden);
        break;
    }
    if (n >= 0x14) {
        text_area_clear();
        story_text_draw(story_texts[16]);
    }
    film_draw(page_hidden);
    page_show_set(page_hidden);
    page_hidden ^= 1;
    if (n < 26) {
        intro_buffer_free();
        film_load(n + 1);
    }
    if (n == 1)
        music_play(first_songs + 0x1c, -1);
    ticks_wait(film_waits[n - 1], 0);
}

/* CODE.1 0053:6c22 */
void film_play(void)
{
    int n;

    resource_load(frame_pictures + 6);
    resource_lock(frame_pictures + 6);
    resource_load(frame_pictures + 7);
    resource_lock(frame_pictures + 7);
    intro_file_open();
    film_load(1);
    for (n = 1; n < 27; n++)
        film_step(n);
    intro_buffer_free();
    resource_unlock(frame_pictures + 6);
    resource_unlock(frame_pictures + 7);
    intro_file_close();
}

/* CODE.1 0053:6c99 */
void name_next(void)
{
    sprites_t far *copy;
    int i;
    name_t *name;

    if (name_size == 0) {
        if (name_picture)
            sprites_free(name_picture);
        name = &names[name_now];
        name_columns = 0;
        for (i = 0; name->count > i; i++)
            if (text_width(name->lines[i], 0) > name_columns)
                name_columns = text_width(name->lines[i], 0);
        name_columns += 8 - name_columns % 8;
        rect_fill(0, 0, name->count * 0x14, 0x140, 0xfe);
        for (i = 0; name->count > i; i++) {
            text_place_set(i * 0x14, name_columns / 2 - text_width(name->lines[i], 0) / 2);
            text_draw(name->lines[i], 0);
            text_place_set(i * 0x14, name_columns / 2 - text_width(name->lines[i], 0) / 2);
            text_draw(name->lines[i], 0);
        }
        name_picture = sprite_grab(0, 0, name->count * 0x14, name_columns, 0xfe);
        copy = sprite_grab(0, 0, name->count * 0x14, name_columns, 0xfe);
        rect_fill(0, 0, name->count * 0x14, 0x140, 0xfe);
        for (i = 0; copy->height * (copy->width << 3) > i; i++)
            if (copy->data[i + 1] != 0xfe)
                copy->data[i + 1] = 0;
        sprite_draw(0, 1, 1, copy);
        sprite_draw(0, 0, 0, name_picture);
        sprites_free(copy);
        sprites_free(name_picture);
        name_picture = sprite_grab(0, 0, name->count * 0x14, name_columns, 0xfe);
        name_height = 0x16a;
        name_column = 0;
        name_size = 100;
        name_now++;
        if (names[name_now].count == -1)
            name_now = 0;
        rect_fill(0, 0, name->count * 0x14, 0x140, 0);
        name_wait = 0x14;
    }
}

/* CODE.1 0053:6f49 */
void name_step(void)
{
    sprites_t far *copy;
    int row;
    int column;

    if (name_height > 0x96) {
        name_height -= 5;
        if (name_height < 0x96)
            name_height = 0x96;
        sprite_draw_cut(0, name_height - 0x14, name_column, name_picture);
        if (name_height - 2 < 0x158)
            line_draw(name_height - 2, name_column, name_height - 2, name_column + name_columns, 0x2f);
        if (name_height - 1 < 0x158)
            line_draw(name_height - 1, name_column + 1, name_height - 1, name_column + name_columns + 1, 0);
    } else if (name_wait) {
        name_wait--;
        sprite_draw_cut(0, 0x82, name_column, name_picture);
        line_draw(0x94, name_column, 0x94, name_column + name_columns, 0x2f);
        line_draw(0x95, name_column + 1, 0x95, name_column + name_columns + 1, 0);
    } else {
        row = 0x96 - (name_size * 0x14 + 0x32) / 100;
        column = 0x3c - (name_size * 0x3c + 0x32) / 100;
        copy = sprites_scale(0, 0, name_size, 100, name_picture);
        sprite_draw(0, row, column, copy);
        if (name_size > 0x32) {
            row += (name_size * 0x12 + 0x32) / 100;
            line_draw(row, column, row, (name_columns * name_size + 0x32) / 100 + column, 0x2f);
            line_draw(row + 1, column + 1, row + 1, (name_columns * name_size + 0x32) / 100 + column + 1, 0);
        }
        sprites_free(copy);
        name_size -= 5;
    }
}

/* CODE.1 0053:7136 */
void end_colors_turn(void)
{
    palette_turn(palette_intro, 0xd6, 0, 5);
    palette_turn(palette_intro, 0xd6, 5, 5);
    palette_turn(palette_intro, 0xd6, 10, 3);
    palette_turn(palette_intro, 0xd6, 13, 2);
    palette_turn(palette_intro, 0xd6, 15, 2);
    palette_set(0xd6, 0x11, palette_intro + 1 + 0xd6 * 3);
}

/* CODE.1 0053:71c2 */
void end_picture_draw(int n, int grabbed, int moves)
{
    if (grabbed) {
        sprite_draw(0, 0x38, 0, end_images[0]);
        sprite_draw(0, 200, 0, end_images[4]);
        sprite_draw(0, 0x38, 0, end_images[3]);
        sprite_draw(0, 0xcc, 0x68, end_images[1]);
        sprite_draw(0, 0x91, 0xe8, end_images[2]);
    } else {
        sprites_draw_id(0x38, 0, frame_pictures);
        sprites_draw_id(200, 0, frame_pictures + 1);
    }
    if (end_first_on)
        sprites_draw_id(0xcc, 0x6e, frame_pictures + 3);
    if (end_second_on)
        sprites_draw_id(0x91, 0xee, frame_pictures + 2);
    if (n > 0x50 && n < 0x55)
        sprites_draw_id(0x54, 0x8a, frame_pictures + 4);
    if (n > 0x54)
        sprites_draw_id(0x5a, 0x89, frame_pictures + 5);
    if (n == 0) {
        end_images[0] = sprite_grab(0x38, 0, 0x90, 0xa0, 0xff);
        end_images[4] = sprite_grab(200, 0, 0x90, 0xa0, 0xff);
        end_images[1] = sprite_grab(0xcc, 0x68, 0x30, 0x30, 0xff);
        end_images[2] = sprite_grab(0x91, 0xe8, 0x9c, 0x50, 0xff);
        end_images[3] = sprite_grab(0x38, 0, 0x1e, 0x140, 0xff);
    }
    if (moves) {
        if (end_first_wait == 0) {
            end_first_wait = 1;
            end_first_on ^= 1;
        } else
            end_first_wait--;
        if (end_second_wait == 0) {
            end_second_wait = 2;
            end_second_on ^= 1;
        } else
            end_second_wait--;
        if (n && n % 5 == 0)
            end_colors_turn();
    }
}

/* CODE.1 0053:73f9 */
void names_show(void)
{
    u32 until;
    int i;
    int fresh;

    for (i = 0; i < 6; i++)
        resource_load(frame_pictures + i);
    music_fade_out();
    music_play(first_songs + 0x1d, -1);
    music_length_set(0x3a);
    for (i = 0; i < 0x5a; i++) {
        page_draw_set(page_hidden);
        ticks_keep();
        end_picture_draw(i, 0, 1);
        if (i < 0x1e) {
            text_area_clear();
            story_text_draw(story_texts[18]);
        } else {
            text_area_clear();
            story_text_draw(story_texts[19]);
        }
        page_show_set(page_hidden);
        if (i == 0)
            palette_fade_in(palette_intro, 0, 0x100, 0, 0, 0);
        page_hidden ^= 1;
        ticks_wait(3, 0);
    }
    view_limits_set(0x38, 0, 0x157, 0x13f);
    for (i = 0x5a; i < 0x2800; i++) {
        until = ticks_now() + 3;
        fresh = 1;
        while (ticks_now() < until) {
            page_draw_set(page_hidden);
            name_next();
            end_picture_draw(i, 1, fresh);
            name_step();
            text_area_clear();
            page_show_set(page_hidden);
            page_hidden ^= 1;
            quit_check();
            ticks_wait(0, 0);
            fresh = 0;
            i = i % 5 + 0x5a;
        }
    }
    if (name_picture)
        sprites_free(name_picture);
    screen_hook_set(0);
}

/* CODE.1 0053:7593 */
void end_text_show(void)
{
    palette_fade_out(palette_intro, 0, 0x100, 0, 0, 0);
    page_draw_set(page_hidden ^ 1);
    rect_fill(0, 0, 0x190, 0x140, 0);
    text_draw_middle(0xc0, 0, 0x140, story_texts[17], 0);
    palette_fade_in(palette_intro, 0, 0x100, 0, 0, 0);
    ticks_wait(0x48, 3);
    palette_fade_out(palette_intro, 0, 0x100, 0, 0, 0);
    page_draw_set(page_hidden);
}

/* CODE.1 0053:7640 */
void intro_stop(void)
{
    view_limits_set(0, 0, 0x18f, 0x13f);
    message_font_set(0, 0x2f, 0x10);
    font_colors_set(0, 0x10, 0x28);
    palette_load(palette_intro + 1, 0, 0x80, "COLORS.", 0x100);
    palette_send(palette_intro);
    resource_load(first_songs + 0x1c);
    resource_lock(first_songs + 0x1c);
    resource_load(first_songs + 0x1d);
    resource_lock(first_songs + 0x1d);
}

/* CODE.1 0053:76d6 */
void intro_end(void)
{
    intro_stop();
    film_play();
    end_text_show();
    names_show();
    video_start(0xff);
    intro_leave(10, 0);
}
