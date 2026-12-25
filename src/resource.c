/* options: -mm -O -zCENGINE_TEXT */
/* Helpers, messages and the cache of resources. */
#include <dos.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"

resource_t far *resource_entries; /* 9466 */
int resource_open_file; /* 946a */
int last_resource_loaded; /* 946c */
config_t far *config; /* 946e */
u32 res_size; /* 9472 */
void (*draw_hook)(void); /* 9476 */
void (*after_load)(int id); /* 947a */
u8 page_saved[10]; /* 947e */
int mouse_none[2]; /* 9488 */
char number_line[33]; /* 948c */
char *program_name; /* 94ad */
u8 sound_choice; /* 94af */
u32 ticks_start; /* 94b0 */
int *mouse_answer; /* 94b4 */
int resource_kept; /* 94b6 */
u8 leave_question; /* 94b8 */
u8 unused_moment; /* 94b9: nothing in the program refers to it */
u8 box_fill_color; /* 94ba */
char quit_key_flags; /* 94bb */

u8 page_depth = 0;

/* CODE.2 122e:1311 */
int mouse_present(void)
{
    return *mouse_answer;
}

/* CODE.2 122e:1318 */
int mouse_button_count(void)
{
    return *mouse_answer ? mouse_answer[1] : 0;
}

/* CODE.2 122e:132d */
void frame_draw_plain(int row, int column, int height, int width, int color)
{
    row_fill(row, column, width, color);
    if (height > 2)
        column_fill(row + 1, column, height - 2, color);
    if (height > 1)
        row_fill(row + height - 1, column, width, color);
    if (height > 2 && width > 1)
        column_fill(row + 1, column + width - 1, height - 2, color);
}

/* CODE.2 122e:13af */
void sprites_recolor(u8 *table, sprites_t far *sprites)
{
    int n;

    for (n = 0; n < sprites->count; n++)
        sprite_recolor(n, table, sprites);
}

/* CODE.2 122e:13d8 */
void sprites_draw_cut_part(int row, int column, int first, int count, sprites_t far *sprites)
{
    register int n;
    register int height;

    if (count == -1)
        count = sprites->count;
    else
        count += first;
    n = first;
    height = sprites->height;
    for (; n < count; n++, row += height)
        sprite_draw_cut(n, row, column, sprites);
}

/* CODE.2 122e:1427 */
void sprites_draw_cut(int row, int column, void far *sprites)
{
    sprites_draw_cut_part(row, column, 0, -1, sprites);
}

/* CODE.2 122e:1445 */
void sprites_draw_part(int row, int column, int first, int count, sprites_t far *sprites)
{
    register int n;
    register int height;

    if (count == -1)
        count = sprites->count;
    else
        count += first;
    n = first;
    height = sprites->height;
    for (; n < count; n++, row += height)
        sprite_draw(n, row, column, sprites);
}

/* CODE.2 122e:1494 */
void sprites_draw(int row, int column, void far *sprites)
{
    sprites_draw_part(row, column, 0, -1, sprites);
}

/* CODE.2 122e:14b2 */
void sprites_draw_id(int row, int column, int id)
{
    void far *sprites = resource_get(id);

    sprites_draw_part(row, column, 0, -1, sprites);
}

/* CODE.2 122e:14e5 */
void sprites_unpack(sprites_t far *sprites)
{
    int n;

    for (n = 0; n < sprites->count; n++)
        sprite_mirror(n, sprites);
}

/* CODE.2 122e:150b */
void sprites_pack(sprites_t far *sprites)
{
    int n;

    for (n = 0; n < sprites->count; n++)
        sprite_flip(n, sprites);
}

/* CODE.2 122e:1531 */
void page_push(u8 page)
{
    if (page_depth == 10)
        fatal("Page Stack Overflow");
    page_saved[page_depth] = canvas_page;
    page_depth++;
    page_draw_set(page);
}

/* CODE.2 122e:1563 */
void page_pop(void)
{
    if (!page_depth)
        fatal("Page Stack Underflow");
    page_draw_set(page_saved[--page_depth]);
}

char *sound_messages[6] = { "Music and Sound Effects ON", "Music OFF, Sound Effects ON", "Music and Sound Effects OFF", "Music ON", 0, "Music OFF" };

/* CODE.2 122e:158a */
void nothing_158a(void)
{
}

/* CODE.2 122e:158b */
void nothing_158b(void)
{
}

/* CODE.2 122e:158c */
void nothing_158c(void)
{
}

/* CODE.2 122e:158d */
void ticks_mark_set(void)
{
    ticks_start = ticks_now();
}

/* CODE.2 122e:159a */
void ticks_mark_clear(void)
{
    ticks_start = 0;
}

