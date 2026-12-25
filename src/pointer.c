/* options: -mm -O -Z -zCGAME_TEXT */
/* The mouse pointer. */
#include <dos.h>
#include <stdlib.h>
#include "engine.h"
#include "game.h"

int pointer_at_row; /* 8616 */
int pointer_at_column; /* 8618 */
int pointer_sprite_file; /* 861a */
u8 pointer_buttons_held; /* 861c */
u8 pointer_switched_on; /* 861d */
u8 pointer_sprite_number; /* 861e */
u8 pointer_background_saved; /* 861f */
char pointer_up; /* 8620 */
char pointer_drag; /* 8621 */
char pointer_back[640]; /* 8622 */
char pointer_work[640]; /* 88a2 */
int pointer_rows; /* 8b22 */
u32 pointer_until; /* 8b24 */
int pointer_fenced; /* 8b28 */
u8 person_pointed; /* 8b2a */
u8 pointer_split; /* 8b2b */
int pointer_hidden; /* 8b2c */
int unused_pointer; /* 8b2e: nothing in the program refers to it */

u8 group_slots[13] = {
    20, 26, 24, 21, 25, 27, 22, 22, 22, 22, 22, 22, 22
};
button_t screen_buttons[9] = {
    { 0, 298, 12, 14, 79 },
    { 17, 262, 29, 48, 315 },
    { 48, 262, 21, 48, 316 },
    { 18, 50, 48, 52, 47 },
    { 15, 187, 34, 36, 49 },
    { 15, 224, 34, 36, 50 },
    { 50, 188, 20, 35, 51 },
    { 50, 224, 20, 36, 52 },
    { -1, 0, 0, 0, 0 }
};
u8 slot_places[8][2] = {
    { 0, 0 },
    { 0, 0 },
    { 115, 13 },
    { 115, 80 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 92, 48 }
};
u8 slot_down[8] = {
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 23
};
u8 slot_up[8] = {
    0xff, 0xff, 27, 27, 0xff, 0xff, 0xff, 0xff
};
u8 slot_right[8] = {
    0xff, 0xff, 23, 16, 0xff, 0xff, 0xff, 12
};
u8 slot_left[8] = {
    0xff, 0xff, 0xff, 22, 0xff, 0xff, 0xff, 22
};

/* CODE.2 0050:5dda */
mouse_t *pointer_read(void)
{
    mouse_t *state = mouse_read();

    if (ticks_now() >= pointer_until || !state->buttons)
        pointer_until = 0;
    if (pointer_until == 0)
        pointer_buttons_held = state->buttons;
    else
        pointer_buttons_held = 0;
    return state;
}

/* CODE.2 0050:5e1f */
int nothing_5e1f(void)
{
    return 0;
}

/* CODE.2 0050:5e22 */
void pointer_release_wait(void)
{
    mouse_release_wait();
    pointer_buttons_held = 0;
}

/* CODE.2 0050:5e2d */
void pointer_or_key_wait(void)
{
    click_or_key_wait();
}

/* CODE.2 0050:5e33 */
void pointer_wait_set(int time)
{
    pointer_buttons_held = 0;
    pointer_until = ticks_now() + time;
}

/* CODE.2 0050:5e56 */
int pointer_in_view(void)
{
    if (!pointer_switched_on)
        return -1;
    if (game.split_now <= pointer_at_row)
        return 0;
    return 1;
}

/* CODE.2 0050:5e75 */
void pointer_draw_view(void)
{
    if (pointer_switched_on && pointer_up && game.split_now > pointer_at_row) {
        view_limits_set(0, 0, 0x7f, 0x13f);
        if (pointer_at_row + 0x10 > 0x80)
            pointer_rows = 0x80 - pointer_at_row;
        rect_get(pointer_work, pointer_at_row, pointer_at_column, pointer_rows, 0x10);
        drawn_add(pointer_sprite_number, pointer_at_row, pointer_at_column, pointer_sprite_file);
        pointer_background_saved |= 2;
    } else
        pointer_background_saved &= ~2;
}

