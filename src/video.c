/* options: -mm -O -zCENGINE_TEXT */
/* The graphics driver (file V), called through interrupt 60h. */
#include <dos.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"

cut_t cut; /* 941c */
u8 card_mode; /* 9428 */
u8 card_extra; /* 9429 */
u8 text_size; /* 942a */
int page_tall; /* 942b */
int page_width; /* 942d */
int colors_used; /* 942f */
int can_split; /* 9431 */
int split_top; /* 9433 */
char *color_table; /* 9435 */
u8 canvas_page; /* 9437 */
u8 page_shown; /* 9438 */
u8 palette_off; /* 9439 */
u8 view_drawn; /* 943a */
u8 view_start; /* 943b */
u8 view_column; /* 943c */
int computer_kind; /* 943d */
limits_t view_limits; /* 943f */
u8 ems_memory_on; /* 9447 */
u8 sound_menu_on; /* 9448 */
drawn_t last_drawn_area; /* 9449 */

/* CODE.2 122e:0929 */
int random_start(int seed)
{
    if (!seed)
        seed = *(int far *)MK_FP(0, 0x46c);
    srand(seed);
    return seed;
}

/* CODE.2 122e:094a */
void far *vector_get(u8 number)
{
    _AL = number;
    _AH = 0x35;
    geninterrupt(0x21);
    return MK_FP(_ES, _BX);
}

/* CODE.2 122e:095a */
void video_start(int mode)
{
    u8 what;

    if (mode == 0xff) {
        _AH = 1;
        geninterrupt(0x60);
        card_mode = 0xff;
    } else {
        _AX = mode;
        geninterrupt(0x60);
        what = _AL;
        card_extra = _AH;
        page_tall = _BX;
        page_width = _CX;
        if (what & 8)
            colors_used = 0x100;
        else
            colors_used = 0x10;
        can_split = what & 4 ? 1 : 0;
        if (split_top < 0xff)
            split_set(0xff);
        if (!(mode & 0x80))
            palette_clear();
        page_draw_set(0);
        page_show_set(0);
        view_limits_set(0, 0, page_tall - 1, page_width - 1);
        card_mode = mode & 0x7f;
    }
}

/* CODE.2 122e:0a00 */
void page_draw_set(u8 page)
{
    _AH = 0x0c;
    _AL = page;
    geninterrupt(0x60);
    canvas_page = page;
}

/* CODE.2 122e:0a12 */
void page_show_set(u8 page)
{
    _AH = 0x0d;
    _AL = page;
    geninterrupt(0x60);
    page_shown = page;
}

/* The driver takes the arguments from the stack itself. */
/* CODE.2 122e:0a24 */
void rect_copy(int from_page, int row, int column, int to_row, int to_column, int height, int width)
{
    _AH = 0x1e;
    geninterrupt(0x60);
    screen_changed();
}

/* CODE.2 122e:0a32 */
void page_copy(u8 page)
{
    _AL = page;
    _AH = 0x1c;
    geninterrupt(0x60);
}

/* CODE.2 122e:0a3e */
void pixel_set(int row, int column, u8 color)
{
    _AH = 2;
    _AL = color;
    _DX = row;
    _CX = column;
    geninterrupt(0x60);
}

/* CODE.2 122e:0a50 */
int pixel_get(int row, int column)
{
    _AH = 0x19;
    _DX = row;
    _CX = column;
    geninterrupt(0x60);
    return _AX;
}

/* CODE.2 122e:0a5f */
void rect_fill(int row, int column, int height, int width, u8 color)
{
    _AH = 4;
    _AL = color;
    _DX = row;
    _CX = column;
    _BX = height;
    _SI = width;
    geninterrupt(0x60);
}

/* CODE.2 122e:0a79 */
void row_fill(int row, int column, int width, u8 color)
{
    _AH = 4;
    _AL = color;
    _DX = row;
    _CX = column;
    _BX = 1;
    _SI = width;
    geninterrupt(0x60);
}

/* CODE.2 122e:0a93 */
void column_fill(int row, int column, int height, u8 color)
{
    if (height) {
        _DI = row + height - 1;
        _AH = 0x0b;
        _AL = color;
        _CX = column;
        _SI = column;
        _DX = row;
        geninterrupt(0x60);
    }
}

/* CODE.2 122e:0ab9 */
void line_draw(int row, int column, int to_row, int to_column, u8 color)
{
    _AH = 0x0b;
    _AL = color;
    _CX = column;
    _DX = row;
    _SI = to_column;
    _DI = to_row;
    geninterrupt(0x60);
}

