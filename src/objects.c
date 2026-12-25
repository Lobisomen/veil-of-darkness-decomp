/* options: -mm -O -Z -zCGAME2_TEXT */
/* Objects, the inventory, and noise backgrounds. */
#include <dos.h>
#include <stdarg.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"
#include "game.h"

char object_full_name[40]; /* 6b0c */
u8 slot_to_redraw[0x28]; /* 6b34 */
int open_bag; /* 6b5c */
int load_look; /* 6b5e */
u8 hand_stale; /* 6b60 */
char life_shape[44]; /* 6b61 */
u8 sign_seen[10]; /* 6b8d */
u8 panel_look; /* 6b97 */
u8 sign_next; /* 6b98 */
u8 *noise_now; /* 6b99 */
object_t *all_things; /* 6b9b */
u8 colors_moved[0x100]; /* 6b9d */
kind_t *item_kinds; /* 6c9d */
u8 palette_base[0x100]; /* 6c9f */
u8 noise_bytes[197]; /* 6d9f */
u8 slot_images[256][2]; /* 6e64 */
int thing_names; /* 7064 */
carry_t carry_places[2][0x60]; /* 7066 */
int kinds_number; /* 7366 */
int unused_after; /* 7368: nothing in the program refers to it */

u8 missiles[3] = { 0x24, 2, 0xff };
u8 bag_pictures[13] = { 0, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4 };
u8 lid_pictures[12] = { 0, 1, 0, 1, 1, 0, 1, 0, 1, 1, 0, 2 };

/* CODE.2 0dd5:000a */
int panel_look_find(void)
{
    int number;
    int look;

    number = game.room;
    look = 8;
    if (number >= 0x97 && number <= 0xb2 || number == 0xb6)
        look = 1;
    else if (number >= 0x6f && number <= 0x96)
        look = 5;
    else if (number >= 0x3d && number <= 0x41 || number == 0xb9)
        look = 6;
    else
        switch (number) {
        case 2:
        case 10:
        case 0x20:
        case 0xb3:
            look = 0;
            break;
        case 5:
        case 9:
        case 0xb4:
            look = 2;
            break;
        case 1:
            look = 3;
            break;
        case 0xb5:
        case 0xb7:
        case 0xb8:
            look = 4;
            break;
        case 0:
        case 8:
        case 0x30:
            look = 7;
            break;
        }
    return look;
}

/* CODE.2 0dd5:00be */
void near pascal hand_object_draw(int above, int row, int column, int step, int hand)
{
    int picture = player.hand_pictures[hand] + first_numbers.carried_pictures - 1;
    carry_t *carry = &carry_places[hand ^ 1][step];

    if (carry->above == above)
        drawn_add(carry->n, carry->row + row, carry->column + column, picture);
}

/* CODE.2 0dd5:011a */
void player_draw(int n, int row, int column, int id)
{
    drawn_t kept;
    int step = n;

    if (first_numbers.player_pictures + 0x4b < id)
        step += 0x30;
    if (player.hand_pictures[0])
        hand_object_draw(0, row, column, step, 0);
    if (player.hand_pictures[1])
        hand_object_draw(0, row, column, step, 1);
    drawn_add(n, row, column, id);
    memcpy(&kept, &last_drawn_area, sizeof(drawn_t));
    if (player.hand_pictures[0])
        hand_object_draw(1, row, column, step, 0);
    if (player.hand_pictures[1])
        hand_object_draw(1, row, column, step, 1);
    memcpy(&last_drawn_area, &kept, sizeof(drawn_t));
}

/* CODE.2 0dd5:01c9 */
void near pascal noise_start(int seed)
{
    seed %= 196;
    noise_now = &noise_bytes[seed];
}

/* CODE.2 0dd5:01e7 */
int noise_color(int base)
{
    int color;

    if (*noise_now == 0xff)
        noise_now = noise_bytes;
    color = *noise_now + base;
    noise_now++;
    if (color < 0)
        color = 0;
    return color;
}

/* CODE.2 0dd5:0216 */
void window_draw(int row, int column, int height, int width, int base, int seed)
{
    int i;

    noise_start(seed);
    for (i = 0; i < height; i++)
        line_draw(row, column + i, row + i, column, noise_color(base));
    for (i = height; i < width; i++)
        line_draw(row, column + i, row + height - 1, column + i - height + 1, noise_color(base));
    for (i = 1; i < height; i++)
        line_draw(row + i, column + width - 1, row + height - 1, column + width - height + i, noise_color(base));
}

/* CODE.2 0dd5:02c3 */
void noise_row(int row, int column, int width, int base, int seed)
{
    int i;

    noise_start(seed);
    for (i = 0; i < width; i++)
        pixel_set(row, column + i, noise_color(base));
}

/* CODE.2 0dd5:02f4 */
void noise_column(int row, int column, int height, int base, int seed)
{
    int i;

    noise_start(seed);
    for (i = 0; i < height; i++)
        pixel_set(row + i, column, noise_color(base));
}

/* CODE.2 0dd5:0325 */
void near objects_load(void)
{
    object_t *object;
    int file;

    if ((all_things = malloc(300 * sizeof(object_t))) == 0)
        fatal("No memory for objects.");
    for (object = all_things; object - all_things < 300; object++) {
        object->kind = 0xff;
        object->inside = 0;
        object->next = -1;
    }
    file = file_open("OBJECTS.");
    file_read(&kinds_number, 2, file);
    file_read(&thing_names, 2, file);
    if ((item_kinds = malloc(kinds_number * sizeof(kind_t))) == 0)
        fatal("No memory for templates.");
    file_read(item_kinds, kinds_number * sizeof(kind_t), file);
    file_close(file);
}

/* CODE.2 0dd5:03d7 */
int near object_find_free(void)
{
    object_t *object;

    for (object = all_things; object - all_things < 300; object++)
        if (object->kind == 0xff)
            return object - all_things;
    fatal("ERROR: Can make no more objects.");
}

/* CODE.2 0dd5:0411 */
int objects_free_count(void)
{
    object_t *object;
    int count;

    for (object = all_things, count = 0; object - all_things < 300; object++)
        if (object->kind == 0xff)
            count++;
    return count;
}

