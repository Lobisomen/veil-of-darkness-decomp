/* options: -mm -O -Z -zCGAME_TEXT */
/* The start of the game and its main loop. */
#include <dos.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"
#include "game.h"

u8 count_of_panels; /* 19d8 */
u8 order_of_panels[20]; /* 19d9 */
place_t panel_positions[20]; /* 19ed */
u8 panel_shown_last; /* 1a3d */
game_t game; /* 1a3e */
player_t player; /* 6a47 */
int data_file; /* 6ac8 */
int draw_page; /* 6aca */
u8 view_edge; /* 6acc */
int scroll_x; /* 6acd */
u8 view_rows; /* 6acf */
int scroll_row; /* 6ad0 */
u32 frame_ticks; /* 6ad2 */
u32 world_ticks; /* 6ad6 */
u32 frame_number; /* 6ada */
int large_memory; /* 6ade */
starts_t first_numbers; /* 6ae0 */
int key_for_player; /* 6b0a */

char *message_font = "Veil of Darkness";
char *full_message = "%q";
char *save_folder = "SAVES";
u8 split_most = 0x80;
char palette_game[0x301] = { 0xff };
void player_move(), person_move(), thrown_move();

void (*creature_acts[4])() = { 0, player_move, person_move, thrown_move };
place_t creature_steps[4] = { { 0, 0 }, { 28, 16 }, { 28, 16 }, { 28, 16 } };

/* CODE.2 0050:000f */
void before_exit(void)
{
}

/* CODE.2 0050:0010 */
void game_leave(u8 how)
{
    screen_hook_set(0);
    palette_fade_out(palette_game, 0, 0xff, 0, 0, 0);
    music_fade_out();
    config->kind = how;
    engine_stop();
    program_exit(10);
}

/* CODE.2 0050:0055 */
void leave_ask(void)
{
    if (message_show(text_get(0x23), 1) == 'Y')
        game_leave(2);
}

/* CODE.2 0050:0079 */
int creature_new(int row, int column, int direction, int pose, int picture, int stride, int delay, int id, int kind)
{
    creature_t *creature;

    if (game.creature_count >= 50)
        return 0;
    creature = &game.creatures[game.creature_count];
    creature->flags = 0;
    creature->time = ticks_now();
    creature->row = row;
    creature->column = column;
    creature->pose = pose;
    creature->picture = picture;
    creature->stride = stride;
    creature->delay = delay;
    creature->direction = direction;
    creature->id = id;
    creature->kind = kind;
    creature->counter = 0;
    game.creature_count++;
    return game.creature_count - 1;
}

/* CODE.2 0050:00ee */
void nothing_00ee(void)
{
}

/* CODE.2 0050:00ef */
void near view_size_set(void)
{
    if (game.split_now >= split_most) {
        view_rows = 0x20;
        view_edge = 0x40;
    } else if (game.split_now > 0x58) {
        view_rows = 0x18;
        view_edge = game.split_now - 0x40;
    } else {
        view_rows = 5;
        view_edge = 0x14;
    }
}

/* CODE.2 0050:0125 */
int split_allowed(int row)
{
    if (row < 0)
        row = 0;
    else if (row > split_most)
        row = split_most;
    return row;
}

/* CODE.2 0050:0149 */
void split_change(int row)
{
    row = split_allowed(row);
    if (game.split_now != row) {
        game.split_before = game.split_now;
        game.split_now = row;
        view_follow(0);
        if (game.split_before > row) {
            split_set(row);
            room_draw(0, 0);
        } else {
            room_draw(0, 0);
            split_set(row);
        }
    }
    view_size_set();
}

/* CODE.2 0050:01af */
void split_scroll(int old)
{
    scroll_row = game.creatures[0].row + 0x10 - game.split_now / 2;
    view_follow(0);
    if (game.split_now)
        rect_copy(draw_page ^ 3, scroll_row - old, 0, 0, 0, game.split_now, 0x140);
}

