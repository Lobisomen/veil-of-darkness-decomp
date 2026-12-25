/* options: -mm -O -Z -zCGAME_TEXT */
/* The player and the creatures. */
#include <dos.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"
#include "game.h"

char name_text[30]; /* 85d2 */
u8 step_wait; /* 85f0 */
char step_list[8][2]; /* 85f1 */
u32 pause_from; /* 8601 */
u8 way_blocked; /* 8605 */
u8 arrow_ways[11]; /* 8606 */
creature_t *last_creature; /* 8611 */
creature_t *creature_met; /* 8613 */
u8 time_advances; /* 8615 */

u8 unused_four[4] = { 0, 8, 0, 16 };
/* For the creatures from number 0x46 on. */
u8 death_sounds[15] = {
    6, 0, 0, 41, 47, 40, 45, 46, 41, 0, 42, 51, 6, 0, 47
};
u8 weapons_needed[15] = {
    0xff, 0, 0, 7, 72, 73, 0, 79, 7, 0xff, 8, 0xff, 0, 64, 72
};
u8 poses_of_104[5] = { 0, 0, 1, 2, 1 };
u8 throw_speeds[8] = { 16, 16, 16, 24, 24, 16, 16, 16 };

/* CODE.2 0050:4378 */
void steps_load(void)
{
    data_read(step_list, 0x10);
    data_read(arrow_ways, 11);
}

/* CODE.2 0050:4397 */
int creature_is(creature_t *creature, int kind)
{
    if (creature && creature->kind == kind)
        return 1;
    return 0;
}

/* CODE.2 0050:43b6 */
int creature_is_dead(creature_t *creature)
{
    if (creature_is(creature, 2) && creature->health == 0)
        return 1;
    return 0;
}

/* CODE.2 0050:43dc */
int creature_is_fixed(creature_t *creature)
{
    if (creature_is(creature, 2) && creature->stride >= 100)
        return 1;
    return 0;
}

/* CODE.2 0050:4402 */
void creatures_time_add(u32 by)
{
    creature_t *creature = game.creatures;
    int i;

    for (i = 0; i < game.creature_count; i++, creature++)
        creature->time += by;
}

/* CODE.2 0050:442b */
void time_stop(void)
{
    pause_from = ticks_now();
    time_advances = 0;
}

/* CODE.2 0050:443d */
void time_run(void)
{
    time_advances = 1;
}

/* CODE.2 0050:4443 */
void time_skip(void)
{
    if (!time_advances)
        creatures_time_add(ticks_now() - pause_from);
}

/* CODE.2 0050:4460 */
void player_health_change(int by, int poisoned, int diseased, int aged, int weakened)
{
    if (by <= 0 && player.health == 0)
        return;
    if (by < 0 && -by > player.health)
        by = -player.health;
    player.health += by;
    if (player.health > player.health_most) {
        by -= player.health - player.health_most;
        player.health = player.health_most;
    }
    inventory_redraw(-3);
    if (poisoned && !(player.ailments & 1)) {
        player.ailments |= 1;
        inventory_redraw(-3);
        message_add(full_message, 0x67);
        ticks_wait(0x12, 0);
    }
    if (diseased && !(player.ailments & 2)) {
        player.ailments |= 2;
        game.disease = 1;
        inventory_redraw(-3);
        message_add(full_message, 0xb0);
        ticks_wait(0x12, 0);
    }
    if (aged && !(player.ailments & 4)) {
        game.creatures[0].delay += 2;
        player.ailments |= 4;
        inventory_redraw(-3);
        message_add(full_message, 0xb1);
        ticks_wait(0x12, 0);
    }
    if (weakened && !(player.ailments & 8)) {
        player.ailments |= 8;
        inventory_redraw(-3);
        message_add(full_message, 0xb2);
        ticks_wait(0x12, 0);
    }
}

/* CODE.2 0050:45a6 */
void creature_remove(creature_t *creature)
{
    if (creature) {
        creature->kind = 0;
        creature->flags = 0;
    }
}

