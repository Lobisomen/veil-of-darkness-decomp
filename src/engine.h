/* The engine: variables and functions that several files use. The comment behind each one is its address:
   four digits for the data segment, segment:offset for a function. The names are new, the original has none. */
typedef unsigned char u8;
typedef unsigned int u16;
typedef unsigned long u32;

typedef struct { u8 kind; u8 unknown_01[9]; u8 code_known; u8 countdown_on; u8 unknown_0c[0x57]; u8 started; u8 mouse_on; u8 joystick_on; u8 graphics; u8 music_kind; u8 sound_port;
    u8 ems_pages; u8 brightness; u8 sound_interrupt; u8 sound_card; u8 unused; u8 sound_mode; u8 sound_on; } config_t;
typedef struct { u16 kind : 4, locked : 1, unknown_05 : 3; u8 state; u16 used; void far *data; } resource_t;
typedef struct { u16 size; u16 count; u8 height, width, flags; u8 data[1]; } sprites_t;
typedef struct { sprites_t far *pictures; u8 widths[1]; } font_t;
typedef struct { char title[0x14]; int start; } sample_t;                     /* a "Creative Voice File"; start is where the sound begins */
typedef struct { int mark; u8 kind; int size; char *extra; } head_t;
typedef struct { int count; u8 height, width; u8 key; u8 packing, split; } pictures_t;
/* The script of a short film. frames: how many times it shows a new picture, as the files say; no code reads it. */
typedef struct { int height, width, row, column, box_row, box_column, box_height, box_width, pictures, count, frames; long size; u8 keys_end; u8 data[1]; } movie_t;
typedef struct { int skip_top, skip_bottom, rows, skip_left, skip_right, columns; } cut_t;
typedef struct { int row, column, height, width; } drawn_t;
typedef struct { u16 more : 1, used : 1, joined : 1, unused_bits : 5; u8 unused_byte; u16 size; } ems_head_t;
typedef struct { int buttons; int unknown_02; int column; int row; } mouse_t;
typedef struct { u16 top, bottom, left, right; } limits_t;
typedef struct { u8 month, day, weekday; int year; } date_t;
typedef struct { u8 hour, minute, second; } daytime_t;
typedef struct { char reserved[21]; u8 attribute; u16 time, date; u32 size; char name[13]; } found_t;    /* what DOS writes for a file that was found */

/* video */
extern int page_tall; /* 942b */
extern int page_width; /* 942d */
extern u8 card_mode; /* 9428 */
extern u8 card_extra; /* 9429 */
extern int colors_used; /* 942f */
extern int can_split; /* 9431 */
extern int split_top; /* 9433 */
extern char *color_table; /* 9435 */
extern u8 page_shown; /* 9438 */
extern u8 palette_off; /* 9439 */
extern u8 view_drawn; /* 943a */
extern u8 view_start; /* 943b */
extern u8 view_column; /* 943c */
extern cut_t cut; /* 941c */
extern u8 text_size; /* 942a */
extern int computer_kind; /* 943d */
extern u8 ems_memory_on; /* 9447 */
extern drawn_t last_drawn_area; /* 9449 */
extern int mouse_none[2]; /* 9488 */
extern u8 key_port; /* 9457 */
extern limits_t view_limits; /* 943f */
extern u8 page_depth; /* 0eec */
extern u8 page_saved[10]; /* 947e */
extern char fade_state; /* 10c8 */
extern char palette_now[0x300]; /* 10c9 */

/* clock and keys */
extern u8 interrupts_set; /* 0e16 */
extern int key_codes[]; /* 0e17 */
extern void interrupt (*old_key_interrupt)(void); /* 9452 */
extern u8 key_new; /* 9456 */
extern u8 canvas_page; /* 9437 */
extern u32 tick_count; /* 945c */
extern void interrupt (*divide_before)(void); /* 9460 */
extern u8 last_key_code; /* 9464 */
extern u8 shift_keys_held; /* 9465 */
extern u32 ticks_start; /* 94b0 */
extern char quit_key_flags; /* 94bb */

/* resources */
extern resource_t far *resource_entries; /* 9466 */
extern int resource_open_file; /* 946a */
extern config_t far *config; /* 946e */
extern u32 res_size; /* 9472 */
extern int resource_kept; /* 94b6 */
extern void (*draw_hook)(void); /* 9476 */
extern void (*after_load)(int id); /* 947a */
extern char number_line[]; /* 948c */

