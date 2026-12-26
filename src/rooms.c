/* options: -mm -O -Z -zCGAME_TEXT */
/* Rooms: the map, and drawing it in the right order. */
#include <dos.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"
#include "game.h"

u8 map_tile_number; /* 736a */
collision_t *room_collisions; /* 736b */
room_head_t *room_file_header; /* 736d */
order_t *orders; /* 736f */
drawn_room_t old_rooms[2]; /* 7371 */
int *solid_from; /* 74bb */
int *sort_begin; /* 74bd */
near_t doors_near[100]; /* 74bf */
element_t live_parts[25]; /* 790b */
number_t numbers_at[10]; /* 7a37 */
u8 show_parts; /* 7a73 */
visit_t far *visit_stack; /* 7a74 */
wall_t wall_edges[20]; /* 7a78 */
u8 room_region; /* 7ab4 */
int entry_count; /* 7ab5 */
int elements_used; /* 7ab7 */
int solid_count; /* 7ab9 */
int orders_known; /* 7abb */
entry_t draw_entries[50]; /* 7abd */
int number_count; /* 7be9 */
change_t room_changes[100]; /* 7beb */
u8 tile_corners[0x14]; /* 7d17 */
u8 door_is_moving; /* 7d2b */
u8 music_of_room[200]; /* 7d2c */
int nears_of_room; /* 7df4 */
int door_progress; /* 7df6 */
u8 door_direction; /* 7df8 */
int near_parts_at; /* 7df9 */
u8 change_counter; /* 7dfb */
char loaded_room_data[2000]; /* 7dfc */
int all_near_count; /* 85cc */
int flood_stack_used; /* 85ce */
u8 condition_shown; /* 85d0 */

inside_t insides[5] = {
#include "0600.tab" /* 5 x biiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii */
};
u8 wall_rules[22][10] = {
    { 2, 14, 4, 12, 99, 99, 99, 99, 7, 3 },
    { 2, 11, 6, 12, 99, 99, 99, 99, 0, 4 },
    { 6, 14, 4, 11, 99, 99, 99, 99, 1, 1 },
    { 0, 14, 4, 13, 99, 99, 99, 99, 6, 2 },
    { 0, 12, 2, 13, 99, 99, 99, 99, 5, 4 },
    { 0, 11, 6, 13, 99, 99, 99, 99, 7, 3 },
    { 2, 2, 4, 1, 6, 0, 99, 99, 0, 3 },
    { 0, 0, 2, 3, 4, 4, 99, 99, 6, 3 },
    { 0, 2, 4, 5, 6, 3, 99, 99, 99, 2 },
    { 0, 1, 2, 5, 6, 4, 99, 99, 99, 4 },
    { 0, 6, 2, 8, 4, 9, 6, 7, 99, 3 },
    { 99, 99, 99, 99, 99, 99, 99, 99, 0, 3 },
    { 99, 99, 99, 99, 99, 99, 99, 99, 7, 4 },
    { 99, 99, 99, 99, 99, 99, 99, 99, 6, 3 },
    { 99, 99, 99, 99, 99, 99, 99, 99, 7, 2 },
    { 99, 99, 99, 99, 99, 99, 99, 99, 99, 99 },
    { 99, 99, 99, 99, 99, 99, 99, 99, 6, 2 },
    { 99, 99, 99, 99, 99, 99, 99, 99, 0, 4 },
    { 99, 99, 99, 99, 99, 99, 99, 99, 6, 2 },
    { 99, 99, 99, 99, 99, 99, 99, 99, 0, 4 },
    { 99, 99, 99, 99, 99, 99, 99, 99, 6, 2 },
    { 99, 99, 99, 99, 99, 99, 99, 99, 0, 4 }
};
u8 song_bars[30] = {
    0, 68, 0, 40, 0, 48, 16, 13, 30, 32, 42, 2, 88, 4, 40, 26, 45, 34, 9, 0, 0, 5, 70, 30, 34, 26, 34, 32, 0,
    58
};
u8 stairs[29][2] = {
#include "088f.tab" /* 29 x bb */
};

/* CODE.2 0050:127f */
void collisions_load(void)
{
    int at;
    char count;
    register int file;
    register int i;

    file = file_open("XCOLL");
    file_read(&solid_count, 2, file);
    room_collisions = malloc(solid_count * sizeof(collision_t));
    solid_from = malloc(solid_count * 2);
    memset(solid_from, 0xff, solid_count * 2);
    for (i = 0, at = 0; first_numbers.room_pictures_end - first_numbers.room_pictures > i; i++) {
        file_read(&count, 1, file);
        if (count) {
            solid_from[i] = at;
            file_read(&room_collisions[at], count * sizeof(collision_t), file);
            at += count;
        }
    }
    file_close(file);
}

/* CODE.2 0050:1343 */
void orders_load(void)
{
    int at;
    char count;
    register int file;
    register int i;

    file = file_open("XSORT");
    file_read(&orders_known, 2, file);
    orders = malloc(orders_known);
    sort_begin = malloc(orders_known * 2);
    memset(sort_begin, 0, orders_known * 2);
    for (i = 0, at = 0; first_numbers.room_pictures_end - first_numbers.room_pictures > i; i++) {
        file_read(&count, 1, file);
        if (count) {
            sort_begin[i] = at;
            file_read(&orders[at], count, file);
            at += count;
        }
    }
    file_close(file);
}

/* CODE.2 0050:13f9 */
void drawn_rooms_forget(void)
{
    old_rooms[0].row = -1;
    old_rooms[1].row = -1;
}

/* CODE.2 0050:1406 */
void drawn_room_set(void)
{
    old_rooms[draw_page - 1].count = 0;
    old_rooms[draw_page - 1].row = scroll_row;
    old_rooms[draw_page - 1].column = scroll_x;
}

/* CODE.2 0050:143f */
int drawn_add(int n, int row, int column, int id)
{
    int page;
    int result;
    register drawn_t *place;

    page = draw_page - 1;
    result = 0;
    if (old_rooms[page].count < 20) {
        result = sprite_draw_cut_id(n, row, column, id);
        if (result) {
            place = &old_rooms[page].places[old_rooms[page].count];
            place->row = last_drawn_area.row;
            place->column = last_drawn_area.column;
            place->height = last_drawn_area.height;
            place->width = last_drawn_area.width;
            old_rooms[page].count++;
        }
    }
    return result;
}

/* From a place on the map to a place on the slanted floor. */
/* CODE.2 0050:14cd */
void map_to_floor(int *row, int *column)
{
    int r = *row;
    int c = *column;

    *row = (r << 4) + (c << 4) + 0x40;
    *column = (c << 5) - (r << 5);
}

/* CODE.2 0050:1509 */
void map_point(int *row, int *column)
{
    int r = *row - 0x10;
    int c = *column / 2;

    *row = (r - c) / 32 - 1;
    *column = (r + c) / 32 - 1;
}