/* CODE.2 0050:0200 */
void split_move(int row, int fast)
{
    int step = 1;
    int old;

    pointer_hide();
    room_draw(2, 1);
    old = scroll_row;
    page_push(draw_page);
    do {
        game.split_before = game.split_now;
        game.split_now = split_allowed(game.split_now - step);
        split_set(game.split_now);
        split_scroll(old);
        step += 2;
        if (fast && key_peek() != key_for_player)
            break;
    } while (game.split_now > row);
    page_pop();
    drawn_rooms_forget();
    view_follow(0);
    pointer_moved(0, -1);
}

/* CODE.2 0050:0294 */
void split_slide(int row, int fast)
{
    int step = 1;
    int old;

    pointer_hide();
    room_draw(2, 1);
    old = scroll_row;
    page_push(draw_page);
    do {
        game.split_before = game.split_now;
        game.split_now = split_allowed(game.split_now + step);
        split_scroll(old);
        split_set(game.split_now);
        step += 2;
        if (key_shift_state(3))
            key_wait();
        if (fast && key_peek() != key_for_player)
            break;
    } while (game.split_now < row);
    drawn_rooms_forget();
    page_pop();
    view_follow(0);
    pointer_moved(0, -1);
}

/* CODE.2 0050:033b */
int split_slide_to(int row)
{
    int old = game.split_now;

    if (old != row)
        split_slide(row, 0);
    return old;
}

/* CODE.2 0050:035c */
int split_move_to(int row)
{
    int old = game.split_now;

    if (old != row)
        split_move(row, 0);
    return old;
}

/* CODE.2 0050:037d */
void talk_to_near(void)
{
    int n;

    if (person_pointed)
        n = person_pointed;
    else
        n = person_find_near();
    if (n) {
        mouse_release_wait();
        if (creature_is(game.creatures + n - 1, 2))
            talk(game.creatures[n - 1].id, &game.creatures[n - 1]);
    }
}

/* CODE.2 0050:03de */
void keys_clear(void)
{
    key_last_clear();
    key_repeat();
    key_for_player = 0;
}

/* CODE.2 0050:03ef */
void near time_message(void)
{
    u32 total;
    daytime_t *now;
    int hours;
    int minutes;

    hours = 0;
    minutes = 0;
    total = ticks_now() * 10 / 182 / 60;
    minutes = total % 60;
    hours = total / 60;
    now = daytime_get();
    if (now->hour > 12)
        now->hour -= 12;
    if (now->minute < 10)
        message_add(text_get(0x74), now->hour, now->minute, hours, minutes);
    else
        message_add(text_get(0x75), now->hour, now->minute, hours, minutes);
}