/* CODE.2 0050:45bc */
creature_t *creature_find(int id)
{
    creature_t *creature;
    int i;

    for (i = 1, creature = &game.creatures[1]; i < game.creature_count; i++, creature++)
        if (creature->id == id)
            return creature;
    return 0;
}

/* CODE.2 0050:45ea */
void creature_wake(creature_t *creature)
{
    if (!person_flag(creature->id, 0x20)) {
        game.people[creature->id].row = creature->pose + 2;
        game.people[creature->id].flags &= ~8;
        game.people[creature->id].flags |= 2;
    }
    creature->time = ticks_now();
    creature->pose = person_poses(creature->id) - 1;
    creature->damage_shown = 0;
    creature->delay = 12;
}

/* CODE.2 0050:4663 */
char *creature_name(creature_t *creature)
{
    if (creature == game.creatures)
        strcpy(name_text, "game player");
    else if (creature->id < 70 || creature->id == 0xff)
        strcpy(name_text, "npc");
    else
        strcpy(name_text, text_get(creature->id + 0x4c));
    return name_text;
}

/* CODE.2 0050:46bf */
int creature_hurt(creature_t *creature, int by, int poisoned, int diseased, int aged, int weakened, int loud)
{
    register int id;
    register int unused;        /* the original keeps DI for a variable that no code uses */

    if (creature) {
        if (creature->id == 0x47)
            by = 0;
        if (creature == game.creatures) {
            if (by == 0)
                by = 1;
            if (loud)
                sound_play(7);
            player_health_change(-by, poisoned, diseased, aged, weakened);
            game.creatures[0].damage_time = 6;
            game.creatures[0].damage_shown = by > 99 ? 99 : by;
        } else if (creature_is(creature, 2) && !creature_is_fixed(creature) && !creature_is_dead(creature)) {
            id = creature->id;
            creature->damage_time = 3;
            creature->damage_shown = by > 99 ? 99 : by;
            creature->time = ticks_now();
            creature->health -= by;
            if (creature->health <= 0) {
                if (creature->id == 0x46)
                    game.story[PROPHECY_HOUND] = 2;
                if (creature->id >= 0x46)
                    sound_play(death_sounds[creature->id - 0x46]);
                creature_drops(creature);
                creature->health = 0;
                creature_wake(creature);
                return id;
            }
        }
    }
    return 0;
}

/* CODE.2 0050:47e4 */
int creature_is_passable(creature_t *creature)
{
    return creature_is_dead(creature);
}

/* CODE.2 0050:47f1 */
int creature_move(register creature_t *creature, int rows, int columns, int how)
{
    int row;
    int column;
    int is_player;
    int found;
    int old_room;
    creature_t *met;
    register int result;

    met = 0;
    old_room = game.room;
    if (how == 0)
        last_creature = 0;
    creature_met = 0;
    row = creature->row;
    column = creature->column;
    near_creatures_add(creature);
    if (is_player = creature == game.creatures) {
        met = 0;
        found = near_look(creature);
        if (found)
            met = creature_met;
    }
    creature->row += rows;
    creature->column += columns;
    if (room_file_header) {
        if (creature->row < 0)
            creature->row = 0;
        if (creature->column < 0)
            creature->column = 0;
        if (creature->row + 0x20 > room_file_header->rows)
            creature->row = room_file_header->rows - 0x20;
        if (creature->column + 0x20 > room_file_header->columns)
            creature->column = room_file_header->columns - 0x20;
    }
    result = creature_step(creature, row, column);
    if (is_player && result) {
        if (result == 2)
            return 1;
        if (rows < 0)
            rows = -1;
        else if (rows > 0)
            rows = 1;
        if (columns < 0)
            columns = -1;
        else if (columns > 0)
            columns = 1;
        creature->row += rows;
        creature->column += columns;
        creature_step(creature, row, column);
    }
    if (game.room != old_room)
        return 1;
    if (near_look(creature)) {
        if (is_player && creature_is_passable(creature_met)) {
            if (met != creature_met) {
                last_creature = creature;
                result = creature_move(creature_met, rows, columns, how + 1);
            } else
                result = 1;
        } else if (met)
            result = 1;
        else
            result = 0;
        if (!result) {
            creature->row = row;
            creature->column = column;
        }
    }
    return creature->row != row || creature->column != column ? 1 : 0;
}