/* CODE.2 122e:15a7 */
int ticks_wait(int count, int stop)
{
    mouse_t *now;
    int buttons;
    u32 end;

    if (ticks_start)
        end = count + ticks_start;
    else
        end = ticks_now() + count;
    if (stop & 4 && !music_is_playing())
        stop &= ~4;
    do {
        quit_check();
        if (stop & 1 && key_pressed()) {
            ticks_start = 0;
            return key_wait();
        }
        if (stop & 2 && mouse_present()) {
            now = mouse_read();
            if (now->buttons) {
                buttons = now->buttons;
                do
                    now = mouse_read();
                while (now->buttons);
                ticks_start = 0;
                return buttons + 0x1f8;
            }
        }
        if (stop & 4 && !music_is_playing()) {
            ticks_start = 0;
            return 0x1f0;
        }
    } while (ticks_now() < end);
    ticks_start = 0;
    return 0;
}

/* CODE.2 122e:16ab */
char *int_text(int value)
{
    itoa(value, number_line, 10);
    return number_line;
}

/* CODE.2 122e:16c5 */
char *long_text(long value)
{
    ltoa(value, number_line, 10);
    return number_line;
}

/* CODE.2 122e:16e2 */
int sign(int value)
{
    if (value < 0)
        return -1;
    if (value > 0)
        return 1;
    return 0;
}

/* CODE.2 122e:16ff */
void resource_hook_set(void (*hook)(int id))
{
    after_load = hook;
}

/* CODE.2 122e:170f */
void screen_hook_set(void (*hook)(void))
{
    draw_hook = hook;
}

/* CODE.2 122e:171f */
void sound_menu_check(void)
{
    if (config->sound_mode != sound_choice) {
        sound_choice = config->sound_mode;
        if (sound_ready())
            message_show(sound_messages[sound_choice - 1], 0x24);
        else
            message_show(sound_messages[sound_choice + 2], 0x24);
    }
}

/* CODE.2 122e:1777 */
void screen_changed(void)
{
    if (sound_menu_on && quit_not_asked())
        sound_menu_check();
    if (draw_hook)
        (*draw_hook)();
}

/* CODE.2 122e:1799 */
void resource_file_start(char *name)
{
    int id;

    if ((resource_open_file = file_open(name)) == -1)
        fatal("Unable to open resource file");
    file_read(&res_size, 4, resource_open_file);
    last_resource_loaded = 0;
    resource_entries = mem_allocate(res_size << 3);
    for (id = 0; id < res_size; id++) {
        resource_entries[id].kind = 15;
        resource_entries[id].locked = 0;
        resource_entries[id].state = 0;
        resource_entries[id].used = 0;
        resource_entries[id].data = 0;
    }
}

/* CODE.2 122e:1878 */
void resources_unload(void)
{
    int id;

    for (id = 0; id < res_size; id++)
        if (id != resource_kept) {
            resource_unlock(id);
            resource_unload(id);
        }
}

/* CODE.2 122e:18a5 */
void resources_used_set(u32 time)
{
    int id;

    time >>= 5;
    for (id = 0; id < res_size; id++)
        if (resource_entries[id].state)
            resource_entries[id].used = time;
}

/* CODE.2 122e:18ff */
void resource_file_close(void)
{
    resources_unload();
    if (resource_open_file) {
        file_close(resource_open_file);
        resource_open_file = 0;
        res_size = 0;
    }
    if (resource_entries) {
        mem_free(resource_entries);
        resource_entries = 0;
    }
}

/* CODE.2 122e:194b */
int resources_loaded(void)
{
    return last_resource_loaded;
}

/* CODE.2 122e:194f */
void resource_head_read(head_t *head, int id)
{
    char text[80];

    file_seek_entry(id, resource_open_file);
    file_read(head, 5, resource_open_file);
    if (head->size) {
        head->extra = malloc(head->size);
        file_read(head->extra, head->size, resource_open_file);
    } else
        head->extra = 0;
    if (head->mark != 0x4845) {
        strcpy(text, "Attempt to load non-resource file: ");
        strcat(text, int_text(id));
        fatal(text);
    }
}

/* CODE.2 122e:19db */
void resource_load(int id)
{
    head_t head;

    if (!resource_entries[id].state) {
        if (after_load)
            (*after_load)(id);
        resource_head_read(&head, id);
        switch (head.kind) {
        case 1:
            resource_entries[id].data = sprites_load(&head, resource_open_file);
            break;
        case 2:
            resource_entries[id].data = font_load(&head, resource_open_file);
            break;
        case 3:
            resource_entries[id].data = song_load(&head, resource_open_file);
            break;
        case 4:
            resource_entries[id].data = sample_load(&head, resource_open_file);
            break;
        case 5:
            resource_entries[id].data = movie_load(&head, resource_open_file);
            break;
        default:
            fatal("Unknown resource type");
        }
        resource_entries[id].state = 1;
        resource_entries[id].kind = head.kind;
        resource_entries[id].locked = 0;
        if (head.extra)
            free(head.extra);
        last_resource_loaded++;
    }
    resource_entries[id].used = ticks_now() >> 5;
}