/* CODE.2 0050:04b5 */
void controls_act(void)
{
    int low;
    int high;
    u32 left;
    u8 nothing;
    u8 alt;
    u8 control;
    u8 shift;                   /* the original stores it and never reads it */
    register int i;

    nothing = 0;
    if (!(pointer_buttons_held & 1) || !pointer_act()) {
        if (pointer_buttons_held & 2)
            hand_put_away();
        else if (pointer_buttons_held & 4)
            key_for_player = 0x31;
        else if (key_peek())
            key_for_player = key_peek();
        else
            nothing = 1;
    }
    alt = key_shift_state(4);
    control = key_shift_state(3);
    shift = key_shift_state(8);
    if (key_for_player) {
        switch (key_for_player) {
        case 'V':
            for (i = 0; i < 3; i++) {
                keys_clear();
                message_add(full_message, i + 0x69);
                if (i < 2)
                    ticks_wait(0x24, 3);
            }
            break;
        case 'P':
            if (!alt)
                message_add(full_message, 0x18);
            keys_clear();
            click_or_key_wait();
            message_add(0);
            break;
        case '1':
        case '2':
        case '3':
        case '4':
            hand_use(key_for_player - '1');
            break;
        case 'C':
            keys_clear();
            talk_to_near();
            break;
        case 'I':
            inventory_redraw(-0x15);
            keys_clear();
            break;
        case '/':
            if (alt)
                message_add("%d,%d,%d", game.room, game.creatures[0].row, game.creatures[0].column);
            else {
                i = inventory_weight();
                message_add("%d/%d hps  %d.%d/%d.0 lb.", player.health, player.health_most, i / 10, i % 10, player.weight_most / 10);
                keys_clear();
            }
            break;
        case 0x13b:
            map_show(0);
            keys_clear();
            break;
        case 0x13c:
            prophecy_show();
            keys_clear();
            break;
        case 'T':
            if (alt)
                time_message();
            else
                object_take();
            keys_clear();
            break;
        case 'A':
            if (alt)
                leave_ask();
            keys_clear();
            break;
        case 0x14c:
            pointer_hide();
            if (alt)
                split_set(200);
            else
                split_change(split_most);
            pointer_moved(0, -1);
            break;
        case 'O':
            talk(0, 0);
            keys_clear();
            break;
        case 'M':
            if (alt) {
                left = memory_left();
                i = left >> 10;
                sound_driver_version(&low, &high);
                message_add("mem: %dK %ub %uE(%d) digi: %d.%d xload: %d", i, coreleft(), ems_largest() >> 10, ems_memory_on, low, high, game.story[COUNTDOWN]);
            } else {
                game.story[MAGNIFY] ^= 1;
                room_draw_all();
                message_add(full_message, game.story[MAGNIFY] + 0xbf);
            }
            keys_clear();
            break;
        case '[':
        case '-':
        case 0x14a:
            if (key_for_player == '[' || control) {
                pointer_hide();
                if (game.split_now == 0)
                    split_change(game.split_before);
                else
                    split_change(0);
                pointer_moved(0, -1);
            } else if (game.split_now > 0)
                split_move(0, 1);
            keys_clear();
            break;
        case ']':
        case '=':
        case 0x14e:
            if (key_for_player == ']' || control) {
                pointer_hide();
                if (game.split_now == split_most)
                    split_change(game.split_before);
                else
                    split_change(split_most);
                pointer_moved(0, -1);
            } else if (game.split_now < split_most)
                split_slide(split_most, 1);
            keys_clear();
            break;
        case 13:
            key_act(13);
            keys_clear();
            break;
        case ' ':
        case 'D':
        case 0x147:
        case 0x148:
        case 0x149:
        case 0x14b:
        case 0x14d:
        case 0x14f:
        case 0x150:
        case 0x151:
            if (key_act(key_for_player))
                keys_clear();
            break;
        }
        if (nothing)
            keys_clear();
    }
}

/* CODE.2 0050:086a */
void room_show(int all)
{
    if (all)
        room_redraw();
    room_draw(1, 0);
    page_draw_set(draw_page ^ 3);
    draw_page = 2;
    page_show_set(draw_page ^ 3);
    page_draw_set(3);
}

/* CODE.2 0050:08af */
void game_lost(void)
{
    split_slide_to(split_most);
    page_draw_set(draw_page ^ 3);
    rect_copy(draw_page, 0, 0, 0, 0, 0x80, 0x140);
    page_show_set(1);
    stencils_load();
    screen_join();
    page_draw_set(0);
    rect_copy(2, 0, 0, 0, 0, 200, 0x140);
    rect_copy(3, 0, 0, 0, 0, 200, 0x140);
    page_draw_set(3);
    sprites_draw_id(0, 0, 0x30);
    page_show_set(0);
    gates_show(199);
    gates_free();
    ticks_mark_set();
    ticks_wait(180, 3);
    game_leave(3);
}

/* CODE.2 0050:097e */
void sound_play(int number)
{
    if (number)
        sample_play(first_numbers.sound_first + number);
}

/* CODE.2 0050:0996 */
void near room_sound(void)
{
    switch (game.room) {
    case 10:
        if (rand() % 12 <= 3)
            sound_play(0x13);
        break;
    case 5:
    case 9:
    case 0xb4:
        sound_play(rand() % 2 + 0x10);
        break;
    case 1:
        if (rand() % 12 <= 3)
            sound_play(rand() % 2 + 0x12);
        break;
    case 0:
    case 8:
        if (rand() % 12 <= 3)
            sound_play(0x17);
        break;
    case 0x18:
        if (!person_flag(0x4a, 2))
            sound_play(0x1d);
        break;
    case 0x44:
        sound_play(0x21);
        break;
    }
}