/* CODE.2 122e:0ad5 */
void palette_send(char *palette)
{
    if (colors_used == 0x100)
        if (*palette == -1) {
            _DX = (u16)(palette + 1);
            _AH = 9;
            _AL = 0;
            _CX = 0x300;
            geninterrupt(0x60);
            color_table = palette + 1;
        } else {
            _DX = (u16)palette;
            _AH = 9;
            _AL = 0;
            _CX = 0x30;
            geninterrupt(0x60);
            color_table = palette;
        }
}

/* CODE.2 122e:0b0f */
void palette_set(u8 first, int count, char *colors)
{
    if (colors_used == 0x100) {
        _CX = (count << 1) + count;
        _DX = (u16)colors;
        _AH = 9;
        _AL = first;
        geninterrupt(0x60);
    }
}

/* CODE.2 122e:0b2e */
void palette_black(void)
{
    char black[16];

    memset(black, 0, 16);
    _DX = (u16)black;
    _AH = 9;
    geninterrupt(0x60);
    palette_off = 1;
}

/* CODE.2 122e:0b57 */
void palette_normal(void)
{
    char colors[17];
    u8 i;

    for (i = 0; i < 8; i++)
        colors[i] = i;
    for (i = 8; i < 16; i++)
        colors[i] = i + 0x30;
    _DX = (u16)colors;
    _AH = 9;
    geninterrupt(0x60);
    palette_off = 0;
}

/* CODE.2 122e:0baf */
void split_set(int row)
{
    split_top = row;
    _CX = row;
    _AH = 0x11;
    geninterrupt(0x60);
}

/* CODE.2 122e:0bc1 */
void view_draw(u8 which, int row, int column)
{
    view_drawn = which;
    view_start = row;
    view_column = column;
    _AH = 0x12;
    _AL = which;
    _CX = row;
    _DX = column;
    geninterrupt(0x60);
}

/* CODE.2 122e:0be5 */
void rect_get(char *buffer, int row, int column, int height, int width)
{
    _DI = (u16)buffer;
    _AH = 0x13;
    _DX = row;
    _CX = column;
    _BX = height;
    _SI = width;
    geninterrupt(0x60);
}

/* CODE.2 122e:0c01 */
void rect_put(char *buffer, int row, int column, int height, int width)
{
    _DI = (u16)buffer;
    _AH = 0x14;
    _DX = row;
    _CX = column;
    _BX = height;
    _SI = width;
    geninterrupt(0x60);
}

/* CODE.2 122e:0c1d */
void far *driver_table(void)
{
    _AH = 0x15;
    geninterrupt(0x60);
    return MK_FP(_DX, _AX);
}

/* The VGA driver does nothing for this one. */
/* CODE.2 122e:0c22 */
void driver_call_18(int value)
{
    _SI = value;
    _AH = 0x18;
    geninterrupt(0x60);
}

/* CODE.2 122e:0c30 */
void scroll_up(int rows)
{
    _CX = page_tall - rows;
    _AH = 0x1b;
    _DX = rows;
    geninterrupt(0x60);
}

/* CODE.2 122e:0c43 */
void scroll_down(int rows)
{
    _DX = rows - page_tall;
    _CX = page_tall - rows;
    _AH = 0x1b;
    geninterrupt(0x60);
}

/* CODE.2 122e:0c5a */
void scroll_left(int columns)
{
    _AH = 0x1d;
    _CX = columns;
    geninterrupt(0x60);
}

/* CODE.2 122e:0c66 */
void scroll_right(int columns)
{
    _CX = -columns;
    _AH = 0x1d;
    geninterrupt(0x60);
}

/* CODE.2 122e:0c74 */
int sprite_size(int count, u8 height, u8 width, u8 depth, u8 key)
{
    _AH = 5;
    _CX = count;
    _DH = height;
    _DL = width;
    _BH = key;
    _BL = depth;
    geninterrupt(0x60);
    return _AX;
}

/* CODE.2 122e:0c8c */
void sprite_convert(int n, int size, char *from, void far *sprites, u8 key)
{
    _ES = FP_SEG(sprites);
    _DI = FP_OFF(sprites);
    _SI = (u16)from;
    _AH = 6;
    _AL = key;
    _CX = size;
    _DX = n;
    geninterrupt(0x60);
    screen_changed();
}