/* CODE.2 0050:5efd */
void near pascal pointer_place(int row, int column)
{
    register int unused;        /* the original keeps SI for a variable that no code uses */

    pointer_at_row = row;
    pointer_at_column = column;
    pointer_rows = 0x10;
    if (card_mode == 3) {
        rect_get(pointer_back, pointer_at_row, pointer_at_column, 0x20, 0x10);
        view_limits_set(0, 0, 0x18f, 0x13f);
        sprite_draw_cut_id(pointer_sprite_number, pointer_at_row, pointer_at_column, 15);
    } else if (game.split_now <= row) {
        page_push(0);
        rect_get(pointer_back, pointer_at_row - game.split_now, pointer_at_column, 0x10, 0x10);
        view_limits_set(0, 0, 0xc7, 0x13f);
        sprite_draw_cut_id(pointer_sprite_number, pointer_at_row - game.split_now, pointer_at_column, pointer_sprite_file);
        view_limits_set(0, 0, 0xdf, 0x1ff);
        pointer_background_saved |= 1;
        page_pop();
    } else if (pointer_fenced) {
        page_push(1);
        rect_get(pointer_work, pointer_at_row, pointer_at_column, 0x10, 0x10);
        view_limits_set(0, 0, game.split_now - 1, 0x13f);
        sprite_draw_cut_id(pointer_sprite_number, pointer_at_row, pointer_at_column, pointer_sprite_file);
        view_limits_set(0, 0, 0xdf, 0x1ff);
        pointer_background_saved |= 2;
        page_pop();
    }
}

/* CODE.2 0050:606a */
void pointer_draw(int below, int view)
{
    if (card_mode == 3)
        rect_put(pointer_back, pointer_at_row, pointer_at_column, 0x20, 0x10);
    else {
        page_push(0);
        if (below && pointer_background_saved & 1) {
            rect_put(pointer_back, pointer_at_row - game.split_now, pointer_at_column, 0x10, 0x10);
            pointer_background_saved &= ~1;
        }
        if (view && pointer_background_saved & 2) {
            if (pointer_fenced)
                page_draw_set(1);
            else
                page_draw_set(draw_page ^ 3);
            rect_put(pointer_work, pointer_at_row, pointer_at_column, pointer_rows, 0x10);
            pointer_background_saved &= ~2;
        }
        page_pop();
    }
}

/* CODE.2 0050:611f */
void pointer_start(void)
{
    pointer_switched_on = mouse_present();
    if (pointer_switched_on)
        mouse_rows_limit(0, 199);
    pointer_drag = 0xff;
}

/* CODE.2 0050:6142 */
void pointer_moved(int number, int picture)
{
    mouse_t *state;

    if (pointer_switched_on) {
        pointer_background_saved = 0;
        if (picture != -1)
            pointer_sprite_file = picture;
        pointer_sprite_number = number;
        state = pointer_read();
        if (++pointer_up >= 1) {
            pointer_up = 1;
            pointer_place(state->row, state->column);
        }
    }
}

/* CODE.2 0050:6186 */
void pointer_hide(void)
{
    if (pointer_switched_on)
        if (!--pointer_up)
            pointer_draw(1, 1);
}

/* CODE.2 0050:619f */
int pointer_is_shown(void)
{
    if (pointer_up == 1)
        return 1;
    return 0;
}

/* CODE.2 0050:61ae */
void pointer_keep_in_view(int shape)
{
    pointer_fenced = 1;
    mouse_rows_limit(0, game.split_now - 1);
    pointer_moved(shape, 2);
}

/* CODE.2 0050:61d7 */
void pointer_free(void)
{
    mouse_rows_limit(0, 199);
    pointer_hide();
    pointer_fenced = 0;
}

/* CODE.2 0050:61f0 */
void pointer_hide_below(void)
{
    if (!pointer_in_view())
        if (++pointer_hidden == 1)
            pointer_hide();
}

/* CODE.2 0050:6209 */
void pointer_show_below(void)
{
    mouse_t *state;

    if (pointer_hidden) {
        state = pointer_read();
        if (!--pointer_hidden) {
            if (state->row >= game.split_now) {
                pointer_choose(state);
                pointer_moved(pointer_sprite_number, -1);
            } else
                pointer_up++;
        }
    }
}

/* CODE.2 0050:6249 */
void pointer_split_move(int row, int column)
{
    if (pointer_drag == -1)
        pointer_drag = row - game.split_now;
    if (row - pointer_drag > split_most) {
        row = split_most + pointer_drag;
        mouse_move(row, column);
    } else if (row - pointer_drag < 0) {
        row = pointer_drag;
        mouse_move(row, column);
    }
    split_change(row - pointer_drag);
}

/* CODE.2 0050:62ad */
int pointer_is_in(int top, int bottom, int left, int right)
{
    if (pointer_at_row >= top && pointer_at_row < bottom && pointer_at_column >= left && pointer_at_column < right)
        return 1;
    return 0;
}