/* CODE.2 0050:49ae */
void after_damage(creature_t *unused)
{
}

/* CODE.2 0050:49b3 */
void creature_message(int text, int color)
{
    if (text == 0x12 || !game.story[BATTLE_TEXT_OFF])
        message_add(text_get(text), color);
}

/* CODE.2 0050:49d9 */
int damage_find(creature_t *creature, int hit, int twice, int unused)
{
    int damage;

    if (hit <= 0)
        return 0;
    damage = hit;
    if (twice)
        damage <<= 1;
    damage -= person_armor(creature->id);
    if (game.story[STRENGTH])
        damage <<= 1;
    if (player.ailments & 4)
        damage = damage * 4 / 10;
    if (player.ailments & 8)
        damage = damage * 7 / 10;
    if (damage < 0)
        damage = 0;
    return damage;
}

/* CODE.2 0050:4a44 */
void creature_name_message(creature_t *creature)
{
    message_add(text_get(0x68), creature_name(creature));
}

/* CODE.2 0050:4a64 */
void near pascal player_look_to(int way, int turn, int forget)
{
    int size;

    if (!creature_met) {
        way = way + turn & 7;
        size = 8;
        if (way & 1)
            size = size / 2;
        game.creatures[0].row += step_list[way][0] * size;
        game.creatures[0].column += step_list[way][1] * 8;
        near_look(game.creatures);
        if (creature_met) {
            if (creature_is(creature_met, 2) && !creature_is_dead(creature_met) && !creature_is_fixed(creature_met)) {
                game.creatures[0].direction = way;
                game.creatures[0].pose = game.creatures[0].pose / 8 * 8 + game.creatures[0].direction;
            } else if (forget)
                creature_met = 0;
        }
        game.creatures[0].row -= step_list[way][0] * size;
        game.creatures[0].column -= step_list[way][1] * 8;
    }
}

/* CODE.2 0050:4b46 */
void near player_look_around(void)
{
    creature_met = 0;
    near_creatures_add(game.creatures);
    player_look_to(game.creatures[0].direction, 0, 1);
    player_look_to(game.creatures[0].direction, 1, 1);
    player_look_to(game.creatures[0].direction, 7, 1);
    player_look_to(game.creatures[0].direction, 2, 1);
    player_look_to(game.creatures[0].direction, 6, 1);
    player_look_to(game.creatures[0].direction, 3, 1);
    player_look_to(game.creatures[0].direction, 5, 1);
    player_look_to(game.creatures[0].direction, 4, 1);
    player_look_to(game.creatures[0].direction, 0, 0);
}

/* CODE.2 0050:4be8 */
int weapon_works(int object, creature_t *creature)
{
    int kind;
    int id = creature->id;
    int needed;

    if (id < 70 || id == 0xff)
        return 1;
    needed = weapons_needed[id - 0x46];
    if (needed != 0xff) {
        kind = object_kind(object);
        if ((id == 0x54 || id == 0x4a) && (needed == kind || kind - 1 == needed))
            return 1;
        if (needed == 0 || needed == kind)
            return 1;
    }
    message_add(text_get(0xad), object, creature_name(creature));
    return 0;
}

