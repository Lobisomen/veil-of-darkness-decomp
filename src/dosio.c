/* options: -mm -O -zCENGINE_TEXT */
/* DOS calls. The carry flag needs inline assembly. */
#include <dos.h>
#include <ctype.h>
#include <string.h>
#include "engine.h"

date_t date; /* 9a92 */
daytime_t daytime; /* 9a97 */
char folder[80]; /* 9a9a */
found_t file_found; /* 9aea */
int disk_error; /* 9b15 */

/* CODE.2 122e:4cab */
u32 bios_ticks(void)
{
    u32 far *clock = MK_FP(0, 0x46c);

    return *clock;
}

/* DOS prints up to a '$', so any in the text become '*'. */
/* CODE.2 122e:4cc9 */
void print(char *text)
{
    char *p;

    for (p = text; *p; p++)
        if (*p == '$')
            *p = '*';
    *p = '$';
    _AH = 9;
    _DX = (u16)text;
    geninterrupt(0x21);
    *p = 0;
}

/* CODE.2 122e:4cf0 */
void far_copy(void far *to, void far *from, int size)
{
    movedata(FP_SEG(from), FP_OFF(from), FP_SEG(to), FP_OFF(to), size);
}

/* CODE.2 122e:4d0d */
date_t *date_get(void)
{
    _AH = 0x2a;
    geninterrupt(0x21);
    date.weekday = _AL;
    date.month = _DH;
    date.day = _DL;
    date.year = _CX;
    return &date;
}

/* CODE.2 122e:4d24 */
daytime_t *daytime_get(void)
{
    _AH = 0x2c;
    geninterrupt(0x21);
    daytime.hour = _CH;
    daytime.minute = _CL;
    daytime.second = _DH;
    return &daytime;
}

/* CODE.2 122e:4d38 */
void find_result_set(void *to)
{
    _DX = (u16)to;
    _AH = 0x1a;
    geninterrupt(0x21);
}

/* CODE.2 122e:4d44 */
int find_first(char *name, int attribute)
{
    _DX = (u16)name;
    _CX = attribute;
    _AH = 0x4e;
    geninterrupt(0x21);
    asm jc none
    return 1;
none:
    return 0;
}

/* CODE.2 122e:4d5c */
int find_next(void)
{
    _AH = 0x4f;
    geninterrupt(0x21);
    asm jc none
    return 1;
none:
    return 0;
}

/* CODE.2 122e:4d6a */
int file_exists(char *name, int attribute)
{
    find_result_set(&file_found);
    return find_first(name, attribute);
}

/* CODE.2 122e:4d84 */
char *file_find(char *name, int attribute)
{
    find_result_set(&file_found);
    return find_first(name, attribute) ? file_found.name : 0;
}

/* CODE.2 122e:4da9 */
char *file_find_next(void)
{
    find_result_set(&file_found);
    return find_next() ? file_found.name : 0;
}

/* CODE.2 122e:4dc2 */
int file_found_attribute(void)
{
    return file_found.attribute;
}

/* CODE.2 122e:4dc8 */
u32 file_size(char *name)
{
    find_result_set(&file_found);
    if (find_first(name, 0))
        return file_found.size;
    return -1;
}

/* CODE.2 122e:4df5 */
int file_open(char *name)
{
    _DX = (u16)name;
    _AH = 0x3d;
    _AL = 0;
    geninterrupt(0x21);
    asm jnc done
    _AX = -1;
done:
    return _AX;
}

/* CODE.2 122e:4e08 */
int file_open_change(char *name)
{
    _DX = (u16)name;
    _AH = 0x3d;
    _AL = 2;
    geninterrupt(0x21);
    asm jnc done
    _AX = -1;
done:
    return _AX;
}

/* CODE.2 122e:4e1b */
int file_create(char *name)
{
    _DX = (u16)name;
    _AH = 0x3c;
    _CX = 0;
    geninterrupt(0x21);
    asm jnc done
    _AX = -1;
done:
    return _AX;
}

/* CODE.2 122e:4e2e */
void file_close(int file)
{
    _BX = file;
    _AH = 0x3e;
    geninterrupt(0x21);
}

