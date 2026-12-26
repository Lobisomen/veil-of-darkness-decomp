# What the bytes show, and what they cannot

All five programs are the same as those on the disks of 1993, byte for byte. (From GOG's `CODE.2` three bytes differ that were changed there.) All 922 functions match. This page lists what is odd in them and what cannot be known. It has four parts:

1. **Code of the original that does nothing**: in seven functions.
2. **Not known**: things that the files of the game cannot answer.
3. **Reviewed**: wordings that look odd but stay, with the reason.
4. **Exceptions in the tools.**

| | Matches | Total |
|---|---|---|
| Functions of `CODE.1` and `CODE.2`, without the C library | 922 | 922 |

`tools/check.py` says 925, because it counts `key_last_clear`, `key_repeat` and `interrupts_restore` twice, because `clock1.c` has its own copy of them.

## 1. Code of the original that does nothing

Seven functions of the original contain something without effect. A matching source has to contain it too, so it stands in the source as normal code.

- **Five store a value that is never read.** This is proven: the instructions are in the original.
- **Two keep a register for a variable that no code uses.** This is concluded: the original saves the register, and in every test Turbo C did that only for such a variable or for a line that names the register and does nothing. The name of the variable is lost.

In the first five, the original program really stores the value: the instruction is in the original code. Nothing uses the stored value afterwards; only in `hand_exchange` it is still passed on as an argument. So the line belongs in the source. What it was for is unknown.

| Function | File | Value that is never read | Without it |
|---|---|---|---|
| `player_side` | `creature.c` | `columns` | 3 bytes shorter |
| `player_move` | `creature.c` | `size` and `step` | differs without either one |
| `pointer_act` | `pointer.c` | `distance` | 5 bytes shorter |
| `controls_act` | `main.c` | `shift`, read from the keyboard next to `alt` and `control` | differs |
| `hand_exchange` | `pointer.c` | `object` | 3 bytes shorter; as a line of its own 2 bytes shorter |

For `player_side`, `player_move`, `pointer_act` and `controls_act` the machine code was searched for every use of the place where the value goes. In each, it is written and never read, and its address is not passed on. So no wording can avoid the store; only its reason can differ. 33 more wordings were tried. 12 give the same bytes, and all 12 still store a value that nothing reads:

- the value as one part of a structure or an array whose other part is used (`player_side`, `pointer_act`);
- a line that does use the value, but that the compiler drops: `if (columns) ;` or anything behind `if (0)`. Test messages that were switched off would leave exactly this trace (tried in all four);
- the two registers of `player_move` declared in the other order.

The bytes cannot choose between these, so the plain variables stay. Without the variable, with another variable used again in its place, with another type, or with the value really used, the code differs.

In the other two only a trace is left: the original keeps a register free that it never uses.

| Function | File | What the source has | Without it |
|---|---|---|---|
| `creature_hurt` | `creature.c` | an unused `register int` | 29 bytes shorter |
| `pointer_place` | `pointer.c` | an unused `register int` | 13 bytes shorter; also differs with `register u8`, a plain `int`, or `row` as `register` |

In both, the original saves a register at the start and puts it back at the end, but no instruction in between uses it. The other bytes that are missing without it follow from this: when a register is saved, Turbo C clears the stack after a call in another way.

About 60 more wordings were tried. 17 of the last 54 give the same bytes:

- **Both functions:** a variable marked `register`, a whole word or a near pointer, that no remaining code uses. It can stand at the top or in an inner block, and in `creature_hurt` it can be a second `id` inside the block that uses it. It can also have a use that the compiler drops, such as `if (i) ;` or a call behind `if (0)`.
- **`pointer_place` only:** the register itself named in a line that does nothing (`_SI;`).

These do not: the same variable without `register`; `register` with a byte, a long, a far pointer, a structure or an array; parameters that cannot go into a register; a real use for the variable (the damage shown, the health left, the player, the split line, `column`).

So the author most likely declared a register variable and left it behind, perhaps with test code that was switched off. Its name and type are lost, and the unused `register int` stays. `hand_exchange` is a milder case: the value is used, as the argument. Only the variable that it goes through seems needless. 22 more wordings were tried; the bytes come out right only when the assignment stands inside the argument.

### Why no other wording can match

- **All types were tried.** For `creature_hurt` and `pointer_place`, 304 combinations of types, `register` marks and places of the variables that exist were compiled, without an extra one. None matches.
- **Not the compiler or its options.** `creature_hurt`, `player_side` and `pointer_place` were compiled in their ordinary wording with 20 sets of options of Turbo C 2.0. None gives the original bytes. Turbo C 2.01 needs the leftover in `creature_hurt` and `pointer_place` too.
- **The five stored values** are written by instructions of the original. Every matching source has to store them.
- **The two saved registers** are the only ones of their kind. The functions in C save SI or DI 901 times. Three times nothing uses the register: in these two, and in `sample_play` (in both programs), where naming `_DI` for the sound driver saves both. Every wording that matched had an unused `register` variable, or a line that names the register and does nothing.
- **What saves a register.** 50 small test functions show when Turbo C 2.0 saves SI or DI without using it: only for a variable without a use that is left in the code (never used, or used only in lines that the compiler drops), or for the register named itself. Copies of structures, long and huge arithmetic, `switch`, calls and interrupts never do it. So every matching source needs such a leftover, and the bytes cannot tell which.
- **It fits the author.** The compiler warns (`tcc -w`) of unused parameters in about ten more functions.

### The three small programs

The three small programs match with ordinary wording. The driver was made with Turbo Assembler, not MASM, and the setup program with Turbo C++ 3.0, not Borland C++ 3.0.

## 2. Not known, and the files cannot tell

### Space that nothing uses

All variables stand in the C files they belong to. In eleven places the original leaves a few bytes that no code refers to. Something fills each of them; its real name, type and purpose are unknown.

| File | Name here | Bytes |
|---|---|---|
| `objects.c` | `unused_after` | 2 |
| `pointer.c` | `unused_pointer` | 2 |
| `resource.c` | `unused_moment` | 1 |
| `ems.c` | `unused_tail` | 4 or 5 |
| `sprites.c` | `padding_gap`, `unused_skip`, `unused_below`, `unused_stretch` | 2, 2, 4, 14 |
| `clock1.c` | `unused_number` | 1 |
| `film.c` | `unused_end` | 8 |
| `film_a.asm` | `film_unused` | 8, all zero; without them `CODE.1` is 8 bytes shorter |

Four more variables have a start value that is in the original, but no code reads them: `unused_four` (`creature.c`), `unused_name` (`save.c`, the text `JAZ.`), `unused_intro` (`intro.c`) and `unused_film` (`film.c`), the last two 0.

### Names

The names of all variables are new. Many were picked from several fitting words, because only some give the original order (see "The order of variables" in `matching.md`). They say what a variable does as far as that is known, but they are not the names of 1993.

- 10 parts of structures are called `unknown_`. No code uses them:

| Structure | Part | What the files show |
|---|---|---|
| `person_t` | `unknown_0a`, `unknown_0c` | 10 and 0 for all 97 people |
| `room_head_t` | `unknown_00` | 10 in all 181 rooms; perhaps the number of starts or doors, there is room for ten of each |
| `actor_t` | `unknown_08` | 0 for all three |
| `config_t` | `unknown_01`, `unknown_0c` | not in any file; no program here fills them |
| `game_t` | `unknown_0c`, `unknown_77` | only written to and read from saved games with the rest |
| `mouse_t` | `unknown_02` | nothing fills it |
| `resource_t` | `unknown_05` | three bits that nothing sets |

- 8 empty functions are called `nothing_` and the number of their address, and three empty calls in the driver have the number of the call. `nothing_00ee` is called from two places that have nothing in common. Nobody calls the other seven.
- `object_weight_80` is never called, and no object has that bit.

## 3. Reviewed: odd, but it stays

### `goto`

A jump in the machine code seldom means a `goto`: `-O` joins equal lines by itself, so writing the lines twice, or a plain `else`, gives the same bytes. The source has 6, where every other wording tried gave other code:

| Function | File | `goto` | Tried without success |
|---|---|---|---|
| `creature_step` | `rooms.c` | 2 | about 75 wordings: the three lines written twice in either place or both, nested `if`, `else`, one test for both, one shared `return 1` at the end |
| `script_find` | `talk.c` | 2 | about 50 wordings: `return 0` in place of either one or both, eleven forms of the loop, four forms of the first test, one shared end |
| `code_ask` | `protect.c` | 1 | the end of the function written twice (five ways), a condition or a test at the end of the loop, `case 13` as an `if` before or after the `switch` |
| `room_rows_find` | `rooms.c` | 1 | `do`/`while`, an endless loop with `break`, starting the inner loop again |

In `code_ask` the `goto` is most likely the author's own. The loop has no test for its end, and the lines after it are in the original. Turbo C leaves out lines that nothing can reach (it does so with `return` in place of the `goto`), so something has to jump there, out of the `switch` and the loop at once.

The same holds for `room_rows_find`: the jump leaves the inner loop and starts the work on the same square again, with no test in between. C has no other statement for that; a loop around it leaves a test in the code.

`creature_step` and `script_find` are less certain. Their jumps go back to lines that end in a `return`. When such lines were written twice, the compiler joined them the other way round, into the later copy, in every wording tried. That speaks for a real `goto`, but does not prove it.

### Results without `return`

14 functions return the registers by name (`return _AX;`, `return MK_FP(_ES, _BX);`), and 6 whose result nobody uses are `void`. Leaving the `return` out gives the same code, so the bytes do not prove this wording. In 6 others the gap is the original's own: one way through the function has no result, and a `return` with a value there adds or changes bytes.

| Function | File | Way without a result | Effect |
|---|---|---|---|
| `player_step_inside` | `rooms.c` | the step is made | none, nobody uses the result |
| `slot_place` | `pointer.c` | the place is found | none, nobody uses the result |
| `object_find_free` | `objects.c` | no free object, after `fatal` | none, `fatal` ends the program |
| `disk_error_handler` | `resource.c` | the only one, after `hardretn` | none, `hardretn` does not come back. `harderr` wants a function with an `int` result |
| `creature_make` | `talk.c` | the creature is not allowed | none, the register holds 0 from the test before |
| `sprite_draw_cut` | `video.c` | there is no picture (`return;`) | none, the register holds 0 from the test before |

### Declarations of `sprite_size`

The three files that call it do not agree, and the original code shows that they did not in 1993 either:

| File | What the code shows | Other declarations tried |
|---|---|---|
| `sprites.c` | bytes go out as bytes: the right declaration was in view | |
| `scale.c` | all arguments go out as whole words: no parameter list with `u8` | the right one differs; none at all, or an empty list, is the same |
| `screen.c` | whole words, four arguments in place of five, and the result is taken from two registers: a long | the right one, none, and `int` all differ; `long` and `u32` are the same |

So the right declaration cannot have been in a header that all of them read. The slip in `screen.c` puts `0xfe` in the place of `depth`, which the driver does not use for this, and leaves `key` to chance: the size may come out one byte per picture too large or too small. The upper half of the long is right, because the driver leaves it at 0 for pictures of this size.

## 4. Exceptions in the tools

- `tools/funcscan.py` reads the three bytes that were changed in GOG's copy (`0050:0fcb`, `0050:1003` and `0050:2b32`) as they are on the disks, and `tools/build.py` reports them as different. Only `--as-installed` writes a copy with them changed.
- TLINK reports `_ticks_wait` twice in `CODE.1`. The original has it twice too.
- 9 tables (921 bytes: texts, instruments, colors, houses and stairs) are read from the installed game while building (`tools/tables.py`), on purpose, so that they are not in the source.
- The headers give the address of most variables and functions. `tools/check.py` uses them to compare a function on its own.