/* CODE.2 0050:4c6b */
void player_strike(int loud, int object, int which, int step)
{
    int behind;
    register int hit;
    register int damage;

    game.creatures[0].pose = (step << 3) + game.creatures[0].direction;
    if (game.creatures[0].picture == first_numbers.player_pictures + 0x4b)
        game.creatures[0].picture++;
    game.creatures[0].id = 2;
    if (!loud)
        return;
    player_look_around();
    if (creature_is(creature_met, 2) && !creature_is_dead(creature_met)) {
        if (creature_is_fixed(creature_met)) {
            if (creature_met->id == 0x3b)
                message_add(text_get(0xea), object);
            else
                creature_message(0x12, 0);
            return;
        }
        hit = rand() % 20;
        hit += game.story[COMBAT] << 1;
        hit++;
        if (behind = game.creatures[0].direction >> 1 == creature_met->direction)
            hit += 4;
        if (player.ailments & 4)
            hit -= 4;
        if (hit <= 0)
            hit = 1;
        if (!weapon_works(object, creature_met))
            return;
        if (hit >= 10) {
            damage = damage_find(creature_met, object_throw_dice(object, which), behind, object);
            after_damage(creature_met);
            if (loud)
                sound_play(0x2b);
            if (!game.story[BATTLE_TEXT_OFF])
                message_add(text_get(0x11), hit, damage);
            if (damage) {
                damage = creature_hurt(creature_met, damage, 0, 0, 0, 0, 0);
                if (damage)
                    creature_name_message(creature_met);
            }
        } else
            creature_message(0x10, hit);
    } else
        creature_message(15, 0);
}

/* CODE.2 0050:4e0a */
void player_suffer(void)
{
    hands_tick();
    if (player.ailments & 1 && rand() % 40 == 0)
        creature_hurt(&game.creatures[0], rand() % 2 + 1, 0, 0, 0, 0, 0);
}

/* CODE.2 0050:4e46 */
void damage_time_step(creature_t *creature)
{
    if (creature->damage_time)
        if (--creature->damage_time == 0) {
            creature->damage_time = 0;
            creature->damage_shown = 0;
        }
}

/* CODE.2 0050:4e68 */
int player_walk(int way, int size)
{
    way &= 7;
    if (way & 1)
        size = size / 2;
    if (creature_move(game.creatures, step_list[way][0] * size, step_list[way][1] * 8, 0)) {
        game.creatures[0].direction = game.creatures[0].pose = way;
        game.creatures[0].phase = (game.creatures[0].phase + 1) % 6;
        game.creatures[0].pose += game.creatures[0].phase << 3;
        return 1;
    }
    if (creature_is(creature_met, 3) || creature_is(creature_met, 2) && !creature_is_dead(creature_met) && !creature_is_fixed(creature_met)) {
        game.creatures[0].direction = game.creatures[0].pose = way;
        return 1;
    }
    return 0;
}

/* CODE.2 0050:4f2e */
void player_move(creature_t *creature)
{
    u8 size;                    /* the original stores size and step and never reads them */
    register int way;
    register int step;

    player_suffer();
    size = 4;
    step = game.creatures[0].pose;
    if (game.room == 0x70 && !game.story[MOVIE_13_SHOWN]) {
        if (game.creatures[0].row >= 0x46) {
            movie_play(0, draw_page ^ 3, draw_page, 0x7fff, 0x7fff, 13);
            game.story[MOVIE_13_SHOWN] = 1;
        } else
            key_for_player = 0x14f;
    }
    if (game.creatures[0].picture != first_numbers.player_pictures + 0x4b) {
        if (game.creatures[0].id == 0) {
            game.creatures[0].pose = game.creatures[0].direction + 8;
            game.creatures[0].phase = 1;
            game.creatures[0].picture = first_numbers.player_pictures + 0x4b;
        } else
            game.creatures[0].id--;
    } else if (key_for_player) {
        way = key_for_player;
        switch (way) {
        case 0x147:
        case 0x148:
        case 0x149:
        case 0x14b:
        case 0x14d:
        case 0x14f:
        case 0x150:
        case 0x151:
            if (game.room == 0xb0 && game.creatures[0].column >= 0x40 && game.creatures[0].row >= 0x40 && object_kind(object_in_slot(0x1b)) != 0x1d) {
                movie_play(0, draw_page ^ 3, draw_page, 0x7fff, 0x7fff, 0x11);
                game_lost();
            }
            size = 8;
            way = arrow_ways[way - 0x147];
            game.creatures[0].direction = game.creatures[0].pose = way;
            if (player_walk(way, game.creatures[0].stride))
                break;
            if (player_walk(way + 1, game.creatures[0].stride))
                break;
            if (player_walk(way + 7, game.creatures[0].stride))
                break;
            if (!game.inside && (way_blocked || creature_met)) {
                if (player_walk(way + 2, game.creatures[0].stride))
                    break;
                if (!player_walk(way + 6, game.creatures[0].stride))
                    break;
            }
        }
    } else if (game.creatures[0].pose < 8 || game.creatures[0].pose > 15) {
        if (++step_wait == 8) {
            step_wait = 0;
            game.creatures[0].pose = game.creatures[0].direction + 8;
            game.creatures[0].phase = 1;
        }
    }
    damage_time_step(game.creatures);
}