/* CODE.2 122e:1b9f */
void resource_unload(int id)
{
    void far *data;

    if (!resource_entries[id].locked && resource_entries[id].state) {
        data = resource_entries[id].data;
        switch (resource_entries[id].kind) {
        case 1:
            if (resource_entries[id].state == 1)
                sprites_free(data);
            else
                ems_block_free(data);
            break;
        case 2:
            font_free(data);
            break;
        case 3:
            song_free(data);
            break;
        case 4:
            sample_free(data);
            break;
        case 5:
            movie_free(data);
        }
        resource_entries[id].state = 0;
        resource_entries[id].used = 0;
        last_resource_loaded--;
    }
}

/* CODE.2 122e:1cc3 */
int resource_to_ems(int id)
{
    register u16 size;
    char far *block;
    char far *to;
    char far *from;

    if (ems_memory_on && resource_entries[id].state == 1 && resource_entries[id].kind == 1) {
        size = sprites_header_size(resource_entries[id].data);
        if (size >= 0x400 && size <= 0xfffc) {
            for (block = (char far *)ems_block_get(size); !block; block = (char far *)ems_block_get(size))
                if (!resource_make_room(2))
                    break;
            if (block) {
                to = ems_pointer(block);
                from = resource_entries[id].data;
                movedata(FP_SEG(from), FP_OFF(from), FP_SEG(to), FP_OFF(to), size);
                mem_free(from);
                resource_entries[id].data = block;
                resource_entries[id].state = 2;
                return 1;
            }
        }
    }
    return 0;
}

/* CODE.2 122e:1dfd */
int resource_make_room(int state)
{
    int id;
    int oldest;
    u32 time;

    if (last_resource_loaded) {
        time = 0;
        oldest = -1;
        for (id = 0; id < res_size; id++)
            if (resource_entries[id].state == state && !resource_entries[id].locked && (oldest == -1 || resource_entries[id].used < time)) {
                time = resource_entries[id].used;
                oldest = id;
            }
        if (oldest != -1) {
            if (!resource_to_ems(oldest))
                resource_unload(oldest);
            return 1;
        }
    }
    return 0;
}

/* CODE.2 122e:1ecf */
void resource_lock(int id)
{
    if (resource_entries[id].state)
        resource_entries[id].locked = 1;
}

/* CODE.2 122e:1efe */
void resource_unlock(int id)
{
    if (resource_entries[id].state)
        resource_entries[id].locked = 0;
}

/* CODE.2 122e:1f2d */
void resources_unlock(void)
{
    int id;

    for (id = 0; id < res_size; id++)
        if (id != resource_kept)
            resource_unlock(id);
}

/* CODE.2 122e:1f52 */
void resources_free(void)
{
    resources_unload();
}

/* CODE.2 122e:1f57 */
void far *resource_get(int id)
{
    resource_load(id);
    if (resource_entries[id].state == 1)
        return resource_entries[id].data;
    return ems_pointer(resource_entries[id].data);
}

/* CODE.2 122e:1fb1 */
int disk_error_handler(int error)
{
    disk_error = error;
    hardretn(-1);
}

/* CODE.2 122e:1fc6 */
void engine_start(char *resource_name)
{
    int i;
    int file;
    char text[10];

    computer_kind = cpu_find();
    text_size = 12;
    sound_menu_on = 1;
    resource_kept = -1;
    harderr(disk_error_handler);
    if (!vector_get(0x60)) {
        print("No graphics driver installed.\n");
        exit(1);
    }
    interrupts_start();
    random_start(0);
    config = driver_table();
    sound_driver_find();
    if (!config->started) {
        file = file_open("graph.ini");
        if (file == -1) {
            config->mouse_on = 1;
            config->music_kind = 0x58;
        } else {
            file_read(text, 10, file);
            file_close(file);
            for (i = 0; i < 10; i++)
                (&config->mouse_on)[i] = text[i];
            config->mouse_on -= '0';
            config->joystick_on -= '0';
        }
        config->music_kind -= '0';
        if (config->sound_card == '0') {
            sound_port_set((config->sound_port - '0' << 4) + 0x200);
            sound_interrupt_set(config->sound_interrupt - '0');
            sound_card_start();
        }
        config->started = 1;
    }
    if (config->ems_pages && ems_start(config->ems_pages << 2))
        ems_memory_on = ems_pages;
    else
        ems_memory_on = 0;
    if (config->music_kind == 0x28)
        music_disable();
    if (!config->mouse_on || !vector_get(0x33)) {
        mouse_none[0] = 0;
        mouse_none[1] = 0;
        mouse_answer = mouse_none;
    } else
        mouse_answer = mouse_reset();
    mouse_columns_limit(0, 0x27e);
    mouse_rows_limit(0, 199);
    resource_file_start(resource_name);
    music_start();
    sound_choice = config->sound_mode;
}