/* CODE.2 0dd5:043a */
void object_free(int object)
{
    all_things[object].kind = 0xff;
    all_things[object].inside = 0;
    all_things[object].next = -1;
}

/* CODE.2 0dd5:0478 */
int object_make_random(int any)
{
    int object;
    int group;

    for (;;) {
        object = object_make(rand() % (kinds_number - 1) + 1);
        group = object_group(object);
        if (!object_is_never_random(object)) {
            if (!any && (object_is_weapon(object) || group == 6))
                break;
            if (any && object_is_weapon(object))
                break;
        }
        object_free(object);
    }
    return object;
}

/* CODE.2 0dd5:04dd */
int object_make(int kind)
{
    int object;
    int inside;

    if (kind == 0)
        return object_make_random(0);
    object = object_find_free();
    all_things[object].kind = kind;
    if (object_holds(object))
        inside = -1;
    else
        inside = item_kinds[kind].start;
    all_things[object].inside = inside;
    all_things[object].row = 0;
    all_things[object].column = 0;
    return object;
}

/* CODE.2 0dd5:056a */
int object_make_full(int kind, int first)
{
    int object;
    int inside;
    int *next;

    object = object_make(kind);
    next = &first;
    for (;;) {
        inside = *next++;
        if (inside == -1)
            break;
        object_put_inside(object, object_make(inside));
    }
    return object;
}

/* CODE.2 0dd5:05a9 */
int picture_top(u8 far *sprites)
{
    return 0x10 - sprites[4];
}

/* CODE.2 0dd5:05be */
void near pascal object_place(int slot, int object)
{
    if (player.here_count + 0x1c > slot) {
        slot_to_redraw[slot] = 1;
        player.carried[slot] = object;
        if (slot >= 0x1c && object_group(object_in_slot(0x17)) == 4 && !slot_to_redraw[0x17])
            slot_to_redraw[0x17] = 2;
    }
}

/* CODE.2 0dd5:060b */
int here_count_get(void)
{
    return player.here_count;
}

/* CODE.2 0dd5:060f */
int object_in_slot(int slot)
{
    if (slot < 0x1c || slot - 0x1c < player.here_count)
        return player.carried[slot];
    return -1;
}

/* CODE.2 0dd5:0636 */
int slot_takes(int slot, int object)
{
    int there;

    if (slot == 0x19) {
        there = object_in_slot(0x19);
        if (there == -1) {
            if (object == -1)
                return 0;
            return object_group(object) == 4;
        }
        if (object == -1)
            return 1;
        return object_looks_low(object) <= object_holds_high(there) && object_count_inside(there) < object_holds_low(there);
    }
    if (object_in_slot(slot) == -1 && object == -1)
        return 0;
    if (slot >= 0x1c) {
        if (slot - 0x1c >= player.here_count)
            return 0;
        if (object != -1 && object_holds_high(object_in_slot(0x17)) < object_looks_low(object))
            return 0;
    }
    return 1;
}

/* CODE.2 0dd5:06fc */
void after_exchange(int slot, int old, int object)
{
}

/* CODE.2 0dd5:0701 */
void here_close(void)
{
    int i;
    int holder;

    if (player.here_shown) {
        player.here_shown = 0;
        holder = object_in_slot(0x17);
        for (i = player.here_count - 1; i >= 0; i--)
            if (object_in_slot(i + 0x1c) != -1)
                object_put_inside(holder, object_in_slot(i + 0x1c));
        player.here_count = 0;
    }
}

/* CODE.2 0dd5:0753 */
void near pascal hand_class_set(int slot, int object)
{
    register int class;

    if (slot == 0x16 || slot == 0x17) {
        if (object == -1)
            class = 0;
        else
            class = object_class(object);
        if (player.hand_pictures[slot - 0x16] != class)
            player.hand_pictures[slot - 0x16] = class;
    }
}

/* CODE.2 0dd5:0790 */
int object_exchange(int slot, int object)
{
    int old;

    old = object_in_slot(slot);
    if (slot == 0x17 && player.here_shown) {
        if (object_put_inside(old, object))
            old = -1;
        else {
            here_close();
            object_place(slot, object);
            after_exchange(slot, old, object);
        }
    } else if (object_put_inside(old, object)) {
        if (slot == 0x19 || slot == 0x16 || slot == 0x17 || object_is_sack(old))
            slot_to_redraw[slot] = 1;
        old = -1;
    } else {
        object_place(slot, object);
        after_exchange(slot, old, object);
        if (slot >= 0x1c && object_is_sack(object_in_slot(0x17)))
            slot_to_redraw[0x1a] = 1;
    }
    hand_class_set(slot, object);
    return old;
}

/* CODE.2 0dd5:0845 */
int object_kind(int object)
{
    if (object == -1)
        return -1;
    return all_things[object].kind;
}

/* CODE.2 0dd5:0867 */
int object_class(int object)
{
    int value = item_kinds[object_kind(object)].class_flags;

    value &= 0x7f;
    return value;
}

/* CODE.2 0dd5:088e */
void object_missile(int object, int *speed, int *picture, int *count)
{
    register int i;
    register int kind;

    *count = object_throw_dice(object, 1);
    kind = object_kind(object);
    for (i = 0; missiles[i] != 0xff; i++, i++)
        if (missiles[i] == kind) {
            *picture = missiles[i + 1] + first_numbers.carried_pictures;
            return;
        }
    *count = object_weight(object) / 10 + 1;
    *picture = object_picture_on_ground(object);
    *speed = 0;
}

/* CODE.2 0dd5:0906 */
int near room_is_special(void)
{
    if (game.room >= 0x7b && game.room <= 0x7d || game.room == 0x86)
        return 1;
    return 0;
}

/* CODE.2 0dd5:0923 */
int object_value(int object, int which)
{
    int kind = object_kind(object);
    int value;

    if (kind == 10 && room_is_special())
        kind = 0x10;
    value = item_kinds[kind].values[which];
    return value;
}

/* CODE.2 0dd5:095e */
int object_is_never_random(int object)
{
    return item_kinds[object_kind(object)].class_flags & 0x80;
}

/* CODE.2 0dd5:097e */
int object_weight_value(int object)
{
    return item_kinds[object_kind(object)].weight_flags & 0x7f;
}