/* CODE.2 0050:5116 */
void scene_ashes(void)
{
    creature_t *creature = creature_find(0x18);

    split_slide_to(split_most);
    game.story[CURSED_MAN] = 1;
    message_wait(0x18, creature);
    creature_remove(creature);
    game.story[CURSED_MAN] = 2;
    room_draw_all();
    room_draw(2, 0);
    movie_play_in_room(0, draw_page ^ 3, draw_page, 0, 0x1a0, 0x10);
    object_drop(object_make(0x30), game.room, 0x4c, 0x1be);
    room_draw_all();
    room_draw(1, 0);
}

/* CODE.2 0050:51b4 */
int creature_hit(creature_t *creature, creature_t *unused, int twice, int unused_2)
{
    int hit;

    hit = person_throw(creature->id);
    if (twice)
        hit = hit * 2;
    if (hit < 0)
        hit = 0;
    if (hit) {
        hit = hit / (game.story[COMBAT] + 1);
        if (game.story[PROTECTION] && person_flag(creature->id, 0x1000))
            hit = hit / 2;
        if (hit < 0)
            hit = 1;
    }
    return hit;
}

/* CODE.2 0050:5224 */
void creature_strike(register creature_t *creature, creature_t *victim)
{
    int thrown;
    int behind;
    int hit;
    register int sum;

    thrown = rand() % 20 + 1;
    sum = person_attack(creature->id);
    sum += thrown;
    if (behind = creature->direction == victim->direction >> 1)
        sum += 4;
    if (sum <= 0)
        sum = 1;
    if (game.story[PROTECTION] && person_flag(creature->id, 0x1000))
        sum -= 4;
    if (creature->id == 0x47)
        sum = 20;
    if (sum >= 10) {
        hit = creature_hit(creature, victim, behind, thrown == 20);
        if (!game.story[BATTLE_TEXT_OFF])
            message_add(text_get(0x19), sum, hit);
        if (hit) {
            creature_hurt(victim, hit, person_poisons(creature->id), person_infects(creature->id), person_ages(creature->id),
                person_weakens(creature->id), 1);
            if (player.health <= 0) {
                if (creature->id == 0x47) {
                    movie_play(1, draw_page ^ 3, draw_page, 0x7fff, 0x7fff, 0x12);
                    game_lost();
                } else if (creature->id == 0x46) {
                    movie_play(1, draw_page ^ 3, draw_page, 0x7fff, 0x7fff, 0x1e);
                    game_lost();
                }
            }
        }
    } else if (!game.story[BATTLE_TEXT_OFF])
        message_add(text_get(0x1a), sum);
}

