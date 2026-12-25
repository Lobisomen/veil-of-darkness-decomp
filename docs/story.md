# The flags of the story

`game.story[]` holds 158 numbers of one byte. They say how far the story is. Three things use them: the program, the conversations (file `INTERACT`)
and the parts and doors of the rooms (file `ROOMS`). All were read from the installed game. The meanings come from what the player and the people say
when a flag is set or tested; nobody has checked them by playing.

A name in the second column is defined in `src/game.h`, because the program itself uses the flag. The others appear only in the files of the game.

## The prophecy, 00 to 16

One flag for each of its 23 lines: 0 = still open, 1 = come true, 2 = come true since the player last looked. F2 shows them (`prophecy_show`),
plays a sound for each new line and then turns every 2 into 1.

| Flag | Name | Comes true when |
|---|---|---|
| 00, 01 | `PROPHECY_BIRD`, `PROPHECY_DAMNED` | at the start (1) |
| 02, 03 | `PROPHECY_DENIAL`, `PROPHECY_TOOL` | at the start (2), so they are new when the player gets the prophecy |
| 04 | | the cursed man is alive again |
| 05 | `PROPHECY_SERVANT` | the dead servant is gone |
| 06 | | Natalia gets the potion |
| 07 | | Ambrose is cleared |
| 08, 09 | | the seven souls have what they want |
| 0a | `PROPHECY_HOUND` | the werewolf is dead |
| 0b | | its bounty is paid |
| 0c | | the secret of the cave is told |
| 0d | | the player has spoken with the prisoner of script 31 |
| 0e | | the player resists Kairn's eyes, because of the blindness |
| 0f | `PROPHECY_CLAW` | garlic keeps Kairn away. Back to 0 if the player takes it off |
| 10 | `PROPHECY_ATTACK` | holy water hits Kairn |
| 11 | `PROPHECY_LIGHT` | the box with the light is opened |
| 12 | | Kairn hears his true name |
| 13, 15, 16 | | never set |
| 14 | `PROPHECY_REST` | the coffin is nailed shut in time |

## The rest

