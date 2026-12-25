/* SETUP.COM, the setup program. It writes the choices of the player to GRAPH.INI.
   Built with Turbo C++ 3.0, tiny memory model. */
#include <alloc.h>
#include <conio.h>
#include <dos.h>
#include <fcntl.h>
#include <io.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned char u8;

typedef struct {
    char *text;
    int value;
} menu_t;

/* The contents of GRAPH.INI. Every choice is one letter or digit, only the two numbers are plain bytes. */
typedef struct {
    u8 mouse;           /* '1' = yes */
    u8 joystick;
    u8 graphics;        /* the letter of the driver */
    u8 sound;           /* 'X' = none, '0' = speaker, '1' = AdLib, '2' = Tandy, '3' = Roland, '4' = Sound Blaster */
    u8 port;            /* '2' = 220h */
    u8 ems_pages;       /* in units of 64 KB */
    u8 brightness;
    u8 irq;             /* '0' + number */
    u8 digital;         /* '0' = yes, 'X' = no */
    u8 unused[3];
} settings_t;

char *title = "Veil of Darkness";
u8 ems_found = 0;
int ems_pages = 0;
settings_t settings = { '0', '0', 'V', 'X', '2', 0, 0, '7', 'X', { '0', '0', '0' } };
u8 background = 1;
menu_t ok_menu[] = { { "Is this OK?", -1 }, { "YES", 'Y' }, { "NO", 'N' }, { 0, 0 } };
menu_t input_menu[] = { { "Input Device:", -1 }, { "MOUSE", 1 }, { "KEYBOARD", 0 }, { 0, 0 } };
menu_t sound_menu[] = {
    { "Sound Device:", -1 }, { "ROLAND LAPC-1", '3' }, { "CMS SOUND BLASTER", '4' }, { "ADLIB", '1' },
    { "TANDY 3 VOICE", '2' }, { "PC SPEAKER", '0' }, { "NO SOUND", 'X' }, { 0, 0 }
};
menu_t port_menu[] = {
    { "Select SoundBlaster IO Port:", -1 }, { "0x0210", '1' }, { "0x0220 (Default)", '2' }, { "0x0230", '3' }, { "0x0240", '4' },
    { "0x0250", '5' }, { "0x0260", '6' }, { "0x0270", '7' }, { "0x0280", '8' }, { 0, 0 }
};
menu_t irq_menu[] = {
    { "Select SoundBlaster DMA Interrupt:", -1 }, { "2", '2' }, { "3", '3' }, { "4", '4' }, { "5 (Default on SB16)", '5' }, { "6", '6' },
    { "7 (Default on SB)", '7' }, { "8", '8' }, { "9", '9' }, { "10", '9' + 1 }, { 0, 0 }
};
char *files_note = "NOTE: You must have the line FILES = 10 (or a higher number) in your CONFIG.SYS file for ";
char *files_note_end = " to run correctly.  Please check your setting and change it accordingly.";

int alone;              /* 1 = started without a word after the name: then the program sets and clears the screen itself */
char buffer[1024];

/* SETUP.COM 0369 */
void cursor_hide(void)
{
    _AH = 1;
    _CH = 7;
    _CL = 0;
    geninterrupt(0x10);
}

/* SETUP.COM 0376 */
void cursor_show(void)
{
    _AH = 1;
    _CH = 6;
    _CL = 7;
    geninterrupt(0x10);
}

/* Waits for a key. Ctrl+C ends the program. */
/* SETUP.COM 0383 */
char key_get(void)
{
    char key;

    while (1) {
        key = getch();
        if (key == 3) {
            if (alone == 1) {
                textmode(C80);
                clrscr();
            }
            cursor_show();
            exit(1);
        }
        return key;
    }
}

/* SETUP.COM 03bd */
void char_put(int column, int row, char letter, char color)
{
    gotoxy(column, row);
    _AH = 9;
    _AL = letter;
    _BH = 0;
    _BL = color;
    _CX = 1;
    geninterrupt(0x10);
}

/* SETUP.COM 03dc */
void text_put(int row, int column, char *text)
{
    gotoxy(column, row);
    cputs(text);
}

/* Writes a long text in lines of at most width letters. */
/* SETUP.COM 03f3 */
void text_put_wrapped(char *text, int row, int column, int width)
{
    char kept;
    int word = 0;
    int used = 0;
    int line_ready = 0;
    int space = 0;
    char *p;
    char *end;

    if (*text == 0)
        return;
    end = text;
    while (1) {
        if (line_ready) {
            kept = *end;
            *end = 0;
            text_put(row, column, text);
            if (kept == 0)
                break;
            row++;
            line_ready = 0;
            *end = kept;
            text = end + 1;
            while (*text == ' ')
                text++;
            space = 0;
        }
        used = word = 0;
        p = text;
        while (1) {
            used += word;
            word = space;
            end = p;
            while (*p != ' ' && *p != 0) {
                word++;
                p++;
            }
            if (used + word > width) {
                end--;
                break;
            }
            if (*p == 0) {
                end = p;
                break;
            }
            p++;
            space = 1;
        }
        line_ready = 1;
    }
}