/* CODE.2 122e:0cb2 */
void sprite_draw(int n, int row, int column, void far *sprites)
{
    if (sprites) {
        _ES = FP_SEG(sprites);
        _SI = FP_OFF(sprites);
        _AH = 7;
        _CX = row;
        _BX = column;
        _DX = n;
        geninterrupt(0x60);
        screen_changed();
    }
}

/* CODE.2 122e:0cdb */
int sprite_draw_cut(int n, int row, int column, sprites_t far *sprites)
{
    int over;

    screen_changed();
    if (!sprites)
        return;
    cut.rows = sprites->height;
    cut.skip_top = 0;
    cut.skip_bottom = 0;
    over = view_limits.top - row;
    if (over > 0) {
        cut.rows -= over;
        cut.skip_top = (sprites->width << 3) * over;
        row = view_limits.top;
    }
    over = row + cut.rows - 1 - view_limits.bottom;
    if (over > 0) {
        cut.rows -= over;
        cut.skip_bottom = (sprites->width << 3) * over;
    }
    cut.columns = sprites->width << 3;
    cut.skip_left = 0;
    cut.skip_right = 0;
    over = view_limits.left - column;
    if (over > 0) {
        cut.columns -= over;
        cut.skip_left = over;
        column = view_limits.left;
    }
    over = column + cut.columns - 1 - view_limits.right;
    if (over > 0) {
        cut.columns -= over;
        cut.skip_right = over;
    }
    last_drawn_area.row = row;
    last_drawn_area.column = column;
    last_drawn_area.height = cut.rows;
    last_drawn_area.width = cut.columns;
    if (sprites->height == cut.rows && sprites->width << 3 == cut.columns) {
        _ES = FP_SEG(sprites);
        _SI = FP_OFF(sprites);
        _AH = 7;
        _CX = row;
        _BX = column;
        _DX = n;
        geninterrupt(0x60);
        return 2;
    }
    if (cut.rows > 0 && cut.columns > 0) {
        _ES = FP_SEG(sprites);
        _SI = FP_OFF(sprites);
        _DI = (u16)&cut;
        _AH = 0x1f;
        _CX = row;
        _BX = column;
        _DX = n;
        geninterrupt(0x60);
        return 1;
    }
    return 0;
}

/* CODE.2 122e:0e58 */
void sprite_mirror(int n, void far *sprites)
{
    _ES = FP_SEG(sprites);
    _SI = FP_OFF(sprites);
    _AH = 0x0f;
    _DX = n;
    geninterrupt(0x60);
}

/* CODE.2 122e:0e6e */
void sprite_flip(int n, void far *sprites)
{
    _ES = FP_SEG(sprites);
    _SI = FP_OFF(sprites);
    _AH = 0x10;
    _DX = n;
    geninterrupt(0x60);
}

/* CODE.2 122e:0e84 */
void sprite_recolor(int n, u8 *table, void far *sprites)
{
    _ES = FP_SEG(sprites);
    _SI = FP_OFF(sprites);
    _BX = (u16)table;
    _AH = 0x17;
    _DX = n;
    geninterrupt(0x60);
}

/* CODE.2 122e:0e9d */
void view_limits_set(int top, int left, int bottom, int right)
{
    if (top < 0)
        top = 0;
    if (left < 0)
        left = 0;
    if (bottom >= page_tall)
        bottom = page_tall - 1;
    if (right >= page_width)
        right = page_width - 1;
    left &= ~3;
    right = ((right / 4 + 1) << 2) - 1;
    view_limits.top = top;
    view_limits.left = left;
    view_limits.bottom = bottom;
    view_limits.right = right;
}

/* CODE.2 122e:0f00 */
void view_limits_get(char *to)
{
    memcpy(to, &view_limits, 8);
}

/* CODE.2 122e:0f17 */
void sprite_draw_id(int n, int row, int column, int id)
{
    void far *sprites = resource_get(id);

    if (sprites) {
        _ES = FP_SEG(sprites);
        _SI = FP_OFF(sprites);
        _AH = 7;
        _CX = row;
        _BX = column;
        _DX = n;
        geninterrupt(0x60);
        screen_changed();
    }
}

/* CODE.2 122e:0f54 */
int sprite_draw_cut_id(int n, int row, int column, int id)
{
    void far *sprites = resource_get(id);

    return sprite_draw_cut(n, row, column, sprites);
}