/* CODE.2 122e:21a8 */
void message_look_set(char *name, int font_id, u8 back)
{
    if (resource_kept != -1)
        resource_unlock(resource_kept);
    resource_kept = font_id;
    resource_load(resource_kept);
    resource_lock(resource_kept);
    program_name = name;
    box_fill_color = back;
}

/* CODE.2 122e:21e1 */
void engine_stop(void)
{
    mouse_reset();
    sound_stop();
    interrupts_restore();
    resource_file_close();
    ems_stop();
}

/* CODE.2 122e:21fa */
void program_exit(int code)
{
    before_exit();
    exit(code);
}

/* CODE.2 122e:220d */
void engine_leave(int leave)
{
    video_start(0xff);
    engine_stop();
    if (leave)
        program_exit(1);
}

/* CODE.2 122e:222f */
void fatal(char *text)
{
    register int key;

    if (resource_kept != -1 && !(quit_key_flags & 0x80)) {
        key = message_show(text, 0);
        engine_leave(0);
        if (key == 'T')
            print(text);
    } else {
        engine_leave(0);
        print(text);
    }
    program_exit(1);
}

/* CODE.2 122e:227d */
int message_show(char *text, int time)
{
    int key;
    int i;
    u32 end;
    int width;
    int row_was;
    int column_was;
    u8 page_was;
    u8 split_was;
    char far *picture;

    if (card_mode != 0xff) {
        split_was = 0xff;
        width = 0x140;
        page_was = canvas_page;
        row_was = text_row_get();
        column_was = text_column_get();
        if (card_mode != 5 && canvas_page != page_shown)
            page_draw_set(page_shown);
        else if (card_mode == 5) {
            page_draw_set(0);
            width -= 8;
        }
        picture = mem_allocate(text_size * 0x140);
        rect_get_cut(picture, 0, 0, text_size, 0x140);
        for (i = 0; i < text_size; i++)
            line_draw(i, 0, i, width - 1, box_fill_color - i);
        if (resource_kept != -1 && text) {
            text_place_set(0, 0xa0 - text_width(text, resource_kept) / 2);
            text_draw(text, resource_kept);
        }
        if (card_mode == 5 && page_shown) {
            split_was = split_top;
            if (200 - text_size < split_top)
                split_set(200 - text_size);
        }
        if (time > 1) {
            end = ticks_now() + time;
            while (ticks_now() < end)
                ;
        } else if (time == 1) {
            do
                key = key_wait();
            while (key != 'N' && key != 'Y' && key != 'S');
            if (key == 'S')
                key = 'Y';
        } else
            do
                key = key_wait();
            while (key != ' ' && key != 'T');
        rect_put_cut(picture, 0, 0, text_size, 0x140);
        mem_free(picture);
        page_draw_set(page_was);
        text_place_set(row_was, column_was);
        if (card_mode == 5 && split_was != 0xff && page_shown)
            split_set(split_was);
        return key;
    }
    print(text);
    return 0;
}

/* CODE.2 122e:248f */
void palette_changed(void)
{
    quit_key_flags |= 0x80;
}

/* CODE.2 122e:2495 */
void quit_allow(void)
{
    quit_key_flags &= 0x7f;
}

/* CODE.2 122e:249b */
int quit_not_asked(void)
{
    return !(quit_key_flags & 0x80);
}

/* CODE.2 122e:24a8 */
void quit_check(void)
{
    char text[80];

    screen_changed();
    if (quit_key_flags && !(quit_key_flags & 0x80) && !leave_question) {
        leave_question = 1;
        quit_key_flags = 0;
        strcpy(text, "Quit ");
        if (program_name)
            strcat(text, program_name);
        strcat(text, " (Y/N) ?");
        if (message_show(text, 1) == 'Y')
            engine_leave(1);
        leave_question = 0;
        quit_key_flags = 0;
    }
}

/* CODE.2 122e:252f */
void quit_ask(void)
{
    quit_key_flags |= 1;
    quit_check();
}