/* The shadow under a box: the letters stay, their colors turn dark. */
/* SETUP.COM 04bd */
void shadow_row(int row, int column, int width)
{
    int i;
    int end;

    i = column;
    end = i + width;
    for (; i < end; i++) {
        gotoxy(i, row);
        _AH = 8;
        _BH = 0;
        geninterrupt(0x10);
        _AH &= 0x87;
        _BL = _AH;
        _AH = 9;
        _BH = 0;
        _CX = 1;
        geninterrupt(0x10);
    }
}

/* The shadow at its right. */
/* SETUP.COM 04f9 */
void shadow_column(int row, int column, int height)
{
    int i;
    int end;

    i = row;
    end = i + height;
    for (; i < end; i++) {
        gotoxy(column, i);
        _AH = 8;
        _BH = 0;
        geninterrupt(0x10);
        _AH &= 0x87;
        _BL = _AH;
        _AH = 9;
        _BH = 0;
        _CX = 1;
        geninterrupt(0x10);
    }
}

/* Draws a box with a frame, a shadow and a text in its upper and lower edge. */
/* SETUP.COM 0535 */
void box_draw(char *top_text, char *bottom_text, int text_color, int color, int row, int column, int height, int width)
{
    int y;
    int x;
    char both;
    char text[80];

    both = background << 4 | color;
    textcolor(color);
    char_put(column + width - 1, row + height - 1, 0xbe, both);
    char_put(column, row + height - 1, 0xd4, both);
    char_put(column, row, 0xd5, both);
    char_put(column + width - 1, row, 0xb8, both);
    for (x = column + 1; x < column + width - 1; x++) {
        char_put(x, row, 0xcd, both);
        char_put(x, row + height - 1, 0xcd, both);
    }
    for (y = row + 1; y < row + height - 1; y++) {
        char_put(column, y, 0xb3, both);
        char_put(column + width - 1, y, 0xb3, both);
    }
    for (x = 0; x < width - 2; x++)
        text[x] = ' ';
    text[x] = 0;
    for (y = row + 1; y < row + height - 1; y++)
        text_put(y, column + 1, text);
    if (column + width < 80)
        shadow_column(row + 1, column + width, height);
    if (row + height < 25)
        shadow_row(row + height, column + 1, width);
    if (top_text) {
        textcolor(text_color);
        strcpy(text, " ");
        strcat(text, top_text);
        strcat(text, " ");
        text_put(row, column + width / 2 - strlen(text) / 2, text);
    }
    if (bottom_text) {
        textcolor(text_color);
        strcpy(text, " ");
        strcat(text, bottom_text);
        strcat(text, " ");
        text_put(row + height - 1, column + width / 2 - strlen(text) / 2, text);
    }
}

/* SETUP.COM 0773 */
void note_show(char *text)
{
    background = 2;
    textbackground(2);
    box_draw(0, 0, 15, 15, 6, 20, 15, 40);
    textcolor(15);
    text_put_wrapped(text, 7, 21, 38);
    background = 1;
    textbackground(1);
}

/* Shows an error and ends the program. */
/* SETUP.COM 07d3 */
void error_show(char *text)
{
    textbackground(4);
    background = 4;
    box_draw(0, 0, 15, 15, 9, 25, 7, 30);
    textcolor(15);
    text_put_wrapped(text, 10, 26, 28);
    background = 1;
    textbackground(1);
    key_get();
    cursor_show();
    if (alone == 1) {
        textmode(C80);
        clrscr();
    }
    exit(1);
}

