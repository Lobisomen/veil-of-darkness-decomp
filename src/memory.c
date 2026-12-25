/* options: -mm -O -zCENGINE_TEXT */
/* Memory and the start of the engine. */
#include <dos.h>
#include <stdlib.h>
#include "engine.h"

u32 memory_left(void);

long memory_most = -1;

/* CODE.2 122e:06fd */
void far *dos_allocate(u16 paragraphs)
{
    _AH = 0x48;
    _BX = paragraphs;
    geninterrupt(0x21);
    asm jc none
    _DX = _AX;
    _AX = 0;
    return MK_FP(_DX, _AX);
none:
    _DX = 0;
    _AX = 0;
    return MK_FP(_DX, _AX);
}

/* CODE.2 122e:0713 */
void dos_free(void far *block)
{
    _SI = FP_SEG(block);
    _ES = _SI;
    _AH = 0x49;
    geninterrupt(0x21);
}

/* CODE.2 122e:0723 */
u32 dos_memory_left(void)
{
    _AH = 0x48;
    _BX = 0xffff;
    geninterrupt(0x21);
    asm jnc none
    if (_AX != 7) {
        _AX = _BX;
        _DX = _BX;
        _DX >>= 12;
        _AX <<= 4;
        return (u32)MK_FP(_DX, _AX);
    }
none:
    return 0;
}

/* CODE.2 122e:0744 */
void memory_none(void)
{
    char text[34];
    long left;

    geninterrupt(3);
    video_start(0xff);
    print("Terminal Error: No main memory available.\n\r");
    print("InitMemory: ");
    ltoa(memory_most, text, 10);
    print(text);
    print("\n\r");
    left = memory_left();
    print("Largest DOS block: ");
    ltoa(left, text, 10);
    print(text);
    print("\n\r");
    engine_stop();
    program_exit(1);
}

/* CODE.2 122e:07e7 */
u32 memory_left(void)
{
    return dos_memory_left();
}

/* CODE.2 122e:07ec */
void far *mem_allocate(u32 size)
{
    char far *block;
    u8 step;

    if (memory_most == -1)
        memory_most = dos_memory_left();
    step = 0;
    block = 0;
    while (!block) {
        block = dos_allocate((size + 19) >> 4);
        if (!block && !resource_make_room(1))
            switch (step) {
            case 0:
                music_stop();
                samples_stop();
                resources_unlock();
                step++;
                break;
            case 1:
                resources_free();
                step++;
                break;
            case 2:
                memory_none();
            }
    }
    *(u32 far *)block = 0x12345678;
    return block + 4;
}

/* CODE.2 122e:08aa */
void mem_free(u32 far *block)
{
    if (!block)
        message_show("Memory Warning: Attempt to free NULL pointer", 0);
    else {
        block--;
        if (*block == 0xabcdef98)
            message_show("Attempt to free dealloc ptr.", 0);
        else if (*block != 0x12345678)
            message_show("Attempt to free unalloc ptr.", 0);
        else {
            *block = 0xabcdef98;
            dos_free(block);
        }
    }
}