/* CODE.2 0dd5:099e */
int object_weight_80(int object)
{
    return item_kinds[object_kind(object)].weight_flags & 0x80;
}

/* CODE.2 0dd5:09be */
int object_looks_high(int object)
{
    return (item_kinds[object_kind(object)].looks & 0xf0) >> 4;
}

/* CODE.2 0dd5:09e1 */
int object_looks_low(int object)
{
    return item_kinds[object_kind(object)].looks & 15;
}

/* CODE.2 0dd5:0a00 */
int object_group(int object)
{
    return item_kinds[object_kind(object)].group_flags & 0x3f;
}

/* CODE.2 0dd5:0a20 */
int object_is_group_7(int object)
{
    if (object_group(object) == 7)
        return 1;
    return 0;
}

/* CODE.2 0dd5:0a39 */
int object_is_group_10(int object)
{
    if (object_group(object) == 10 && object_looks_high(object) > 0)
        return 1;
    return 0;
}

/* CODE.2 0dd5:0a5e */
int object_is_weapon(int object)
{
    return item_kinds[object_kind(object)].group_flags & 0x40;
}

/* CODE.2 0dd5:0a7e */
int object_is_two_handed(int object)
{
    if (object != -1)
        return item_kinds[object_kind(object)].group_flags & 0x80;
    return 0;
}

/* CODE.2 0dd5:0aa8 */
int object_scene(int object)
{
    return item_kinds[object_kind(object)].scene;
}

/* CODE.2 0dd5:0ac5 */
int dice_throw_packed(int dice)
{
    int count;
    int sides;
    register int total;
    register int i;

    count = ((dice & 0xf0) >> 4) + 1;
    sides = (dice & 15) + 1;
    if (count == 1 && sides == 1)
        return 0;
    for (total = i = 0; i < count; i++)
        total += rand() % sides + 1;
    return total;
}

/* CODE.2 0dd5:0b14 */
int dice_throw(int count, int sides)
{
    int total;
    int i;

    total = 0;
    if (sides != 0)
        for (i = 0; i < count; i++)
            total += rand() % sides + 1;
    return total;
}

/* CODE.2 0dd5:0b3c */
int object_throw_dice(int object, int which)
{
    int total;

    if (object == -1)
        total = dice_throw(2, 2);
    else
        total = dice_throw_packed(item_kinds[object_kind(object)].dice[which]);
    if (game.story[COMBAT])
        total <<= game.story[COMBAT];
    return total;
}

/* CODE.2 0dd5:0b8a */
int object_dice_most(int object, int which)
{
    int value;

    value = item_kinds[object_kind(object)].dice[which];
    value = (((value & 0xf0) >> 4) + 1) * ((value & 15) + 1);
    if (game.story[COMBAT])
        value <<= game.story[COMBAT];
    return value;
}

/* CODE.2 0dd5:0bd2 */
int object_speed(int object, int low)
{
    int value;

    if (!low)
        value = ((item_kinds[object_kind(object)].speed & 0xf0) >> 4) + 1;
    else
        value = (item_kinds[object_kind(object)].speed & 15) + 1;
    return value + 2;
}

/* CODE.2 0dd5:0c27 */
int object_is_sack(int object)
{
    if (object_kind(object) == 4)
        return 1;
    return 0;
}

/* CODE.2 0dd5:0c40 */
int object_picture(int object)
{
    int kind;
    int picture;

    if (object == -1)
        return 2;
    kind = object_kind(object);
    if (kind == 4)
        return bag_pictures[object_count_inside(object)] + (item_kinds[kind].picture + first_numbers.item_pictures);
    if (kind == 10) {
        picture = item_kinds[kind].picture;
        picture += first_numbers.item_pictures;
        if (room_is_special())
            picture += 6;
        return picture;
    }
    return item_kinds[kind].picture + first_numbers.item_pictures;
}

/* CODE.2 0dd5:0cd4 */
int object_picture_on_ground(int object)
{
    if (object == -1)
        return 2;
    return item_kinds[object_kind(object)].picture + first_numbers.object_pictures;
}

/* CODE.2 0dd5:0d00 */
void far *object_sprites(int object)
{
    return resource_get(object_picture(object));
}

/* CODE.2 0dd5:0d14 */
char *object_name(int object)
{
    if (object == -1)
        return 0;
    strcpy(object_full_name, text_get(item_kinds[object_kind(object)].name + thing_names));
    return object_full_name;
}

/* CODE.2 0dd5:0d55 */
int object_holds(int object)
{
    return item_kinds[object_kind(object)].uses;
}

/* CODE.2 0dd5:0d72 */
int object_holds_low(int object)
{
    return (item_kinds[object_kind(object)].uses & 15) + 1;
}

/* CODE.2 0dd5:0d93 */
int object_holds_high(int object)
{
    return (item_kinds[object_kind(object)].uses & 0xf0) >> 4;
}

/* CODE.2 0dd5:0db7 */
int object_first_inside(int object)
{
    return all_things[object].inside;
}

/* CODE.2 0dd5:0dcd */
int object_count_inside(int object)
{
    int i;
    int count;

    if (!object_holds(object))
        return 0;
    if (object_in_slot(0x17) == object && player.here_shown) {
        for (count = 0, i = player.here_count - 1; i >= 0; i--)
            if (object_in_slot(i + 0x1c) != -1)
                count++;
    } else
        for (i = object_first_inside(object), count = 0; i != -1; i = all_things[i].next, count++)
            ;
    return count;
}

/* CODE.2 0dd5:0e42 */
int object_put_inside(int holder, int object)
{
    int most;
    int count;

    if (holder == -1 || object == -1 || !object_holds(holder) || object_looks_low(object) > object_holds_high(holder)
        || player.here_shown && object_in_slot(0x17) == holder)
        return 0;
    most = object_holds_low(holder);
    count = object_count_inside(holder);
    if (count >= most)
        return 0;
    all_things[object].next = all_things[holder].inside;
    all_things[holder].inside = object;
    return 1;
}

/* CODE.2 0dd5:0ee0 */
int object_next(int object)
{
    return all_things[object].next;
}

/* CODE.2 0dd5:0ef6 */
int object_weight_inside(int object)
{
    int weight;
    int i;

    weight = 0;
    if (object_kind(object) != 5 && object_holds(object))
        for (i = object_first_inside(object); i != -1; i = all_things[i].next)
            weight += object_weight(i);
    return weight;
}