/* CODE.2 0050:1547 */
void creature_map_point(creature_t *creature, int *row, int *column)
{
    if (creature->direction == 1) {
        *column -= 8;
        *row -= 4;
    }
    map_point(row, column);
}

/* CODE.2 0050:156d */
void near room_buffer_make(void)
{
    visit_stack = mem_allocate(0x36b0L);
    flood_stack_used = 0;
}

/* CODE.2 0050:1589 */
void near room_buffer_free(void)
{
    mem_free(visit_stack);
    visit_stack = 0;
    flood_stack_used = 0;
}

/* CODE.2 0050:15ab */
void near pascal visit_push(u8 *at, int way, u8 *from, u8 *to)
{
    visit_t far *visit;

    visit = &visit_stack[flood_stack_used];
    visit->at = at;
    visit->way = way;
    visit->from = from;
    visit->to = to;
    if (++flood_stack_used >= 2000)
        fatal("Visibility stack overflow");
}

/* CODE.2 0050:15fc */
int visit_pop(visit_t *to)
{
    visit_t far *visit;

    if (!flood_stack_used)
        return 0;
    flood_stack_used--;
    visit = &visit_stack[flood_stack_used];
    far_copy(to, visit, sizeof(visit_t));
    return 1;
}

/* CODE.2 0050:1640 */
void map_flags_keep(u8 mask)
{
    u8 *p;
    int i;

    for (i = 0, p = game.map_flags[0]; i < 0x1000; i++, p++)
        *p &= mask;
}

/* CODE.2 0050:165d */
int near pascal map_flag_is_door(u8 *flag)
{
    map_tile_number = game.map[0][flag - game.map_flags[0]];
    if (map_tile_number >= 0x1a && map_tile_number <= 0x1e)
        return 1;
    return 0;
}

/* CODE.2 0050:1687 */
void map_look(u8 *from, int way, u8 *a, u8 *b)
{
    u8 *last;
    visit_t visit;
    register u8 *p;
    register u8 *first;

    room_buffer_make();
    visit_push(from, way, a, b);
    for (;;) {
        if (!visit_pop(&visit))
            break;
        p = visit.at;
        if (*p & 0x40)
            continue;
        if (map_flag_is_door(p)) {
            first = p;
            last = p;
            while (map_flag_is_door(first))
                first--;
            while (map_flag_is_door(last))
                last++;
            for (p = first; p <= last; p++)
                *p |= 0x40;
            for (p = visit.way + first; visit.way + last >= p; p++)
                if (!(*p & 0x40))
                    visit_push(p, visit.way, visit.way + first, visit.way + last);
            for (p = first - visit.way; visit.from - visit.way > p; p++)
                if (!(*p & 0x40))
                    visit_push(p, -visit.way, first - visit.way, last - visit.way);
            for (p = visit.to - visit.way; last - visit.way >= p; p++)
                if (!(*p & 0x40))
                    visit_push(p, -visit.way, first - visit.way, last - visit.way);
        } else
            *p |= 0x40;
    }
    room_buffer_free();
}

/* CODE.2 0050:17ac */
void visible_find(void)
{
    int row = game.creatures[0].row;
    int column = game.creatures[0].column;
    u8 *flag;

    map_point(&row, &column);
    map_flags_keep(0xbf);
    flag = &game.map_flags[row][column];
    map_look(flag, 0x40, flag, flag);
}

/* CODE.2 0050:17f6 */
void map_seen_keep(void)
{
    int bit;
    u8 *from;
    int i;
    u8 *to;

    i = game.room - 0xb5;
    if (i >= 0 && i < 5) {
        from = game.map_flags[0];
        to = game.map_seen[i];
        memset(to, 0, 0x200);
        for (i = 0; i < 0x200; i++, to++)
            for (bit = 0; bit < 8; bit++, from++)
                if (*from & 0x80)
                    *to |= 0x80 >> bit;
    }
}

/* CODE.2 0050:1868 */
void map_seen_get(void)
{
    u8 *to;
    u8 *from;
    register int i;
    register int bit;

    i = game.room - 0xb5;
    if (i >= 0 && i < 5) {
        from = game.map_seen[i];
        to = game.map_flags[0];
        map_flags_keep(0x7f);
        for (i = 0; i < 0x200; i++, from++)
            for (bit = 0x80; bit; bit >>= 1, to++)
                if (bit & *from)
                    *to |= 0x80;
    }
}

/* CODE.2 0050:18d0 */
u8 *map_pointer(int row, int column)
{
    return &game.map[row][column];
}

/* CODE.2 0050:18e2 */
int map_get(int row, int column)
{
    return game.map[row][column];
}

/* CODE.2 0050:18f7 */
int map_flags_get(int row, int column)
{
    return game.map_flags[row][column];
}

/* CODE.2 0050:190c */
int map_is_visible(int row, int column)
{
    return map_flags_get(row, column) & 0x40;
}

/* CODE.2 0050:1920 */
void map_set(int row, int column, u8 tile)
{
    game.map[row][column] = tile;
}

/* CODE.2 0050:1936 */
int near pascal change_find(int row, int column)
{
    int i;

    for (i = 0; change_counter > i; i++)
        if (room_changes[i].row == row && room_changes[i].column == column)
            return i;
    if (change_counter >= 100)
        fatal("Too many modifications to map!");
    i = change_counter;
    room_changes[i].tile = 0xff;
    change_counter++;
    return i;
}

/* CODE.2 0050:19a1 */
void near pascal map_change(int row, int column, u8 tile)
{
    int n;
    u8 *place;
    u8 *change;

    place = map_pointer(row, column);
    n = change_find(row, column);
    change = (u8 *)&room_changes[n];
    *change++ = row;
    *change++ = column;
    if (*change == 0xff)
        *change = *place;
    *place = tile;
}

/* CODE.2 0050:19f0 */
int near pascal visible_beside(int row, int column, int way)
{
    int c;
    register int r;

    c = column;
    r = row;
    r += step_list[way][0];
    c += step_list[way][1];
    if (r < 0 || c < 0 || game.map_rows <= r || game.map_columns <= c)
        return 0;
    return map_is_visible(r, c) ? 1 : 0;
}

/* CODE.2 0050:1a4a */
int near pascal hidden_beside(int row, int column, int way)
{
    int c;
    register int r;

    c = column;
    r = row;
    r += step_list[way][0];
    c += step_list[way][1];
    if (r < 0 || c < 0 || game.map_rows <= r || game.map_columns <= c)
        return 0;
    return !map_is_visible(r, c);
}

/* CODE.2 0050:1a9e */
void map_changes_undo(void)
{
    int row;
    int column;
    u8 tile;
    int i;
    u8 *change;

    for (i = 0, change = (u8 *)room_changes; change_counter > i; i++) {
        row = *change++;
        column = *change++;
        tile = *change++;
        *map_pointer(row, column) = tile;
    }
    change_counter = 0;
}