| Flag | Name | Meaning |
|---|---|---|
| 17 | `NAME_KNOWN` | The player's name is known |
| 18 | `PROPHECY_KNOWN` | The player has the prophecy |
| 19 | `MAP_KNOWN` | The player has heard the way to the farm and may travel by the map |
| 1a | `CURSED_MAN` | 1 = his curse ends, 2 = ashes, 3 = alive again, 4 = he told where the plane is |
| 1b | | Ambrose is cleared, for the talk with him |
| 1d | | The player tried the back door of the shop |
| 1e | `TAVERN_NEWS` | How far the talk in the tavern is, 0 to 6 |
| 1f | | How far the talk with Kirill is |
| 20 | | Ivan has given the money |
| 21 | | Kirill has told about Kairn |
| 22 | `RIBBON_GIVEN` | The player has got the ribbon, or it lies in room 13 |
| 23 | | The goblet: 1 = Seth misses it, 2 = settled |
| 24 | | Seth has given a match |
| 25 | | The talk about revenge on Frank |
| 26 | | Maria has told the future |
| 27 | | Maria has given Eduard's key |
| 28 | | The voodoo doll is made |
| 29 | `ANDREI_KNOWN` | Christiana has told about Andrei |
| 2a | | The quill is taken |
| 2b | | Things blessed on this visit |
| 2c | | Vials of holy water bought, 10 at most |
| 2d | `CUP` | 1 = the priest has it and has raised the cursed man, 2 = bought back |
| 2e | | The lock of hair is lent |
| 2f | | The talisman is bought |
| 30 | | Candles bought, 2 at most |
| 31 | | Proofs against Kregorh, 0 to 3 |
| 32 | | The bounty for the werewolf is paid |
| 33 | `NATALIA` | 1 = she drank the potion, 2 = healed, 3 = her father's spirit gave its key |
| 34 | | The tooth is bought |
| 35 | | The healing potion is made |
| 36 | | The staff is carved |
| 37 | `BRIMSTONE_SMELL` | The player smells of brimstone, nobody talks to him |
| 38 | | Fennel seeds: 1 = offered, 2 = bought |
| 39 | | The garlic necklace is made |
| 3a | | Which plant is being sold, 1 to 5 |
| 3b | | The holy symbol is traded |
| 3c | | The horn is carved |
| 3d | | What is being bought in the shop |
| 3e to 43 | | Bought there: lamp, sack, nails, tobacco, elixir, torch |
| 44 | | The deal about the secret of the cave |
| 45, 46, 47 | | The smith has made: silver bullets, sword, bell |
| 48 to 4d | | The six brothers have: quill, dagger, coin, cap, violin, rapier |
| 4e | `SOULS_FREE` | All seven souls are at peace, their father too |
| 4f | | Kirill has given a pipe |
| 50 | | The hammer: 1 = asked back, 2 = Ivan gave it |
| 51 | `BLINDNESS` | Time left |
| 52 to 56 | | Doors that open in steps, in rooms 1c, 1e, 87, 86 and 8e: 0 = closed, 4 = open |
| 57 | `KREGORH_HANGED` | Kregorh is hanged and Ambrose cleared |
| 58 | `MUSICIAN_KILLED` | The musician of the tavern is dead |
| 59 | | Seth has told about the rapier |
| 5a | `WEREWOLF_SHOWN` | Sylva has changed |
| 5b, 5c, 64 | `PROTECTION`, `STRENGTH`, `VITALITY` | Time left |
| 5d | `COMBAT` | 0 = full, 1 = simplified, 2 = easy, FF = not chosen |
| 5e | `PRINT_TO_FILE` | Conversations go to the printer (0) or to a file (1) |
| 5f | | Which option is being changed |
| 60 | `BATTLE_TEXT_OFF` | No messages during fights |
| 61 | `GAME_OPTIONS` | Which menu: 0 = disk, 1 = game |
| 62 | `MAGNIFY` | Objects on the ground are drawn larger |
| 63 | `PRINTING` | Conversations are recorded |
| 65 | `MAY_DIG` | 1 until the player has dug in room 1 |
| 66 | `ROPE_TIED` | The rope is tied to the branch |
| 67 | | The place of the betony is told |
| 68 | `TRUE_NAME` | Which of seven names is Kairn's, drawn when the book is opened |
| 69 | `SERVANT_FREED` | The dead servant is gone |
| 6a | `WALL_PRIED` | The wall in room b7 is open |
| 6b | `COFFIN` | 1 = nailed shut in time, 2 = too late |
| 6c | `KAIRN` | 1 = he attacks, 2 = garlic keeps him away, 3 = he calls the statues |
| 6d | `KAIRN_SPEAKS` | Counts up to his first words |
| 6e | `KAIRN_WAITS` | Counts up to the statues |
| 6f | `KAIRN_LOSSES` | 3 = he must flee, 4 = he has fled |
| 70 | `KAIRN_HIT_BY` | 1 = holy water, 2 = the light |
| 71, 74 | | Holy water, his name: already used against him |
| 72 | `STATUES_ALIVE` | The statues move |
| 73 | | Annabelle has told about parsley |
| 75 | `DEIRDRE_FOUND` | 1 = found in her cell, 2 = her father knows |
| 76 | `CELL_KEY_GIVEN` | Kirill has given the key |
| 77 | | The player has been in the monastery |
| 78 | `MOVIE_13_SHOWN` | Film 13 was shown in room 70; a door there needs it |
| 79, 7a, 7b | | Sold to Annabelle, 2 at most: thistle, motherwort, mushrooms |
| 7c | | Josep has said that his candles are not ready |
| 7d | `COUNTDOWN` | To the end of the game, if the question from the manual was not answered |
| 7e | `DEIRDRE_PLACE` | Which of three rooms she is in |
| 7f | | The recipe of the healing potion is known |
| 80 | | Kregorh has said who he is |
| 81 | | A joke in the menu of options |
| 1c, 82 to 9d | | Not used |