/* sound */
extern char *sound_messages[]; /* 0eed */
extern u8 sound_menu_on; /* 9448 */
extern u8 sound_choice; /* 94af */

/* mouse */
extern int *mouse_answer; /* 94b4 */
extern int mouse_reset_result[2]; /* 94bc */
extern mouse_t mouse; /* 94c0 */

/* expanded memory */
extern u8 ems_used; /* 94c8 */
extern char far *ems_frame; /* 94c9 */
extern int ems_left; /* 94cd */
extern int ems_pages; /* 94cf */
extern int ems_number; /* 94d1 */

extern int disk_error; /* 9b15 */
extern int last_resource_loaded; /* 946c */
extern void interrupt (*old_timer)(void); /* 9458 */
extern char *program_name; /* 94ad */
extern u8 box_fill_color; /* 94ba */

/* sprites, fonts, unpacking */
extern font_t far *font; /* 94dc */
extern int packed_file; /* 94e0 */
extern int letter_row; /* 9566 */
extern int text_left; /* 94e2 */
extern u8 read_buffer[0x400]; /* 9570 */
extern char *run_position; /* 9975 */
extern u8 run_buffer[]; /* 94e4 */
extern u8 unpack_ready; /* 9a8f */
extern int *unpack_info; /* 956c */
extern int unpack_count; /* 9979 */
extern int unpack_rows; /* 9973 */
extern int packed_width; /* 9568 */
extern char far *unpacked_target; /* 94d8 */
extern u8 bytes_in_run; /* 9970 */
extern int packed_left; /* 9971 */
extern u8 *file_pointer; /* 9977 */
extern u8 *unpacked_row; /* 997b */
extern u8 colors_remapped[0x100]; /* 9981 */
extern u8 remap_color_on; /* 9a90 */

extern char folder[]; /* 9a9a */
extern long memory_most; /* 0d58 */
extern u8 leave_question; /* 94b8 */

/* DOS */
extern date_t date; /* 9a92 */
extern daytime_t daytime; /* 9a97 */
extern found_t file_found; /* 9aea */

