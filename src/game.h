/* The game itself: variables and functions of the segments 0050 and 0dd5. The names are new, the original has none. */
typedef struct { u8 kind; int inside; int next; int row, column; } object_t;
typedef struct { u8 looks, name, weight, uses; u8 values[2], dice[2]; u8 speed, start; u8 picture; u8 class_flags; u8 weight_flags; u8 group_flags; u8 scene; } kind_t;
typedef struct { u16 flags; u32 time; int row, column; int picture; int health; u8 kind, damage_shown, damage_time, pose, stride, delay, direction, id, counter, phase; } creature_t;
/* pose: number of the picture. damage_time: how long damage_shown stays. counter: of the movement or the rest; for a thrown object how far it still goes.
   stride: points in a step; from 100 on the creature stays in its place and the rest is the number of its movement. delay: ticks between two moves.
   phase: of the walk; for a thrown object (kind 3) its number. */
typedef struct { u8 script, looks, health, health_dice, armor, attack, row, column, poses, damage_dice; u8 unknown_0a, delay, unknown_0c[2]; int flags; } person_t;
typedef struct { drawn_t places[20]; int row, column; u8 count; } drawn_room_t;
typedef struct { u16 kind; int number, id, row, column; } part_t;
typedef struct { int row, column, number, id; u16 first, second; } element_t;
typedef struct { int row, column, number; } number_t;
typedef struct { u8 *at, *from, *to; char way; } visit_t;
typedef struct { u8 row, column, tile; } change_t;
typedef struct { u16 upright : 2, at : 6; } order_t;
typedef struct { int first; int second; int third; } entry_t;
typedef struct { u16 edge; u8 upright; } wall_t;
typedef struct { u8 row, column, right, left; } collision_t;
typedef struct { char *text; int row, column, height, width; } answer_t;
typedef struct { u8 kind, number; int at; } talk_entry_t;
typedef struct { char text[0x1770]; int count, used; talk_entry_t entries[1]; } talk_data_t;
typedef struct { int row, column, width, height; } zoom_t;
typedef struct { int first, count; } kept_t;
typedef struct { int row; char *memory; } strip_t;
typedef struct { u8 above, n; char row, column; } carry_t;
typedef struct { int value, end, step, at; } movie_value_t;
typedef struct { int row, column; } place_t;
typedef struct { int row, column, height, width, key; } button_t;
typedef struct { int row, column, right, left; u8 which, door, condition; } near_t;
typedef struct { int row, column, room, door; } exit_t;
typedef struct { u8 pictures; place_t doors[10]; exit_t exits[5]; } inside_t;
typedef struct { int mark; u8 kind; int size; } room_mark_t;    /* the first five bytes of a head_t */
typedef struct { u8 id; int row, column; } thing_t;
typedef struct { u8 count, ids[9]; } id_list_t;
typedef struct { u8 unknown_00; int starts[10]; int rows, columns, count; place_t doors[10]; part_t parts[1]; } room_head_t;

