/* Sprites in another size. */
/* options: -mm -zCENGINE_TEXT */
#include "engine.h"

/* sprite_size is not declared here, nor was it in the original: height and width go out as whole words. */


/* CODE.2 122e:0004 */
void far *sprites_scale(int turned, int n, int part, u16 whole, sprites_t far *from)
{
    u16 i;
    sprites_t far *to;
    char far *from_rows[4];
    char far *to_rows[4];
    u8 key;
    u16 height;
    u16 rows;
    u16 width;

    rows = !turned ? from->height : from->count;
    n = (1 - turned) * n;
    key = (from->flags & 0x80) >> 7;
    if (!(height = (rows * part + (whole >> 1)) / whole))
        height = 1;
    if (!(width = ((from->width << 3) * part + (whole >> 1)) / whole + 7 >> 3))
        width = 1;
    i = sprite_size(1, height, width, 1, 0xfe);
    to = mem_allocate(key + i + 7);
    if (!to)
        return 0;
    to->count = 1;
    to->size = i;
    to->height = height;
    to->width = width;
    to->flags = from->flags;
    memory_fill_far(to->data, !key ? 0 : 0xfe, i);
    for (i = 0; i < 4; i++)
        from_rows[i] = from->data + from->size * n + (from->size - key >> 2) * i + key;
    for (i = 0; i < 4; i++)
        to_rows[i] = to->data + (to->size - key >> 2) * i + key;
    sprite_scale_draw(from_rows, to_rows, part, whole, rows, turned, from->width << 3, to->width << 3, from->size);
    return to;
}