/* CODE.2 0050:62d3 */
int person_find_near(void)
{
    int found;
    int best;
    int distance;
    int i;
    creature_t *creature;

    found = 0;
    best = 32000;
    for (i = 1, creature = &game.creatures[1]; game.creature_count > i; i++, creature++)
        if (creature_is(creature, 2) && person_flag(creature->id, 8) && creature->row >= scroll_row && creature->row <= scroll_row + 0x80
            && creature->column >= scroll_x && creature->column <= scroll_x + 0x140) {
            distance = abs(creature->row + 0x10 - game.creatures[0].row) + abs(creature->column + 8 - game.creatures[0].column);
            if (distance < best) {
                best = distance;
                found = i + 1;
            }
        }
    return found;
}

/* CODE.2 0050:6391 */
int person_at(mouse_t *state)
{
    int column;
    creature_t *creature;
    register int row;
    register int i;

    if (state->row < game.split_now) {
        row = state->row + scroll_row + 8;
        column = state->column + scroll_x + 8;
        for (i = 1, creature = &game.creatures[1]; game.creature_count > i; i++, creature++)
            if (creature_is(creature, 2) && person_flag(creature->id, 8) && creature->row < row && creature->row + 0x20 > row
                && creature->column < column && creature->column + 0x20 > column)
                return i + 1;
    }
    return 0;
}

/* CODE.2 0050:6439 */
void pointer_choose(mouse_t *state)
{
    if (state->row >= game.split_now && state->row < game.split_now + 15 && state->column < 0x12a && game.hand_object == -1) {
        pointer_sprite_number = 12;
        pointer_sprite_file = 2;
    } else {
        pointer_sprite_number = 0;
        pointer_sprite_file = object_picture(game.hand_object);
    }
}

/* CODE.2 0050:648d */
void pointer_look(mouse_t *state)
{
    int n;

    if (pointer_sprite_file == 2) {
        if (n = person_at(state)) {
            pointer_sprite_number = 9;
            person_pointed = n > 0 ? n : 0;
            return;
        }
    }
    person_pointed = 0;
    pointer_choose(state);
}

/* CODE.2 0050:64cc */
void pointer_rows_limit(int rows)
{
    mouse_rows_limit(0, rows);
    pointer_split = rows < 199;
    if (pointer_split)
        mouse_columns_limit(0, 0x260);
    else
        mouse_columns_limit(0, 0x280);
}

/* CODE.2 0050:6514 */
void pointer_follow(void)
{
    mouse_t *state;

    if (pointer_up > 0 && pointer_switched_on) {
        state = pointer_read();
        if (state->row != pointer_at_row || state->column != pointer_at_column) {
            pointer_draw(0, 1);
            pointer_place(state->row, state->column);
        }
    }
}

/* CODE.2 0050:6553 */
void split_drag(int row, int column)
{
    mouse_t *state;
    int old;
    int new;
    register int rows;

    pointer_draw(1, 0);
    if (game.hand_object == -1) {
        pointer_sprite_number = 12;
        pointer_sprite_file = 2;
    }
    pointer_place(row, column);
    if (pointer_drag == -1)
        pointer_drag = row - game.split_now;
    mouse_rows_limit(pointer_drag, pointer_drag + split_most);
    room_draw(2, 1);
    rows = scroll_row;
    page_push(draw_page);
    do {
        state = pointer_read();
        old = game.split_now;
        new = state->row - pointer_drag & ~1;
        game.split_now = new;
        if (old > new) {
            split_set(new);
            split_scroll(rows);
        } else {
            split_scroll(rows);
            split_set(new);
        }
    } while (pointer_buttons_held);
    page_pop();
    drawn_rooms_forget();
    view_follow(0);
    mouse_move(game.split_now + pointer_drag, column);
    pointer_at_row = game.split_now + pointer_drag;
    pointer_at_column = column;
    pointer_drag = -1;
}

/* CODE.2 0050:666c */
int controls_read(void)
{
    mouse_t *state;

    if (pointer_up > 0 && pointer_switched_on) {
        state = pointer_read();
        if (pointer_drag == -1 && state->row >= game.split_now && state->row < game.split_now + 15 && state->column < 0x12a && pointer_buttons_held) {
            split_drag(state->row, state->column);
            return 0;
        }
        if (state->row != pointer_at_row || state->column != pointer_at_column || state->row < game.split_now) {
            pointer_draw(1, 0);
            if (pointer_buttons_held && state->row < game.split_now && pointer_drag == -1)
                pointer_rows_limit(game.split_now - 1);
            else if (pointer_sprite_file != 2 || pointer_sprite_number != 0)
                pointer_rows_limit(199);
            if (!pointer_buttons_held) {
                if (state->row < game.split_now && pointer_split)
                    pointer_rows_limit(199);
                pointer_look(state);
            }
            pointer_place(state->row, state->column);
        }
    }
    return pointer_buttons_held;
}

