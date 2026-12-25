/* options: -mm -O -zCENGINE_TEXT */
/* Mouse. The graphics driver passes these calls on to the mouse driver. */
#include <dos.h>
#include "engine.h"

int mouse_reset_result[2]; /* 94bc */
mouse_t mouse; /* 94c0 */

/* CODE.2 122e:2539 */
int *mouse_reset(void)
{
    _AX = 0x0a00;
    geninterrupt(0x60);
    mouse_reset_result[0] = _AX;
    mouse_reset_result[1] = _BX;
    return mouse_reset_result;
}

/* CODE.2 122e:2549 */
void mouse_move(int row, int column)
{
    if (mouse_present()) {
        _AX = 0x0a04;
        _CX = column << 1;
        _DX = row;
        geninterrupt(0x60);
    }
}

/* CODE.2 122e:2564 */
mouse_t *mouse_read(void)
{
    if (mouse_present()) {
        _AX = 0x0a03;
        geninterrupt(0x60);
        mouse.buttons = _BX;
        mouse.row = _DX;
        mouse.column = _CX >> 1;
    }
    return &mouse;
}

/* CODE.2 122e:2584 */
void mouse_columns_limit(int from, int to)
{
    if (mouse_present()) {
        _AX = 0x0a07;
        _CX = from;
        _DX = to;
        geninterrupt(0x60);
    }
}

/* CODE.2 122e:259d */
void mouse_rows_limit(int from, int to)
{
    if (mouse_present()) {
        _AX = 0x0a08;
        _CX = from;
        _DX = to;
        geninterrupt(0x60);
    }
}

/* CODE.2 122e:25b6 */
void mouse_release_wait(void)
{
    mouse_t *now;

    if (mouse_present())
        do {
            now = mouse_read();
            screen_changed();
        } while (now->buttons);
}

/* CODE.2 122e:25d2 */
void click_or_key_wait(void)
{
    mouse_t *now;

    if (mouse_present()) {
        do {
            now = mouse_read();
            screen_changed();
        } while (now->buttons);
        for (;;) {
            if (key_pressed())
                break;
            now = mouse_read();
            if (now->buttons)
                break;
            screen_changed();
        }
        if (key_pressed()) {
            key_last_clear();
            key_repeat();
        } else
            do {
                screen_changed();
                now = mouse_read();
            } while (now->buttons);
    } else
        key_wait();
}
