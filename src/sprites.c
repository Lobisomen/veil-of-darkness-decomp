/* options: -mm -O -zCENGINE_TEXT */
/* Pictures: reading, unpacking and writing them on the screen, and the texts. */
#include <dos.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"

int sprite_size(int count, u8 height, u8 width, u8 depth, u8 key);

char far *unpacked_target; /* 94d8 */
font_t far *font; /* 94dc */
int packed_file; /* 94e0 */
int text_left; /* 94e2 */
u8 run_buffer[130]; /* 94e4 */
int letter_row; /* 9566 */
int packed_width; /* 9568 */
int padding_gap; /* 956a: nothing in the program refers to it */
int *unpack_info; /* 956c */
int unused_skip; /* 956e: nothing in the program refers to it */
u8 read_buffer[0x400]; /* 9570 */
u8 bytes_in_run; /* 9970 */
int packed_left; /* 9971 */
int unpack_rows; /* 9973 */
char *run_position; /* 9975 */
u8 *file_pointer; /* 9977 */
int unpack_count; /* 9979 */
u8 *unpacked_row; /* 997b */
char unused_below[4]; /* 997d: nothing in the program refers to it */
u8 colors_remapped[0x100]; /* 9981 */
char unused_stretch[14]; /* 9a81: nothing in the program refers to it */
u8 unpack_ready; /* 9a8f */
u8 remap_color_on; /* 9a90 */

/* Up to the next multiple of 1024 bytes, so that later reads are whole blocks. */
/* CODE.2 122e:2ca6 */
void near unpack_start(void)
{
    int size = 0x400 - (file_seek(0, 1, packed_file) & 0x3ff);

    packed_left = file_read(read_buffer, size, packed_file);
    file_pointer = read_buffer;
}

/* CODE.2 122e:2cdf */
void near unpack_fill(void)
{
    if (!packed_left) {
        packed_left = file_read(read_buffer, 0x400, packed_file);
        file_pointer = read_buffer;
    }
}

/* CODE.2 122e:2d04 */
int near unpack_byte(void)
{
    u8 value;

    if (!packed_left)
        unpack_fill();
    packed_left--;
    value = *file_pointer++;
    return value;
}

/* CODE.2 122e:2d2e */
void remap_set(int color, u8 to)
{
    register int i;

    if (colors_used == 0x100) {
        if (!remap_color_on) {
            for (i = 0; i < 0x100; i++)
                colors_remapped[i] = i;
            remap_color_on = 1;
        }
        colors_remapped[color] = to;
    }
}

/* CODE.2 122e:2d64 */
void near pascal remap_row(int size)
{
    register int i;
    u8 *p;

    if (remap_color_on)
        for (i = 0, p = unpacked_row; i < size; i++, p++)
            *p = colors_remapped[*p];
}

/* CODE.2 122e:2d91 */
void near unpack_lzss_put(u8 value)
{
    if (!unpack_ready) {
        unpacked_row[unpack_count] = value;
        unpack_count++;
        if (unpack_count >= packed_width) {
            quit_check();
            remap_row(packed_width);
            sprite_convert(unpack_rows, packed_width, unpacked_row, unpacked_target, unpack_info[2]);
            unpack_count = 0;
            unpack_rows++;
        }
        if (*unpack_info <= unpack_rows)
            unpack_ready = 1;
    }
}

/* CODE.2 122e:2e00 */
void unpack_lzss(char far *to, int *head, char *row, int row_size)
{
    unpack_ready = 0;
    unpack_info = head;
    unpack_count = 0;
    unpack_rows = 0;
    packed_width = row_size;
    unpacked_target = to;
    unpacked_row = row;
    unpack_lzss_run();
}

/* CODE.2 122e:2e38 */
void near pascal unpack_copy(int size, u8 *to)
{
    register int part;

    unpack_fill();
    if (packed_left >= size) {
        memcpy(to, file_pointer, size);
        file_pointer += size;
    } else {
        part = packed_left;
        memcpy(to, file_pointer, part);
        size -= part;
        packed_left = file_read(read_buffer, 0x400, packed_file);
        memcpy(to + part, read_buffer, size);
        file_pointer = read_buffer + size;
    }
    packed_left -= size;
}