/* CODE.2 0050:1aed */
void near room_rows_find(void)
{
    u8 tile;
    u8 *flag;
    u8 *rule;
    int at;
    int i;
    register int row;
    register int column;

    for (row = 0; row < game.map_rows; row++)
        for (column = 0; column < game.map_columns; column++) {
            at = (row << 6) + column;
            flag = game.map_flags[0] + at;
            *flag &= 0xc0;
            tile = game.map[0][at];
            if (tile == 0xff) {
                *flag &= 0xbf;
                continue;
            }
            if (!(*flag & 0x40))
                continue;
again:
            if (tile >= 0x32 && tile <= 0x4f) {
                if (tile % 10 < 5)
                    tile = 1;
                else
                    tile = 3;
            }
            if (tile > 0x15)
                continue;
            rule = wall_rules[tile];
            for (i = 0; i < 8; i += 2) {
                if (rule[i] == 0x63)
                    break;
                if (hidden_beside(row, column, rule[i])) {
                    tile = rule[i + 1];
                    map_change(row, column, tile);
                    goto again;
                }
            }
            if (rule[8] != 0x63)
                *flag |= visible_beside(row, column, rule[8]);
            if (rule[9] != 0x63)
                *flag |= visible_beside(row, column, rule[9]) << 1;
        }
}

/* CODE.2 0050:1c13 */
void room_find(void)
{
    if (game.inside) {
        map_changes_undo();
        visible_find();
        room_rows_find();
    }
}

/* CODE.2 0050:1c26 */
void song_play(int song, int bars)
{
    if (config->sound_mode == 1 && song != 99) {
        if (bars == -1)
            bars = song_bars[song];
        if (song != 0x13 && song != 0x14)
            music_fade_in(first_numbers.song_first + song, -1);
        else
            music_play(first_numbers.song_first + song, -1);
        if (bars)
            music_length_set(bars);
        if (music_is_playing())
            room_region = song + 1;
    }
}

/* CODE.2 0050:1c9b */
int music_wanted(void)
{
    int song = music_of_room[game.room];

    if (!song) {
        song = room_region;
        song--;
    }
    if (song == 0x1a && game.story[PROPHECY_KNOWN] && !game.story[MUSICIAN_KILLED])
        song = 0x18;
    return song;
}

/* CODE.2 0050:1cd1 */
void music_check(void)
{
    int song = music_wanted();

    if (music_is_playing() && room_region != song + 1)
        music_fade_out();
}

/* CODE.2 0050:1cf4 */
void music_change_room(void)
{
    int song = music_wanted();

    if (room_region != song + 1)
        song_play(song, song_bars[song]);
    if (music_is_playing()) {
        if (song == 0x16 && game.room != 0xb3)
            volume_set(100);
        else if ((song == 0x18 || song == 0x1a) && game.room != 0x31) {
            if (game.room == 0x32)
                volume_set(110);
            else if (game.room == 0x33)
                volume_set(100);
            else
                volume_set(90);
        } else
            volume_set(127);
    }
}

/* CODE.2 0050:1d79 */
int part_is_hidden(int list, part_t far *part)
{
    int how;
    int now;

    if (list == 9)
        door_progress = part->number;
    now = game.story[part->number] - part->row;
    how = part->id;
    if (how == 0 && now >= 0 || how == 1 && now != 0 || how == 2 && now <= 0)
        return 1;
    return 0;
}

/* CODE.2 0050:1dd0 */
void parts_draw(int from, int to, int row, int column)
{
    part_t far *part;
    int list;

    part = &room_file_header->parts[room_file_header->starts[from]];
    for (list = from; list <= to; part++) {
        switch (part->kind) {
        case 0:
            list = to;
            break;
        case 1:
            if (++list == 8)
                objects_draw_all(game.room, 0, 0);
            break;
        case 2:
            sprite_draw_cut_id(part->number, part->row - row, part->column - column, part->id);
            if (show_parts) {
                rect_copy(draw_page ^ 3, scroll_row, scroll_x, 0, 0, 0x80, 0x140);
                key_wait();
            }
            break;
        case 3:
            if (part_is_hidden(list, part))
                part++;
            break;
        }
    }
}

/* CODE.2 0050:1ebe */
void near pascal view_fill(int color)
{
    int top = view_limits.top;
    int left = view_limits.left;

    rect_fill(top, left, view_limits.bottom - top + 1, view_limits.right - left + 1, color);
}

/* CODE.2 0050:1eec */
void room_part_draw(int row, int column, int height, int width)
{
    if (!game.inside) {
        door_progress = 0;
        drawn_rooms_forget();
        page_push(3);
        view_limits_set(row, column, row + height - 1, column + width - 1);
        view_fill(0);
        parts_draw(0, 7, 0, 0);
        parts_draw(9, 9, 0, 0);
        parts_draw(8, 8, 0, 0);
        page_pop();
    }
}

/* CODE.2 0050:1f63 */
void room_draw_all(void)
{
    room_part_draw(0, 0, 0xe0, 0x200);
}

/* CODE.2 0050:1f77 */
void room_draw_by_parts(void)
{
    show_parts = 1;
    room_part_draw(0, 0, 0xe0, 0x200);
    show_parts = 0;
}

/* CODE.2 0050:1f95 */
void near pascal wall_add(part_t far *part, int n)
{
    int column;
    int second;
    int first;
    sprites_t far *sprites;
    register order_t *order;
    register int row;

    sprites = resource_get(part->id);
    order = sort_begin[part->id - first_numbers.room_pictures] + orders + part->number;
    row = part->row + sprites->height;
    column = part->column + order->at;
    second = (row - column / 2 + 0x100) / 2;
    first = (column / 2 + row) / 2;
    wall_edges[n].upright = order->upright;
    if (order->upright == 1)
        wall_edges[n].edge = (first << 8) + second;
    else
        wall_edges[n].edge = (second << 8) + first;
}

/* CODE.2 0050:2076 */
void near walls_find(void)
{
    part_t far *part;
    int done;
    int start;
    int hidden;
    collision_t *collision;
    register int i;
    register near_t *near_;

    nears_of_room = near_parts_at;
    hidden = 0;
    part = &room_file_header->parts[room_file_header->starts[9]];
    done = 0;
    near_ = &doors_near[near_parts_at];
    for (i = 0; !done; part++, i++) {
        if (i >= 20)
            fatal("Out of Table sort space");
        switch (part->kind) {
        case 0:
        case 1:
            done = 1;
            break;
        case 2:
            if ((start = solid_from[part->id - first_numbers.room_pictures]) != -1) {
                collision = room_collisions + start + part->number;
                near_->row = part->row + collision->row + 4;
                near_->column = part->column + collision->column + 4;
                near_->right = collision->right - 1;
                near_->left = collision->left - 1;
                near_->which = hidden == 0 ? 0xff : 0xfe;
                near_++;
                if (++nears_of_room >= 100)
                    fatal("Out of table collision space");
                hidden = 0;
            }
            wall_add(part, i);
            break;
        case 3:
            if (part_is_hidden(0, part))
                part++;
            else
                hidden = 1;
            break;
        }
    }
}