/* What a saved game keeps, first part: 5009h bytes, written and read in one piece */
typedef struct {
    int things_done;
    u32 panel_bits;
    u8 split_now, split_before;
    int hand_object;
    u8 hands[2], unknown_0c;
    int people_count;
    person_t people[130];
    u32 hours;
    u8 story[0x9e];             /* flags; conversations use them by number */
    u8 rooms_seen[0x100];
    u8 slot_now, inside, room;
    u8 map[64][64], map_flags[64][64], map_seen[5][0x200];
    u8 creature_count, map_rows, map_columns;
    creature_t creatures[50];
    kept_t rooms_kept[200];
    int creatures_kept_count;
    creature_t creatures_kept[200];
    int room_objects[200];
    u32 saved_time;
    int wall_pictures, edge_pictures, door_pictures, ornament_pictures, unused_pictures;
    int disease;
} game_t;
/* The flags of the story that the program uses by name. The conversations use these and more by number: docs/story.md lists all. */
#define PROPHECY_BIRD      0x00       /* lines of the prophecy, 0 to 16h: 0 = open, 1 = come true, 2 = come true since the player last looked */
#define PROPHECY_DAMNED    0x01
#define PROPHECY_DENIAL    0x02
#define PROPHECY_TOOL      0x03
#define PROPHECY_SERVANT   0x05
#define PROPHECY_HOUND     0x0a
#define PROPHECY_CLAW      0x0f
#define PROPHECY_ATTACK    0x10
#define PROPHECY_LIGHT     0x11
#define PROPHECY_REST      0x14
#define NAME_KNOWN         0x17       /* the player's name is known, the inventory shows it */
#define PROPHECY_KNOWN     0x18       /* the player has the prophecy */
#define MAP_KNOWN          0x19       /* the player may travel by the map */
#define CURSED_MAN         0x1a       /* 1 = his curse ends, 2 = he is ashes, 3 = alive again, 4 = told where the plane is */
#define TAVERN_NEWS        0x1e       /* how far the talk in the tavern is; 5 = the murder, 6 = Matthias is back */
#define RIBBON_GIVEN       0x22
#define ANDREI_KNOWN       0x29       /* Christiana told about Andrei */
#define CUP                0x2d       /* 1 = the priest has it and has raised the cursed man, 2 = bought back */
#define NATALIA            0x33       /* 1 = she drank the potion, 2 = she is healed, 3 = her father's spirit gave its key */
#define BRIMSTONE_SMELL    0x37       /* people send the player away */
#define SOULS_FREE         0x4e       /* the seven lost souls are at peace */
#define BLINDNESS          0x51       /* time left */
#define KREGORH_HANGED     0x57       /* and Ambrose cleared */
#define MUSICIAN_KILLED    0x58
#define WEREWOLF_SHOWN     0x5a       /* Sylva has changed */
#define PROTECTION         0x5b       /* against the undead: time left */
#define STRENGTH           0x5c       /* time left */
#define COMBAT             0x5d       /* 0 = full, 1 = simplified, 2 = easy, FFh = not chosen yet */
#define PRINT_TO_FILE      0x5e       /* 0 = printer, 1 = file */
#define BATTLE_TEXT_OFF    0x60
#define GAME_OPTIONS       0x61       /* which menu of options: 0 = disk, 1 = game */
#define MAGNIFY            0x62       /* objects on the ground are drawn with their pictures of the inventory */
#define PRINTING           0x63       /* conversations are recorded */
#define VITALITY           0x64       /* time left */
#define MAY_DIG            0x65       /* 1 until the player has dug in room 1 */
#define ROPE_TIED          0x66
#define TRUE_NAME          0x68       /* which of the seven names is the vampire's; 0 = not drawn yet */
#define SERVANT_FREED      0x69
#define WALL_PRIED         0x6a
#define COFFIN             0x6b       /* 1 = nailed shut in time, 2 = too late */
#define KAIRN              0x6c       /* 1 = he attacks, 2 = garlic keeps him away, 3 = he calls the statues */
#define KAIRN_SPEAKS       0x6d       /* counts up to his first words */
#define KAIRN_WAITS        0x6e       /* counts up to the statues, while garlic keeps him away */
#define KAIRN_LOSSES       0x6f       /* 3 = he must flee, 4 = he has fled */
#define KAIRN_HIT_BY       0x70       /* 1 = holy water, 2 = the light */
#define STATUES_ALIVE      0x72
#define DEIRDRE_FOUND      0x75       /* 1 = in her cell, 2 = her father knows */
#define CELL_KEY_GIVEN     0x76
#define MOVIE_13_SHOWN     0x78       /* in room 70h */
#define COUNTDOWN          0x7d       /* to the end of the game, if the question was not answered */
#define DEIRDRE_PLACE      0x7e       /* which of three rooms she is in */

/* Second part of a saved game: 81h bytes */
typedef struct {
    char name[30];
    int health, health_most, ailments;
    int carried[40];
    int here_count;
    u8 here_shown, unknown_77[6];
    u8 hand_pictures[2];
    int weight_most;
} player_t;