/* CODE.2 122e:4e3a */
int file_read(void *to, int size, int file)
{
    _BX = file;
    _CX = size;
    _DX = (u16)to;
    _AH = 0x3f;
    geninterrupt(0x21);
    asm jnc done
    _AX = -1;
done:
    return _AX;
}

/* CODE.2 122e:4e51 */
int file_read_far(void far *to, int size, int file)
{
    asm push ds
    _DS = FP_SEG(to);
    _DX = FP_OFF(to);
    _BX = file;
    _CX = size;
    _AH = 0x3f;
    geninterrupt(0x21);
    asm pop ds
    asm jnc done
    _AX = -1;
done:
    return _AX;
}

/* CODE.2 122e:4e6f */
int file_write(void *from, int size, int file)
{
    _BX = file;
    _CX = size;
    _DX = (u16)from;
    _AH = 0x40;
    geninterrupt(0x21);
    asm jnc done
    _AX = 0;
done:
    return _AX;
}

/* CODE.2 122e:4e85 */
int file_write_far(void far *from, int size, int file)
{
    asm push ds
    _DS = FP_SEG(from);
    _DX = FP_OFF(from);
    _BX = file;
    _CX = size;
    _AH = 0x40;
    geninterrupt(0x21);
    asm pop ds
    asm jnc done
    _AX = 0;
done:
    return _AX;
}

/* CODE.2 122e:4ea2 */
u32 file_seek(u32 to, int from, int file)
{
    asm mov cx, word ptr to + 2
    asm mov dx, word ptr to
    _BX = file;
    _AH = 0x42;
    _AL = from;
    geninterrupt(0x21);
    asm jnc done
    _DX = -1;
    _AX = _DX;
done:
    return (u32)MK_FP(_DX, _AX);
}

/* CODE.2 122e:4ebe */
void file_seek_entry(int n, int file)
{
    u32 at;

    file_seek(n + 1 << 2, 0, file);
    file_read(&at, 4, file);
    file_seek(at, 0, file);
}

/* CODE.2 122e:4f04 */
int file_delete(char *name)
{
    _DX = (u16)name;
    _AH = 0x41;
    geninterrupt(0x21);
    asm jnc done
    _AX = -1;
done:
    return _AX;
}

/* CODE.2 122e:4f15 */
int drive_set(int drive)
{
    _DL = drive;
    _AH = 0x0e;
    geninterrupt(0x21);
    return _AL;
}

/* CODE.2 122e:4f23 */
int drive_get(void)
{
    _AH = 0x19;
    geninterrupt(0x21);
    return _AL;
}

/* CODE.2 122e:4f2a */
int drive_ready(void)
{
    int file;

    disk_error = -1;
    file = file_open("t.t");
    if (file == -1 && disk_error != -1)
        return 0;
    if (file != -1)
        file_close(file);
    return 1;
}

/* CODE.2 122e:4f5c */
int drive_count(void)
{
    return drive_set(drive_get());
}

/* CODE.2 122e:4f67 */
char *folder_get(void)
{
    register char *to;
    int error = 0;

    strcpy(folder, "?:\\");
    folder[0] = drive_get() + 'A';
    to = folder;
    to += 3;
    _DL = 0;
    _AH = 0x47;
    geninterrupt(0x21);
    asm jnc done
    error = -1;
done:
    if (error == -1)
        return 0;
    else
        return folder;
}

/* CODE.2 122e:4fa5 */
int folder_set(char *name)
{
    register int drive;
    register int old = drive_get();

    if (name[1] == ':') {
        drive = toupper(*name) - 'A';
        drive_set(drive);
        if (drive_get() != drive)
            return -1;
        name += 2;
    }
    _DX = (u16)name;
    _AH = 0x3b;
    geninterrupt(0x21);
    asm jnc done
    drive = -1;
    drive_set(old);
    return drive;
done:
    drive = 0;
    return drive;
}

/* CODE.2 122e:4ffe */
int folder_make(char *name)
{
    _DX = (u16)name;
    _AH = 0x39;
    geninterrupt(0x21);
    _AX = 0;
    asm jnc done
    _AX = -1;
done:
    return _AX;
}