/* CODE.2 0dd5:0f46 */
int object_weight(int object)
{
    int weight;

    weight = item_kinds[all_things[object].kind].weight;
    if (object_holds(object))
        weight += object_weight_inside(object);
    return weight;
}

/* CODE.2 0dd5:0f89 */
int inventory_weight(void)
{
    int slot;
    int total;

    for (total = slot = 0; player.here_count + 0x1c > slot; slot++)
        if (object_in_slot(slot) != -1)
            total += object_weight(object_in_slot(slot));
    return total;
}

/* CODE.2 0dd5:0fba */
int object_charge(int object)
{
    if (object_holds(object))
        return 0;
    return all_things[object].inside;
}

/* CODE.2 0dd5:0fe0 */
int object_is_kind(int object, int kind)
{
    if (object == -1)
        return 0;
    return object_kind(object) == kind;
}

/* CODE.2 0dd5:1003 */
int object_count_in(int object, int kind)
{
    int count;
    int i;

    count = 0;
    if (object != -1) {
        if (object_is_kind(object, kind))
            count++;
        if (object_holds(object))
            for (i = object_first_inside(object); i != -1; i = all_things[i].next)
                count += object_count_in(i, kind);
    }
    return count;
}

/* CODE.2 0dd5:1060 */
int inventory_count(int kind)
{
    int slot;
    int total;

    for (total = slot = 0; player.here_count + 0x1c > slot; slot++)
        total += object_count_in(object_in_slot(slot), kind);
    return total;
}

/* CODE.2 0dd5:108e */
int inventory_touch(int kind)
{
    int found;
    int slot;

    for (found = slot = 0; player.here_count + 0x1c > slot; slot++)
        if (object_is_kind(object_in_slot(slot), kind)) {
            object_exchange(slot, object_exchange(slot, -1));
            if (slot == 0x16 || slot == 0x17)
                hand_stale = 1;
            found = 1;
        }
    return found;
}

/* CODE.2 0dd5:10e3 */
int inventory_add(int object)
{
    int slot;

    for (slot = 0; slot < 20; slot++)
        if (object_in_slot(slot) == -1) {
            object_place(slot, object);
            inventory_redraw(-3);
            return 1;
        }
    return 0;
}

/* CODE.2 0dd5:1117 */
int object_take_from(int holder, int kind)
{
    int next;
    register int object;

    if (object_holds(holder) && object_count_in(holder, kind)) {
        object = object_first_inside(holder);
        if (object_is_kind(object, kind)) {
            all_things[holder].inside = all_things[object].next;
            object_free(object);
            return 1;
        }
        if (object_take_from(object, kind))
            return 1;
        if (object != -1)
            while (all_things[object].next != -1) {
                if (object_is_kind(all_things[object].next, kind)) {
                    next = all_things[object].next;
                    all_things[object].next = all_things[next].next;
                    object_free(next);
                    return 1;
                }
                if (object_take_from(all_things[object].next, kind))
                    return 1;
                object = all_things[object].next;
            }
    }
    return 0;
}

/* CODE.2 0dd5:1244 */
void inventory_use_up(int kind)
{
    int slot;
    int object;

    for (slot = 0; player.here_count + 0x1c > slot; slot++) {
        object = object_in_slot(slot);
        if (object_is_kind(object, kind)) {
            object_free(object_exchange(slot, -1));
            inventory_redraw(-3);
            return;
        }
        if (object_take_from(object, kind)) {
            if (object_is_kind(object, 4)) {
                object_exchange(slot, object_exchange(slot, -1));
                inventory_redraw(-3);
            }
            return;
        }
    }
}

/* CODE.2 0dd5:12c1 */
void coins_use_up(int count)
{
    int i;

    for (i = 0; i < count; i++)
        inventory_use_up(13);
}

/* CODE.2 0dd5:12db */
int object_use_charge(int object)
{
    if (object_charge(object)) {
        all_things[object].inside--;
        return all_things[object].inside == 0;
    }
    return 0;
}

/* CODE.2 0dd5:131d */
void objects_draw_all(int number, int row, int column)
{
    int at_row;
    int at_column;
    int object;
    int magnified;
    int picture;
    register int object_row;
    register int object_column;

    magnified = game.story[MAGNIFY];
    for (object = game.room_objects[number]; object != -1; object = object_next(object)) {
        object_row = all_things[object].row;
        object_column = all_things[object].column;
        if (game.inside) {
            at_row = object_row - 20;
            at_column = object_column - 16;
            map_point(&at_row, &at_column);
            if (!map_is_visible(at_row, at_column))
                continue;
        }
        if (magnified) {
            picture = object_picture(object);
            object_row -= 4;
            object_column -= 4;
        } else
            picture = object_picture_on_ground(object);
        sprite_draw_cut_id(0, object_row - row, object_column - column, picture);
    }
}

/* CODE.2 0dd5:13ed */
void object_drop(int object, int number, int row, int column)
{
    register int i;
    register int *first;

    first = &game.room_objects[number];
    all_things[object].next = -1;
    all_things[object].row = row;
    all_things[object].column = column;
    if (*first == -1)
        *first = object;
    else {
        for (i = *first; all_things[i].next != -1; i = object_next(i))
            ;
        all_things[i].next = object;
    }
}

/* CODE.2 0dd5:147e */
int near pascal object_distance(int object, int row, int column)
{
    return abs(all_things[object].row - row) + abs(all_things[object].column - column);
}

/* CODE.2 0dd5:14bd */
int object_near(int number, int row, int column, int *row_there, int *column_there)
{
    register int *first;
    int found;
    int distance;
    int object;
    int best;

    first = &game.room_objects[number];
    if (*first != -1) {
        best = 500;
        found = -1;
        object = *first;
        while (object != -1) {
            distance = object_distance(object, row, column);
            if (distance <= best) {
                best = distance;
                found = object;
            }
            object = object_next(object);
        }
        if (found != -1 && best < 0x20) {
            if (*first == found)
                *first = all_things[found].next;
            else {
                object = *first;
                while (all_things[object].next != found)
                    object = object_next(object);
                all_things[object].next = all_things[found].next;
            }
        } else
            found = -1;
    } else
        found = -1;
    if (row_there) {
        *row_there = all_things[found].row;
        *column_there = all_things[found].column;
    }
    return found;
}