/* CODE.2 0050:21d4 */
void near pascal pictures_choose(int n)
{
    game.wall_pictures = n * 2 + first_numbers.map_pictures + 0x18;
    game.edge_pictures = (n <= 2 ? n : 2) + first_numbers.map_pictures + 0x10;
    game.door_pictures = first_numbers.map_pictures + n;
    game.ornament_pictures = n * 3 + first_numbers.map_pictures + 4;
    game.unused_pictures = first_numbers.map_pictures + n + 0x13;
}

/* CODE.2 0050:2228 */
void near map_mark_middle(void)
{
    int row;
    int column;

    for (row = 11; row <= 17; row++)
        for (column = 19; column <= 27; column++)
            game.map_flags[row][column] |= 0x80;
}

/* CODE.2 0050:2250 */
void room_load(int to, int draw)
{
    int holder;
    u8 *line;
    u8 place[2];
    u8 what[10];
    id_list_t list;
    int i;
    room_mark_t mark;
    room_head_t head;
    int people;
    int things;
    int row;
    int column;
    thing_t thing;
    register int file;
    register int object;

    if (room_file_header)
        room_file_header = 0;
    if (!loading) {
        if (game.inside) {
            map_changes_undo();
            if (to == 0x41)
                map_mark_middle();
            map_seen_keep();
        }
        creatures_keep();
        game.room = to;
    }
    music_check();
    game.inside = 0;
    file = file_open("ROOMS");
    file_seek_entry(to, file);
    if (to >= 0xb5) {
        near_parts_at = 0;
        nears_of_room = 0;
        game.inside = 1;
        memset(game.map, 0xff, 0x1000);
        if (!loading)
            map_seen_get();
        file_read(&game.map_rows, 1, file);
        file_read(&game.map_columns, 1, file);
        file_seek(0x40L, 1, file);
        for (row = 0, line = game.map[0]; row < game.map_rows; row++, line += 0x40)
            file_read(line, game.map_columns, file);
        for (;;) {
            file_read(place, 2, file);
            if (place[0] == 0xff && place[1] == 0xff)
                break;
            row = place[0];
            column = place[1];
            map_to_floor(&row, &column);
            file_read(&list.count, 1, file);
            file_read(list.ids, list.count, file);
            file_read(what, 2, file);
            switch (what[1]) {
            case 9:
                file_read(what, 1, file);
                creature_make(what[0], row, column);
                break;
            case 4:
                file_read(what, 1, file);
                break;
            case 1:
                file_read(what, 1, file);
                map_set(place[0], place[1], what[0] + 0x32);
                break;
            }
            if (game.rooms_seen[to])
                continue;
            holder = -1;
            for (i = 0; i < list.count; i++) {
                object = object_make(list.ids[i]);
                if (holder == -1 || !object_put_inside(holder, object))
                    object_drop(object, game.room, row + 0x10, column + 0x10);
                if (object_holds(object))
                    holder = object;
            }
        }
        pictures_choose(insides[to - 0xb5].pictures);
        if (to == 0xb5)
            game.map[43][32] = 0x15;
        else if (to == 0xb7)
            game.map[28][19] = 0x14 - (game.story[WALL_PRIED] << 1);
        else if (to == 0xb9)
            game.map[11][23] = 0x13;
    } else {
        if (to == 0 && game.story[PROPHECY_KNOWN])
            game.story[DEIRDRE_PLACE] = rand() % 3;
        file_read(&mark, 5, file);
        if (mark.mark != 0x4845)
            fatal("Attempt to LoadRoom a non-room\n");
        file_read(&head, 0x43, file);
        if ((row = head.count * sizeof(part_t) + 0x43) >= 2000)
            fatal("Room data too large!");
        room_file_header = (room_head_t *)loaded_room_data;
        memcpy(room_file_header, &head, 0x43);
        file_read(room_file_header->parts, room_file_header->count * sizeof(part_t), file);
        file_read(&people, 2, file);
        if (people)
            for (row = 0; row < people; row++) {
                file_read(&thing, 5, file);
                creature_make(thing.id, thing.row, thing.column);
            }
        file_read(&things, 2, file);
        if (things)
            for (row = 0; row < things; row++) {
                file_read(&thing, 5, file);
                if (!game.rooms_seen[to])
                    object_drop(object_make(thing.id), to, thing.row, thing.column);
            }
        file_read(&near_parts_at, 2, file);
        if (near_parts_at)
            file_read(doors_near, near_parts_at * sizeof(near_t), file);
        file_read(&door_direction, 1, file);
        door_direction = (door_direction << 1) + 1;
        walls_find();
        if (to >= 0x97 && to <= 0xb2)
            room_file_header->columns = 0x140;
        if (room_file_header->rows > 0xe0)
            room_file_header->rows = 0xe0;
        if (room_file_header->columns > 0x200)
            room_file_header->columns = 0x200;
        if (!loading && game.room == 13 && !game.story[RIBBON_GIVEN] && game.story[ANDREI_KNOWN] == 1) {
            game.story[RIBBON_GIVEN] = 1;
            object_drop(object_make(0x13), 13, 0x6a, 0x8e);
        }
        if (draw)
            room_draw_all();
    }
    if (!loading) {
        creatures_return();
        if (game.room == 0x91 || game.room == 0x7d)
            game.story[KAIRN_SPEAKS] = 1;
        else
            game.story[KAIRN_SPEAKS] = 0;
        game.story[KAIRN_WAITS] = 0;
    }
    game.rooms_seen[to] = 1;
    file_close(file);
    if (game.room == 0x67)
        panel_add(12);
    if (game.room == 9)
        game.things_done |= 8;
    music_change_room();
    if ((game.room == 0x86 || game.room == 0x88) && inventory_touch(10))
        inventory_redraw(-3);
}

/* CODE.2 0050:27ab */
void view_follow(int all)
{
    int height;

    if (!game.inside) {
        if (all)
            height = 0x80;
        else
            height = game.split_now;
        if (scroll_row + height > room_file_header->rows)
            scroll_row = room_file_header->rows - height;
        if (scroll_x + 0x140 > room_file_header->columns)
            scroll_x = room_file_header->columns - 0x140;
        if (0xe0 - height - 1 < scroll_row)
            scroll_row = 0xe0 - height - 1;
        if (scroll_x > 0xc0)
            scroll_x = 0xc0;
        if (scroll_row < 0)
            scroll_row = 0;
        if (scroll_x < 0)
            scroll_x = 0;
        scroll_x &= ~3;
    }
}

/* CODE.2 0050:283f */
void near pascal player_put(int row, int column)
{
    game.creatures[0].row = row;
    game.creatures[0].column = column;
    map_to_floor(&game.creatures[0].row, &game.creatures[0].column);
}

