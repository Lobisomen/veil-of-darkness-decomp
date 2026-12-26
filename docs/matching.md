# How the source gives the original's machine code

What is proven, and what is only a reading of the code. All names are new: the game contains no names.

| | |
|---|---|
| `src/*.c`, `src/*.asm` | `CODE.1` and `CODE.2`. `tools/build.py` has the order of the files in each program |
| `src/engine.h`, `game.h`, `intro.h`, `sound.h` | types, variables and functions. The comment behind each one is its address in the original |
| `config/functions.csv` | all functions: program, address, size, name, and the result of the last recorded check. `same_as_code2` names the twin of a function that both programs have |

An address like `122e:0a00` is segment and offset inside the program, `9437` alone is an offset in the data segment.

"Same" in `tools/check.py` means: all bytes agree, and every address in the function is the address of the variable or function it names.
Texts are compared by content. `tools/build.py` compares the finished programs, with everything in them.

## The programs

`VEIL.COM` finds out which display there is, loads the drivers `V` (interrupt 60h) and `S` (61h), and runs `CODE.1` and `CODE.2` in turn while `CODE.2` ends with 10.

| `CODE.2` | Starts at |
|---|---|
| Main loop, rooms, creatures, pointer, conversations, panels, saved games | `0050:0000` |
| Objects, inventory, messages, copy protection | `0dd5:0000` |
| Engine: memory, resources, EMS, palette, sprites, fonts, keyboard, files | `122e:0000` |
| Music and sound | `172f:0000` |
| Timer | `192f:0000` |

`CODE.1` has the intro at `0053:0000`. The engine and the sound are the same source, linked again; only 13 of their functions differ.

The English disks of 1993 (version 1.0) and the copy from GOG have the same files, but for three bytes of `CODE.2`, which switch off the copy protection. Who changed them is not known.

| Place | Byte of the file | Disks | GOG | |
|---|---|---|---|---|
| `0050:0fcb` | `3acb` | `0b` | `0a` | The start adds 1 to `code_known` in place of `countdown_on` |
| `0050:1003` | `3b03` | `74` | `eb` | "Jump if equal" became "jump": no question before a new game |
| `0050:2b32` | `5632` | `74` | `eb` | The same for the question when a room is entered |

The files on the disks are packed, in `DISK.001` to `DISK.003`: a table with 79 bytes for each file, then the files, with the method `-lh5-` of LHA. `INSTALL.EXE` unpacks them.

## Proven

- Compiler: Turbo C 2.0, medium model. The options differ per part of the program. Functions that match out of those tried:

  | Options | Engine and sound (138 tried) | Game, segments 0050 and 0dd5 (192) |
  |---|---|---|
  | `-mm -O` | **138** | 175 |
  | `-mm -O -Z` | 119 | **192** |
  | `-mm` | 107 | 96 |
  | `-mm -Z` | 92 | 109 |
  | `-mm -O -Z -G` | 89 | 105 |
  | `-mm -O -Z -a` | 119 | 168 |

- The intro (`CODE.1` 0053) and `CODE.1`'s own clock file were built with `-mm`, without `-O`. `-Z` changes nothing in their
  first 24 functions, so it is undecided there. Files that need other options than `-mm -O` say so in their first line.
- `CODE.1` has its own, slightly different clock and keyboard file (`clock1.c`). The other shared files were the same source:
  309 functions are also the same in `CODE.1`, with one address there for each variable or function. 77 of 289 names are used only once
  in `CODE.1`, so for these the address there has no second witness.
- The engine's files are in another order in `CODE.1`: clock (07c2:0000), then memory and video (0521), then keys. So there is a
  file border in `CODE.2` at 122e:06fd and one between 122e:0f54 and 122e:114d.
- `scale.c` was built without `-O`, unlike the rest of the engine: only then its jumps match.
  It also calls `sprite_size` without its prototype in view: the bytes go out as words.
- Which files contained inline assembly shows in the code, because those went through an assembler that leaves a `nop` after
  short forward jumps and turns `neg al` into `neg ax`: memory and sprites did, the palette did not.
- More file borders in the engine (122e), from near and far calls: one between 1128 and 1311, and none from 1311 to 15a7 or
  from 2f83 to 3253.
- The assembly parts are in `scale_a.asm`, `unpack_a.asm` and `timer.asm`. The original had at least the first two inside C files,
  or linked between them. They are rebuilt from the machine code, so labels and comments are new.
- The timer has a handler at 192f:014e (9 bytes) that no call shows.
- `-d` (merge equal texts) was off: the data of both programs has the same text several times, a few bytes apart.
- Not decided: `-f-` and `-y`. They changed nothing in the first 126 functions.
- `CODE.1`, linked from `src/`, is identical to the original: all 80,710 bytes, with header, relocation table, data and library. `CODE.2` is too, all
  122,504 bytes, compared with the disks of 1993. From the copy from GOG it differs in the three bytes above. `tools/selftest.py` plants 8 errors to show that the checks notice them.