/* CODE.2 0dd5:15bc */
int inventory_find_room(void)
{
    int slot;

    for (slot = 0; slot < 20; slot++)
        if (object_in_slot(slot) == -1)
            return slot;
    message_add(full_message, 0x1b);
    return -1;
}

/* CODE.2 0dd5:15ea */
void object_take(void)
{
    int object;
    int slot;

    slot = inventory_find_room();
    if (slot != -1) {
        object = object_pick_up();
        if (object != -1) {
            object_exchange(slot, object);
            inventory_redraw(-5);
            message_add(object_name(object));
        } else
            message_add(full_message, 0x1c);
    }
}

/* CODE.2 0dd5:1636 */
void objects_start(void)
{
    u8 count;

    data_read(&count, 1);
    data_read(slot_images, count << 1);
    data_read(noise_bytes, 0xc5);
    data_read(palette_base, 0x100);
    data_read(carry_places, 0x300);
    objects_load();
    game.hand_object = -1;
}

/* CODE.2 0dd5:1698 */
void near carried_clear(void)
{
    memset(player.carried, 0xff, 0x38);
}

/* CODE.2 0dd5:16ad */
void near pascal inventory_forget(int clear)
{
    open_bag = -2;
    load_look = -2;
    sign_seen[0] = 0;
    sign_seen[3] = 0;
    sign_seen[4] = 0;
    sign_seen[5] = 0;
    sign_seen[6] = 0;
    sign_seen[7] = 0;
    sign_seen[8] = 0;
    sign_seen[9] = 0;
    sign_seen[1] = 0;
    sign_seen[2] = 0;
    memset(life_shape, 0, 0x2c);
    memset(slot_to_redraw, 1, 0x28);
    if (clear)
        carried_clear();
    slot_to_redraw[0x17] = 0;
    panel_look = 0;
    object_exchange(0x17, object_exchange(0x17, -1));
}

/* CODE.2 0dd5:1743 */
void palette_shift_set(int by)
{
    int i;

    memcpy(colors_moved, palette_base, 0x100);
    for (i = 0; i < 0x100; i++)
        colors_moved[i] += by;
}

/* CODE.2 0dd5:1770 */
void panel_draw(void)
{
    sprite_draw_id(0, 2, 0x68, 12);
    sprites_draw_part(2, 0, 2, 9, resource_get((panel_look << 1) + first_numbers.panel_pictures + 0x42));
}

/* CODE.2 0dd5:17b6 */
void message_add(char *text, ...)
{
    char number[0x28];
    char line[0x50];
    char *string;
    char letter;
    long value;
    register va_list at;
    register int n;

    n = 0;
    pointer_hide_below();
    page_push(0);
    if (!text)
        panel_draw();
    else {
        page_draw_set(draw_page);
        panel_draw();
        text_place_set(2, 5);
        strncpy(line, text, 0x4f);
        line[0x4f] = 0;
        text = line;
        va_start(at, text);
        for (; *text; text++) {
            if (*text == '%') {
                text++;
                switch (toupper(*text)) {
                case 'P':
                case 'p':
                    if (n != 1)
                        letter_draw('s', 1);
                    break;
                case 'L':
                    value = va_arg(at, long);
                    ltoa(value, number, 10);
                    text_draw(number, 1);
                    break;
                case 'T':
                    n = va_arg(at, int);
                    text_draw(text_get(item_kinds[n].name + thing_names), 1);
                    break;
                case 'N':
                    n = va_arg(at, int);
                    string = object_name(n);
                    if (!string)
                        string = text_get(0x78);
                    else
                        text_draw(text_get(0x79), 1);
                    text_draw(string, 1);
                    break;
                case 'U':
                    n = va_arg(at, int);
                    ltoa((u16)n, number, 10);
                    text_draw(number, 1);
                    break;
                case 'D':
                    n = va_arg(at, int);
                    ltoa(n, number, 10);
                    text_draw(number, 1);
                    break;
                case 'X':
                    n = va_arg(at, int);
                    ltoa(n, number, 16);
                    text_draw(number, 1);
                    break;
                case 'Q':
                    n = va_arg(at, int);
                    text_draw(text_get(n), 1);
                    break;
                case 'S':
                    string = va_arg(at, char *);
                    text_draw(string, 1);
                    break;
                case 'C':
                    letter = va_arg(at, char);
                    letter_draw(letter, 1);
                    break;
                default:
                    letter_draw('%', 1);
                    letter_draw(*text, 1);
                    break;
                }
            } else
                letter_draw(*text, 1);
        }
        rect_copy(0, 2, 0, 2, 0, 9, 0x140);
        drawn_rooms_forget();
    }
    page_pop();
    pointer_show_below();
}

/* CODE.2 0dd5:1a2a */
void near pascal bar_draw(int row, int column, int height, int value, int most, char *look, int kind)
{
    int full;
    int i;

    if (value < 0)
        value = 0;
    if (value > most)
        value = most;
    full = (long)value * height / most;
    if (value > 0 && full == 0)
        full = 1;
    if (value < most && full == height) {
        full = height;
        full--;
    }
    for (i = 0; i < full; i++, row++)
        if (look[i]) {
            look[i] = 0;
            sprite_draw_id(i, row, column, kind);
        }
    kind++;
    for (i = full; i < height; i++, row++)
        if (look[i] != 1) {
            look[i] = 1;
            sprite_draw_id(i, row, column, kind);
        }
}

/* CODE.2 0dd5:1ae2 */
void near pascal hand_draw_picture(int hand, int picture)
{
    sprite_draw_id(hand * 3 + picture, 0x36, hand * 0x25 + 0xbf, 0x24);
}

/* CODE.2 0dd5:1b10 */
void near pascal hand_draw_object(int hand, int value)
{
    sprites_t far *picture;
    sprites_t far *copy;
    register int column;

    column = hand * 0x21 + 0xbf;
    if (value != 0xff) {
        picture = resource_get(first_numbers.use_pictures + value);
        if (hand)
            sprite_mirror(0, picture);
        if (game.hands[hand]) {
            palette_shift_set(0x10);
            copy = sprites_scale(0, 0, 1, 1, picture);
            sprite_recolor(0, colors_moved, copy);
            sprite_draw(0, 0x13, column, copy);
            sprites_free(copy);
        } else
            sprite_draw(0, 0x13, column, picture);
        if (hand)
            sprite_mirror(0, picture);
    } else
        rect_fill(0x13, hand * 0x25 + 0xbf, 0x1a, 0x1c, 0);
}

