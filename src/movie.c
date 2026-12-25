/* options: -mm -O -Z -zCGAME2_TEXT */
/* The player for the short films inside the game. */
#include <stdlib.h>
#include <string.h>
#include "engine.h"
#include "game.h"

int first_movie_sound; /* 8d74 */
movie_value_t movie_values[10]; /* 8d76 */
void (*draw_function)(); /* 8dc6 */
int film_pictures; /* 8dca */
int movie_scripts; /* 8dcc */

int movie_at = 0;
int movie_time = 0;

/* CODE.2 0dd5:2d32 */
void sprites_draw_stairs(int row, int column, sprites_t far *sprites)
{
    int n;

    for (n = 0; n < sprites->count; n++)
        sprite_draw_cut(n, row + n, column, sprites);
}

/* CODE.2 0dd5:2d61 */
int movie_read(movie_t far *movie)
{
    u8 low;
    u8 high;
    int value;

    low = movie->data[movie_at];
    movie_at++;
    high = movie->data[movie_at];
    movie_at++;
    value = high;
    value <<= 8;
    value |= low;
    if (value < 0)
        value = movie_values[value & 0x7fff].value;
    return value;
}

/* CODE.2 0dd5:2db9 */
void movie_play(int whole, int front, int back, int row, int column, int id)
{
    int kind;
    int op;
    int number;
    int x;
    int stop;
    int part;
    int size;
    int first;
    movie_t far *movie;
    char far *under;
    void far *copy;
    register int n;
    register int y;

    first = 1;
    drawn_rooms_forget();
    split_slide_to(split_most);
    movie = resource_get(id + movie_scripts);
    resource_lock(id + movie_scripts);
    if (whole) {
        page_draw_set(front);
        rect_copy(back, 0, 0, 0, 0, 0x80, 0x140);
    }
    page_draw_set(back);
    if (row == 0x7fff)
        row = 0x40 - movie->height / 2;
    if (column == 0x7fff)
        column = 0xa0 - movie->width / 2;
    y = movie->row;
    y += row;
    x = movie->column + column;
    if (movie->box_height == 0)
        view_limits_set(y, x, movie->height + y, movie->width + x);
    else
        view_limits_set(y, x, movie->height + y - 9, movie->width + x - 9);
    if (view_limits.bottom >= 0x80)
        view_limits.bottom = 0x7f;
    if (view_limits.right >= 0x140)
        view_limits.right = 0x13f;
    under = mem_allocate((movie->width + 8) * movie->height);
    rect_get_cut(under, row, column, movie->height, movie->width);
    for (n = movie->count, n--; n >= 0; n--)
        resource_load(movie->pictures + (film_pictures + n));
    movie_at = 0;
    movie_time = 0;
    stop = 0;
    while (stop != 1) {
        op = movie->data[movie_at];
        movie_at++;
        if (op == 0xff)
            break;
        switch (op) {
        case 0x98:
            movie_at = movie_read(movie);
            break;
        case 0x84:
            n = movie_read(movie);
            kind = movie_read(movie);
            size = movie_read(movie);
            y = movie_read(movie);
            switch (kind) {
            case 0:
                if (n != size)
                    movie_at = y;
                break;
            case 1:
                if (n >= size)
                    movie_at = y;
                break;
            case 2:
                if (n <= size)
                    movie_at = y;
                break;
            case 3:
                if (n > size)
                    movie_at = y;
                break;
            case 4:
                if (n < size)
                    movie_at = y;
                break;
            case 5:
                if (n == size)
                    movie_at = y;
                break;
            }
            break;
        case 0x81:
            n = movie_read(movie);
            movie_values[n].value = movie_read(movie);
            break;
        case 0x82:
            n = movie_read(movie);
            movie_values[n].value = movie_read(movie);
            movie_values[n].end = movie_read(movie);
            movie_values[n].step = movie_read(movie);
            movie_values[n].at = movie_at;
            break;
        case 0x83:
            n = movie_read(movie);
            movie_values[n].value += movie_values[n].step;
            if (movie_values[n].value != movie_values[n].end)
                movie_at = movie_values[n].at;
            break;
        case 0x93:
            n = movie_read(movie);
            movie_values[n].value /= movie_read(movie);
            break;
        case 0x94:
            n = movie_read(movie);
            movie_values[n].value *= movie_read(movie);
            break;
        case 0x92:
            n = movie_read(movie);
            movie_values[n].value -= movie_read(movie);
            break;
        case 0x91:
            n = movie_read(movie);
            movie_values[n].value += movie_read(movie);
            break;
        case 0x95:
            n = movie_read(movie);
            movie_values[n].value %= movie_read(movie);
            break;
        case 0x96:
            n = movie_read(movie);
            movie_values[n].value = rand() % movie_read(movie);
            break;
        case 0x8d:
            n = movie_read(movie);
            y = movie_read(movie);
            x = movie_read(movie);
            part = movie_read(movie);
            size = movie_read(movie);
            sprites_draw_scaled(0, part, size, resource_get(movie->pictures + film_pictures + n), movie->row + row + y, movie->column + column + x);
            break;
        case 0x8e:
            n = movie_read(movie);
            number = movie_read(movie);
            y = movie_read(movie);
            x = movie_read(movie);
            part = movie_read(movie);
            size = movie_read(movie);
            copy = sprites_scale(0, number, part, size, resource_get(movie->pictures + film_pictures + n));
            sprite_draw(0, movie->row + row + y, movie->column + column + x, copy);
            sprites_free(copy);
            break;
        case 0x8b:
            n = movie_read(movie);
            y = movie_read(movie);
            x = movie_read(movie);
            sprites_draw_stairs(movie->row + row + y, movie->column + column + x, resource_get(movie->pictures + film_pictures + n));
            break;
        case 0x8c:
            n = movie_read(movie);
            number = movie_read(movie);
            y = movie_read(movie);
            x = movie_read(movie);
            sprite_draw_cut(number, movie->row + row + y, movie->column + column + x, resource_get(movie->pictures + film_pictures + n));
            break;
        case 0x97:
            n = movie_read(movie);
            part = movie_read(movie);
            size = movie_read(movie);
            movie_values[n].value = (movie_values[n].value * part + (size >> 1)) / size;
            break;
        case 0x90:
            (*draw_function)(movie->box_row + row, movie->box_column + column, movie->box_height / 8, movie->box_width / 8, 0);
            break;
        case 0x86:
            rect_put_cut(under, row, column, movie->height, movie->width);
            ticks_mark_set();
            movie_time++;
            if (movie_time == 0x15 && id == 0x14)
                sample_repeat_end(1);
            if (movie_time == 0x27 && id == 0x10)
                sample_repeat_end(1);
            break;
        case 0x89:
            n = movie_read(movie);
            sample_play(first_movie_sound + n);
            break;
        case 0x8a:
            movie_read(movie);
            break;
        case 0x88:
            if (first && !whole)
                rect_copy(front, 0, 0, 0, 0, 0x80, 0x140);
            else
                rect_copy(front, row, column, row, column, movie->height, movie->width);
            first = 0;
            break;
        case 0x87:
            if (movie->keys_end) {
                n = ticks_wait(movie_read(movie), 3);
                if (movie->keys_end && (n == 0x1b || n == 0x1fa))
                    stop = 1;
            } else
                ticks_wait(movie_read(movie), 0);
            break;
        case 0x8f:
            rect_fill(movie->box_row + row + 4, movie->box_column + column + 4, movie->box_height - 8, movie->box_width - 8, 0);
            break;
        }
        if (op == 0xff)
            break;
    }
    view_limits_set(0, 0, 0x12b, 0x13f);
    random_start(0);
    mem_free(under);
    resource_unlock(id + movie_scripts);
    resource_unload(id + movie_scripts);
    samples_stop();
}

/* CODE.2 0dd5:36e6 */
void movie_play_in_room(int a, int b, int c, int row, int column, int id)
{
    split_slide_to(split_most);
    movie_play(a, b, c, row - scroll_row, column - scroll_x, id);
}

/* CODE.2 0dd5:3719 */
void movies_start(int pictures, int scripts, int sound, void (*draw)())
{
    film_pictures = pictures;
    movie_scripts = scripts;
    first_movie_sound = sound;
    draw_function = draw;
}