- 921 of these bytes are tables that the build reads from the user's copy (`tools/tables.py`). That these are equal proves only their place and size.
- Two functions contain bytes that were changed in the GOG copy (`game_start` and `room_enter`). `tools/funcscan.py` puts those of the disks back
  before comparing.
- The order and the borders of the files. The relocation table keeps the order of linking, and within a file Turbo C writes it in blocks of about
  1,000 bytes, backwards; a file that went through the assembler has it forwards. So a border shows as a short block. With one file cut wrongly the table differs.
  Game: main, objects, rooms, creature, pointer, talk, panels, use, movie, text, gates, protect, save, then the engine and sound.
- Files with the same `-zC` name share a code segment. The names of the segments are new.
- The engine is in another order in `CODE.1`, where the drawing of sprites in another size comes last, after the sound.
- `CODE.1` has two functions `ticks_wait`, one in `clock1.c` and one in `resource.c`. TLINK reports this as an error and takes the first one, and the sound code in the
  original calls that one. So the message is expected.
- Functions that are easy to miss, because no call or no usual start shows them: 0000:0207 (0000:0214 in the intro) and 0cdb:000f, which look like library code, 0050:0d5a, 0d5b and 0dde, and 0053:0004 in the intro, whose address is only handed to the engine.

## How the source has to be written

- `if ((x = f()) == -1)` and `x = f(); if (x == -1)` give different code. So do `f(a, x = 0)` and `x = 0; f(a, x)`.
- `if (a) return 3; return 2;` ends in one shared exit, `return a ? 3 : 2` does not.
- The order in the last part of a `for` shows: `i++, p++` is not `p++, i++`.
- `*(s + strlen(s) - 1)` and `s[strlen(s) - 1]` give different code.
- The intro was compiled with a wrong declaration of `sprite_size`: it takes the result for a long. `scale.c` has none at all.
- A `char` passed to a parameter declared as `char` or `u8` goes out as a whole word, with the byte behind it. So `push word [si]` in the
  machine code is no cast in the source: the caller saw a prototype (`letter_width`, `map_change`).
- `box_pictures_set` in the intro loads the front picture a second time where the back picture is meant. The original does this too.

- The registers are set by name (`_AH = 4;`) and followed by `geninterrupt`. The order of these lines is the original order.
- `asm jc` / `asm jnc` after a DOS call: C cannot see the carry flag. These files go through `TCC -S` and Turbo Assembler, because
  Turbo C 2.0 needs an assembler for `asm` lines.
- `return _AX;`, `return MK_FP(_ES, _BX);` and `return (u32)MK_FP(_DX, _AX);` add no code when the value is in those registers already.
  After `asm jnc done`, set `_AX` and let both ways run into one `done: return _AX;`. A `return -1;` of its own leaves a jump to the next line.
- `tcc -w` lists functions with a missing `return`. It does not show the opposite: a `void` function whose result another file uses.
- Of the variables that compete for a register, one marked `register` gets SI, the next one DI. Without the mark TC chooses by itself.
- Of the variables on the stack, the one declared first has the lowest address.
- `for (x = f(); !x; x = f())`: `-O` merges the two calls. `while (!(x = f()))` gives other code.
- `return` at the end of a function without `-O` leaves a jump to the next instruction.
- `register` matters. `remap_set`, `remap_row` and `sprite_read` match only with it.
- `x * 3` compiles to a multiplication, `(x << 1) + x` to a shift and an addition. The game has both.
- `x = a | 0x90 | b` moves the constant to the end; `0x90 | a | b` does not.
- `if (!--x)` on a `char` tests the flags directly; on an unsigned char it loads the value again.
- A number passed as `mov ax, 1` to a parameter of one byte means: the caller saw no prototype.
- A call with `lcall` to a function of the same segment means: another file, or further down in the same file.

- An assignment inside an argument (`zoom_show(picture = sprite_grab(...), zoom, 0)`) is not the same as one in a line before it.
- `register` on one of two variables is enough to decide which one gets SI; marking both can turn them round (`object_near`). Parameters may need it too.
- If a function matches only with an odd wording or a cast, a type is usually wrong: a time is one `long` and not two `int`, a font and a sample are structures and not plain bytes, and `u16` is not `int`.
- An unused `register int` (or near pointer, but not a byte, long, far pointer or structure) still takes a register, and an unused variable still takes room on the stack. Some functions match only with one; they are listed in `open.md`.
- `-O` joins equal lines at the end of branches into one copy, also when that copy stands further up. So a jump into another branch in the
  machine code usually means that the author wrote the lines twice, not `goto` (`hand_use_near`: 13 such jumps, none needs a `goto`).