/* CODE.2 0050:53ab */
int player_side(creature_t *creature)
{
    char left;
    char above;
    int rows;
    int columns;                /* the original stores it and never reads it */
    creature_t *victim = game.creatures;
    int slope;

    left = victim->column < creature->column;
    rows = victim->row - creature->row;
    above = rows < 0;
    rows = abs(rows);
    columns = abs(victim->column - creature->column);
    slope = victim->column - creature->column;
    slope <<= 4;
    if (slope)
        slope = (victim->row - creature->row << 4) / slope;
    if (slope == 0) {
        if (left) {
            if (!above)
                return 2;
            return 3;
        }
        if (!above)
            return 1;
        return 0;
    }
    if (slope > 0) {
        if (left)
            return 3;
        return 1;
    }
    if (left)
        return 2;
    return 0;
}

/* CODE.2 0050:545f */
void creature_stand(creature_t *creature, int how)
{
    creature->flags &= ~0x80;
    if (how == 3)
        creature->pose = 0;
    else
        creature->pose = creature->direction + 4;
    creature->direction = 4;
    creature->counter = rand() % 5 + 10;
    creature->phase = 0;
}

/* CODE.2 0050:549a */
void person_move(register creature_t *creature)
{
    int last;
    int way;
    register int count;

    count = person_poses(creature->id);
    if (creature_is_fixed(creature)) {
        way = creature->pose;
        switch (creature->stride - 100) {
        case 0:
            creature->pose = creature->direction;
            break;
        case 1:
            creature->pose = rand() % 3;
            break;
        case 2:
            creature->pose ^= 1;
            break;
        case 3:
            creature->pose = rand() % 2;
            break;
        case 4:
            creature->pose = poses_of_104[creature->counter];
            if (creature->counter == 0) {
                creature->counter = 5;
                creature->time += (rand() % 25 + 10) * creature->delay;
            }
            creature->counter--;
            break;
        case 5:
            creature->pose = rand() % 4;
            break;
        case 6:
            if (creature->id == 0x14 && creature->pose == 0)
                sound_play(0x19);
            if (creature->counter == 0) {
                creature->counter = rand() % 10 + 10;
                creature->pose = 0;
            } else if (creature->counter > 1)
                creature->pose ^= 1;
            else
                creature->pose = 2;
            creature->counter--;
            break;
        case 7:
            if (creature->counter == 0) {
                creature->counter = rand() % 10 + 10;
                creature->pose = rand() % 2 << 1;
            } else if (creature->counter == 1)
                creature->pose = 1;
            creature->counter--;
            break;
        case 8:
            if (creature->counter == 0)
                creature->counter = 8;
            else if (creature->counter == 1) {
                creature->pose = 0;
                creature->time += (rand() % 20 + 10) * creature->delay;
            } else if (creature->counter == 7)
                creature->pose = 1;
            else
                creature->pose ^= 3;
            creature->counter--;
            break;
        case 9:
            creature->pose = creature->counter;
            if (creature->pose == 3)
                creature->pose = 1;
            creature->counter = creature->counter + 1 & 3;
            break;
        case 10:
            creature->pose = creature->counter;
            if (creature->counter < 2)
                creature->counter++;
            else
                creature->delay = 0xff;
            break;
        case 11:
            if (creature->pose == 8)
                creature->delay = 0xff;
            else if (creature->pose > 1)
                creature->pose++;
            else
                creature->pose ^= 1;
            break;
        case 12:
            creature->pose++;
            if (creature->pose == 3)
                creature->pose = 0;
            break;
        case 13:
            if (creature->pose == 0) {
                if (game.story[SOULS_FREE]) {
                    creature->pose++;
                    creature->delay = 8;
                }
            } else if (creature->pose == 4)
                creature_remove(creature);
            else
                creature->pose++;
            break;
        case 14:
            if (creature->pose <= 1) {
                if (game.story[NATALIA] >= 3)
                    creature->pose = 2;
                else
                    creature->pose ^= 1;
            } else if (creature->pose == 5)
                creature_remove(creature);
            else
                creature->pose++;
            break;
        case 15:
            if (creature->pose < 4)
                creature->pose++;
            else if (creature->pose == 4)
                creature->pose = 3;
            break;
        case 16:
            if (creature->pose == 8)
                creature->pose = 0;
            else if (creature->pose >= 3)
                creature->pose++;
            else
                creature->pose ^= 1;
            break;
        }
    } else if (creature->health == 0) {
        last = count + 1;
        if (count == 3)
            last++;
        if (creature->pose == last && !person_flag(creature->id, 0x10))
            creature_remove(creature);
        else if (creature->pose < last)
            creature->pose++;
        else
            creature->delay = 0xff;
    } else {
        if (creature->id == 0x47 && game.story[KAIRN] != 1) {
            creature->direction = player_side(creature);
            creature->pose = creature->direction + 4;
            if (game.story[KAIRN] == 2 && object_kind(object_in_slot(0x1b)) != 14) {
                game.story[PROPHECY_CLAW] = 0;
                game.story[KAIRN] = 1;
            }
            return;
        }
        if (creature->id == 0x4f) {
            if (!game.story[STATUES_ALIVE]) {
                creature->pose = creature->direction;
                return;
            }
            if (game.story[KAIRN_LOSSES] >= 3 && game.room == 0x91) {
                creature_hurt(creature, 30000, 0, 0, 0, 0, 0);
                return;
            }
        }
        if (creature->counter == 0) {
            creature->direction = player_side(creature);
            creature->counter = 1;
        }
        if (creature->direction < 4) {
            way = (creature->direction << 1) + 1;
            if (creature_move(creature, step_list[way][0] * creature->stride / 2, step_list[way][1] * creature->stride, 0)) {
                if (count == 3)
                    creature->pose = creature->phase = (creature->phase + 1) % 3;
                else {
                    creature->phase = creature->phase + 1 & 1;
                    creature->pose = creature->direction + (creature->phase << 2);
                    if (count == 16)
                        creature->pose += 4;
                }
            } else if (creature_met == game.creatures) {
                if (creature->flags & 0x80) {
                    if (count == 3 || creature->pose >= count - 4)
                        creature_stand(creature, count);
                    else if (creature->id == 0x47 && object_kind(object_in_slot(0x1b)) == 14) {
                        message_wait(0x47, creature_find(0x47));
                        game.story[KAIRN] = 2;
                        game.story[PROPHECY_CLAW] = 2;
                        creature->pose = creature->direction + 4;
                    } else {
                        creature->pose = creature->direction + count - 4;
                        creature_strike(creature, creature_met);
                    }
                } else {
                    creature->phase = 0;
                    creature->flags |= 0x80;
                    if (count == 3) {
                        creature->pose = 3;
                        creature_strike(creature, creature_met);
                    } else
                        creature->pose = creature->direction = player_side(creature);
                }
            } else if (creature->flags & 0x80)
                creature_stand(creature, count);
            else {
                creature->direction = rand() % 4;
                creature->counter = rand() % 5;
            }
        }
        creature->counter--;
        if (count > 3 && creature->pose >= count)
            creature->pose %= count;
    }
    damage_time_step(creature);
}