/* CODE.2 0050:2860 */
void player_enter(int door)
{
    register int n;

    if (game.inside) {
        n = game.room - 0xb5;
        player_put(insides[n].doors[door].row, insides[n].doors[door].column);
        room_find();
    } else {
        game.creatures[0].row = room_file_header->doors[door].row;
        game.creatures[0].column = room_file_header->doors[door].column;
    }
    scroll_row = game.creatures[0].row + 0x10 - game.split_now / 2 & ~7;
    scroll_x = game.creatures[0].column - 0xa0 & ~7;
    view_follow(0);
}

/* CODE.2 0050:2901 */
int is_near(near_t *place, int row, int column)
{
    int r = (row - place->row) / 2;
    int c = (column - place->column) / 4;

    if (r < c || -c > r || r - c > place->right || r + c > place->left)
        return 0;
    return 1;
}

/* CODE.2 0050:295b */
int near_find(int row, int column, near_t *places, int count)
{
    int i;
    near_t *place = places;

    for (i = 0; i < count; i++, place++)
        if (is_near(place, row, column))
            return i;
    return -1;
}

/* CODE.2 0050:298d */
int condition_check(int kind)
{
    register int yes;

    condition_shown = 0;
    if (kind >= 0x80)
        yes = game.story[0x100 - kind];
    else {
        if (kind == 0 || object_kind(game.hand_object) == kind || inventory_count(kind))
            yes = 1;
        else
            yes = 0;
        if (kind && yes) {
            message_add(text_get(0x71), kind);
            condition_shown = 1;
        } else
            message_add(0);
    }
    return yes;
}

/* CODE.2 0050:2a04 */
void stairs_show(int to)
{
    u8 *pair;

    for (pair = stairs[0]; *pair != 0xff; pair += 2) {
        if (pair[0] == game.room && pair[1] == to) {
            movie_play(1, draw_page ^ 3, draw_page, 0x7fff, 0x7fff, 9);
            return;
        }
        if (pair[1] == game.room && pair[0] == to) {
            movie_play(1, draw_page ^ 3, draw_page, 0x7fff, 0x7fff, 10);
            return;
        }
    }
}

/* The game asks the question from the manual a second time here. In the copy from GOG this is switched off. */
/* CODE.2 0050:2a7f */
int room_enter(int to, int door, int row, int column)
{
    int split;

    if (to == 3) {
        game.creatures[0].row = row;
        game.creatures[0].column = column;
        map_show(1);
        return 1;
    }
    if (to == 0xb8) {
        pointer_hide();
        game.creatures[0].kind = 0;
        room_draw(2, 0);
        movie_play_in_room(0, draw_page ^ 3, draw_page, 0x5c, 0x34, 0x17);
        game.creatures[0].kind = 1;
        pointer_moved(0, -1);
    }
    stairs_show(to);
    room_load(to, 1);
    player_enter(door);
    inventory_redraw(-3);
    message_add(0);
    if (config->code_known != 1) {
        pointer_hide();
        split = game.split_now;
        code_ask(1);
        page_show_set(1);
        split_set(game.split_now = split);
        room_redraw();
        palette_fade_in(palette_game, 0, 0xff, 0, 0, 0);
        screen_hook_set(colors_tick);
        pointer_moved(0, -1);
    }
    return 0;
}

/* CODE.2 0050:2ba4 */
int exit_take(int row, int column, int old_row, int old_column)
{
    exit_t *way;
    int i;

    way = insides[game.room - 0xb5].exits;
    for (i = 0; i < 5; i++, way++)
        if (way->row == row && way->column == column) {
            room_enter(way->room, way->door, old_row, old_column);
            return 1;
        }
    return 0;
}

/* CODE.2 0050:2bf6 */
void near creature_31_make(void)
{
    creature_t *creature = creature_find(0x31);

    if (!creature) {
        creature = creature_make(0x31, 0x3e, 0x196);
        if (creature)
            creature->pose = 0;
    }
}

/* CODE.2 0050:2c27 */
int player_step_inside(int row, int column, int old_row, int old_column, int way)
{
    row += step_list[way][0];
    column += step_list[way][1];
    if (map_get(row, column) == 0x1a && exit_take(row, column, old_row, old_column))
        return 0;
    game.creatures[0].row = row;
    game.creatures[0].column = column;
    map_to_floor(&game.creatures[0].row, &game.creatures[0].column);
    room_find();
}

/* CODE.2 0050:2c8c */
int creature_step(creature_t *creature, int old_row, int old_column)
{
    int row;
    int column;
    u8 tile;
    u8 way;
    int rows;
    int columns;
    register int n;

    rows = creature_steps[creature->kind].row;
    columns = creature_steps[creature->kind].column;
    if (game.inside) {
        row = creature->row;
        column = creature->column;
        if (creature_is(creature, 3))
            creature_map_point(creature, &row, &column);
        else
            map_point(&row, &column);
        tile = map_get(row, column);
        if (tile >= 0x1b && tile <= 0x1e)
            return 0;
        if (creature == game.creatures) {
            if (tile == 0x1a && exit_take(row, column, old_row, old_column))
                return 0;
            if ((game.creatures[0].direction & 1) == 1) {
                way = game.creatures[0].direction + 7 & 7;
                if (tile >= 0x10 && tile <= 0x13) {
                    player_step_inside(row, column, old_row, old_column, way);
                    message_add(0);
                    return 2;
                }
                if (game.room == 0xb5 && tile == 0x15) {
                    if (condition_check(0x21)) {
                        player_step_inside(row, column, old_row, old_column, way);
                        return 0;
                    }
                    message_add(full_message, 0x73);
                } else if (tile == 0x15 || tile == 0x14)
                    message_add(full_message, 0x73);
            }
        }
back:
        creature->row = old_row;
        creature->column = old_column;
        return 1;
    }
    n = near_find(creature->row + rows, creature->column + columns, doors_near, near_parts_at);
    if (n == -1)
        goto back;
    if (doors_near[n].which == 0xff)
        return 0;
    if (creature_is(creature, 3) && doors_near[n].which == 6 && game.room == 2)
        return 0;
    if (creature != game.creatures)
        goto back;
    if (!condition_check(doors_near[n].condition)) {
        creature->row = old_row;
        creature->column = old_column;
        if (doors_near[n].condition == 1) {
            if (!(game.things_done & 1)) {
                game.things_done |= 1;
                message_wait(2, 0);
            }
            message_add(full_message, 0x72);
        } else if (doors_near[n].condition < 0x80)
            message_add(full_message, 0x73);
        else if (doors_near[n].which == 6 && game.room == 1 && game.creatures[0].column >= 0x140)
            creature_31_make();
        return 1;
    }
    if (!game.story[NAME_KNOWN]) {
        game.story[NAME_KNOWN] = 1;
        strcpy(player.name, "Squid McFearson");
        inventory_redraw(-3);
    }
    if (doors_near[n].which == 6) {
        if (game.room == 2 && !person_flag(0x60, 1))
            message_wait(0x60, 0);
        return 0;
    }
    if (game.room == 0x91 && game.story[KAIRN_LOSSES] < 3 || game.room == 0x7d && game.story[KAIRN_LOSSES] >= 3) {
        creature->row = old_row;
        creature->column = old_column;
        message_wait(0x41, 0);
        keys_clear();
        if (game.room == 0x7d)
            player_enter(2);
        else
            player_enter(0);
        return 1;
    }
    part_open();
    if (room_enter(doors_near[n].which, doors_near[n].door, old_row, old_column))
        return 2;
    return 0;
}