/* CODE.2 0050:6773 */
int button_find(int row, int column, button_t *button)
{
    for (; button->row != -1; button++)
        if (button->row <= row && button->row + button->height > row && button->column <= column && button->column + button->width > column) {
            key_for_player = button->key;
            return 1;
        }
    return 0;
}

/* CODE.2 0050:67b8 */
void pointer_to_middle(void)
{
    mouse_move(0x40, 0xa0);
}

/* CODE.2 0050:67c8 */
void hand_exchange(int slot, void (*show)())
{
    register int object;

    game.hand_object = object_exchange(slot, object = game.hand_object);
    inventory_redraw(game.hand_object);
    message_add(object_name(game.hand_object));
    (*show)(0, object_picture(game.hand_object));
}

/* CODE.2 0050:680e */
int slot_at(int row, int column)
{
    int slot;

    if (row >= 0x48 && column >= 0x23 && row < 0x6e && column < 0x41 && object_in_slot(0x1b) != -1)
        slot = 0x1b;
    else if (column < 0x2c)
        slot = 0x16;
    else
        slot = 0x17;
    return slot;
}

/* CODE.2 0050:6853 */
int slot_for_hand(int row, int column)
{
    int slot = slot_at(row, column);

    if (game.hand_object != -1) {
        slot = group_slots[object_group(game.hand_object)];
        if (slot == 0x16 && column >= 0x2c)
            slot++;
    }
    return slot;
}

/* CODE.2 0050:6891 */
int pointer_act(void)
{
    int object;
    int distance;               /* the original stores it and never reads it */
    register int row;
    register int column;

    if (pointer_switched_on && pointer_up > 0 && pointer_drag == -1) {
        if (pointer_sprite_number == 9 && game.split_now > pointer_at_row) {
            key_for_player = 0x43;
            return 1;
        }
        if (game.split_now > pointer_at_row) {
            row = game.creatures[0].row;
            row -= scroll_row;
            row += 8;
            column = game.creatures[0].column;
            column -= scroll_x;
            column += 8;
            key_for_player = 0;
            distance = abs(pointer_at_row - (row + 10)) + abs(pointer_at_column - (column + 0x10));
            if (pointer_at_row < 5 || row - pointer_at_row > 0x12) {
                if (column - 0x10 > pointer_at_column)
                    key_for_player = 0x147;
                else if (column + 0x10 < pointer_at_column)
                    key_for_player = 0x149;
                else
                    key_for_player = 0x148;
            } else if (game.split_now - 10 < pointer_at_row || pointer_at_row - row > 0x20) {
                if (column - 0x10 > pointer_at_column)
                    key_for_player = 0x14f;
                else if (column + 0x10 < pointer_at_column)
                    key_for_player = 0x151;
                else
                    key_for_player = 0x150;
            } else if (pointer_at_column < 0x14 || column - pointer_at_column > 0x10) {
                if (row - 0x18 > pointer_at_row)
                    key_for_player = 0x147;
                else if (row + 0x10 < pointer_at_row)
                    key_for_player = 0x14f;
                else
                    key_for_player = 0x14b;
            } else if (pointer_at_column > 300 || pointer_at_column - column > 0x18) {
                if (row - 0x18 > pointer_at_row)
                    key_for_player = 0x149;
                else if (row + 0x10 < pointer_at_row)
                    key_for_player = 0x151;
                else
                    key_for_player = 0x14d;
            }
            if (!key_for_player && game.hand_object != -1) {
                key_for_player = 0;
                pointer_wait_set(0x12);
                pointer_hide();
                hand_put_down(pointer_moved);
            } else if (!key_for_player && pointer_sprite_file == 2 && pointer_sprite_number == 0) {
                object = object_pick_up();
                if (object != -1) {
                    pointer_wait_set(0x12);
                    pointer_hide();
                    game.hand_object = object;
                    inventory_redraw(object);
                    message_add(object_name(game.hand_object));
                    pointer_moved(0, object_picture(game.hand_object));
                    key_for_player = 0;
                }
            }
            if (key_for_player >= 0x147 && key_for_player <= 0x151 && pointer_sprite_file == 2)
                pointer_sprite_number = arrow_ways[key_for_player - 0x147] + 1;
            return 1;
        }
        row = pointer_at_row - game.split_now;
        column = pointer_at_column;
        if (row >= 0x11 && row < 0x75 && column >= 0x65 && column < 0xb5 || (row >= 0x48 || row >= 0x10 && game.hand_object != -1) && column < 0x60
            || here_count_get() && row >= 0x90 && row < 0xb8 && column >= 0xa8 && (here_count_get() >> 1) * 0x15 + 0xa8 > column) {
            if (column < 0x60)
                row = slot_for_hand(row, column);
            else if (row >= 0x90)
                row = (here_count_get() >> 1) * ((row - 0x90) / 0x14) + (column - 0xa8) / 0x15 + 0x1c;
            else
                row = ((row - 0x11) / 0x14 << 2) + (column - 0x65) / 0x14;
            if (slot_takes(row, game.hand_object)) {
                pointer_wait_set(9);
                pointer_hide();
                hand_exchange(row, pointer_moved);
            }
        } else if (row >= 0x50 && row < 0x78 && column >= 200 && column < 300) {
            inventory_redraw(((row - 0x50) / 0x14 << 2) + (column - 200) / 0x19 - 0x14);
            pointer_wait_set(9);
        } else if (button_find(row, column, screen_buttons)) {
            pointer_wait_set(9);
            return 1;
        }
    }
    return 0;
}