/* Numbers of the first picture, song and sound of each kind, read from the file INIT in one piece */
typedef struct {
    int intro_pictures, outside_pictures, wall_pictures, floor_pictures, song_first, rug_pictures, room_pictures, room_pictures_end, panel_row;
    int movie_pictures, movie_scripts, player_pictures, item_pictures, body_pictures, object_pictures, panel_pictures, use_pictures, map_pictures;
    int carried_pictures, scene_pictures, sound_first;
} starts_t;

extern game_t game; /* 1a3e */
extern player_t player; /* 6a47 */
extern starts_t first_numbers; /* 6ae0 */

/* screen and rooms */
extern char *full_message; /* 0196 */
extern u8 split_most; /* 019a */
extern u8 view_rows; /* 6acf */
extern u8 view_edge; /* 6acc */
extern int data_file; /* 6ac8 */
extern int scroll_x; /* 6acd */
extern int scroll_row; /* 6ad0 */
extern int draw_page; /* 6aca */
extern int key_for_player; /* 6b0a */
extern u8 map_tile_number; /* 736a */
extern drawn_room_t old_rooms[2]; /* 7371 */
extern u8 show_parts; /* 7a73 */
extern visit_t far *visit_stack; /* 7a74 */
extern int flood_stack_used; /* 85ce */
extern u8 room_region; /* 7ab4 */
extern int entry_count; /* 7ab5 */
extern entry_t draw_entries[50]; /* 7abd */
extern u8 music_of_room[]; /* 7d2c */
extern u8 map_kept; /* 8d6a */


extern char palette_game[]; /* 019b */
extern u32 world_ticks; /* 6ad6 */
extern collision_t *room_collisions; /* 736b */
extern int *solid_from; /* 74bb */
extern int orders_known; /* 7abb */
extern order_t *orders; /* 736f */
extern int *sort_begin; /* 74bd */
extern room_head_t *room_file_header; /* 736d */
extern near_t doors_near[]; /* 74bf */
extern int near_parts_at; /* 7df9 */
extern int all_near_count; /* 85cc */
extern element_t live_parts[25]; /* 790b */
extern int elements_used; /* 7ab7 */
extern number_t numbers_at[10]; /* 7a37 */
extern int number_count; /* 7be9 */
extern wall_t wall_edges[]; /* 7a78 */
extern change_t room_changes[]; /* 7beb */
extern u8 change_counter; /* 7dfb */
extern u8 tile_corners[0x14]; /* 7d17 */
extern int large_memory; /* 6ade */
extern u8 door_direction; /* 7df8 */
extern inside_t insides[5]; /* 0600 */
extern u8 stairs[][2]; /* 088f */
extern u8 song_bars[]; /* 0871 */
extern place_t creature_steps[]; /* 04ac */
extern void (*creature_acts[])(creature_t *creature); /* 049c */
extern u8 way_blocked; /* 8605 */
extern int kinds_number; /* 7366 */
extern u8 condition_shown; /* 85d0 */
extern u8 door_is_moving; /* 7d2b */
extern u32 frame_number; /* 6ada */
extern u32 frame_ticks; /* 6ad2 */

/* creatures and people */
extern u8 sign_next; /* 6b98 */
extern object_t *all_things; /* 6b9b */
extern u32 pause_from; /* 8601 */
extern u8 time_advances; /* 8615 */

/* pointer */
extern int pointer_at_row; /* 8616 */
extern int pointer_at_column; /* 8618 */
extern u8 pointer_buttons_held; /* 861c */
extern u8 pointer_switched_on; /* 861d */
extern char pointer_up; /* 8620 */
extern char pointer_drag; /* 8621 */
extern char pointer_back[]; /* 8622 */
extern u32 pointer_until; /* 8b24 */
extern int pointer_fenced; /* 8b28 */
extern int pointer_hidden; /* 8b2c */