void before_exit(void); /* 0050:000f */
void mem_free(u32 far *block); /* 122e:08aa */
void video_start(int mode); /* 122e:095a */
void page_draw_set(u8 page); /* 122e:0a00 */
void palette_send(char *palette); /* 122e:0ad5 */
void palette_black(void); /* 122e:0b2e */
void sprite_mirror(int n, void far *sprites); /* 122e:0e58 */
void sprite_flip(int n, void far *sprites); /* 122e:0e6e */
void sprite_recolor(int n, u8 *table, void far *sprites); /* 122e:0e84 */
u32 ticks_now(void); /* 122e:0f83 */
void interrupts_restore(void); /* 122e:12c3 */
int mouse_present(void); /* 122e:1311 */
void ticks_mark_clear(void); /* 122e:159a */
void screen_changed(void); /* 122e:1777 */
void memory_fill_far(void far *to, u8 value, u16 size); /* 122e:06c0 */
void sprite_scale_draw(char far * far *from, char far * far *to, int part, int whole, int rows, int turned, int from_width, int to_width, int size); /* 122e:0214 */
int ticks_wait(int count, int stop); /* 122e:15a7 */
void far *sprites_load(head_t *head, int file); /* 122e:2f83 */
void far *font_load(head_t *head, int file); /* 122e:3253 */
void far *movie_load(head_t *head, int file); /* 122e:2b6d */
void far *song_load(head_t *head, int file); /* 172f:0001 */
void far *sample_load(head_t *head, int file); /* 172f:1fae */
u32 ems_block_get(u16 size); /* 122e:2704 */
mouse_t *mouse_read(void); /* 122e:2564 */
void line_draw(int row, int column, int to_row, int to_column, u8 color); /* 122e:0ab9 */
int cpu_find(void); /* 122e:3a2e */
void interrupts_start(void); /* 122e:1252 */
int random_start(int seed); /* 122e:0929 */
void far *driver_table(void); /* 122e:0c1d */
void sprites_split(void far *sprites); /* 122e:4b4b */
void music_start(void); /* 172f:07db */
void music_disable(void); /* 172f:06af */
void music_switch(void); /* 172f:0719 */
void computer_restart(void); /* 122e:35cc */
void resource_unload(int id); /* 122e:1b9f */
void resource_unlock(int id); /* 122e:1efe */
void far *resource_get(int id); /* 122e:1f57 */
void fatal(char *text); /* 122e:222f */
int message_show(char *text, int time); /* 122e:227d */
void palette_changed(void); /* 122e:248f */
int quit_not_asked(void); /* 122e:249b */
void quit_check(void); /* 122e:24a8 */
int *mouse_reset(void); /* 122e:2539 */
void ems_stop(void); /* 122e:2b57 */
void print(char *text); /* 122e:4cc9 */
int file_open(char *name); /* 122e:4df5 */
void file_close(int file); /* 122e:4e2e */
int file_read(void *to, int size, int file); /* 122e:4e3a */
u32 file_seek(u32 to, int from, int file); /* 122e:4ea2 */
int sound_ready(void); /* 172f:070e */
void sound_stop(void); /* 172f:0920 */
void unpack_lzss_run(void); /* 122e:3a66 */
char near unpack_run_byte(void); /* 122e:2eb2 */
void far *vector_get(); /* 122e:094a */
char far *ems_pointer(); /* 122e:26ba */
void far_copy(void far *to, void far *from, int size); /* 122e:4cf0 */
void page_push(); /* 122e:1531 */
void page_pop(void); /* 122e:1563 */
void rect_fill(int row, int column, int height, int width, u8 color); /* 122e:0a5f */
void rect_copy(int from_page, int row, int column, int to_row, int to_column, int height, int width); /* 122e:0a24 */
void rect_put(char *buffer, int row, int column, int height, int width); /* 122e:0c01 */
void page_show_set(u8 page); /* 122e:0a12 */
void view_draw(u8 which, int row, int column); /* 122e:0bc1 */
void pixel_set(int row, int column, u8 color); /* 122e:0a3e */
void sprite_draw(int n, int row, int column, void far *sprites); /* 122e:0cb2 */
void sprite_draw_id(int n, int row, int column, int id); /* 122e:0f17 */
int sprite_draw_cut(int n, int row, int column, sprites_t far *sprites); /* 122e:0cdb */
void sprites_draw_id(int row, int column, int id); /* 122e:14b2 */
void mouse_rows_limit(int from, int to); /* 122e:259d */
void mouse_move(int row, int column); /* 122e:2549 */
void mouse_release_wait(void); /* 122e:25b6 */
void key_last_clear(void); /* 122e:114d */
void key_repeat(void); /* 122e:1153 */
void engine_stop(void); /* 122e:21e1 */
void program_exit(int code); /* 122e:21fa */
int file_delete(char *name); /* 122e:4f04 */
int music_is_playing(void); /* 172f:0b47 */
void resources_free(void); /* 122e:1f52 */
void resources_unlock(void); /* 122e:1f2d */
int resource_make_room(int state); /* 122e:1dfd */
void palette_clear(void); /* 122e:38df */
void palette_normal(void); /* 122e:0b57 */
void split_set(int row); /* 122e:0baf */
void view_limits_set(int top, int left, int bottom, int right); /* 122e:0e9d */
void row_fill(int row, int column, int width, u8 color); /* 122e:0a79 */
void column_fill(int row, int column, int height, u8 color); /* 122e:0a93 */
void sprites_draw(int row, int column, void far *sprites); /* 122e:1494 */
void sprite_convert(int n, int size, char *from, void far *sprites, u8 key); /* 122e:0c8c */
void far *mem_allocate(u32 size); /* 122e:07ec */
void file_seek_entry(int n, int file); /* 122e:4ebe */
int key_pressed(void); /* 122e:1114 */
int key_wait(void); /* 122e:1128 */
void quit_allow(void); /* 122e:2495 */
void rect_get_cut(char far *memory, int row, int column, int height, int width); /* 122e:34b4 */
void palette_copy(char *to, int to_color, char *from, int from_color, int count); /* 122e:3813 */
void palette_mix(u8 *palette, int first, int count, int step, int shift, u8 *to); /* 122e:388b */
void music_stop(void); /* 172f:06ca */
void samples_stop(void); /* 172f:1f6a */
void sprites_draw_stencil(int from, int to, void far *sprites, char far *screen, int mask); /* 122e:03d2 */
void sprites_draw_solid(int from, int to, void far *sprites, char far *screen, int mask); /* 122e:04c6 */