/* CODE.2 0dd5:1c10 */
void near pascal hand_draw(int hand)
{
    int object;

    page_push(0);
    object = object_in_slot(hand + 0x16);
    if (object == -1) {
        hand_draw_object(hand, 0x19);
        hand_draw_picture(hand, 0);
    } else {
        hand_draw_picture(hand, 2 - (game.hands[hand] == 0));
        hand_draw_object(hand, object_value(object, 0));
    }
    page_pop();
}

/* CODE.2 0dd5:1c76 */
void hand_set(int hand, int state)
{
    game.hands[hand] = state * 3 | game.hands[hand] & 0x80;
    hand_draw(hand);
}

/* CODE.2 0dd5:1c99 */
int hand_get(int hand)
{
    return game.hands[hand];
}

/* CODE.2 0dd5:1ca7 */
void hands_tick(void)
{
    int hidden;
    int hand;

    for (hidden = hand = 0; hand < 2; hand++)
        if (game.hands[hand] & 0x7f) {
            game.hands[hand] = game.hands[hand] & 0x80 | game.hands[hand] - 1;
            if (!game.hands[hand]) {
                if (!hidden) {
                    pointer_hide_below();
                    hidden = 1;
                }
                if (hand < 2)
                    hand_draw(hand);
            }
        }
    if (hidden)
        pointer_show_below();
}

/* CODE.2 0dd5:1cf7 */
void near pascal weight_draw(int weight)
{
    text_draw(int_text(weight / 10), 1);
    letter_draw('.', 1);
    text_draw(int_text(weight % 10), 1);
    text_draw(" lb.", 1);
}

/* CODE.2 0dd5:1d53 */
void near pascal object_draw(int row, int column, int object)
{
    void far *sprites = object_sprites(object);

    sprite_draw(0, picture_top(sprites) + row, column, sprites);
}

/* CODE.2 0dd5:1d89 */
void near pascal object_draw_framed(int row, int column, int object)
{
    sprite_draw_id(0, row - 4, column - 4, 0x20);
    object_draw(row, column, object);
}

/* CODE.2 0dd5:1db8 */
void near inventory_open(void)
{
    int i;
    int column;

    page_push(0);
    rect_copy(draw_page, 0x88, 0x6c, 0, 0, 0x38, 8);
    page_draw_set(draw_page);
    for (i = 0, column = 2; i < 12; i++, column += 16)
        sprite_draw_id(lid_pictures[i], 0, column, 0x1b);
}

/* CODE.2 0dd5:1e17 */
void near inventory_close(void)
{
    rect_copy(0, 0, 0, 0x88, 0x6c, 0x38, 0xc0);
    drawn_rooms_forget();
    page_pop();
}

/* CODE.2 0dd5:1e3f */
int near pascal sign_is_on(int sign)
{
    if (sign == 0 && player.ailments & 1 || sign == 1 && player.ailments & 2 || sign == 2 && player.ailments & 4 || sign == 3 && game.story[BRIMSTONE_SMELL] || sign == 4 && player.ailments & 8
        || sign == 5 && game.story[PROTECTION] || sign == 6 && game.story[STRENGTH] || sign == 7 && game.story[VITALITY])
        return 1;
    return 0;
}

/* CODE.2 0dd5:1eb8 */
int near pascal sign_text_draw(int sign)
{
    register int next;

    if (sign >= 0) {
        if (!sign_is_on(sign))
            return 1;
    } else {
        next = sign_next;
        for (;;) {
            if (sign_is_on(next)) {
                sign_next = next + 1 & 7;
                sign = next;
                break;
            }
            next = next + 1 & 7;
            if (sign_next == next)
                return 1;
        }
    }
    sign = sign * 3 + 0xca;
    text_place_set(12, 8);
    text_draw(text_get(sign), 1);
    text_place_set(text_row_get() + 10, 8);
    text_draw(text_get(sign + 1), 1);
    text_place_set(text_row_get() + 10, 8);
    text_draw(text_get(sign + 2), 1);
    return 0;
}

/* CODE.2 0dd5:1f8c */
void near pascal slot_text_draw(int slot)
{
    register int n;
    register int row;

    open_bag = slot;
    if (!player.here_shown) {
        inventory_open();
        if (slot < -1 && sign_text_draw(slot + 0x14)) {
            open_bag = slot = -1;
        }
        if (slot == -1) {
            text_place_set(12, 8);
            if (game.story[NAME_KNOWN])
                text_draw(player.name, 1);
            text_place_set(text_row_get() + 10, 8);
            weight_draw(inventory_weight());
            if (game.story[COMBAT] != 0xff) {
                text_place_set(text_row_get() + 10, 8);
                text_draw(text_get(game.story[COMBAT] + 0xc7), 1);
            }
        } else if (slot >= 0) {
            if ((n = object_scene(slot)) > 0)
                sprites_draw_id(0, 0, first_numbers.scene_pictures + n - 1);
            else {
                n = object_is_weapon(slot);
                if (n)
                    row = 12;
                else
                    row = 0x10;
                object_draw_framed(0x11, 10, slot);
                text_place_set(row, 0x24);
                text_draw(object_name(slot), 1);
                text_place_set(text_row_get() + 10, 0x24);
                text_draw(text_get(0x1d), 1);
                weight_draw(object_weight(slot));
                if (n) {
                    n = object_dice_most(slot, 0);
                    if (object_dice_most(slot, 1) > n)
                        n = object_dice_most(slot, 1);
                    if (n > 1) {
                        text_place_set(text_row_get() + 10, 0x24);
                        text_draw(text_get(0x1e), 1);
                        text_draw(int_text(n), 1);
                        text_draw(text_get(0x1f), 1);
                    }
                }
            }
        }
        inventory_close();
    }
}