/* conversations */
extern kind_t *item_kinds; /* 6c9d */
extern int answers_possible; /* 8d68 */
extern answer_t answer_table[]; /* 8b94 */
extern u8 palette_base[0x100]; /* 6c9f */
extern char *known_words; /* 8c81 */
extern talk_data_t far *talk_written; /* 8c87 */
extern char recorded_text[0x32]; /* 8d32 */
extern place_t panel_positions[]; /* 19ed */

/* objects, inventory, messages */
extern u8 arrow_ways[11]; /* 8606 */
extern int answers_file; /* 8bf8 */
extern u8 *noise_now; /* 6b99 */
extern u8 noise_bytes[]; /* 6d9f */
extern u8 colors_moved[0x100]; /* 6b9d */
extern person_t *person_there; /* 8bfc */
extern char life_shape[]; /* 6b61 */
extern char *text_file_name; /* 0c66 */
extern int first_movie_sound; /* 8d74 */
extern int pointer_rows; /* 8b22 */
extern int film_pictures; /* 8dca */
extern int movie_scripts; /* 8dcc */
extern int text_file; /* 8dce */
extern void far *gate_pictures[5]; /* 93a2 */
extern int code_given[5]; /* 93b6 */
extern int code_right[5]; /* 93c0 */

/* engine functions without a prototype in these files */
extern void click_or_key_wait(); /* 122e:25d2 */
extern void music_fade_out(); /* 172f:09d2 */
extern void sample_play(); /* 172f:1f0d */

/* segment 0050 */
extern void near room_rows_find(); /* 0050:1aed */
extern void near drawing_start(void); /* 0050:391d */
extern void room_draw(); /* 0050:3f2e */
extern int controls_read(); /* 0050:666c */
extern void near pascal print_text(char *text); /* 0050:823a */

extern int music_wanted(void); /* 0050:1c9b */