/* CODE.2 0050:597e */
int weapon_hit(creature_t *creature, int object, int damage, int spare)
{
    register int kind;

    kind = object_kind(object);
    if (kind == 12 && (creature->id == 0x51 || creature->id == 0x47)) {
        if (creature->id == 0x47) {
            game.story[KAIRN_HIT_BY] = 1;
            game.story[PROPHECY_ATTACK] = 2;
            message_wait(0x47, creature_find(0x47));
        } else
            damage = 10000;
        object_free(object);
        object = object_make(11);
    }
    creature_hurt(creature, damage, 0, 0, 0, 0, 0);
    return object;
}

/* CODE.2 0050:59fd */
void near pascal creature_step_back(creature_t *creature)
{
    int way = creature->direction;

    way += 4;
    way &= 7;
    creature->row += step_list[way][0] << 2;
    creature->column += step_list[way][1] << 2;
}

/* CODE.2 0050:5a39 */
void near pascal object_throw_down(int way, int object, int row, int column)
{
    switch (way) {
    case 1:
        row += 4;
        break;
    case 0:
    case 2:
        row += 22;
        break;
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
        row += 11;
        break;
    }
    object_put(object, row, column, 0);
}

/* CODE.2 0050:5a85 */
void thrown_end(creature_t *creature, int object)
{
    int tries;
    int row;
    int column;
    u8 tile;

    if (object_kind(object) == 0x26 && creature->row < 0x5c && creature->column > 0x7a && game.room == 2) {
        object_free(object);
        creature_remove(creature);
        scene_ashes();
        return;
    }
    creature_step_back(creature);
    if (game.inside) {
        for (tries = 0;; tries++) {
            row = creature->row;
            column = creature->column;
            creature_map_point(creature, &row, &column);
            tile = map_get(row, column);
            if (tile >= 0x1b && tile <= 0x1e)
                break;
            creature_step_back(creature);
            if (creature->direction == 1)
                break;
            if (tries == 10) {
                object_free(object);
                creature_remove(creature);
                return;
            }
        }
    } else {
        creature_step_back(creature);
        creature_step_back(creature);
        if (creature->direction <= 2 || creature->direction >= 6)
            creature_step_back(creature);
    }
    if (creature->health & 4)
        object_throw_down(creature->direction, object, creature->row, creature->column);
    else
        object_free(object);
    creature_remove(creature);
}

