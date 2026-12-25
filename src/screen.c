/* options: -mm -zCINTRO_TEXT */
/* Pictures and fonts for the intro (program CODE.1). */
#include <string.h>
#include "engine.h"
#include "intro.h"

/* Not the right declaration (see video.c). The original has the same slip: it takes a long and gives four arguments, not five. */
u32 sprite_size();

/* CODE.1 0053:67d9 */
void far *sprites_copy(sprites_t far *from, int mirror)
{
    u32 size;
    sprites_t far *copy;
    int n;

    size = sprite_size(from->count, from->height, from->width, 0xfe);
    size += 7;
    copy = mem_allocate(size);
    far_copy(copy, from, size);
    for (n = 0; n < copy->count; n++)
        if (!mirror)
            sprite_flip(n, copy);
        else
            sprite_mirror(n, copy);
    return copy;
}

/* CODE.1 0053:6882 */
void sprites_draw_between(int row, int column, int top, int bottom, sprites_t far *sprites)
{
    int i;
    int n;

    for (i = 0, n = 0; i < sprites->count; i++, n++)
        if (row + i >= top && row + i <= bottom)
            sprite_draw(n, row + i, column, sprites);
}

/* CODE.1 0053:68ca */
void sprites_draw_below(int row, int column, sprites_t far *sprites)
{
    int n;

    for (n = 0; n < sprites->count; n++, row += sprites->height)
        sprite_draw_cut(n, row, column, sprites);
}

/* CODE.1 0053:6902 */
void pages_clear(void)
{
    page_push(0);
    page_draw_set(0);
    rect_fill(0, 0, page_tall, 0x140, 0);
    page_draw_set(1);
    rect_fill(0, 0, page_tall, 0x140, 0);
    page_pop();
}

/* CODE.1 0053:6955 */
void sprites_draw_on_screen(int row, int column, sprites_t far *sprites)
{
    int i;
    int n;

    for (i = 0, n = 0; i < sprites->count; i++, n++)
        if (row + i >= 0 && row + i <= 199)
            sprite_draw(n, row + i, column, sprites);
}

/* CODE.1 0053:699a */
void font_colors_set(int id, int first, int by)
{
    char table[0x100];
    font_t far *font;
    int i;

    for (i = 0; i < 0x100; i++)
        table[i] = i;
    for (i = 0; i < 0x10; i++)
        table[first + i] = first + 15 - i + by;
    font = resource_get(id);
    sprites_recolor(table, font->pictures);
}

/* CODE.1 0053:6a11 */
int escape_pressed(void)
{
    if (key_peek() == 0x1b)
        return 1;
    return 0;
}

/* CODE.1 0053:6a25 */
void message_font_set(int font_id, int back, int rows)
{
    resource_unlock(0);
    resource_unlock(1);
    resource_unload(0);
    resource_unload(1);
    message_look_set("Veil of Darkness", font_id, back);
    text_size = rows;
}