/* segment 0dd5 */
extern void near pascal object_place(int where, int object); /* 0dd5:05be */
extern int object_make(); /* 0dd5:04dd */
extern int dice_throw_packed(); /* 0dd5:0ac5 */
extern void object_drop(); /* 0dd5:13ed */
extern void message_add(); /* 0dd5:17b6 */
extern void panel_draw(); /* 0dd5:1770 */
extern void window_draw(); /* 0dd5:0216 */
extern void near pascal bar_draw(int row, int column, int height, int value, int most, char *look, int kind); /* 0dd5:1a2a */
extern void near pascal hand_draw(int hand); /* 0dd5:1c10 */
extern void hands_tick(); /* 0dd5:1ca7 */
extern void inventory_redraw(); /* 0dd5:2a95 */
extern char *text_get(); /* 0dd5:3940 */
extern creature_t *creature_find(); /* 0050:45bc */
extern creature_t *creature_make(); /* 0050:7a53 */
extern void data_read(); /* 0050:0e35 */
extern int pointer_is_shown(void); /* 0050:619f */
extern void pointer_hide(void); /* 0050:6186 */
extern void drawn_rooms_forget(void); /* 0050:13f9 */
extern int hand_get(); /* 0dd5:1c99 */
extern int map_is_allowed(void); /* 0050:c335 */
extern int split_slide_to(int row); /* 0050:033b */
extern int inventory_add(); /* 0dd5:10e3 */
extern int person_flag(int id, int mask); /* 0050:7caa */
extern void screen_hook_set(void (*hook)(void)); /* 122e:170f */
extern void palette_fade_out(char *palette, int first, int last, int red, int green, int blue); /* 122e:36d0 */
extern int sprite_draw_cut_id(); /* 122e:0f54 */
extern void near pascal room_ground_draw(int height); /* 0050:3d89 */
extern int object_near(); /* 0dd5:14bd */
extern int split_slide_to(int row); /* 0050:033b */
extern void colors_tick(void); /* 0050:0dde */
extern void code_ask(); /* 0dd5:42ac */
extern void door_open(void); /* 0050:3ff2 */
extern void room_redraw(void); /* 0050:435b */
extern daytime_t *daytime_get(void); /* 122e:4d24 */
extern char *int_text(); /* 122e:16ab */
extern char name_text[]; /* 85d2 */
extern u8 weapons_needed[]; /* 09df */
extern void (*draw_function)(); /* 8dc6 */
extern char pointer_work[]; /* 88a2 */
extern u8 pointer_sprite_number; /* 861e */
extern int pointer_sprite_file; /* 861a */
extern u8 pointer_background_saved; /* 861f */
extern u8 pointer_split; /* 8b2b */
extern u8 group_slots[]; /* 0a0c */
extern u8 slot_places[][2]; /* 0a73 */
extern char *object_name(); /* 0dd5:0d14 */
extern char first_folder[]; /* 8c8b */
extern char folder_saves[]; /* 8cdd */
extern char *save_folder; /* 0198 */
extern int script_begin; /* 8c85 */
extern char blank_length; /* 8bfb */
extern int keywords_known; /* 8d64 */
extern char word_file_text[]; /* 8b30 */
extern char *print_places[]; /* 0acc */
extern u8 talk_must_stop; /* 8d67 */
extern int door_progress; /* 7df6 */
extern u8 quit_is_free; /* 8c00 */
extern int talk_window; /* 8cdb */
extern char *cursor_brightness; /* 8b58 */
extern u8 cursor_blink_wait; /* 8b5a */
extern char cursor_blink_direction; /* 8b5b */
extern u8 file_list_top; /* 8d30 */
extern u8 file_list_kind; /* 8d2d */
extern u8 load_from_talk; /* 8d31 */
extern int split_height; /* 8d2e */
extern int printer_file; /* 8bfe */
extern u8 talk_looks; /* 8bfa */
extern creature_t *talk_creature; /* 8c83 */
extern u8 player_is_alone; /* 8d66 */
extern int letter_width(u8 letter, int font); /* 122e:3378 */
extern char *folder_get(void); /* 122e:4f67 */
extern int game_load(); /* 0050:d5a8 */
extern int game_save(); /* 0050:d708 */
extern char _ctype[]; /* 18a4 */
extern u8 count_of_panels; /* 19d8 */
extern char *message_font; /* 0194 */
extern u8 prophecy_sounds[]; /* 0c11 */
extern u8 prophecy_waits[]; /* 0c28 */
extern int used_hand; /* 8d6c */
extern int other_slot; /* 8d70 */
extern int other_object; /* 8d72 */
extern char *save_ending; /* 0d32 */
extern char save_path[]; /* 93cb */
extern int save_free_find(int last); /* 0050:d425 */
extern void save_name_get(int number, char *to); /* 0050:d475 */
extern int save_name_set(int number, char *from); /* 0050:d6b6 */
extern u32 file_size(char *name);
extern void near map_inside_show(void); /* 0050:b91e */
extern void near map_outside_show(void); /* 0050:bf45 */
extern void near prophecy_page(void); /* 0050:c4a8 */
extern int object_throw(); /* 0050:5c08 */
extern void inventory_start(); /* 0dd5:2bf1 */
extern carry_t carry_places[2][0x60]; /* 7066 */
extern creature_t *creature_met; /* 8613 */
extern int thing_names; /* 7064 */
extern u8 slot_to_redraw[0x28]; /* 6b34 */
extern u8 missiles[]; /* 057c */
extern u8 bag_pictures[]; /* 057f */
extern u8 lid_pictures[]; /* 058c */
extern char object_full_name[]; /* 6b0c */
extern u8 hand_stale; /* 6b60 */
extern u8 slot_images[][2]; /* 6e64 */
extern int open_bag; /* 6b5c */
extern int load_look; /* 6b5e */
extern u8 sign_seen[]; /* 6b8d */
extern u8 step_wait; /* 85f0 */
extern u8 panel_look; /* 6b97 */
extern int movie_at; /* 0c62 */
extern movie_value_t movie_values[]; /* 8d76 */
extern int text_count; /* 8ec4 */
extern char text_buffer[]; /* 8ec6 */
extern int text_length; /* 8ec0 */
extern int text_ids[]; /* 8dd0 */
extern u32 text_uses[]; /* 8e0c */
extern int text_ages[]; /* 8e84 */
extern int texts_clock; /* 8ec2 */
extern int gates_page; /* 93a0 */
extern place_t gates_places[]; /* 0cc8 */
extern int code_order[]; /* 0d16 */
extern void far *sprite_grab(int row, int column, int height, int width, int key);
extern void stencil_put(); /* 0000:0207 */
extern int map_is_visible(int row, int column); /* 0050:190c */
extern void sprites_draw_stairs(int row, int column, sprites_t far *sprites); /* 0dd5:2d32 */
extern void message_look_set(char *name, int font_id, u8 back); /* 122e:21a8 */
extern void letter_draw(char letter, int font_id);
extern int code_pictures[]; /* 0cfe */
extern void far *sprites_scale(int turned, int n, int part, int whole, void far *sprites);