/* CODE.2 0dd5:2186 */
void near weight_picture_draw(void)
{
    int weight;
    int look;

    weight = inventory_weight();
    if (weight >= player.weight_most)
        look = 11;
    else
        look = weight * 5 / player.weight_most + 6;
    if (load_look != look) {
        load_look = look;
        view_limits_set(0x12, 0x34, 0x41, 0x4b);
        sprites_draw_stairs(0, 0, resource_get((panel_look << 1) + first_numbers.panel_pictures + 0x42));
        sprite_draw_id(0, 0x12, 0x34, look);
    }
    nothing_00ee();
}

/* CODE.2 0dd5:220c */
void near pascal slot_draw(int row, int column)
{
    sprite_draw_id(column, row * 20 + 0x15, column * 20 + 0x6a, 0x10);
}

/* CODE.2 0dd5:2239 */
void near pascal body_object_draw(int slot)
{
    int column;
    sprites_t far *sprites;
    register int object;
    int look;

    object = object_in_slot(slot);
    if (object != -1) {
        look = object_picture(object);
        look -= first_numbers.item_pictures;
        if (slot == 0x17) {
            if (object_is_sack(object)) {
                look = bag_pictures[object_count_inside(object)];
                look += 0x18;
            } else if (object_holds(object))
                look++;
        }
        sprites = resource_get(look + first_numbers.body_pictures);
        column = slot_images[look][0];
        if (slot == 0x16) {
            sprites_unpack(sprites);
            column = 0x60 - column - (sprites->width << 3);
        }
        sprites_draw(slot_images[look][1] - 0x42, column, sprites);
        if (slot == 0x16)
            sprites_unpack(sprites);
    }
}

/* CODE.2 0dd5:2314 */
void near body_draw(void)
{
    void far *kept;

    page_push(3);
    kept = sprite_grab(0, 0, 0x86, 0x68, 0xff);
    sprites_draw_id(0, 0, (panel_look << 1) + first_numbers.panel_pictures + 0x43);
    body_object_draw(0x1b);
    body_object_draw(0x16);
    body_object_draw(0x17);
    rect_copy(0, 0, 0, 0x42, 0, 0x86, 0x68);
    drawn_rooms_forget();
    sprite_draw(0, 0, 0, kept);
    sprites_free(kept);
    page_pop();
}

/* CODE.2 0dd5:23bc */
void near pascal here_draw(int n, u8 far *sprites)
{
    int row;
    int column;

    column = player.here_count;
    column >>= 1;
    row = n / column * 0x14 + 0x92;
    column = n % column * 0x15 + 0xac;
    if (colors_used == 0x100)
        sprite_draw_id(4, row, column, 0x10);
    if (sprites) {
        row += 0x10 - sprites[4] >> 1;
        sprite_draw(0, row, column, sprites);
    }
}

/* CODE.2 0dd5:2435 */
void near pascal here_frame_draw(int count)
{
    void far *sprites;
    register int i;
    register int column;

    count >>= 1;
    sprites = resource_get(0x21);
    sprite_draw(0, 6, column = 0x3d, sprites);
    sprite_draw(2, 6, (count - 1) * 0x15 + column + 1, sprites);
    for (i = 0, column += 0x16, count -= 2; i < count; i++, column += 0x15)
        sprite_draw(1, 6, column, sprites);
}

/* CODE.2 0dd5:24bd */
void near pascal here_open(int holder)
{
    int before;
    int n;
    int i;

    if (holder != -1) {
        inventory_open();
        i = object_holds_low(holder);
        sprite_draw_id(0, 0x14, 0x26, 0x22);
        object_draw_framed(0x11, 10, holder);
        here_frame_draw(i);
        player.here_count = i;
        player.here_shown = 1;
        for (i = 0; i < 12; i++)
            player.carried[i + 0x1c] = -1;
        inventory_close();
        i = object_first_inside(holder);
        all_things[holder].inside = -1;
        for (n = 0; i != -1; n++, before = i, i = all_things[i].next, all_things[before].next = -1) {
            player.carried[n + 0x1c] = i;
            here_draw(n, object_sprites(i));
        }
    }
}

/* CODE.2 0dd5:2596 */
void near slots_draw(void)
{
    register int i;
    register int object;

    pointer_under_put();
    for (i = 0; i < 20; i++)
        if (slot_to_redraw[i]) {
            slot_draw(i >> 2, i & 3);
            if ((object = object_in_slot(i)) != -1)
                object_draw((i >> 2) * 20 + 0x15, (i & 3) * 20 + 0x6a, object);
        }
    if (player.here_count)
        for (i = 0x1c; i < 0x28; i++)
            if (slot_to_redraw[i]) {
                here_draw(i - 0x1c, 0);
                if (object_in_slot(i) != -1)
                    here_draw(i - 0x1c, object_sprites(object_in_slot(i)));
            }
    for (i = 20; i < 0x1c; i++)
        if (slot_to_redraw[i]) {
            body_draw();
            break;
        }
    if (slot_to_redraw[0x17] == 2)
        slot_to_redraw[0x17] = 0;
    if (slot_to_redraw[0x17]) {
        i = object_in_slot(0x17);
        if (player.here_shown && (i == -1 || !object_holds(i)))
            here_open(-1);
        else if (object_holds(i))
            here_open(i);
        hand_draw(1);
    }
    if (slot_to_redraw[0x16])
        hand_draw(0);
    memset(slot_to_redraw, 0, 0x28);
    pointer_slot_show(0, object_picture(game.hand_object));
}

/* CODE.2 0dd5:26d6 */
void near signs_draw(void)
{
    sprite_draw_id(0, 0x12, 2, 0x36);
    if (player.ailments & 8)
        sprite_draw_id(0, 0x12, 2, 0x37);
    if (player.ailments & 4)
        sprite_draw_id(1, 0x12, 2, 0x37);
    if (player.ailments & 1)
        sprite_draw_id(2, 0x12, 2, 0x37);
    if (player.ailments & 2)
        sprite_draw_id(3, 0x12, 2, 0x37);
    if (game.story[BRIMSTONE_SMELL])
        sprite_draw_id(4, 0x12, 2, 0x37);
}

