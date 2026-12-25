/* Music and sound: AdLib, PC speaker, Tandy, MIDI and the sound driver S (interrupt 61h). The names are new, the original has none. */
/* length: the ticks that the song lasts. commands: about as many as it has. No code reads these two. */
typedef struct { u8 beats, ticks_per_beat; u32 length; u32 size; u32 commands; u8 drums, bend_range; int tempo;
    u8 lead_voice, next_voice, first_voice, second_voice, tandy_voice; u8 instrument_count; u8 far *instruments; u8 far *events; } song_t;

extern u8 clock_on; /* 9b2d */
extern u8 adlib_on; /* 9b2c */
extern u8 roland_on; /* 9b38 */
extern u8 music_off; /* 9b2e */
extern char music_sound_setting; /* 9b20 */
extern u8 fade_speed; /* 9b30 */
extern u8 far *event_byte; /* 9b31 */
extern u8 channel_on[]; /* 9b3b */
extern int sounds_used[]; /* 9b4b */
extern char music_going; /* 9b8d */
extern u8 music_volume; /* 9b8e */
extern long music_ticks; /* 9b8f */
extern u8 music_loops; /* 9b93 */
extern u8 volume_kept; /* 9b94 */
extern int speaker_notes[]; /* 1610 */
extern u8 speaker_busy; /* 9b9b */
extern int tandy_notes[]; /* 16b8 */
extern u8 adlib_split_select; /* 9c62 */
extern u8 adlib_deep_tremolo; /* 9c61 */
extern int adlib_address_port; /* 9c63 */
extern u8 adlib_vibrato_strong; /* 9c65 */
extern u16 bend_notes; /* 9c72 */
extern int bend_step_most; /* a012 */
extern u8 speaker_high; /* 9b99 */
extern int wave_select; /* 9fd4 */
extern char operator_volume[]; /* 9fec */
extern char operator_slot[]; /* 17f5 */
extern u16 music_event_wait; /* 9b1d */
extern int song_resource_id; /* 9b18 */
extern char song_first_voice; /* 9b1a */
extern char song_second_voice; /* 9b1b */
extern char tandy_third_voice; /* 9b1c */
extern char lead_voice; /* 9b36 */
extern char next_voice; /* 9b37 */
extern u32 song_total; /* 9b85 */
extern char loudness_of_channel[]; /* 9b21 */
extern u8 speaker_up; /* 9b96 */
extern u8 pitch_wait; /* 9b97 */
extern u8 pitch_left; /* 9b98 */
extern char operator_data[][14]; /* 9ecc */
extern u8 speaker_low; /* 9b9a */
extern u8 speaker_steps_most; /* 1760 */
extern u8 speaker_wait_most; /* 1761 */
extern u8 speaker_step; /* 1762 */
extern u8 speaker_hold; /* 1763 */
extern u8 drum_mode_on; /* 9fc8 */
extern char drums_heard; /* 9c71 */
extern char voice_plays[]; /* 9fc9 */
extern char voice_note[]; /* 9c66 */
extern int *voices_tuning[]; /* 9fd6 */
extern int voice_bent_by[]; /* a014 */
extern int *frequencies_kept; /* 9b9e */
extern int last_bend_octave; /* 9b9c */
extern long bend_last; /* 1830 */
extern char octaves_of_notes[]; /* 9ba0 */
extern char note_in_its_octave[]; /* 9c00 */
extern int frequencies[][12]; /* 9c74 */
extern char operator_is_carrier[]; /* 1807 */
extern char operator_voice[]; /* 1819 */
extern char voice_operators[][2]; /* 17d9 */
extern char drum_operators[][2]; /* 17eb */
extern char modulator_settings[]; /* 1769 */
extern char carrier_settings[]; /* 1777 */
extern char drum_settings[][14]; /* 1785 */
extern u8 tandy_on; /* 9b2f */
extern u8 speaker_used_alone; /* 9b1f */
extern u8 raised_voice_heard; /* 9c60 */
extern int beeper_time; /* 9b39 */
extern u8 event_type; /* 9b35 */
extern song_t far *song_played; /* 9b89 */
extern char midi_note_down[]; /* 9ffe */
extern char drum_notes[]; /* 182b */
extern char drum_bits[]; /* 1764 */
extern int timer_stack_end; /* 1604 */
extern int timer_now; /* 1606 */
extern int adlib_delay_short; /* 1608 */
extern int adlib_delay_long; /* 160a */
extern int timer_old_offset; /* 160c */
extern int timer_old_segment; /* 160e */
extern int sample_id; /* 1834 */
extern void (far *sound_driver)(void); /* a02a */