/* CODE.2 0050:3013 */
void near_creatures_add(creature_t *except)
{
    int i;
    int person;
    register creature_t *creature;
    register near_t *place;

    all_near_count = nears_of_room;
    place = &doors_near[nears_of_room];
    for (i = 0, creature = game.creatures; i < game.creature_count; i++, creature++) {
        if (!creature->kind || creature == except || creature == last_creature)
            continue;
        if ((person = creature_is(creature, 2)) && person_flag(creature->id, 0x800))
            continue;
        if (i == 0 || person && !creature_is_fixed(creature)) {
            place->row = creature->row + 0x16;
            place->column = creature->column + 0x10;
            place->right = 5;
            place->left = 5;
        } else {
            if (creature_is(creature, 3)) {
                place->row = creature->row + 12;
                place->column = creature->column + 4;
            } else {
                place->row = creature->row + 0x14;
                place->column = creature->column + 0x10;
            }
            place->right = 8;
            place->left = 8;
        }
        place->which = i;
        place++;
        if (++all_near_count >= 100)
            fatal("Out of creature collision space");
    }
}

/* CODE.2 0050:3126 */
int near_look(creature_t *creature)
{
    int row;
    int column;
    int n;
    int which;

    row = creature_steps[creature->kind].row;
    column = creature_steps[creature->kind].column;
    n = near_find(creature->row + row, creature->column + column, &doors_near[near_parts_at], all_near_count - near_parts_at);
    creature_met = 0;
    way_blocked = 0;
    if (n == -1)
        return 0;
    which = doors_near[near_parts_at + n].which;
    if (which == 0xff)
        way_blocked = 1;
    else {
        if (which == 0xfe && door_progress && !game.story[door_progress] && game.creatures[0].direction == door_direction) {
            door_open();
            return 0;
        }
        creature_met = &game.creatures[which];
    }
    return 1;
}

/* CODE.2 0050:31f3 */
int picture_is_door(int id)
{
    switch (id - first_numbers.room_pictures) {
    case 0x01:
    case 0x11:
    case 0x12:
    case 0x17:
    case 0x20:
    case 0x27:
    case 0x28:
    case 0x29:
    case 0x2a:
    case 0x2b:
    case 0x30:
    case 0x34:
    case 0x36:
    case 0x40:
    case 0x47:
    case 0x60:
    case 0x62:
        return 1;
    }
    return 0;
}

/* CODE.2 0050:325f */
int far *part_find(int list, int row, int column)
{
    part_t far *part;

    part = &room_file_header->parts[room_file_header->starts[list]];
    for (;; part++) {
        if (part->kind == 0 || part->kind == 1)
            break;
        if (part->kind == 2 && picture_is_door(part->id) && part->number <= 1 && abs(part->row - row) < 0x18
            && abs(part->column - column) < 0x18)
            return &part->number;
    }
    return 0;
}

/* CODE.2 0050:32ec */
void near pascal element_add(int row, int column, int number, int id, int bottom, int middle)
{
    int second;
    int first;
    element_t *element;

    second = (bottom - middle / 2 + 0x100) / 2;
    first = (middle / 2 + bottom) / 2;
    element = &live_parts[elements_used];
    element->row = row;
    element->column = column;
    element->number = number;
    element->id = id;
    element->first = (first << 8) + second;
    element->second = (second << 8) + first;
    if (++elements_used >= 25)
        fatal("Too many elements to display");
}

/* CODE.2 0050:3376 */
void near pascal number_add(int row, int column, int number)
{
    number_t *n;

    if (number_count < 10) {
        n = &numbers_at[number_count];
        n->row = row;
        n->column = column;
        n->number = number > 99 ? 99 : number;
        number_count++;
    }
}

/* CODE.2 0050:33b4 */
void near pascal entry_add(int first, int second, int third)
{
    entry_t *entry;

    if (entry_count < 50) {
        entry = &draw_entries[entry_count];
        entry->first = first;
        entry->second = second;
        entry->third = third;
        entry_count++;
    }
}

/* CODE.2 0050:33e7 */
void entry_draw(entry_t *entry)
{
    register int n;
    register int more;

    n = entry->third;
    if (n < 15) {
        sprite_draw_cut_id(n, entry->first, entry->second, game.wall_pictures);
        if (tile_corners[n] & 2)
            sprite_draw_cut_id(0, entry->first - 8, entry->second, game.wall_pictures + 1);
        if (tile_corners[n] & 1)
            sprite_draw_cut_id(1, entry->first - 8, entry->second + 0x10, game.wall_pictures + 1);
    } else if (n <= 0x15)
        sprite_draw_cut_id(n - 0x10, entry->first - 8, entry->second, game.door_pictures);
    else if (n <= 0x4f) {
        if (n % 10 < 5)
            n = 1;
        else
            n = 3;
        sprite_draw_cut_id(n, entry->first, entry->second, game.wall_pictures);
        if (tile_corners[n] & 2)
            sprite_draw_cut_id(0, entry->first - 8, entry->second, game.wall_pictures + 1);
        if (tile_corners[n] & 1)
            sprite_draw_cut_id(1, entry->first - 8, entry->second + 0x10, game.wall_pictures + 1);
        more = entry->third / 10 - 5;
        n = entry->third % 10;
        sprite_draw_cut_id(n, entry->first + 8, entry->second + 8, game.ornament_pictures + more);
    }
}

/* CODE.2 0050:353f */
void near entries_draw_all(void)
{
    entry_t *entry;
    int i;

    for (i = 0, entry = draw_entries; i < entry_count; i++, entry++)
        entry_draw(entry);
}

/* CODE.2 0050:355b */
void near elements_sort(void)
{
    u16 edge;
    int j;
    int best;
    element_t kept;
    int i;
    register element_t *element;

    for (i = 0; elements_used - 1 > i; i++) {
        best = i;
        edge = live_parts[i].second;
        for (j = i + 1, element = &live_parts[j]; j < elements_used; j++, element++)
            if (element->second < edge) {
                best = j;
                edge = element->second;
            }
        if (best != i) {
            memcpy(&kept, &live_parts[i], sizeof(element_t));
            memcpy(&live_parts[i], &live_parts[best], sizeof(element_t));
            memcpy(&live_parts[best], &kept, sizeof(element_t));
        }
    }
}

