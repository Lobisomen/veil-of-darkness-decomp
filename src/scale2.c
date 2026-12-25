/* Sprites in another size. */
/* options: -mm -zCENGINE_TEXT */
#include <dos.h>
#include "engine.h"

/* Draws sprites in another size straight on the screen. */
/* CODE.2 122e:032d */
void sprites_draw_scaled(int stencil, int part, int whole, void far *sprites, int row, int column)
{
    int plane;
    char far *screen;

    if (part == whole)
        sprites_draw(row, column, sprites);
    else {
        screen = MK_FP((page_tall / 50 * canvas_page << 8) + 0xa000, row * 80 + (column >> 2));
        plane = 1 << (column & 3);
        if (stencil)
            sprites_draw_stencil(part, whole, sprites, screen, plane);
        else
            sprites_draw_solid(part, whole, sprites, screen, plane);
    }
}