/* CODE.2 0050:6c52 */
void hand_put_away(void)
{
    int slot;

    if (pointer_switched_on && pointer_up > 0 && pointer_drag == -1) {
        if (game.hand_object != -1) {
            slot = inventory_find_room();
            if (slot != -1) {
                pointer_hide();
                game.hand_object = object_exchange(slot, game.hand_object);
                inventory_redraw(-3);
                message_add(0);
                pointer_moved(0, 2);
            }
        } else
            key_for_player = 0x54;
        pointer_wait_set(9);
    }
}

/* CODE.2 0050:6cc1 */
void hand_put_down(void (*show)())
{
    if (object_put(game.hand_object, game.creatures[0].row + 0x16, game.creatures[0].column + 12, 1)) {
        inventory_redraw(game.hand_object = -1);
        message_add(0);
        (*show)(0, 2);
    } else
        (*show)(0, object_picture(game.hand_object));
}

/* CODE.2 0050:6d1e */
int slot_place(int *row, int *column)
{
    int half;

    if (game.slot_now < 20) {
        *row = (game.slot_now >> 2) * 20 + 0x1d;
        *column = (game.slot_now & 3) * 20 + 0x71;
    } else if (game.slot_now < 0x1c) {
        *row = slot_places[game.slot_now - 20][0];
        *column = slot_places[game.slot_now - 20][1];
    } else if (game.slot_now < player.here_count + 0x1c) {
        half = player.here_count;
        half >>= 1;
        *row = (game.slot_now - 0x1c) / half * 0x16 + 0x9a;
        *column = (game.slot_now - 0x1c) % half * 0x16 + 0xb4;
    } else
        return 0;
}

/* CODE.2 0050:6dd9 */
void pointer_slot_show(int number, int picture)
{
    if (!pointer_switched_on) {
        pointer_sprite_number = number;
        if (picture != -1)
            pointer_sprite_file = picture;
        if (++pointer_up == 1) {
            slot_place(&pointer_at_row, &pointer_at_column);
            page_push(0);
            rect_get(pointer_back, pointer_at_row, pointer_at_column, 0x10, 0x10);
            view_limits_set(0, 0, 0xc7, 0x137);
            sprite_draw_cut_id(pointer_sprite_number, pointer_at_row, pointer_at_column, pointer_sprite_file);
            view_limits_set(0, 0, 0xdf, 0x1ff);
            page_pop();
        }
    }
}

/* CODE.2 0050:6e78 */
void pointer_under_put(void)
{
    if (!pointer_switched_on) {
        if (!--pointer_up) {
            page_push(0);
            rect_put(pointer_back, pointer_at_row, pointer_at_column, 16, 16);
            page_pop();
        }
    }
}

/* CODE.2 0050:6ead */
int slot_group(int slot)
{
    if (slot < 20)
        return 0;
    if (slot < 28)
        return 1;
    return 2;
}