/* CODE.2 0050:3624 */
void near drawn_parts_draw(void)
{
    int i;
    drawn_t *place;

    if (!game.inside)
        for (i = 0, place = old_rooms[draw_page - 1].places; old_rooms[draw_page - 1].count > i; i++, place++) {
            view_limits_set(place->row, place->column, place->row + place->height - 1, place->column + place->width - 1);
            parts_draw(8, 8, scroll_row, scroll_x);
        }
}

/* CODE.2 0050:368c */
void near numbers_draw(void)
{
    int shown;
    int i;
    char *text;
    number_t *n;

    view_limits_set(0, 0, 0x7f, 0x13f);
    for (i = 0, n = numbers_at; i < number_count; i++, n++) {
        shown = drawn_add(11, n->row, n->column, 2);
        if (shown == 2) {
            text = int_text(n->number);
            text_place_set(n->row + 4, (0x10 - text_width(text, 1) >> 1) + n->column);
            text_draw(text, 1);
        }
    }
}

/* CODE.2 0050:371b */
int wall_is_before(wall_t *wall, element_t *element)
{
    if (wall->upright == 1)
        return wall->edge > element->first ? 1 : 0;
    return wall->edge > element->second ? 1 : 0;
}

/* CODE.2 0050:374f */
void near pascal walls_draw(element_t *element)
{
    part_t far *part;
    int done;
    wall_t *wall;

    view_limits_set(last_drawn_area.row, last_drawn_area.column, last_drawn_area.row + last_drawn_area.height - 1, last_drawn_area.column + last_drawn_area.width - 1);
    part = &room_file_header->parts[room_file_header->starts[9]];
    for (done = 0, wall = wall_edges; !done; part++, wall++) {
        switch (part->kind) {
        case 0:
        case 1:
            done = 1;
            break;
        case 2:
            if (wall_is_before(wall, element))
                sprite_draw_cut_id(part->number, part->row - scroll_row, part->column - scroll_x, part->id);
            break;
        case 3:
            if (part_is_hidden(0, part))
                part++;
            break;
        }
    }
}

/* CODE.2 0050:3822 */
void near pascal entries_draw(element_t *element)
{
    int i;
    entry_t *entry;

    view_limits_set(last_drawn_area.row, last_drawn_area.column, last_drawn_area.row + last_drawn_area.height - 1, last_drawn_area.column + last_drawn_area.width - 1);
    for (i = 0, entry = draw_entries; i < entry_count; i++, entry++) {
        if (entry->first >= element->row + 0x28)
            break;
        if (entry->first >= element->row)
            entry_draw(entry);
    }
}

/* CODE.2 0050:387a */
void near pascal elements_draw(int height)
{
    int i;
    int shown;
    element_t *element;

    for (i = 0, element = live_parts; i < elements_used; i++, element++) {
        shown = 2;
        view_limits_set(0, 0, height - 1, 0x13f);
        if (element->id >= first_numbers.player_pictures + 0x4b && element->id <= first_numbers.player_pictures + 0x4c)
            player_draw(element->number, element->row, element->column, element->id);
        else
            shown = drawn_add(element->number, element->row, element->column, element->id);
        if (shown) {
            if (game.inside)
                entries_draw(element);
            else if (!door_is_moving)
                walls_draw(element);
        }
    }
}

/* CODE.2 0050:391d */
void near drawing_start(void)
{
    sprites_t far *sprites;
    int top;
    int row;
    int column;
    register creature_t *creature;
    register int i;

    number_count = 0;
    elements_used = 0;
    for (i = 0, creature = game.creatures; i < game.creature_count; i++, creature++) {
        if (!creature->kind)
            continue;
        sprites = resource_get(creature->picture);
        if (creature == game.creatures || creature_is(creature, 2) && !creature_is_fixed(creature))
            top = -2;
        else if (creature_is(creature, 3))
            top = 0x20 - sprites->height;
        else
            top = 0;
        if (game.inside) {
            if (creature->row < scroll_row - 0x20)
                continue;
            if (creature->row > scroll_row + 0x80)
                continue;
            if (creature->column < scroll_x - 0x20)
                continue;
            if (creature->column > scroll_x + 0x140)
                continue;
            row = creature->row;
            column = creature->column;
            map_point(&row, &column);
            if (!map_is_visible(row, column))
                continue;
        }
        element_add(creature->row - scroll_row, creature->column - scroll_x, creature->pose, creature->picture,
            sprites->height + creature->row + top, creature->column + 15);
        if (creature->damage_shown)
            number_add(creature->row - scroll_row + 4, creature->column - scroll_x + 8, creature->damage_shown);
    }
}

/* CODE.2 0050:3a86 */
void room_objects_draw(int value)
{
    if (!game.story[BLINDNESS]) {
        drawing_start();
        elements_sort();
        elements_draw(value);
        drawn_parts_draw();
        numbers_draw();
        rect_fill(0x80, 0, 2, 0x140, 0);
    }
}

/* CODE.2 0050:3abd */
void near pascal map_square_draw(int map_row, int map_column, int row, int column)
{
    int n;
    u8 tile;
    u8 flags;
    u8 seen;
    u8 *flag;
    register int at;

    if (map_row < 0 || map_column < 0 || map_row >= game.map_rows || map_column >= game.map_columns)
        return;
    at = (map_row << 6) + map_column;
    tile = game.map[0][at];
    flag = game.map_flags[0] + at;
    flags = *flag;
    if (row > 0xe0)
        return;
    seen = flags & 0x40;
    if (!seen)
        return;
    *flag |= 0x80;
    if (tile > 0x15) {
        if (tile <= 0x1e) {
            n = tile - 0x1b << 1;
            if (n < 0)
                n = 0;
            sprite_draw_cut_id(n, row, column, game.edge_pictures);
            sprite_draw_cut_id(n + 1, row + 0x10, column, game.edge_pictures);
            return;
        }
        if (tile > 0x4f)
            return;
    }
    entry_add(row, column, tile);
    if (flags & 1)
        sprite_draw_cut_id(0, row, column, game.edge_pictures);
    if (flags & 2)
        sprite_draw_cut_id(1, row + 0x10, column, game.edge_pictures);
}

