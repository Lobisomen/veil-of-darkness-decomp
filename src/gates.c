/* options: -mm -O -Z -zCGAME2_TEXT */
/* The gates that open and close over the picture. */
#include <stdlib.h>
#include <string.h>
#include "engine.h"
#include "game.h"

int gates_page; /* 93a0 */
void far *gate_pictures[5]; /* 93a2 */

place_t gates_places[11] = {
    { 199, 0 },
    { 179, 32 },
    { 159, 64 },
    { 139, 96 },
    { 119, 128 },
    { 100, 159 },
    { 80, 191 },
    { 60, 223 },
    { 40, 255 },
    { 20, 287 },
    { 1, 318 }
};

/* CODE.2 0dd5:3a92 */
void gates_open(void)
{
    int i;

    for (i = 0; i < 11; i++) {
        page_draw_set(2);
        page_copy(gates_page);
        page_draw_set(gates_page);
        sprite_draw_cut(0, gates_places[i].row - 0x22, gates_places[i].column - 0xbc, resource_get(0x35));
        sprite_draw_cut(0, gates_places[i].row + 0x41, gates_places[i].column - 0x165, resource_get(0x33));
        page_show_set(gates_page);
        gates_page ^= 1;
    }
}

/* CODE.2 0dd5:3b36 */
void gates_close(void)
{
    int i;

    for (i = 10; i >= 0; i--) {
        page_draw_set(2);
        page_copy(gates_page);
        if (i > 3)
            stencil_put(3, gates_page, gate_pictures[0]);
        else
            stencil_put(3, gates_page, gate_pictures[4 - i]);
        page_draw_set(gates_page);
        sprite_draw_cut(0, gates_places[i].row - 10, gates_places[i].column - 0xbe, resource_get(0x34));
        sprite_draw_cut(0, gates_places[i].row + 0x44, gates_places[i].column - 0x167, resource_get(0x33));
        page_show_set(gates_page);
        gates_page ^= 1;
    }
}

/* CODE.2 0dd5:3c1a */
void stencils_load(void)
{
    int file;
    int i;

    if ((file = file_open("STENCILS.")) == -1)
        exit(1);
    for (i = 0; i < 5; i++) {
        gate_pictures[i] = mem_allocate(8000L);
        file_read_far(gate_pictures[i], 8000, file);
    }
    file_close(file);
}

/* CODE.2 0dd5:3c84 */
void gates_free(void)
{
    int i;

    for (i = 0; i < 5; i++)
        mem_free(gate_pictures[i]);
}

/* CODE.2 0dd5:3ca6 */
void gates_show(int bottom)
{
    gates_page = 1;
    resource_load(0x33);
    resource_load(0x34);
    resource_load(0x35);
    view_limits_set(0, 0, bottom, 0x13f);
    page_show_set(0);
    page_draw_set(2);
    page_copy(0);
    gates_open();
    sample_play(first_numbers.sound_first + 8);
    gates_close();
    page_draw_set(3);
    page_copy(page_shown);
    resource_unload(0x33);
    resource_unload(0x34);
    resource_unload(0x35);
}

/* CODE.2 0dd5:3d44 */
void screen_join(void)
{
    page_draw_set(0);
    rect_copy(1, 0, 0, 0x80, 0, 0x48, 0x140);
    page_show_set(1);
    split_set(200);
    page_draw_set(1);
    rect_copy(0, 0, 0, 0, 0, 200, 0x140);
    page_show_set(0);
    page_draw_set(0);
    video_start(0x80);
}
