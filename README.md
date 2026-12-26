# Veil of Darkness, matching decompilation

This is a reconstruction of the source code of *Veil of Darkness*, the adventure game for DOS by Event Horizon Software, published by Strategic Simulations, Inc. in 1993. Built with the tools of that time, it gives the programs of the original disks again, byte for byte. In the copy from GOG three of their bytes are changed.

It was worked out from the machine code of version 1.0, as GOG sells it, and compared with the English disks of 1993. Most of it was written in C, for Turbo C 2.0, the rest in assembly, for Turbo Assembler 1.0. The setup program was made with Turbo C++ 3.0.

**This repository contains source code only.** The game itself is not included: to build or play it, you need your own copy.

## Status

| Program | | The same as in the original |
|---|---|---|
| `CODE.1` | intro, story, ending and credits | 80,710 of 80,710 bytes |
| `CODE.2` | the game | 122,504 of 122,504 bytes |
| `VEIL.COM` | the launcher | 1,550 of 1,550 bytes |
| `V` | the graphics driver for VGA | 3,767 of 3,767 bytes |
| `SETUP.COM` | the setup program | 14,230 of 14,230 bytes |

- **The copy protection is in the source.** The original asks questions from the manual, and ends the game after a while if they are not answered. In the copy from GOG, three bytes of `CODE.2` are changed so that it never does. The source is that of the original, so with GOG's copy these three bytes differ, and the built game asks the questions. `tools/build.py --as-installed` also writes a copy with the three bytes changed to `build/as-installed`.
- **Texts, sounds, colors and levels come from your copy.** 9 tables (921 bytes, and the texts they point to) are read from your own `CODE.1` and `CODE.2` while building. All other start values are in the source.
- **One file is not included:** the sound driver `S` is Creative's own `CT-VOICE`. The game loads it from your copy.

The built game was started in DOSBox: the intro runs, and the game gets to its opening conversation. It was not played further, and the sound was not tried. The setup program was used from start to end.

### Odd, but in the original

- **Code that does nothing.** Seven of the 922 functions contain some. Five store a value and never read it; those instructions are in the original. Two keep a register for a variable that no code uses; that such a variable was there is a conclusion from how Turbo C works.
- **Unused space.** 15 variables stand for bytes that no code refers to. Their names are made up.
- **Reviewed.** Six `goto` lines stay; every other wording tried gave different code. Six functions have a way out without a result, as in the original.

The full list is in [docs/open.md](docs/open.md).

The machine code cannot tell everything. The compiler throws away names, comments and most of the layout of the files, so all of these are new. The code itself is one that gives the same bytes. It is probably close to what was written in 1993, but nobody can know for sure.

## Requirements

- Windows. It has not been tried on other systems.
- Your own copy of the game. `config/game_files.txt` lists the five programs with their SHA-256.
- [Python](https://www.python.org/), tested with 3.10.
- [DOSBox](https://www.dosbox.com/) 0.74-3. The original compilers run in it, without a window.
- The original toolchain. These programs are not free software and are not included. Use exactly these versions, others give different bytes:
  - Borland Turbo C 2.0, **not** 2.01
  - Borland Turbo C++ 3.0, **not** Borland C++ 3.0 or 3.1
  - Borland Turbo Assembler 1.0 (1.01 works too), **not** 2.0 or later

## Building

The commands are for PowerShell, in the folder of the project.

1. Make a Python environment with the one package that is needed:

   ```powershell
   python -m venv tools\.venv
   ```

   ```powershell
   tools\.venv\Scripts\python.exe -m pip install -r requirements.txt
   ```

2. Copy `settings.example.ini` to `settings.ini`, and write into it where the game, DOSBox and the original compilers are.

3. Get the original compilers ready. This looks through your folders, also inside of disk images (`.img`). The names do not matter, the right files are known by their content:

   ```powershell
   tools\.venv\Scripts\python.exe -I tools\unpack.py
   ```

4. See whether something is missing:

   ```powershell
   tools\.venv\Scripts\python.exe tools\ready.py
   ```

5. Compile and link the five programs, and compare them with yours. It takes a few seconds:

   ```powershell
   tools\.venv\Scripts\python.exe tools\build.py
   ```

With the files of the original disks, all five programs should be the same. With the copy from GOG, four should be, and `CODE.2` should differ only in the three bytes described above. TLINK also reports that `_ticks_wait` is there twice in `CODE.1`. That is expected, the original has it twice too. The programs are in `build`. To run them, put them into a **copy** of the game's folder. They contain everything the originals contain, so do not publish them.

To compare every function of `CODE.1` and `CODE.2` on its own:

```powershell
tools\.venv\Scripts\python.exe tools\check.py
```

If you change something in `src`, `check.py` shows which functions differ, and with `--show` where.

## Folders

| | |
|---|---|
| `src/` | the source of `CODE.1` and `CODE.2`; they share the engine and the sound |
| `src/launcher/`, `src/driver/`, `src/setup/` | the source of `VEIL.COM`, `V` and `SETUP.COM` |
| `config/` | the functions with their addresses in the original; the files that are needed |
| `tools/` | the scripts that build and compare, see below |
| `docs/open.md` | what is odd in the original, and what cannot be known |
| `docs/matching.md` | how the compiler behaves, which wordings give which code, and what is still uncertain |
| `docs/story.md` | the flags of the story, `game.story[]`: number, name and meaning |

## Tools

| Tool | Purpose |
|---|---|
| `tools/unpack.py` | finds the original compilers in your folders and disk images, and copies them to `work/compilers` |
| `tools/ready.py` | says what is there, what is missing, and whether the game can be built |
| `tools/build.py` | compiles and links the five programs, and compares them with the original; `--diff` shows where they differ |
| `tools/check.py` | compares every function on its own; `--show` prints the differences |
| `tools/coverage.py` | shows whether any byte of the code is not covered by a function |
| `tools/selftest.py` | plants errors in copies of the source, to prove that the checks notice them |
| `tools/settings.py` | reads the folders from `settings.ini` |
| `tools/tables.py` | reads the large tables from your copy of the game |
| `tools/funcscan.py` | reads the original programs and finds their functions |
| `tools/libmatch.py` | finds the functions of the C library in the original |
| `tools/omf.py` | reads the object files that the compilers write |

The first six are the ones to run. The others are used by them.

## How it was made

All of it comes from reading and testing one copy of the game. No leaked source code, source port or other decompilation of the game was used. The analysis and the code were written with the help of an AI, Claude by Anthropic.

These programs helped. Only Capstone is needed for building; step 1 installs it.

| Program | Used for |
|---|---|
| [Ghidra](https://github.com/NationalSecurityAgency/ghidra), through [REA](https://github.com/morluto/rea) | the first overview of the programs |
| [Capstone](https://www.capstone-engine.org/) | reading the machine code: finding all functions, and showing where ours differs from the original |

## Legal

This is an unofficial project for preservation and study. It has no connection to Strategic Simulations, Event Horizon Software, GOG or anyone else who made or owns the game. *Veil of Darkness* and its parts belong to their owners.

No pictures, music, data files or programs of the game are in the repository, and none of the original compilers. The source does contain some of the game's short texts and small tables, because the compiler needs them in the code.