/* SETUP.COM 0853 */
void settings_show(void)
{
    int row = 4;
    char port[] = "0x02?0";
    char irq_text[10];
    char number[26];
    int column;

    textbackground(1);
    background = 1;
    textcolor(15);
    text_put(row, 5, "Current Input Device:");
    if (settings.mouse == '1')
        text_put(row, 28, "Mouse   ");
    else if (settings.joystick == '1')
        text_put(row, 28, "Joystick");
    else
        text_put(row, 28, "Keyboard");
    row += 2;
    text_put(row, 5, "Current Sound Device:");
    if (settings.sound == 'X')
        text_put(row, 28, "No Sound                                ");
    else if (settings.sound == '0')
        text_put(row, 28, "PC Speaker                              ");
    else if (settings.sound == '1')
        text_put(row, 28, "Adlib                                   ");
    else if (settings.sound == '2')
        text_put(row, 28, "Tandy 3 Voice                           ");
    else if (settings.sound == '3')
        text_put(row, 28, "Roland LAPC-1                           ");
    else
        text_put(row, 28, "CMS SoundBlaster                        ");
    if (settings.sound == '4') {
        port[4] = settings.port;
        text_put(row, 45, "at Port");
        text_put(row, 53, port);
        text_put(row, 60, "/ DMA");
        irq_text[2] = irq_text[1] = 0;
        if (settings.irq <= '9')
            irq_text[0] = settings.irq;
        else {
            irq_text[0] = (settings.irq - '0') / 10 + '0';
            irq_text[1] = (settings.irq - '0') % 10 + '0';
        }
        text_put(row, 66, irq_text);
        settings.digital = '0';
    } else
        settings.digital = 'X';
    row += 2;
    text_put(row, 5, "Expanded Memory:");
    if (!ems_found)
        text_put(row, 28, "Not Found or Not Installed.          ");
    else {
        text_put(row, 28, "                                     ");
        itoa(settings.ems_pages << 2, number, 10);
        text_put(row, 28, number);
        column = strlen(number) + 29;
        text_put(row, column, "16K Pages or ");
        column += 13;
        itoa(settings.ems_pages << 6, number, 10);
        text_put(row, column, number);
        column += strlen(number);
        text_put(row, column, "K Total Memory.");
    }
    row += 2;
    text_put(row, 5, "Palette Intensity:");
    itoa(settings.brightness, irq_text, 10);
    strcat(irq_text, "  ");
    text_put(row, 28, irq_text);
}

/* SETUP.COM 0ae6 */
void settings_read(void)
{
    int file;

    if ((file = open("GRAPH.INI", O_RDONLY | O_BINARY)) == -1)
        error_show("Cannot find file GRAPH.INI.");
    read(file, &settings, sizeof(settings));
    close(file);
    if (!ems_found)
        settings.ems_pages = 0;
    if (settings.brightness > 24)
        settings.brightness = 24;
    if (settings.sound == '4')
        settings.digital = '0';
    else
        settings.digital = 'X';
}

/* SETUP.COM 0b4a */
void settings_write(void)
{
    int file;

    if ((file = open("GRAPH.INI", O_RDWR | O_BINARY)) == -1)
        error_show("Cannot find file GRAPH.INI.");
    lseek(file, 0L, SEEK_SET);
    write(file, &settings, sizeof(settings));
    close(file);
}

/* Shows a menu; the arrow keys and Enter choose. The first line is its title. Returns the value of the chosen line. */
/* SETUP.COM 0b8f */
int menu_choose(menu_t *menu, int value)
{
    int count;
    int chosen;
    int top;
    int left;
    int key;
    char *under;
    int i;
    int n;

    cursor_hide();
    for (i = 0; menu[i].text; i++)
        if (menu[i].value == value)
            chosen = i;
    count = i;
    i += 3;
    top = 18 - i / 2;
    under = (char *)malloc(i * 72);
    gettext(22, top, 58, top + i, under);
    textbackground(3);
    background = 3;
    box_draw(menu[0].text, 0, 1, 1, top, 22, i, 36);
    textcolor(1);
    for (n = 1, left = 40; n < count; n++) {
        key = 40 - strlen(menu[n].text) / 2;
        if (key < left)
            left = key;
    }
    while (1) {
        for (n = 1; n < count; n++) {
            textbackground(n == chosen ? 1 : 3);
            textcolor(n == chosen ? 3 : 1);
            text_put(top + n + 1, left, menu[n].text);
        }
        key = key_get();
        if (key == 13)
            break;
        if (key == 0)
            key = getch();
        switch (key) {
        case 0x48:
            if (chosen > 1)
                chosen--;
            break;
        case 0x50:
            if (chosen < count - 1)
                chosen++;
            break;
        }
    }
    puttext(22, top, 58, top + i, under);
    free(under);
    cursor_show();
    return menu[chosen].value;
}