- Which copy is kept depends on what follows. Lines before a `break` can be joined into an earlier copy (`music_start`: `else speaker_used_alone = 1;`
  and then `break;`), lines before their own `return` went into the later one in every test.
- `for (;;)` with `if (x) break;` as its last line gives the same code as `do ... while (!x)`, but `continue` then skips the test (`music_step`).
- Turbo C leaves out lines that nothing can reach. If the original has lines after an endless loop, something in the loop jumps to them (`code_ask`).
- Copying a structure (`storms[1].place = storms[2].place`) and copying its two fields give different code.
- `x -= a / b` calculates the division first, `x = y; x -= a / b` loads y before it.
- A `break` after the last `case` leaves a jump in files without `-O`.

## The order of variables

Turbo C 2.0 does not keep variables without a start value in the order of the source. It sorts those of one file by a number made from the name:

    (code of the first letter + 4 * code of the last letter + 32 * length) mod 1024

The name counts without the underscore that the compiler puts in front. Names with the same number stay in the order in which they are first declared, in a header or in the file. This was found with test files; it explains the place of every variable in both programs.

The original names are gone, but each new name must give a number that fits between its neighbours. Keep that in mind when renaming one, and run `tools/build.py` afterwards. Variables with a start value do keep the order of the source.

## Uncertain

| Thing | What is known | What is a guess |
|---|---|---|
| `talk_data_t`, `talk_entry_t`, `answer_t` | Sizes and offsets; a text of 1770h bytes, then a count and a table | What the kinds of entry mean |
| `kept_t`, `strip_t`, `carry_t`, `zoom_t`, `button_t` | Sizes and offsets | Names |
| `frames` in `movie_t` | No code reads it. In 30 of the 33 scripts it is the number of times the script shows a new picture; in the other three it is one or two less | The word |
| `bat_t`, `wave_t`, `actor_t`, `place_t` (intro) | Sizes, offsets and which field is a row, a column or a time | "Bats", "waves", "clouds", "castle": from the drawing code, not seen running |
| `scene_0` to `scene_15`, `story_texts` | The order in which the story calls them | The numbers are the values of the variable `scene`; `scene_3b` has none of its own that is known |
| `movie_play` and the numbers 81h-98h | What each command does in the code: values, jumps, pictures, waiting, sounds | "Movie" and the field names |
| `storm_t`, `candle_t`, `name_t`, `hall_draw`, `globe_draw`, `sailor_draw` (intro) | Sizes, offsets, order of drawing | What the pictures show: not seen running |
| The flags in `game.story[]`, see [story.md](story.md) | The program, and what the conversations and rooms of the installed game do with each | The words. `MOVIE_13_SHOWN`: what the film shows. Not checked by playing |
| `resource_t`, 8 bytes | Bit 4 of the first word is the lock, byte 1 is the state (0 = not loaded, 1 = in normal memory), the pointer is at 4 | Bits 0-3 and 5-7, the word at 2 |
| `config_t` | 64h-6dh are the ten characters of `GRAPH.INI`: mouse, sound kind, port, interrupt and so on. 6eh is the sound setting | Names of 65h, 66h and 6dh |
| `mouse_t` | Buttons at 0, column at 4, row at 6 | The word at 2 |
| `sprites_t` | Size of one picture, number, height, width in blocks of 8, then a byte whose bit 7 says that there is a see-through color | The other bits of that byte | - |
| `sprite_size`, `sprite_convert` | Order and size of the arguments | The meaning of `depth` and `key` |
| `rect_put`, `rect_get`, `view_draw` | Driver calls 13h, 14h and 12h | Names; directions read from the driver, not seen running on their own |
| `song_t`, 32 bytes | Tempo, beats, instruments, events; the player follows the MIDI numbers for its commands | 1ah-1ch and 36h, 37h: which voices Tandy and the speaker play |
| `ems_blocks_join` | After a used neighbour it goes on from the wrong block. The original does this too, so it stays | Whether that ever matters in the game |
| `length`, `commands` in `song_t` | No code reads them. `length` is the number of ticks in the song (27 of the 30 songs, counted). `commands` is exactly the number of commands in 12 songs and higher in the other 18 | What else `commands` counts |
| `intro_pictures` to `rug_pictures` in `starts_t` | The pictures themselves, drawn from the installed game: the intro, trees and other scenery, walls and large furniture, floors, things that lie on the floor. The rooms use all but the first. The program reads only `wall_pictures` and `floor_pictures` | The words |
| `rect_copy` | The function ignores its arguments, the driver reads them from the stack | Their order, read from the driver |
| `driver_call_18` | The VGA driver does nothing for it | What other drivers did |
| `sprite_mirror`, `sprite_flip` | Read from the driver: left to right, and upside down. | - |
| `object_t`, 9 bytes, 300 of them | Kind at 0 (ffh = free), a word at 1 (first object inside, or a charge), next object at 3 | The words at 5 and 7 |
| `kind_t`, 15 bytes | Which bits each function takes | Nearly all field names; "weight" and "group" are readings |
| `creature_t`, 24 bytes | Flags at 0, time at 2, row 6, column 8, kind 0eh, direction 14h, number 15h. Number 0 is the player | Health at 0ch |
| `person_t`, 16 bytes (`NPC` file) | Flags at 0eh | The rest |
| `unknown_XX`, `nothing_XXXX` | Address and size | Meaning not known; no code uses the `unknown_` ones |
| `stride`, `delay`, `phase`, `damage_shown` in `creature_t` | How each one is calculated and used | The words. `phase` also holds the number of a thrown object |
| `player.ailments`, `person_poisons`, `person_infects`, `person_ages`, `person_weakens` | The bits, and the messages that the game shows for each | |
| `object_is_weapon`, `object_is_sack`, `coins_use_up`, `picture_is_door` | The object table and the messages of the installed game | |
| `object_is_two_handed`, `object_is_never_random` | What the code does with the bit | No object of this game has it |
| `armor`, `attack`, `damage_dice`, `poses` in `person_t` | How each one enters the calculation | The words |
| `pose`, `picture`, `counter`, `damage_time` in `creature_t` | How they are used | The words. What `counter` counts depends on the movement |
| `movie_pictures` to `carried_pictures` in `starts_t`, `door_pictures`, `ornament_pictures` | Where the pictures are drawn | The words. `unused_pictures` is calculated and never read |
| `title_prepare` to `title_letters_show`, `film_play`, `end_text_show`, `names_show` | Order of the calls and what each draws | What the pictures show: not seen running |
| `in_front` in `bat_t` | Drawn after the box, not before it | |
| `lead_voice` to `tandy_voice` in `song_t` | Copied into the variables of those names | See the row about `song_t` |
| `after_damage`, `after_exchange`, `after_bars` | Empty functions, each called from one kind of place | Purpose. The names only say where they are called |
| `sound_port_set`, `sound_card_start` and so on | The number of the driver call | Names, partly from how `CT-VOICE` drivers usually number their calls |
| `file_word_at` | Reads the word into its own parameter `file` | |
| Files in `src/` | The borders inside the game and the intro | Their names; borders between two assembly files, or where a file has no relocations near its edge |
| `film_unused`, 8 bytes at 1c88 in `CODE.1` | They belong to a file between `film.c` and `memory.c` | That this file is the assembly routine of the film |
| `stencil.asm`, `film_a.asm` | Every byte | Where in the list of files they stood |
| `unused_four`, `unused_name`, `unused_intro`, `unused_film` | Address, size, start value | Purpose: no function uses them |
| `before_exit` | An empty function in both programs, called just before the end | Purpose |

