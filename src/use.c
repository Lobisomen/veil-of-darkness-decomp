/* options: -mm -O -Z -zCGAME_TEXT */
/* Using objects, by hand on the room and on each other. */
#include <dos.h>
#include "engine.h"
#include "game.h"

int used_hand; /* 8d6c */
int used_thing; /* 8d6e */
int other_slot; /* 8d70 */
int other_object; /* 8d72 */

/* CODE.2 0050:c6d3 */
void hand_use_far(int hand)
{
    int object;

    object = object_in_slot(hand + 0x16);
    if (object != -1) {
        pointer_hide();
        if (object_throw(object, game.creatures, 0)) {
            hand_set(hand, 3);
            object_exchange(hand + 0x16, -1);
            inventory_redraw(-5, -3);
        } else
            hand_set(hand, 2);
        pointer_moved(0, -1);
    }
}

/* CODE.2 0050:c753 */
void objects_join(int kind, int first, int second, int text_wrong, int text, int picture)
{
    if (object_kind(other_object) != kind)
        message_add(text_get(text_wrong), other_object);
    else {
        if (picture)
            movie_play(1, draw_page ^ 3, draw_page, 0x7fff, 0x7fff, picture);
        if (second != -1)
            second = object_make(second);
        object_free(object_exchange(used_hand, second));
        if (first != -1)
            first = object_make(first);
        object_free(object_exchange(other_slot, first));
        inventory_redraw(-3);
        message_add(full_message, text);
    }
}