extern int solid_count; /* 7ab9 */
extern u8 loading; /* 93ca */
extern creature_t *last_creature; /* 8611 */
extern int nears_of_room; /* 7df4 */
extern char loaded_room_data[2000]; /* 7dfc */
extern u8 wall_rules[][10]; /* 0795 */
extern u8 person_pointed; /* 8b2a */
extern u8 order_of_panels[]; /* 19d9 */
extern int pointer_act(void); /* 0050:6891 */
extern int key_act(int key); /* 0050:722e */
extern void player_health_change(); /* 0050:4460 */
extern void creatures_keep(void); /* 0050:7a71 */
extern int talk_window_draw(); /* 0050:750f */
extern u32 memory_left(void);
extern u16 ems_largest(void);

extern void collisions_load(void); /* 0050:127f */
extern void orders_load(void); /* 0050:1343 */
extern void part_open(void); /* 0050:4086 */

extern u8 death_sounds[]; /* 09d0 */
extern u8 unused_four[4]; /* 09cc */
extern u8 throw_speeds[8]; /* 09f3 */
extern u8 poses_of_104[]; /* 09ee */
extern char step_list[8][2]; /* 85f1 */
extern int creature_step(); /* 0050:2c8c */

extern button_t screen_buttons[]; /* 0a19 */
extern u8 slot_down[]; /* 0a83 */
extern u8 slot_up[]; /* 0a8b */
extern u8 slot_right[]; /* 0a93 */
extern u8 slot_left[]; /* 0a9b */

extern void hand_put_down(); /* 0050:6cc1 */

extern zoom_t face_reply[4]; /* 8c01 */
extern zoom_t zoom_input[4]; /* 8c21 */
extern zoom_t face_player[4]; /* 8c41 */
extern zoom_t zoom_person[4]; /* 8c61 */
extern void far *zoom_kept[4]; /* 8b84 */
extern char typed[0x28]; /* 8b5c */

extern char print_name[]; /* 0aa4 */

extern u8 print_tiles[]; /* 0be8 */
extern u8 panel_shown_last; /* 1a3d */
extern int used_thing; /* 8d6e */
extern char *save_line; /* 0d2e */
extern char *unused_name; /* 0d34 */
extern char *save_stop; /* 0d30 */

extern int movie_time; /* 0c64 */
extern char small_texts[4][0x3c]; /* 92af */
extern void frame_draw(int row, int column, int height, int width, int color, int with_pointer, int seed); /* 0050:9242 */

/* not written yet */
extern void near_creatures_add(); /* 0050:3013 */
extern int object_exchange(); /* 0dd5:0790 */
extern void pointer_choose(mouse_t *state); /* 0050:6439 */
extern void talk(int id, creature_t *creature); /* 0050:b49a */
extern void stencils_load(); /* 0dd5:3c1a */
extern void screen_join(); /* 0dd5:3d44 */
extern void gates_show(); /* 0dd5:3ca6 */
extern void objects_draw_all(); /* 0dd5:131d */
extern void map_show(int always); /* 0050:c367 */
extern void player_draw(); /* 0dd5:011a */