Signed or unsigned is known only where the code compares or widens a value.

## The launcher, the driver and the setup program

Proven: all three are identical to the originals. They are linked without a patch.

- The driver was made with Turbo Assembler, not MASM, and most likely the other assembly too. In `video_start` of `V`, `and cs:memory_keep, 80h` uses a name defined further down. TASM (1.0 to 3.1) leaves
  a `nop` after it, as in the original; MASM 5.0, 5.1 and 5.1A stop with a phase error. Everything else is the same with both.
- Version 1.0 or 1.01: with 2.0, 2.01, 2.51 and 3.0 the files of `CODE.1` and `CODE.2` give other bytes. `VEIL.COM` and `V` alone would allow any of them.
- `SETUP.COM`: Turbo C++ 3.0, `-mt`, no other option, compiled as C. As C++ the file got about 1,000 bytes larger (tried with Borland C++ 3.0). Borland C++ 3.0 writes `push ss` before `lea` when a local
  text array gets its start value, the original after it. Borland C++ 3.1 does that right, but divides and shifts in another way.
- `V` reads the arguments of `rect_copy` from the stack of the C function that calls it.

| Item | Known | Not known |
|---|---|---|
| Labels in the assembly files | What the code does there | The words: all names are new |
| Letters `r s i m` for `VEIL.COM` | They set a digit that is passed to `CODE.1` and `CODE.2`, which never read it | Purpose; perhaps sound devices from an older version |
| Letters `c e t x` | Driver files with these names | They are not in this copy |
| Mode 5 of `V` (512 x 224) | The sizes are changed, the card is not | Whether it ever worked |
| Joystick, call 16h | What it does | Why neither `CODE.1` nor `CODE.2` calls it |