void song_start(song_t far *song); /* 172f:00fb */
void speaker_play(int frequency); /* 172f:0c4b */
void speaker_quiet(void); /* 172f:0ce4 */
void midi_command(int value); /* 172f:0e0f */
void tandy_frequency(int channel, int value); /* 172f:0d95 */
void adlib_defaults(void); /* 172f:0ee2 */
void operator_set(int slot, int *settings, int wave); /* 172f:1976 */
void operator_volumes_reset(void); /* 172f:16a4 */
void operators_default(void); /* 172f:15f5 */
void frequencies_start(void); /* 172f:17cf */
void frequencies_make(int *to, int part, int note); /* 172f:1759 */
void voice_bend_set(int voice, int bend); /* 172f:1867 */
void operator_send_all(int slot); /* 172f:1a72 */
void operator_level_send(int slot); /* 172f:1ab0 */
void operator_feedback_send(int slot); /* 172f:1b32 */
void operator_attack_send(int slot); /* 172f:1b81 */
void operator_sustain_send(int slot); /* 172f:1bc5 */
void operator_flags_send(int slot); /* 172f:1c09 */
void operator_wave_send(int slot); /* 172f:1cde */
void operator_set_small(int slot, char *settings, int wave); /* 172f:19b6 */
void voice_send(int voice, int note, int on); /* 172f:1d19 */
void adlib_drums_set(int on); /* 172f:0f2e */
void adlib_waves_set(int on); /* 172f:0f97 */
void adlib_effects_set(); /* 172f:1003 */
void adlib_voice_quiet(int voice); /* 172f:1db8 */
void bend_range_set(u16 notes); /* 172f:0fda */
void tempo_set(u16 tempo, u16 beats); /* 172f:01b4 */
void volume_set(int value); /* 172f:120f */
void voice_end(); /* 172f:14b0 */
int file_read_far(void far *to, int size, int file); /* 122e:4e51 */
void timer_rate_set(int rate); /* 192f:002c */
void timer_count_set(int count);
int music_step(void); /* 172f:026e */ /* 192f:00ae */
void operator_send(int slot, int setting); /* 172f:19f1 */
void adlib_drums_send(void); /* 172f:1c9b */
void adlib_split_send(void); /* 172f:1b17 */
void music_close(void); /* 172f:0ac2 */
void speaker_set(); /* 172f:1eb0 */
void timer_start(void); /* 192f:0051 */
void adlib_delay_find(void); /* 192f:016b */
void tandy_start(void); /* 172f:0d1b */
void tandy_note(int channel, int note); /* 172f:0d6d */
void tandy_quiet(); /* 172f:0dcb */
void speaker_start(void); /* 172f:0cc5 */
void speaker_note(int note); /* 172f:0b4c */
void speaker_click(int note); /* 172f:0b60 */
void speaker_tick(void); /* 172f:0bd1 */
int midi_start(void); /* 172f:0e3d */
int adlib_start(int port); /* 172f:0ec3 */
void channel_volume_set(int channel, int value); /* 172f:11cf */
void voice_start(); /* 172f:12bb */
void voice_bend(u16 voice, u16 bend); /* 172f:126b */
void instrument_send(int voice, int *settings); /* 172f:1024 */
void timer_stop(void); /* 192f:0099 */
void adlib_send(int register_, int value); /* 192f:01e6 */
int adlib_find(void); /* 192f:024e */
void far sample_ended(void); /* 122e:3a0a */