/* CODE.2 0dd5:278c */
void near signs_change(void)
{
    page_push(draw_page);
    sprite_draw_id(0, 0, 0, 0x25);
    if (player.ailments & 1)
        sprite_draw_id(0, 0, 8, 0x26);
    if (player.ailments & 2)
        sprite_draw_id(1, 0, 0x21, 0x26);
    if (player.ailments & 4)
        sprite_draw_id(2, 0, 0x3a, 0x26);
    if (game.story[BRIMSTONE_SMELL])
        sprite_draw_id(3, 0, 0x53, 0x26);
    if (player.ailments & 8)
        sprite_draw_id(4, 0x14, 8, 0x26);
    if (game.story[PROTECTION])
        sprite_draw_id(5, 0x14, 0x21, 0x26);
    if (game.story[STRENGTH])
        sprite_draw_id(6, 0x14, 0x3a, 0x26);
    if (game.story[VITALITY])
        sprite_draw_id(7, 0x14, 0x53, 0x26);
    rect_copy(0, 0, 0, 0x50, 0xc0, 0x27, 0x70);
    sign_seen[0] = player.ailments & 1;
    sign_seen[3] = player.ailments & 2;
    sign_seen[4] = player.ailments & 4;
    sign_seen[5] = game.story[BRIMSTONE_SMELL];
    sign_seen[6] = player.ailments & 8;
    sign_seen[7] = game.story[PROTECTION];
    sign_seen[8] = game.story[STRENGTH];
    sign_seen[9] = game.story[VITALITY];
    drawn_rooms_forget();
    page_pop();
    page_push(0);
    rect_copy(draw_page, 0x12, 2, 0x12, 2, 0x30, 0x30);
    page_draw_set(draw_page);
    signs_draw();
    rect_copy(0, 0x12, 2, 0x12, 2, 0x30, 0x30);
    page_pop();
}

/* CODE.2 0dd5:2958 */
void near signs_check(void)
{
    if (sign_seen[0] != (player.ailments & 1) || sign_seen[3] != (player.ailments & 2) || sign_seen[4] != (player.ailments & 4) || sign_seen[5] != game.story[BRIMSTONE_SMELL]
        || sign_seen[6] != (player.ailments & 8) || sign_seen[7] != game.story[PROTECTION] || sign_seen[8] != game.story[STRENGTH] || sign_seen[9] != game.story[VITALITY])
        signs_change();
}

/* CODE.2 0dd5:29c4 */
void near health_draw(void)
{
    bar_draw(0x14, 0x51, 0x2c, player.health, player.health_most, life_shape, 4);
}

/* CODE.2 0dd5:29e4 */
void near panel_look_check(void)
{
    int look;

    look = panel_look_find();
    if (panel_look != look) {
        panel_look = look;
        page_push(draw_page);
        sprites_draw_id(0, 0, (look << 1) + first_numbers.panel_pictures + 0x42);
        signs_draw();
        load_look = 0;
        weight_picture_draw();
        memset(life_shape, 0, 0x2c);
        health_draw();
        slot_to_redraw[0x14] = 1;
        rect_copy(0, 0, 0, 0, 0, 0x42, 0x68);
        page_pop();
        message_add(0);
        drawn_rooms_forget();
    }
}

/* CODE.2 0dd5:2a78 */
int near inventory_state(void)
{
    int state = map_is_allowed();

    if (game.inside || game.room == 0x41)
        state = 2;
    return state;
}

/* CODE.2 0dd5:2a95 */
void inventory_redraw(int what)
{
    register int changed;
    register int i;

    page_push(0);
    pointer_hide_below();
    if (what == -0x15 && open_bag == -0x15)
        what = -5;
    if (what == -3)
        what = open_bag;
    if (what == -5) {
        what = open_bag;
        open_bag = -2;
    }
    if (sign_seen[1] != game.story[PROPHECY_KNOWN]) {
        sign_seen[1] = 1;
        sprite_draw_id(0, 0x30, 0x106, 14);
    }
    if (inventory_state() != sign_seen[2]) {
        sign_seen[2] = inventory_state();
        sprite_draw_id(sign_seen[2], 0x11, 0x106, 13);
    }
    panel_look_check();
    for (changed = i = 0; i < 0x28; i++)
        if (slot_to_redraw[i]) {
            changed = 1;
            break;
        }
    if (changed)
        slots_draw();
    weight_picture_draw();
    signs_check();
    if (what != open_bag)
        slot_text_draw(what);
    if (hand_stale) {
        hand_stale = 0;
        hand_draw(0);
        hand_draw(1);
    }
    health_draw();
    pointer_show_below();
    page_pop();
}

/* CODE.2 0dd5:2b89 */
void health_fill(void)
{
    if (game.story[COMBAT] == 0xff)
        player.health_most = 100;
    else
        player.health_most = game.story[COMBAT] * 100 + 100;
    player.health = player.health_most;
}

/* CODE.2 0dd5:2baf */
void near player_start(void)
{
    health_fill();
    strcpy(player.name, "stranger");
    player.weight_most = 750;
    object_place(0, object_make(6));
}

/* CODE.2 0dd5:2bd9 */
void near page_0_copy(void)
{
    rect_copy(0, 0, 0, 0, 0, 200, 0x138);
}

/* CODE.2 0dd5:2bf1 */
void inventory_start(int new)
{
    int look;

    inventory_forget(new);
    page_draw_set(draw_page);
    sprites_draw(0, 0, resource_get(3));
    look = panel_look_find();
    sprites_draw_id(0, 0, (look << 1) + first_numbers.panel_pictures + 0x42);
    sprites_draw_id(0x42, 0, (look << 1) + first_numbers.panel_pictures + 0x43);
    sprite_draw_id(0, 0x12, 0x34, 6);
    page_0_copy();
    if (new)
        player_start();
    inventory_redraw(-1);
    page_draw_set(0);
    message_add(0);
    page_draw_set(1);
    rect_fill(0, 0, 200, 0x140, 0);
    view_draw(1, 0, 0);
    page_show_set(1);
    draw_page ^= 3;
}

/* CODE.2 0dd5:2cd4 */
void sprite_draw_mirrored(int row, int column, int n, int mirrored)
{
    void far *sprites;

    sprites = resource_get(first_numbers.panel_pictures + n);
    if (mirrored)
        sprite_mirror(0, sprites);
    sprite_draw(0, row, column, sprites);
    if (mirrored)
        sprite_mirror(0, sprites);
}