/* Asks how much expanded memory the game may use. */
/* SETUP.COM 0d41 */
u8 ems_choose(u8 pages)
{
    int key;
    int now;
    char *under;
    char text[256];
    register int top;
    register int height;

    cursor_hide();
    height = 7;
    now = pages;
    top = 16 - height / 2;
    under = (char *)malloc(height * 72);
    gettext(22, top, 58, top + height, under);
    textbackground(3);
    background = 3;
    box_draw("Select Maximum Expanded Pages", 0, 1, 1, top, 22, height, 36);
    textcolor(1);
    strcpy(text, "Use + or - to Change");
    text_put(top + 4, 40 - strlen(text) / 2, text);
    key = 0;
    while (1) {
        text_put(top + 2, 23, "                                  ");
        itoa(now << 2, text, 10);
        strcat(text, " 16K Pages");
        text_put(top + 2, 40 - strlen(text) / 2, text);
        key = key_get();
        if (key == 13)
            break;
        if (key == 0)
            key = getch();
        switch (key) {
        case '-':
            if (now > 0)
                now--;
            break;
        case '+':
            if (now + 1 << 2 <= ems_pages)
                now++;
            break;
        }
    }
    puttext(22, top, 58, top + height, under);
    free(under);
    return now;
}

/* SETUP.COM 0ec5 */
u8 brightness_choose(u8 brightness)
{
    int key;
    int now;
    char *under;
    char text[256];
    register int top;
    register int height;

    cursor_hide();
    height = 7;
    now = brightness;
    top = 16 - height / 2;
    under = (char *)malloc(height * 72);
    gettext(22, top, 58, top + height, under);
    textbackground(3);
    background = 3;
    box_draw("Select Palette Intensity", 0, 1, 1, top, 22, height, 36);
    textcolor(1);
    strcpy(text, "Use + or - to Change");
    text_put(top + 4, 40 - strlen(text) / 2, text);
    key = 0;
    while (1) {
        text_put(top + 2, 23, "                                  ");
        itoa(now, text, 10);
        text_put(top + 2, 40 - strlen(text) / 2, text);
        key = key_get();
        if (key == 13)
            break;
        if (key == 0)
            key = getch();
        switch (key) {
        case '-':
            if (now > 0)
                now--;
            break;
        case '+':
            if (now < 24)
                now++;
            break;
        }
    }
    puttext(22, top, 58, top + height, under);
    free(under);
    return now;
}

/* Opens the same file until DOS refuses, to see how many files can be open. The files are never closed. */
/* SETUP.COM 102e */
void files_check(void)
{
    int file;
    int count;

    count = 0;
    while (1) {
        if ((file = open("GRAPH.INI", O_RDONLY | O_BINARY)) == -1)
            break;
        count++;
    }
    if (count < 5) {
        strcpy(buffer, files_note);
        strcat(buffer, title);
        strcat(buffer, files_note_end);
        note_show(buffer);
        key_get();
    }
}

/* SETUP.COM 108d */
void setup_run(void)
{
    u8 mouse;
    int answer;

    if (alone == 1) {
        textmode(C80);
        textbackground(1);
        clrscr();
    }
    strcpy(buffer, title);
    strcat(buffer, " Setup");
    box_draw(buffer, "Copyright (c) 1992 Event Horizon Software", 3, 15, 1, 1, 25, 80);
    answer = 'N';
    textcolor(15);
    settings_read();
    settings.graphics = 'V';
    if (settings.mouse == '1')
        mouse = 1;
    else
        mouse = 0;
    while (1) {
        settings_show();
        answer = menu_choose(ok_menu, 'Y');
        if (answer == 'Y')
            break;
        mouse = menu_choose(input_menu, mouse);
        settings.mouse = (mouse == 1) + '0';
        settings.joystick = '0';
        settings_show();
        settings.sound = menu_choose(sound_menu, settings.sound);
        if (settings.sound == '4') {
            settings.port = menu_choose(port_menu, settings.port);
            settings.irq = menu_choose(irq_menu, settings.irq);
        }
        settings_show();
        if (ems_found)
            settings.ems_pages = ems_choose(settings.ems_pages);
        settings_show();
        settings.brightness = brightness_choose(settings.brightness);
    }
    settings_write();
    files_check();
    if (alone == 1) {
        textmode(C80);
        clrscr();
    }
}

/* Looks for a driver for expanded memory and asks it for the number of pages. */
/* SETUP.COM 11d8 */
void ems_find(void)
{
    char far *driver;
    char name[8] = "EMMXXXX0";
    int i;

    _AH = 0x35;
    _AL = 0x67;
    geninterrupt(0x21);
    i = _ES;
    driver = (char far *)MK_FP(i, 10);
    ems_found = 1;
    for (i = 0; i < 8; i++)
        if (driver[i] != name[i])
            ems_found = 0;
    if (ems_found) {
        _AX = 0x4200;
        geninterrupt(0x67);
        if (_AH > 9)
            ems_found = 0;
        else
            ems_pages = _BX;
        if (ems_pages > 1020)
            ems_pages = 1020;
    }
}

/* SETUP.COM 124d */
void main(int count)
{
    alone = count;
    ems_find();
    setup_run();
}