/* CODE.2 122e:2eb2 */
char near unpack_run_byte(void)
{
    char value;

    if (!bytes_in_run) {
        run_position = run_buffer;
        value = unpack_byte();
        if (value >= 0) {
            bytes_in_run = value + 1;
            unpack_copy(bytes_in_run, run_buffer);
        } else {
            bytes_in_run = -value + 1;
            run_buffer[0] = unpack_byte();
            memset(run_buffer + 1, run_buffer[0], bytes_in_run - 1);
        }
    }
    bytes_in_run--;
    value = *run_position++;
    return value;
}

/* CODE.2 122e:2f29 */
void near pascal unpack_picture_part(u8 *to, int height, int width)
{
    int i;
    int size;

    size = height * width;
    size <<= 3;
    for (i = 0; i < size; i++, to++)
        *to = unpack_run_byte();
}

/* CODE.2 122e:2f56 */
void near pascal sprite_read(u8 *to, int height, int width)
{
    register int size = height * width << 3;
    register int i;

    for (i = 0; i < size; i++, to++)
        *to = unpack_byte();
}

/* CODE.2 122e:2f83 */
void far *sprites_load(head_t *head, int file)
{
    register int i;
    pictures_t *from;
    int row_size;
    char *row;
    sprites_t far *to;
    u16 size;

    packed_file = file;
    from = (pictures_t *)head->extra;
    if (!from->count)
        fatal("Sprite file has no sprites in it");
    size = sprite_size(from->count, from->height, from->width, 8, from->key);
    to = mem_allocate(size + 7);
    to->size = size / from->count;
    to->height = from->height;
    to->width = from->width;
    to->count = from->count;
    to->flags = (from->key != 0xff) << 7 | 8;
    row_size = from->height * from->width << 3;
    if (!(row = malloc(row_size)))
        fatal("Sprites in file too large to load");
    unpack_start();
    switch (from->packing) {
    case 0:
        for (i = 0; i < from->count; i++) {
            quit_check();
            sprite_read(row, from->height, from->width);
            remap_row(row_size);
            sprite_convert(i, row_size, row, to, from->key);
        }
        break;
    case 1:
        for (i = 0; i < from->count; i++) {
            quit_check();
            unpack_picture_part(row, from->height, from->width);
            remap_row(row_size);
            sprite_convert(i, row_size, row, to, from->key);
        }
        break;
    case 2:
        fatal("Can't read LZW, not active");
        break;
    case 3:
        unpack_lzss((char far *)to, (int *)from, row, row_size);
        break;
    default:
        fatal("Unknown compression in sprite file");
    }
    remap_color_on = 0;
    free(row);
    if (from->split)
        sprites_split(to);
    return to;
}

/* CODE.2 122e:3147 */
void sprites_free(void far *picture)
{
    mem_free(picture);
}

/* CODE.2 122e:3159 */
int sprites_header_size(sprites_t far *sprites)
{
    return sprites->count * sprites->size + 7;
}

/* CODE.2 122e:316e */
void far *sprite_grab(int row, int column, int height, int width, int key)
{
    sprites_t far *sprites;
    u16 size;

    if (column & 3 || width & 7)
        fatal("Invalid params passed into GrabSprite");
    size = sprite_size(1, height, width / 8, 8, key);
    sprites = mem_allocate(size + 7);
    sprites->size = size;
    sprites->height = height;
    sprites->width = width / 8;
    sprites->count = 1;
    sprites->flags = (key != 0xff) << 7 | 8;
    rect_get_cut(sprites->data + (key == 0xff ? 0 : 1), row, column, height, width);
    if (key != 0xff)
        sprites->data[0] = key;
    return sprites;
}

/* CODE.2 122e:3253 */
void far *font_load(head_t *head, int file)
{
    font_t far *loaded;
    head_t pictures;
    char *from;
    u8 was_allowed;
    register int i;
    register int *count;

    if (quit_not_asked()) {
        was_allowed = 1;
        palette_changed();
    }
    count = (int *)(head->extra + head->size - 7);
    loaded = mem_allocate(*count + sizeof(sprites_t far *));
    for (i = 0, from = head->extra; i < *count; i++, from++)
        loaded->widths[i] = *from;
    memcpy(&pictures, head, 7);
    pictures.size = 7;
    pictures.extra = (char *)count;
    loaded->pictures = sprites_load(&pictures, file);
    if (was_allowed)
        quit_allow();
    return loaded;
}