/* CODE.2 0050:5b68 */
void thrown_move(creature_t *creature)
{
    register int size;

    size = creature->stride;
    if (creature->direction & 1)
        size >>= 1;
    if (creature->counter < 0x80) {
        if (--creature->counter == 0)
            thrown_end(creature, creature->phase);
        else if (!creature_move(creature, step_list[creature->direction][0] * size, step_list[creature->direction][1] * 8, 0)) {
            if (creature_met)
                creature->phase = weapon_hit(creature_met, creature->phase, creature->id, creature->health & 4);
            thrown_end(creature, creature->phase);
        }
    } else
        creature->counter -= 0x80;
}

/* CODE.2 0050:5c08 */
int object_throw(int object, register creature_t *creature)
{
    int row;
    int column;
    int turn;
    int weight;
    int picture;
    int speed;
    int range;
    int count;
    int n;
    int is_player;
    register int way;

    is_player = creature == game.creatures;
    if (creature == game.creatures || creature_is(creature, 2)) {
        weight = object_weight(object);
        if (weight > 100)
            weight = 100;
        range = (100 - weight) / 5 + 5;
        weight = 8;
        if (is_player)
            turn = creature->direction;
        else
            turn = (creature->direction << 1) + 1;
        speed = turn;
        way = turn;
        picture = throw_speeds[way];
        row = step_list[way][0] * picture + creature->row + 4;
        column = step_list[way][1] * picture + creature->column + 8;
        if (creature->direction == 7 || creature->direction == 1)
            row += 8;
        if (creature->direction == 5)
            row -= 8;
        object_missile(object, &speed, &picture, &count);
        creature_met = 0;
        near_creatures_add(game.creatures);
        player_look_to(turn, 0, 0);
        if (creature_met && creature_met != game.creatures) {
            object = weapon_hit(creature_met, object, count, 1);
            object_put(object, game.creatures[0].row + 0x16, game.creatures[0].column + 12, 0);
            return 1;
        }
    }
    n = creature_new(row, column, way, speed, picture, 8, 1, count, 3);
    if (n > 0) {
        game.creatures[n].phase = object;
        game.creatures[n].counter = range + 0x80;
        game.creatures[n].health |= 1;
        if (is_player)
            game.creatures[n].health |= 4;
        return 1;
    }
    return 0;
}

/* CODE.2 0050:5dd4 */
void nothing_5dd4(void)
{
}

/* CODE.2 0050:5dd5 */
void nothing_5dd5(int unused)
{
}
