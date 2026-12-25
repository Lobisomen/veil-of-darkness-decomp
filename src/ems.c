/* options: -mm -O -zCENGINE_TEXT */
/* Expanded memory, interrupt 67h. */
#include <dos.h>
#include "engine.h"

u8 ems_used; /* 94c8 */
char far *ems_frame; /* 94c9 */
int ems_left; /* 94cd */
int ems_pages; /* 94cf */
int ems_number; /* 94d1 */
char unused_tail[4]; /* 94d3: nothing in the program refers to it */

/* CODE.2 122e:2635 */
int ems_status(void)
{
    _AX = 0x4000;
    geninterrupt(0x67);
    if (!_AH)
        return 0;
    return -1;
}

/* CODE.2 122e:2646 */
void far *ems_frame_get(void)
{
    _AX = 0x4100;
    geninterrupt(0x67);
    if (!_AH)
        return MK_FP(_BX, 0);
    return 0;
}

/* CODE.2 122e:265a */
int ems_pages_free(void)
{
    _AX = 0x4200;
    geninterrupt(0x67);
    if (_AH > 9)
        return -1;
    return _BX;
}

/* CODE.2 122e:266c */
int ems_allocate(int pages)
{
    _AX = 0x4300;
    _BX = pages;
    geninterrupt(0x67);
    if (_AH > 9)
        return -1;
    return _DX;
}

/* CODE.2 122e:2685 */
int ems_map(int slot, int page, int handle)
{
    _AX = slot;
    _BX = page;
    _DX = handle;
    _AH = 0x44;
    geninterrupt(0x67);
    if (!_AH)
        return 0;
    return -1;
}

/* CODE.2 122e:26a2 */
int ems_free(int handle)
{
    _DX = handle;
    _AX = 0x4500;
    geninterrupt(0x67);
    if (!_AH)
        return 0;
    return -1;
}

/* An address here is the number of a 64 KB block and an offset. */
/* CODE.2 122e:26ba */
char far *ems_pointer(offset, block)
u16 offset;
int block;
{
    int page = block << 2;
    int start = offset;
    int slot;

    for (slot = 0; slot < 4; slot++) {
        ems_map(slot, page + slot, ems_number);
        if (page + slot >= ems_pages)
            break;
    }
    return ems_frame + start;
}

/* CODE.2 122e:2704 */
u32 ems_block_get(u16 size)
{
    u16 rest;
    ems_head_t far *head;
    u32 at;
    u8 joined;
    u8 more;

    size = size + 3 & ~3;
    head = (ems_head_t far *)ems_pointer(at = 0);
    for (;;) {
        if (!head->used && head->size >= size) {
            head->used = 1;
            if (head->size - size >= 0x100) {
                rest = head->size - size - 4;
                joined = head->joined;
                more = head->more;
                head->joined = 1;
                head->size = size;
                head = (ems_head_t far *)ems_pointer(head->size + at + 4);
                head->more = more;
                head->used = 0;
                head->joined = joined;
                head->unused_bits = 0;
                head->unused_byte = 0;
                head->size = rest;
            }
            return at + 4;
        }
        if (!head->more)
            break;
        at += (u32)head->size + 4;
        head = (ems_head_t far *)ems_pointer(at);
    }
    return 0;
}

/* Joins free blocks that lie next to each other. */
/* CODE.2 122e:2857 */
void ems_blocks_join(void)
{
    u16 size;
    ems_head_t far *head;
    u32 at;
    u8 joined;
    u8 more;

    head = (ems_head_t far *)ems_pointer(at = 0);
    for (;;) {
        if (!head->used && head->joined) {
            head = (ems_head_t far *)ems_pointer(head->size + at + 4);
            if (!head->used) {
                size = head->size;
                joined = head->joined;
                more = head->more;
                head = (ems_head_t far *)ems_pointer(at);
                head->joined = joined;
                head->more = more;
                head->size += size + 4;
            }
        } else {
            if (!head->more)
                break;
            at += (u32)head->size + 4;
            head = (ems_head_t far *)ems_pointer(at);
        }
    }
}

/* CODE.2 122e:296f */
void ems_block_free(u32 block)
{
    ems_head_t far *head;

    if (block) {
        head = (ems_head_t far *)ems_pointer(block - 4);
        head->used = 0;
        ems_blocks_join();
    }
}

/* CODE.2 122e:29a7 */
u16 ems_largest(void)
{
    ems_head_t far *head;
    u32 at;
    u16 most = 0;

    if (ems_used) {
        head = (ems_head_t far *)ems_pointer(at = 0);
        for (;;) {
            if (!head->used && head->size > most)
                most = head->size;
            if (!head->more)
                break;
            at += (u32)head->size + 4;
            head = (ems_head_t far *)ems_pointer(at);
        }
    }
    return most;
}

/* CODE.2 122e:2a28 */
void ems_blocks_make(void)
{
    ems_head_t far *head = (ems_head_t far *)ems_frame;
    int page;

    for (page = 0; page < ems_pages; page += 4) {
        ems_map(0, page, ems_number);
        head->more = 1;
        head->used = 0;
        head->joined = 0;
        head->unused_bits = 0;
        head->unused_byte = 0;
        head->size = 0xfffc;
    }
    head->more = 0;
}

/* CODE.2 122e:2a93 */
int ems_start(int pages)
{
    char far *driver;
    char name[8] = "EMMXXXX0";
    int i;

    driver = (char far *)getvect(0x67);
    driver = MK_FP(FP_SEG(driver), 10);
    ems_used = 1;
    for (i = 0; ems_used && i < 8; i++)
        if (driver[i] != name[i])
            ems_used = 0;
    if (ems_used && ems_status() == -1 || (ems_frame = ems_frame_get()) == 0 || (ems_left = ems_pages_free()) == -1)
        ems_used = 0;
    else {
        if (pages > ems_left)
            pages = ems_left;
        pages &= ~3;
        if (!pages || (ems_number = ems_allocate(pages)) == -1)
            ems_used = 0;
        else {
            ems_pages = pages;
            ems_blocks_make();
        }
    }
    return ems_used;
}

/* CODE.2 122e:2b57 */
void ems_stop(void)
{
    if (ems_used) {
        ems_free(ems_number);
        ems_used = 0;
    }
}
