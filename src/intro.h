/* CODE.1: the intro, the story and the credits. Variables and functions that only this program has, and the addresses here
   of things that engine.h declares and no shared function shows. The names are new, the original has none. */
/* also tick_count 299c */
/* also key_new 2996 */
/* also shift_keys_held 29aa */
/* also key_port 2997 */
/* also last_key_code 29a8 */
/* also key_codes 1770 */
/* also interrupts_set 176f */
/* also quit_check 07c2:1f3e */
typedef struct { int row, column; } place_t;
typedef struct { int row, column, rows, columns, unknown_08, sum; u8 look, busy; } actor_t;
typedef struct { int column, row, in_front, kind; u32 time, start; } bat_t;
typedef struct { int row, column; u8 step; } candle_t;
typedef struct { u8 moves[2]; u8 size, by; place_t place; u8 turn, ends; } storm_t;
typedef struct { int count; char *lines[5]; } name_t;
typedef struct { u8 turns; char step; u8 count; char at; u8 start; int row, column; place_t ends[16]; } wave_t;

extern u8 leave_wanted; /* 176e */
int letter_width(char letter, int font_id);
extern u32 ticks_kept; /* 29a0 */
extern int picture_first; /* 2820 */
extern u8 box_on; /* 0b64 */
extern actor_t actors[3]; /* 0b71 */
extern int intro_file; /* 29ac */
extern void far *intro_image; /* 2938 */
extern void far *intro_buffer; /* 1846 */

extern void names_show(void); /* 0053:73f9 */
extern int intro_running; /* 1864 */
extern int key_peek(void); /* 07c2:022f */
extern void resource_load(int id); /* 07c2:1471 */
extern void sprites_free(void far *picture); /* 07c2:2bdd */

extern void intro_leave(int code, u8 how); /* 0053:1c0d */
extern void sprites_draw_on_screen(int row, int column, sprites_t far *sprites); /* 0053:6955 */
extern void pages_clear(void); /* 0053:6902 */
extern void far *sprites_copy(sprites_t far *from, int mirror); /* 0053:67d9 */
extern void message_font_set(); /* 0053:6a25 */
extern void font_colors_set(int id, int first, int by); /* 0053:699a */
extern void text_area_clear(void); /* 0053:1d84 */
extern void story_text_draw(char *text); /* 0053:1d9f */
extern void screen_hook_set(void (*hook)(void)); /* 07c2:11a5 */
extern void film_draw(); /* 0000:0214 */
extern u32 ticks_now(void);

extern int page_hidden; /* 0a97 */
extern u8 leave_text; /* 0a9b */
extern int title_picture; /* 27e2 */
extern int first_songs; /* 27e0 */
extern int first_sample; /* 27de */
extern int frame_pictures; /* 2822 */
extern int scene; /* 2826 */
extern char palette_work[]; /* 0796 */
extern char palette_intro[]; /* 0194 */
extern char palette_next[]; /* 0495 */
extern char turn_way; /* 0aaf */
extern char turn_count; /* 0ab0 */
extern char line_text[]; /* 2838 */
extern char *story_texts[]; /* 0b12 */
extern void far *figure_table[5]; /* 297d */
extern place_t clouds[6]; /* 0cc1 */
extern int box_front; /* 0b6b */
extern int box_back; /* 0b6d */
extern int box_speed; /* 0b5e */
extern int box_row; /* 0b5a */
extern int box_column; /* 0b5c */
extern int back_column; /* 0b65 */
extern int back_row; /* 0b67 */
extern int scroll_rows; /* 0b69 */
extern bat_t bat_places[4]; /* 293d */
extern void far *bat_views[4]; /* 2828 */
extern int bat_widths[4]; /* 0b3a */
extern int bat_heights[4]; /* 0b42 */
extern int bat_speeds[4]; /* 0b4a */
extern int castle_row; /* 0c95 */
extern int castle_wait; /* 0c97 */
extern int sea_row; /* 0c99 */
extern wave_t waves[14]; /* 0cde */
extern u8 waves_roll; /* 293c */
extern u32 turn_time; /* 1112 */
extern int flame_step; /* 1116 */
extern int flame_wait; /* 1118 */
extern u8 flame_colors[][3]; /* 0c65 */
extern u8 storm_starts; /* 0cdc */
extern int storm_step; /* 0cd9 */
extern u8 film_waits[]; /* 184a */
extern int title_look; /* 0a99 */
extern u32 lights_time; /* 0a9c */
extern u32 look_time; /* 0aa0 */
extern int title_color_now; /* 0aa4 */
extern char title_colors[2][30]; /* 27e4 */
extern char *company_lines[3]; /* 0b08 */
extern char *company_name; /* 0b0e */
extern char *company_word; /* 0b10 */
extern void far *credit_pictures[10]; /* 27b6 */
extern void far *figure_first; /* 0b60 */
extern int globe_map_column; /* 2824 */
extern bat_t globe_bats[4]; /* 0c13 */
extern candle_t candles[10]; /* 0bb1 */
extern place_t hand_places[5]; /* 0b9d */
extern place_t hand_middles[5]; /* 0be3 */
extern int hand_sizes[5]; /* 0bf7 */
extern int sea_scroll; /* 0c11 */
extern int sea_wait; /* 0c0f */
extern int sea_speed; /* 0b6f */
extern int cloud_wait; /* 0c01 */
extern place_t window_clouds[3]; /* 0c03 */
extern int actors_wait; /* 0b9b */
extern u8 blink_on; /* 0c60 */
extern u32 blink_time; /* 0c61 */
extern place_t drops[2]; /* 0c53 */
extern u8 drops_under[2]; /* 0c5b */
extern u8 drops_colors[2]; /* 0c5d */
extern u8 splash_step; /* 0c5f */
extern storm_t storms[3]; /* 0c9f */
extern u8 storm_moves; /* 0cdb */
extern u8 storm_now; /* 0cdd */
extern int water_scroll; /* 0cbd */
extern int box_to_row; /* 0b56 */
extern int box_to_column; /* 0b58 */
extern int box_rest_row; /* 0b52 */
extern int box_rest_column; /* 0b54 */
extern int sailor_pose; /* 0c9b */
extern int sailor_turned; /* 0c9d */
extern int name_now; /* 1872 */
extern int unused_intro; /* 0cbf */
extern int unused_film; /* 1870 */
extern int name_size; /* 1874 */
extern void far *name_picture; /* 1876 */
extern name_t names[]; /* 187a */
extern int name_columns; /* 29ce */
extern int name_height; /* 29cc */
extern int name_column; /* 29ca */
extern int name_wait; /* 1866 */
extern void far *end_images[5]; /* 29b6 */
extern int end_first_on; /* 1868 */
extern int end_second_on; /* 186a */
extern int end_first_wait; /* 186c */
extern int end_second_wait; /* 186e */
extern void sky_colors_turn(void); /* 0053:4e7f */
extern void flames_step(void); /* 0053:5002 */
extern void company_show(void); /* 0053:0198 */
extern void drink_show(void); /* 0053:6502 */
extern void far *sprite_grab(int row, int column, int height, int width, int key); /* 07c2:2c04 */
extern void far *sprites_scale(int turned, int n, int part, int whole, void far *from);
extern void music_play();
extern void sprites_draw_between(int row, int column, int top, int bottom, sprites_t far *sprites);
extern void sprites_draw_below(int row, int column, sprites_t far *sprites);
extern void story_show(void);
extern u32 memory_left(void);