/* CODE.2 122e:3300 */
void font_free(font_t far *loaded)
{
    sprites_free(loaded->pictures);
    mem_free(loaded);
}

/* CODE.2 122e:3322 */
char *text_shift(char *text, char by)
{
    char *start = text;

    for (; *text; text++)
        *text += by;
    return start;
}

/* CODE.2 122e:333f */
int text_width(char *text, int font_id)
{
    int width;

    font = resource_get(font_id);
    for (width = 0; *text; text++)
        width += font->widths[*text];
    return width;
}

/* CODE.2 122e:3378 */
int letter_width(char letter, int font_id)
{
    font = resource_get(font_id);
    return font->widths[letter];
}

/* CODE.2 122e:339d */
int font_height(int font_id)
{
    font = resource_get(font_id);
    return font->pictures->height;
}

/* CODE.2 122e:33bf */
void letter_draw(char letter, int font_id)
{
    font = resource_get(font_id);
    sprite_draw(letter, letter_row, text_left, font->pictures);
    text_left += font->widths[letter];
}

/* CODE.2 122e:3407 */
void text_draw(char *text, int font_id)
{
    font = resource_get(font_id);
    for (; *text; text++) {
        sprite_draw(*text, letter_row, text_left, font->pictures);
        text_left += font->widths[*text];
    }
}

/* CODE.2 122e:345b */
void text_place_set(int row, int column)
{
    letter_row = row;
    text_left = column;
}

/* CODE.2 122e:346c */
void text_draw_middle(int row, int column, int width, char *text, int font_id)
{
    font = resource_get(font_id);
    letter_row = row;
    text_left = (width - text_width(text, font_id) >> 1) + column;
    text_draw(text, font_id);
}

/* CODE.2 122e:34ac */
int text_row_get(void)
{
    return letter_row;
}

/* CODE.2 122e:34b0 */
int text_column_get(void)
{
    return text_left;
}

/* CODE.2 122e:34b4 */
void rect_get_cut(char far *memory, int row, int column, int height, int width)
{
    u16 segment;
    u16 offset;

    if (row < 0) {
        height += row;
        row = 0;
    }
    if (column < 0) {
        width += column;
        column = 0;
    }
    if (row + height > page_tall)
        height = page_tall - row;
    if (column + width > page_width)
        width = page_width - column;
    if (height > 0 && width > 0) {
        segment = FP_SEG(memory);
        offset = FP_OFF(memory);
        asm push ds
        _DI = segment;
        _DS = _DI;
        _DI = offset;
        _AH = 0x13;
        _DX = row;
        _CX = column;
        _BX = height;
        _SI = width;
        geninterrupt(0x60);
        asm pop ds
    }
}

/* CODE.2 122e:3540 */
void rect_put_cut(char far *memory, int row, int column, int height, int width)
{
    u16 segment;
    u16 offset;

    if (row < 0) {
        height += row;
        row = 0;
    }
    if (column < 0) {
        width += column;
        column = 0;
    }
    if (row + height > page_tall)
        height = page_tall - row;
    if (column + width > page_width)
        width = page_width - column;
    if (height > 0 && width >= 0) {
        segment = FP_SEG(memory);
        offset = FP_OFF(memory);
        asm push ds
        _DI = segment;
        _DS = _DI;
        _DI = offset;
        _AH = 0x14;
        _DX = row;
        _CX = column;
        _BX = height;
        _SI = width;
        geninterrupt(0x60);
        asm pop ds
    }
}

/* CODE.2 122e:35cc */
void computer_restart(void)
{
    void (far *start)(void) = MK_FP(0xffff, 0);

    _AX = 0;
    _BX = 0;
    _CX = 0;
    _DX = 0;
    _SI = 0;
    _DI = 0;
    _ES = _AX;
    _DS = _AX;
    (*start)();
}