/* CODE.2 0050:0a73 */
void time_act(void)
{
    u32 now;

    now = ticks_now();
    if (world_ticks > now)
        return;
    room_sound();
    if (player.health <= 0)
        game_lost();
    game.hours++;
    world_ticks = now + 0x6d;
    if (game.story[VITALITY])
        player_health_change(1, 0, 0, 0, 0);
    if (game.story[BLINDNESS]) {
        if (--game.story[BLINDNESS] == 0) {
            message_add(full_message, 0x90);
            inventory_redraw(-3);
        }
    }
    if (game.story[PROTECTION]) {
        if (--game.story[PROTECTION] == 0) {
            message_add(full_message, 0xbc);
            inventory_redraw(-3);
        }
    }
    if (game.story[STRENGTH]) {
        if (--game.story[STRENGTH] == 0) {
            message_add(full_message, 0xbd);
            inventory_redraw(-3);
        }
    }
    if (game.story[VITALITY]) {
        if (--game.story[VITALITY] == 0) {
            message_add(full_message, 0xbe);
            inventory_redraw(-3);
        }
    }
    if ((player.ailments & 2) && rand() % 20 == 0) {
        game.disease <<= 1;
        creature_hurt(game.creatures, game.disease, 0, 0, 0, 0, 0);
    }
    if (game.story[COUNTDOWN] && game.room != 13) {
        if (--game.story[COUNTDOWN] == 1) {
            engine_leave(0);
            print(text_get(0xe6));
            program_exit(1);
        }
    }
    if (game.story[KAIRN_SPEAKS]) {
        if (game.story[KAIRN_SPEAKS] == 2) {
            if (game.room == 0x7d && !game.story[DEIRDRE_FOUND] && game.story[CELL_KEY_GIVEN] == 1)
                message_wait(0x42, creature_find(0x42));
            if (game.story[KAIRN_LOSSES] >= 3 || game.room == 0x91)
                message_wait(0x47, creature_find(0x47));
            game.story[KAIRN_SPEAKS] = 0;
        } else
            game.story[KAIRN_SPEAKS]++;
    }
    if (game.story[KAIRN_WAITS]) {
        if (game.story[KAIRN_WAITS] == 10) {
            game.story[KAIRN] = 3;
            message_wait(0x47, creature_find(0x47));
            game.story[KAIRN_WAITS] = 0;
        } else
            game.story[KAIRN_WAITS]++;
    }
}

/* CODE.2 0050:0c9c */
void game_step(void)
{
    u32 now;
    creature_t *creature;
    int i;

    now = ticks_now();
    if (game.inside && game.creatures[0].time > now)
        return;
    for (creature = game.creatures, i = 0; i < game.creature_count; i++, creature++)
        if (creature->kind && creature->time <= now) {
            creature->time = creature->delay + now;
            (*creature_acts[creature->kind])(creature);
        }
    while (game.creatures[game.creature_count - 1].kind == 0)
        game.creature_count--;
}

/* CODE.2 0050:0d3b */
void game_run(void)
{
    for (;;) {
        time_act();
        game_step();
        controls_read();
        room_draw(0, 0);
        controls_act();
    }
}

/* CODE.2 0050:0d5a */
void nothing_0d5a(void)
{
}

/* Turns the moving colors of the game's palette. */
/* CODE.2 0050:0d5b */
void colors_turn(void)
{
    if (frame_number % 8 == 0) {
        palette_turn(palette_game, 0xe0, 0, 8);
        palette_turn(palette_game, 0xe8, 0, 8);
        palette_turn(palette_game, 0xf0, 0, 8);
        palette_turn(palette_game, 0xf8, 0, 6);
        palette_set(0xe0, 0x1e, palette_game + 1 + 0xe0 * 3);
    }
}

/* CODE.2 0050:0dde */
void colors_tick(void)
{
    if (ticks_now() != frame_ticks) {
        colors_turn();
        frame_ticks = ticks_now();
        frame_number++;
    }
}

/* CODE.2 0050:0e0a */
void data_open(char *name)
{
    if ((data_file = file_open(name)) == -1)
        fatal("Unable to open init data file.");
}

/* CODE.2 0050:0e2a */
void data_close(void)
{
    file_close(data_file);
}

/* CODE.2 0050:0e35 */
void data_read(void *to, int size)
{
    file_read(to, size, data_file);
}