/* CODE.2 0050:c808 */
void hand_use_near(int hand)
{
    int speed;
    int value;
    int kind;
    register int object;
    register int other;

    used_hand = hand + 0x16;
    object = object_in_slot(used_hand);
    if (object != -1) {
        value = object_value(used_thing = object, 0);
        kind = object_kind(used_thing);
        other_slot = (hand ^ 1) + 0x16;
        other_object = object_in_slot(other_slot);
        other = object_kind(other_object);
        if (value != 0xff) {
            pointer_hide();
            speed = object_speed(object, 0);
            hand_set(hand, speed);
            if (object_is_two_handed(object))
                hand_set(hand ^ 1, speed);
            else
                switch (value) {
                case 20: {
                    creature_t *creature = creature_find(0x46);

                    if (game.things_done & 4)
                        message_add(full_message, 0xaf);
                    else if (kind == 9 && !creature || game.room != 0x21 || !creature)
                        message_add(full_message, 0xae);
                    else if (kind == 9)
                        message_add(full_message, 0xe8);
                    else {
                        message_add(full_message, 0xe9);
                        if (config->sound_on) {
                            sound_play(0x2c);
                            while (sample_is_playing())
                                ;
                            ticks_wait(2, 0);
                            sound_play(0x2c);
                            while (sample_is_playing())
                                ;
                            ticks_wait(2, 0);
                            sound_play(0x2c);
                            while (sample_is_playing())
                                ;
                            ticks_wait(2, 0);
                        }
                        object_free(object_exchange(used_hand, object_make(0x67)));
                        creature_hurt(creature, 1000, 0, 0, 0, 0, 0);
                        game.things_done |= 4;
                        inventory_redraw(-3);
                    }
                    break;
                }
                case 18:
                case 19:
                case 21:
                case 22:
                case 23:
                case 24:
                case 34:
                    player_strike(1, object, 0, hand);
                    break;
                case 0:
                    sound_play(1);
                    if (other == 0x4e)
                        objects_join(0x4e, 0x4f, 5, 0, 0x7b, 0);
                    else if (other == 0x19)
                        objects_join(0x19, 0x1a, 5, 0, 0x7c, 0);
                    else if (other == 0x5d)
                        objects_join(0x5d, 0x5f, 5, 0, 0x7d, 0);
                    else if (other == 0x23)
                        message_add(full_message, 0xe7);
                    else
                        message_add(text_get(0x7a), other_object);
                    break;
                case 1:
                    objects_join(0x11, 0x12, -1, 0x76, 0x77, 0);
                    break;
                case 2:
                    if (other == 0x12) {
                        music_fade_out();
                        ticks_wait(0x24, 0);
                        song_play(0x14, -1);
                        while (music_is_playing())
                            ;
                        ticks_wait(0x24, 0);
                        if (game.room == 1 && inventory_count(0x5f) && !game.story[SERVANT_FREED]) {
                            creature_remove(creature_find(0x31));
                            room_draw(2, 0);
                            movie_play_in_room(0, draw_page ^ 3, draw_page, 0, 0x174, 12);
                            game.story[SERVANT_FREED] = 1;
                            game.story[PROPHECY_SERVANT] = 2;
                        }
                    } else if (other == 0x11)
                        message_add(full_message, 0xe2);
                    else
                        message_add(text_get(0x7f), other_object);
                    break;
                case 3:
                    if (!game.story[MAY_DIG] || game.room != 1)
                        message_add(full_message, 0x80);
                    else {
                        movie_play(1, draw_page ^ 3, draw_page, 0x7fff, 0x7fff, 2);
                        game.story[MAY_DIG] = 0;
                        room_draw_all();
                        game.creatures[0].row = 0x5e;
                        game.creatures[0].column = 0xf5;
                        object_put(object_make(0x14), game.creatures[0].row + 0x16, game.creatures[0].column + 12, 0);
                        object_put(object_make_full(0x4b, 13, 13, 13, -1), game.creatures[0].row + 0x16, game.creatures[0].column + 12, 0);
                    }
                    break;
                case 4:
                    message_wait(0x38, 0);
                    break;
                case 5:
                    if (other == 0x23) {
                        message_add(full_message, 0xe7);
                        break;
                    }
                    objects_join(0x25, 0x26, 0x28, 0x7a, 0x81, 0x1d);
                    break;
                case 6:
                    if (game.room != 5)
                        message_add(full_message, 0x82);
                    else if (game.creatures[0].row > 0x6c && game.creatures[0].column < 0x91) {
                        split_slide_to(split_most);
                        object_free(object_exchange(used_hand, -1));
                        inventory_redraw(-3);
                        game.creatures[0].kind = 0;
                        room_draw(2, 0);
                        movie_play_in_room(0, draw_page ^ 3, draw_page, 0x5c, 0x34, 0x15);
                        game.creatures[0].kind = 1;
                        game.creatures[0].row = 0x81;
                        game.creatures[0].column = 0x3e;
                        game.creatures[0].direction = 1;
                        game.creatures[0].pose = 9;
                        game.story[ROPE_TIED] = 1;
                        room_draw_all();
                    } else if (game.creatures[0].column > 0xc0)
                        message_add(full_message, 0xeb);
                    else
                        message_add(full_message, 0xec);
                    break;
                case 7:
                    message_wait(0x3d, 0);
                    break;
                case 8:
                    if (other == 0x32) {
                        if (game.room == 0x7d) {
                            if (!creature_find(0x47)) {
                                game.story[COFFIN] = 1;
                                game.story[PROPHECY_REST] = 2;
                            } else
                                game.story[COFFIN] = 2;
                            movie_play(1, draw_page ^ 3, draw_page, 0x7fff, 0x7fff, 11);
                            object_free(object_exchange(other_slot, -1));
                            inventory_redraw(-3);
                        } else
                            message_add(full_message, 0x84);
                    } else
                        message_add(text_get(0x83), other_object);
                    break;
                case 9:
                    if (game.room == 0x91) {
                        game.story[KAIRN_HIT_BY] = 2;
                        game.story[PROPHECY_LIGHT] = 2;
                        message_wait(0x47, creature_find(0x47));
                        object_free(object_exchange(used_hand, -1));
                        inventory_redraw(-3);
                        break;
                    }
                    message_add(full_message, 0x85);
                    break;
                case 10:
                    music_fade_out();
                    ticks_wait(0x24, 0);
                    song_play(0x13, -1);
                    while (music_is_playing())
                        ;
                    break;
                case 11:
                    music_fade_out();
                    ticks_wait(0x24, 0);
                    song_play(0x13, -1);
                    while (music_is_playing())
                        ;
                    if (game.room == 0xb4 && !creature_find(0x43)) {
                        music_fade_out();
                        song_play(8, -1);
                        movie_play_in_room(1, draw_page ^ 3, draw_page, 0x50, 0xf8, 20);
                        creature_make(0x43, 0x50, 0xf8);
                    }
                    break;
                case 12:
                    if (player.ailments & 1) {
                        player.ailments &= ~1;
                        message_add(full_message, 0x87);
                        object_free(object_exchange(used_hand, -1));
                        inventory_redraw(-3);
                        break;
                    }
                    message_add(full_message, 0x88);
                    break;
                case 13:
                    if (player.ailments & 2) {
                        player.ailments &= ~2;
                        message_add(full_message, 0x89);
                        object_free(object_exchange(used_hand, -1));
                        inventory_redraw(-3);
                        break;
                    }
                    message_add(full_message, 0x8a);
                    break;
                case 14:
                    if (player.health == player.health_most)
                        message_add(full_message, 0x8b);
                    else {
                        int by = dice_throw(6, 6);

                        object_free(object_exchange(used_hand, object_make(0x51)));
                        player_health_change(by, 0, 0, 0, 0);
                        message_add(text_get(0x91), by);
                        inventory_redraw(-3);
                    }
                    break;
                case 15:
                    if (other == 0x2f)
                        message_add(full_message, 0x8c);
                    else
                        message_add(text_get(0x8d), other_object);
                    break;
                case 16: {
                    int row;
                    int column;

                    speed = game.story[WALL_PRIED];
                    if (game.room == 0xb7 && speed == 0) {
                        row = game.creatures[0].row;
                        column = game.creatures[0].column;
                        map_point(&row, &column);
                        if (row == 0x1c && column == 20) {
                            movie_play(1, draw_page ^ 3, draw_page, 0x7fff, 0x7fff, 0x19);
                            drawn_rooms_forget();
                            game.map[0x1c][0x13] = 0x12;
                            game.story[WALL_PRIED] = 1;
                        } else
                            message_add(full_message, 0x8e);
                    } else {
                        if (game.room != 0xb5) {
                            message_add(full_message, 0x8e);
                            break;
                        }
                        row = game.creatures[0].row;
                        column = game.creatures[0].column;
                        map_point(&row, &column);
                        if (row != 0x2a && row != 0x2c || column != 0x20) {
                            message_add(full_message, 0x8e);
                            break;
                        }
                        message_add(full_message, 0xc1);
                    }
                    break;
                }
                case 17:
                    message_add(full_message, 0x8f);
                    object_free(object_exchange(used_hand, -1));
                    inventory_redraw(-3);
                    game.story[BLINDNESS] += 3;
                    break;
                case 26:
                    if (player.ailments & 8) {
                        player.ailments &= ~8;
                        message_add(full_message, 0xb7);
                        object_free(object_exchange(used_hand, -1));
                        inventory_redraw(-3);
                        break;
                    }
                    message_add(full_message, 0xb8);
                    break;
                case 27:
                    if (game.story[BRIMSTONE_SMELL]) {
                        game.story[BRIMSTONE_SMELL] = 0;
                        message_add(full_message, 0xb5);
                        inventory_redraw(-3);
                        break;
                    }
                    message_add(full_message, 0xb6);
                    break;
                case 28:
                    message_add(full_message, 0xba);
                    object_free(object_exchange(used_hand, object_make(0x61)));
                    game.story[STRENGTH] += 20;
                    inventory_redraw(-3);
                    break;
                case 29:
                    if (player.ailments & 4) {
                        player.ailments &= ~4;
                        message_add(full_message, 0xb3);
                        inventory_redraw(-3);
                        game.creatures[0].delay -= 2;
                    } else
                        message_add(full_message, 0xb4);
                    break;
                case 30:
                case 31:
                    message_add(full_message, 0xb9);
                    if (object_use_charge(object))
                        object_free(object_exchange(used_hand, -1));
                    game.story[PROTECTION] += 10;
                    inventory_redraw(-3);
                    break;
                case 32:
                    message_add(full_message, 0xbb);
                    if (object_use_charge(object))
                        object_free(object_exchange(used_hand, -1));
                    game.story[VITALITY] += 40;
                    inventory_redraw(-3);
                    break;
                case 33:
                    message_wait(0x3c, 0);
                    break;
                }
            pointer_moved(0, -1);
        }
    } else {
        pointer_hide_below();
        hand_set(hand, 2);
        player_strike(1, -1, 0, hand);
        pointer_show_below();
    }
}

/* CODE.2 0050:d314 */
void hand_use(int button)
{
    int hand = button;

    hand &= 1;
    if (!hand_get(hand))
        if (button > 1)
            hand_use_far(hand);
        else
            hand_use_near(hand);
}