/* CODE.2 0050:6eca */
void slot_move(int key)
{
    int slot;
    int wanted;
    register int group;
    register int half;

    slot = -1;
    half = player.here_count;
    half >>= 1;
    group = slot_group(game.slot_now);
    switch (key) {
    case 0x148:
        if (group == 0 && game.slot_now >= 4)
            slot = game.slot_now - 4;
        else if (group == 1 && slot_up[game.slot_now - 20] != 0xff)
            slot = slot_up[game.slot_now - 20];
        else if (group == 2) {
            if (game.slot_now < half + 0x1c)
                slot = 0x13;
            else
                slot = game.slot_now - half;
        }
        break;
    case 0x149:
        if (group == 0 && game.slot_now >= 4 && (game.slot_now & 3) != 3)
            slot = game.slot_now - 3;
        break;
    case 0x14d:
        if (group == 0 && (game.slot_now & 3) != 3)
            slot = game.slot_now + 1;
        else if (group == 1 && slot_right[game.slot_now - 20] != 0xff) {
            if (player.here_count && (game.slot_now == 0x18 || game.slot_now == 0x18))
                slot = 0x1c;
            else
                slot = slot_right[game.slot_now - 20];
        } else if (group == 2 && (game.slot_now - 0x1c) % half != half - 1)
            slot = game.slot_now + 1;
        break;
    case 0x151:
        if (group == 0 && game.slot_now < 0x10 && (game.slot_now & 3) != 3)
            slot = game.slot_now + 5;
        break;
    case 0x150:
        if (group == 0) {
            if (game.slot_now < 0x10)
                slot = game.slot_now + 4;
            else if (player.here_count)
                slot = 0x1c;
        } else if (group == 1 && slot_down[game.slot_now - 20] != 0xff)
            slot = slot_down[game.slot_now - 20];
        else if (group == 2 && game.slot_now < half + 0x1c)
            slot = game.slot_now + half;
        break;
    case 0x14f:
        if (group == 0 && game.slot_now < 0x10 && game.slot_now & 3)
            slot = game.slot_now + 3;
        else if (group == 1)
            slot = 0x16;
        break;
    case 0x14b:
        if (group == 0) {
            if (game.slot_now & 3)
                slot = game.slot_now - 1;
            else
                slot = game.slot_now == 0x10 ? 0x17 : 0x1b;
        } else if (group == 1 && slot_left[game.slot_now - 20] != 0xff)
            slot = slot_left[game.slot_now - 20];
        else if (group == 2) {
            if ((game.slot_now - 0x1c) % half)
                slot = game.slot_now - 1;
            else
                slot = 0x17;
        }
        break;
    case 0x147:
        if (group == 0 && game.slot_now >= 4 && game.slot_now & 3)
            slot = game.slot_now - 5;
        else if (group == 1)
            slot = 0x1b;
        break;
    }
    if (slot != -1) {
        group = slot_group(slot);
        if (game.hand_object != -1 && group == 1) {
            wanted = group_slots[object_group(game.hand_object)];
            if (wanted == 0x16) {
                if (slot != 0x16 && slot != 0x17 && (!object_is_group_7(game.hand_object) || slot != 0x19))
                    slot = 0x17;
            } else if (game.slot_now != wanted)
                slot = wanted;
            else
                slot = -1;
        }
        if (slot != -1) {
            pointer_under_put();
            game.slot_now = slot;
            pointer_slot_show(0, -1);
        }
    }
}

/* CODE.2 0050:722e */
int key_act(int key)
{
    register int may;

    if (!pointer_switched_on) {
        may = game.things_done & 2 || game.split_now < 10;
        if (key == 13) {
            if (may && slot_takes(game.slot_now, game.hand_object)) {
                pointer_under_put();
                hand_exchange(game.slot_now, pointer_slot_show);
            }
            return 1;
        }
        if (key == ' ') {
            game.things_done ^= 2;
            if (may)
                message_add(full_message, 0x20);
            else
                message_add(full_message, 0x21);
            return 1;
        }
        if (key == 'D') {
            if (object_in_slot(game.slot_now) != -1) {
                pointer_under_put();
                hand_exchange(game.slot_now, pointer_slot_show);
            }
            if (game.hand_object != -1) {
                pointer_under_put();
                hand_put_down(pointer_slot_show);
                return 1;
            }
        } else if (key_shift_state(4) && !may || !key_shift_state(4) && may) {
            slot_move(key);
            if (pointer_at_row + 0x10 > 200 - game.split_now)
                split_change(200 - pointer_at_row - 0x10);
            return 1;
        }
    }
    return 0;
}