/* CODE.2 0050:0e4b */
void game_data_load(void)
{
    game.story[PROPHECY_BIRD] = 1;
    game.story[PROPHECY_DAMNED] = 1;
    game.story[PROPHECY_DENIAL] = 2;
    game.story[PROPHECY_TOOL] = 2;
    game.story[COUNTDOWN] = 6;
    memset(game.room_objects, 0xff, 400);
    panel_add(0);
    video_start(5);
    palette_load(palette_game + 1, 0, 0, "COLORS.", 0x100);
    pointer_start();
    split_set(game.split_now = 0);
    view_draw(1, 0, 0);
    data_open("INIT");
    data_read(&first_numbers, sizeof(first_numbers));
    movies_start(first_numbers.movie_pictures, first_numbers.movie_scripts, first_numbers.sound_first, talk_window_draw);
    objects_start();
    steps_load();
    data_read(tile_corners, 0x14);
    data_read(&count_of_panels, 1);
    data_read(order_of_panels, count_of_panels);
    data_read(panel_positions, count_of_panels * sizeof(place_t));
    data_read(music_of_room, 200);
    data_close();
    collisions_load();
    orders_load();
    people_load();
    talk_prepare();
    memset(game.rooms_kept, 0xff, 800);
    draw_page = 1;
    if (config->countdown_on != 1)
        game.story[COUNTDOWN] = 0;
    game.story[MAY_DIG] = 1;
}

/* Asks the question from the manual before a new game, unless it was answered already. In the copy from GOG this is switched off. */
/* CODE.2 0050:0f98 */
void game_start(void)
{
    folder_make("SAVES");
    engine_start("RESOURCE.");
    message_look_set(message_font, 1, 0x3c);
    text_size = 9;
    config->countdown_on++;
    game_data_load();
    page_draw_set(0);
    sprites_draw(0, 0, resource_get(3));
    if (config->kind == 0) {
        if (config->code_known != 1)
            code_ask(0);
        palette_fade_in(palette_game, 0, 0xff, 0, 0, 0);
        screen_hook_set(colors_tick);
        split_set(game.split_now = 0);
        room_load(12, 1);
        game.creature_count = 0;
        page_draw_set(3);
        rect_copy(1, 0x10, 0, 0, 0, 0x80, 0x140);
        rect_copy(2, 0x10, 0, 0, 0, 0x80, 0x140);
        page_show_set(2);
        split_slide_to(split_most);
        talk(1, 0);
        pointer_hide();
    } else
        game.story[COMBAT] = 0xff;
    if (load_from_talk) {
        draw_page = 2;
        inventory_redraw(-3);
    } else {
        split_move_to(0);
        game.room = 13;
        inventory_start(1);
        creature_new(0x22, 0x78, 1, 0, first_numbers.movie_pictures + 0x5b, 8, 3, 0xff, 1);
        room_load(13, 1);
        page_push(3);
        sprite_draw_id(0, 0x19, 0x5c, first_numbers.wall_pictures + 14);
        sprite_draw_id(0, 0x22, 0x78, first_numbers.movie_pictures + 0x5b);
        page_pop();
        room_draw(1, 0);
        split_slide_to(split_most);
        if (config->kind) {
            palette_fade_in(palette_game, 0, 0xff, 0, 0, 0);
            screen_hook_set(colors_tick);
        }
        movie_play(1, 1, 2, 0x22, 0x78, 7);
        key_for_player = 'C';
        game.creatures[0].picture = first_numbers.player_pictures + 0x4b;
        game.creatures[0].pose = 12;
        game.creatures[0].phase = 1;
        game.creatures[0].direction = 4;
        player_enter(1);
        room_part_draw(0x22, 0x78, 0x32, 0x40);
    }
    message_add(0);
    pointer_moved(0, 2);
    pointer_slot_show(0, 2);
    nothing_00ee();
    large_memory = 1;
}

/* CODE.2 0050:1249 */
void main(int count)
{
    if (count == 2) {
        game_start();
        game_run();
        engine_stop();
        program_exit(10);
    }
    print("Bad command or file name\n\r");
    exit(10);
}
