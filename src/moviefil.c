/* options: -mm -O -zCENGINE_TEXT */
/* The scripts of the short films: kind 5 in the resource file. */
#include "engine.h"

/* CODE.2 122e:2b6d */
void far *movie_load(head_t *head, int file)
{
    movie_t far *from;
    movie_t far *to;

    from = (movie_t *)head->extra;
    to = mem_allocate(from->size + 0x1b);
    to->height = from->height;
    to->width = from->width;
    to->row = from->row;
    to->column = from->column;
    to->box_row = from->box_row;
    to->box_column = from->box_column;
    to->box_height = from->box_height;
    to->box_width = from->box_width;
    to->pictures = from->pictures;
    to->count = from->count;
    to->frames = from->frames;
    to->size = from->size;
    to->keys_end = from->keys_end;
    to->data[0] = from->data[0];
    file_read_far(&to->data[1], (int)to->size - 1, file);
    return to;
}

/* CODE.2 122e:2c94 */
void movie_free(void far *movie)
{
    mem_free(movie);
}