/* CODE.2 0050:3bd5 */
void near pascal map_ground_draw(int height)
{
    int i;
    int j;
    int row;
    int column;
    int first_row;
    int first_column;
    int b;
    int a;
    register int map_row;
    register int map_column;

    entry_count = 0;
    rect_fill(0, 0, height, 0x140, 0);
    if (scroll_row < 0)
        a = (scroll_row + 1) / 0x20 - 1;
    else
        a = scroll_row / 0x20;
    if (scroll_x < 0)
        b = (scroll_x + 1) / 0x40 - 1;
    else
        b = scroll_x / 0x40;
    first_row = a - b;
    first_column = a + b;
    row = -abs(scroll_row & 0x1f);
    if (scroll_x >= 0 && scroll_x % 0x40 >= 0x20 || scroll_x < 0 && (-scroll_x - 1) % 0x40 < 0x20) {
        first_row--;
        row -= 0x10;
    }
    b = -abs(scroll_x & 0x1f);
    first_row--;
    first_column--;
    row -= 0x20;
    for (i = -2; i < 5; i++) {
        for (j = 0, map_row = first_row + i, map_column = first_column + i, column = b; j < 6; j++, map_row--, map_column++, column += 0x40)
            map_square_draw(map_row, map_column, row, column);
        row += 0x10;
        for (j = 0, map_row = first_row + i, map_column = first_column + i + 1, column = b + 0x20; j < 6; j++, map_row--, map_column++, column += 0x40)
            map_square_draw(map_row, map_column, row, column);
        row += 0x10;
    }
}

/* CODE.2 0050:3d3c */
void near pascal map_objects_draw(int height)
{
    if (game.story[BLINDNESS])
        rect_fill(0, 0, 0x82, 0x140, 0);
    else {
        drawing_start();
        elements_sort();
        elements_draw(height);
        numbers_draw();
        rect_fill(height, 0, 2, 0x140, 0);
    }
}

/* CODE.2 0050:3d89 */
void near pascal room_ground_draw(int height)
{
    int i;
    register int page;
    register drawn_t *place;

    page = draw_page - 1;
    if (game.story[BLINDNESS])
        rect_fill(0, 0, 0x81, 0x140, 0);
    else if (old_rooms[page].row == scroll_row && old_rooms[page].column == scroll_x) {
        page_push(3);
        if (game.inside)
            for (i = 0, place = old_rooms[page].places; i < old_rooms[page].count; i++, place++)
                rect_copy(draw_page, place->row, place->column, place->row, place->column, place->height, place->width);
        else
            for (i = 0, place = old_rooms[page].places; i < old_rooms[page].count; i++, place++)
                rect_copy(draw_page, place->row + scroll_row, place->column + scroll_x, place->row, place->column, place->height, place->width);
        page_pop();
    } else if (game.inside) {
        map_ground_draw(height);
        objects_draw_all(game.room, scroll_row, scroll_x);
        entries_draw_all();
        rect_copy(3, 0, 0, 0, 0, 0x80, 0x140);
    } else if (height < 0x80) {
        page_push(3);
        rect_copy(draw_page, scroll_row, scroll_x, 0, 0, height + 1, 0x140);
        page_pop();
    } else
        view_draw(draw_page, scroll_row, scroll_x);
}

/* CODE.2 0050:3f2e */
void room_draw(int how, int all)
{
    int height;

    if (all)
        height = 0x80;
    else
        height = game.split_now;
    scroll_row = game.creatures[0].row + 0x10 - height / 2;
    scroll_x = game.creatures[0].column - 0xa0 & ~7;
    view_follow(all);
    if (height) {
        page_push(draw_page);
        view_limits_set(0, 0, height - 1, 0x13f);
        room_ground_draw(height);
        drawn_room_set();
        if (game.inside)
            map_objects_draw(height);
        else
            room_objects_draw(height);
        pointer_draw_view();
        if (how == 1)
            rect_copy(draw_page ^ 3, 0, 0, 0, 0, height, 0x140);
        else if (how == 0) {
            page_show_set(draw_page);
            draw_page ^= 3;
        }
        page_pop();
    }
}

/* CODE.2 0050:3ff2 */
void door_open(void)
{
    if (door_progress && !game.story[door_progress]) {
        door_is_moving = 1;
        sound_play(0x18);
        while (game.story[door_progress] < 5) {
            ticks_mark_set();
            drawn_rooms_forget();
            room_part_draw(scroll_row, scroll_x, 0x80, 0x140);
            room_draw(0, 0);
            ticks_wait(3, 0);
            game.story[door_progress]++;
        }
        game.story[door_progress]--;
        walls_find();
        room_draw_all();
        room_draw(0, 0);
        samples_stop();
        door_is_moving = 0;
    }
}

/* CODE.2 0050:4086 */
void part_open(void)
{
    int far *part;
    sprites_t far *sprites;
    register int list;
    register int kept;

    part = part_find(list = 3, game.creatures[0].row, game.creatures[0].column);
    if (!part) {
        part = part_find(list = 8, game.creatures[0].row, game.creatures[0].column);
    } else {
        sprites = resource_get(part[1]);
        if (sprites->count != 2) {
            if (part[0] == 1) {
                game.creatures[0].row = part[2] + 0x10;
                game.creatures[0].column = part[3] + 8;
            } else {
                game.creatures[0].row = part[2] + 14;
                game.creatures[0].column = part[3] - 0x16;
            }
        }
    }
    if (part) {
        sprites = resource_get(part[1]);
        if (list == 8 && sprites->count != 2) {
            if (part[0] == 1) {
                game.creatures[0].row = part[2];
                game.creatures[0].column = part[3] - 12;
            } else {
                game.creatures[0].row = part[2];
                game.creatures[0].column = part[3];
            }
        }
        sound_play(0x1c);
        kept = part[0];
        ticks_mark_set();
        if (sprites->count == 2) {
            part[0]++;
            room_part_draw(part[2], part[3], sprites->height, sprites->width << 3);
            room_draw(0, 0);
            ticks_wait(8, 0);
        } else {
            part[0] += 2;
            room_part_draw(part[2], part[3], sprites->height, sprites->width << 3);
            room_draw(0, 0);
            ticks_wait(2, 0);
            part[0] += 2;
            ticks_mark_set();
            sprites = resource_get(part[1]);
            room_part_draw(part[2], part[3], sprites->height, sprites->width << 3);
            room_draw(0, 0);
            ticks_wait(4, 0);
            if (game.story[COMBAT] == 0xff) {
                message_wait(0x5f, 0);
                health_fill();
            }
        }
        part[0] = kept;
        if (condition_shown)
            ticks_wait(0x24, 3);
    }
}

/* CODE.2 0050:42c4 */
int object_put(int object, int row, int column, int unused)
{
    object_drop(object, game.room, row, column);
    if (game.inside)
        drawn_rooms_forget();
    else
        room_part_draw(row - 4, column - 4, 0x14, 0x14);
    return 1;
}

/* CODE.2 0050:4308 */
int object_pick_up(void)
{
    int row;
    int column;
    int object;

    object = object_near(game.room, game.creatures[0].row + 0x16, game.creatures[0].column + 12, &row, &column);
    if (object != -1)
        room_part_draw(row - 4, column - 4, 0x14, 0x14);
    return object;
}

/* CODE.2 0050:435b */
void room_redraw(void)
{
    drawn_rooms_forget();
    if (!game.inside)
        room_draw_all();
    room_draw(1, 0);
}
