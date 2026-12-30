# What the start says, and what stops it

Everything the game or its launcher can say before the title screen about the settings file, the settings folder, the player's own
files or the disc, and every way the start ends or refuses (m7-inimsg20a). The searches at the end find them again.

**Rule.** No state of the settings file or its folder stops the start, and the game writes only settings that are its own to write
(m7-inimsg20afix1). One decision is taken at the start, in `pc_settings_open` (`src/pc/features/settings/settings_open.c`):

- The settings file is a regular file that reads as settings: as always (a link to such a file elsewhere too; the 1.0 file aside).
- It is a damaged regular file, not a link, no other start is busy with it, and its folder can move a file to a name without ever
  replacing one: it is kept, whole, as `config-2.0.ini.damaged` (then `.damaged-2` ... `.damaged-99`), a fresh file is made at once,
  and one sentence says so. The next start finds a good file and says nothing.
- Anything else (the 2.0 and the 1.0 name are one file, in either direction, or cannot be told apart; a link to a damaged file or to
  nothing; a folder, a pipe or another special file at the name; no right to read it; no free backup name; no safe move; another copy
  of the game busy with the file): **nothing on the disk is touched for the whole session**. No move, no new file, no save from the
  launcher's Start, the Options screen or the key bindings (`pc_user_config_save` does nothing, `user_config.c`). The game plays with
  what could be read, else the defaults, and says one sentence ending in `No settings are saved this time, and no file was changed.`

The sentence is on the terminal and on a line above the launcher's Start button; a start that would skip the launcher opens it that one
time, because a window's start has no terminal. The 1.0 file is only ever read: copied once when it is a regular file of at most 1 MiB
that reads as settings, otherwise left alone and said once. A disc that is gone leads to the launcher's disc page with the reason. No
text sends a player to a file when a menu can do it. Lines are those of the commit that last changed this file.

## Who reads what

| Where | Linux | Windows |
| --- | --- | --- |
| launcher window | the line above Start, the disc page's status line | the same |
| terminal | stderr of `pc_game`; seen only when started from a terminal | the console window the program opens; `setup error` lines hold it open with "Press Enter to close this window." when the program owns the console |
| message box | none: the program opens no message box (search 2) | none |
| log only | none: the program writes no log file of its own | none |

## The settings file and its folder

| Text | Source | Seen | How a player gets there | Goes on without editing a file |
| --- | --- | --- | --- | --- |
| `The settings file could not be read (WHY). The game starts with the default settings. The old file is kept as PATH` with WHY one of `it is not a text file`, `nothing in it is a setting`, `it is too large`, `it cannot be read` | `settings_open.c:204` | launcher line and terminal, once | the file was overwritten by another program or saved as something else | yes: a fresh file is there at once (also when the player quits the launcher), Start plays and saves as always |
| `The settings file could not be read (WHY) and stays where it is (WHY2). The game starts with the default settings. No settings are saved this time, and no file was changed.` with WHY2 one of `it is a link`, `another copy of the game is using it`, `it changed while it was read`, `this folder has no safe way to rename a file`, `all 99 backup names are taken`, or the system's reason (`Permission denied`: a read-only folder) | `settings_open.c:220` | launcher line and terminal, every start while it lasts | a damaged file that is a link, or in a folder that takes no new name, or two starts at once | yes: Start plays with the defaults; nothing is saved that time. Lasting: remove the link or the damaged file |
| `The settings file could not be read (WHY). The game starts with the default settings. No settings are saved this time, and no file was changed.` with WHY one of `it is a folder`, `it is not a regular file` (a pipe, a device), `it is a link to a file that is not there`, or the system's reason (`Permission denied`) | `settings_open.c:160` | the same | something that is not a readable file has the settings' name | yes, the same way |
| `The settings file is the same file as the 1.0 settings file (one is a link to the other). The game starts with the settings in it. No settings are saved this time, and no file was changed.` (`cannot be told from the 1.0 settings file` when the system gives no identity for one of them; `with the default settings` when the file does not read as settings) | `settings_open.c:176` | the same | the player linked `config-2.0.ini` to `config.ini` or the other way round, as a link or a hard link | yes: Start plays with the 1.0 settings; version 1.0's file keeps every byte. Lasting: remove the link, the next start copies the 1.0 settings once |
| `The settings cannot be saved (cannot open config PATH: WHY). The game starts with the default settings.` (when the folder itself cannot be made: `cannot create player directory PATH: WHY`, `user_paths.c:126`; in an installed app `:115`, or `cannot use the folder of PATH: Windows does not let the app look at it`, `:133`) | `settings_open.c:131`, `pc_main.c:1890` | the same | there is no settings file and none can be made: the folder's place is a file, a read-only home | yes: Start says the next row's text when it has a choice to save, the second Start plays |
| `These settings could not be saved (WHY). Press Start again to play without saving them.` | `launcher.cpp:744` | launcher line under the notice | Start in the launcher when a file of the game's own cannot be written (not in a session that saves nothing: there Start plays at once) | yes: Start again |
| `The 1.0 settings were not taken over (WHY). The game starts with the default settings.` with WHY `cannot read the 1.0 settings PATH:` and `it is a folder`, `it is not a regular file`, `it is too large`, `it is not a text file`, `nothing in it is a setting` or the system's reason; or that the copy could not be made | `settings_open.c:122` (WHY from `settings_import.c:98`, `:114`, `:121`, `:126`, `:146`, `:149`) | launcher line and terminal, once: the fresh 2.0 file made with it ends the question | the 1.0 file is damaged, too large, not a file, or cannot be copied | yes: defaults; the 1.0 file is never changed or moved |
| `pc_game: config PATH:LINE: invalid KEY; using default` (`invalid section` for a section, `invalid line (expected key=value)` for a line without `=`) | `user_config.c:134` | terminal | a value out of range or of another kind; a key or a section this version does not know; a line cut in the middle of its key | yes: that value's default, the unknown line is passed over; the launcher's page sets a value |
| `pc_game: config PATH: SECTION.KEY has an input that another button needs; using default` | `features/options/bindings.c:240` | terminal | two buttons on one input | yes: the launcher's controls page |
| `pc_game: config PATH:LINE: KEY needs a drive and a folder (for example D:/Games/)`, `... two files fit this KEY: using "A" as version 1.0.1 did, not "B"` | `user_config.c:395`, `:398` | terminal | Windows: a path without a folder; letters 1.0 wrote differently | yes: the launcher's disc and card pages |
| `pc_game: settings copied once from the 1.0 file A to B` | `pc_main.c:1845` | terminal (stdout) | first 2.0 start beside a 1.0 | yes (information) |
| `pc_game: player config: PATH` | `pc_main.c:1848` | Windows console (stdout) | every Windows start | yes (information) |
| `pc_game: the settings could not be saved: WHY` | `pc_main.c:420` | terminal | an option changed in the game's Options screen, or a key bound there, cannot be written (not in a session that saves nothing: there the save is not tried) | yes: the game goes on and the option holds; it is saved again at the next close of the Options screen and when the game ends, and said again each time that fails |
| `pc_game: setup error: player settings: WHY` | `pc_main.c:1831` | terminal; **stops the start** | no place for the player's files can be named: neither `HOME` nor `XDG_CONFIG_HOME` (Windows: nor `APPDATA`) is set, or the path is longer than the program's limit (in an installed app, where the folder is the app's own: `the app's own folder for settings and memory cards is not known, or its name is too long`, `user_paths.c:68`) | no menu can help: there is no folder to keep a choice in. A desktop session always sets these. |

Unknown keys and sections get the terminal line above and are passed over (the launcher says nothing of them); an empty file, a
byte-order mark, UTF-16 (Notepad's "Unicode"), Windows line ends and a file cut in the middle are read as they are (a cut line
gives what is left of it, or its default).

## The disc

| Text | Source | Seen | How a player gets there | Goes on without editing a file |
| --- | --- | --- | --- | --- |
| `Select a CHD, CUE or PBP image.` | `launcher.cpp:771` | launcher disc page | first start | yes: Browse |
| `file not found. Choose it again.` and the other reasons of the disc check (`Choose a .chd, .cue or .pbp file, not a folder or device.`, `Cannot verify this disc. Choose Mega Man Legends (USA).`, a CUE's or a PBP's own error, a data track that is too short) | `src/pc/cd/cd_exe.c:165` (`pc_user_disc_check`; the texts at `:171`, `:175`, `:185`, `:194` to `:198`), shown by `launcher.cpp:785` | launcher disc page; the launcher opens for it also when it is switched off | the disc was moved, deleted, its drive is away | yes: Browse |
| `This path needs a drive and a folder (for example D:/Games/). Choose the disc again.` | `launcher.cpp:767` | launcher disc page | Windows: a path without a folder | yes: Browse |
| `pc_game: No disc chosen yet. Start without --no-launcher and --headless to choose one in the launcher, or give --chd FILE (.chd or .pbp) or --cue FILE. See GUIDE.` | `pc_main.c:1909` (`:1913` in a build without the launcher) | terminal; **stops the start** | no disc in the settings and the launcher switched off on the command line | yes: start without those options |
| `pc_game: PATH: REASON` | `pc_main.c:1927` | terminal; **stops the start** | `--headless` or `--no-launcher`, or a disc given with `--chd`/`--cue`, and the disc fails its check | with `--chd`/`--cue`: give the right file; without: start without those options |
| `pc_game: setup error: the disc image: "PATH" needs a drive and a folder (for example D:/Games/)` | `pc_main.c:1922` | terminal; **stops the start** | Windows, the launcher switched off on the command line | yes: start without those options |
| `pc_game: setup error: the disc image: PATH: REASON` | `pc_main.c:2028` | terminal; **stops the start** | the image passed its check and cannot be opened a moment later | start again |
| `pc_game: setup error: the disc image: no disc under the data root's disks/us; give --data-root, --cue or --chd` | `pc_main.c:2014` | terminal; **stops the start** | developer starts without `--play` | not a player's start |

## Other refusals before the title

| Text | Source | How a player gets there |
| --- | --- | --- |
| `pc_game: setup error: memory card: Card N: ...` (three texts: a path without a folder; a named card that is not there; a card whose file cannot be told) | `pc_main.c:1932`, `:1938`; texts `user_config.c:852`, `:856`, `:861` | the settings name a card file that is gone and the launcher did not open (switched off). With the launcher its card page refuses Start with the same text and offers the path. Not changed by m7-inimsg20a (carried). |
| `pc_game: setup error: --card1: PATH: the card is in use by another instance ...` (`--card2`) | `pc_main.c:2117`, `:2120` | a second copy of the game with the same card: the first goes on, the second ends. Meant: two programs must not write one card. |
| `pc_game: setup error: the memory cards: WHY` | `pc_main.c:2130` | the card file cannot be made (its folder takes no file) |
| `pc_game: setup error: launcher: WHY` | `pc_main.c:1880` | the launcher's window cannot be opened (no display, no video driver) |
| `pc_game: setup error: launcher disc path: PATH` | `pc_main.c:1868` | a `--chd`/`--cue` path longer than the limit |
| `pc_game: setup error: the picture: WHY` | `pc_main.c:2166` | the game's window or renderer cannot be made |
| `pc_game: setup error: data root: the path of the game's folder is too long. Move the folder to a shorter place, such as C:\Games` | `pc_main.c:1212` | Windows: the program's folder is very deep |
| `pc_game: setup error: start-up: cannot find the folder of the executable` | `pc_main.c:1257` | Linux release: `/proc/self/exe` cannot be read |
| `pc_game: setup error: ROCK_NEO.EXE: WHY` | `pc_main.c:2032` | the disc is not the game after all |
| a usage line | `usage()` in `pc_main.c` | a wrong option on the command line or in a shortcut |
| `A memory card path is too long or cannot be resolved.` | `launcher.cpp:734` | launcher, the line on its Memory cards page (Start is refused and that page opens); both systems. The player chooses the card file again with Browse, or clears the path for the default card. |
| `pc_game: setup error: --card1: PATH: N bytes, a memory card image is exactly 131072 bytes (a raw .mcd/.mcr file)` with, for a known other format, `; this looks like X file, which is not supported (convert it to a raw image first)` (Windows: `PATH: card must be an unchanged plain raw 131072-byte image (no reparse point or hard link)`) | `src/pc/card/card_host.c:432`, `src/pc/win/card_host_win.c:249`, said at `pc_main.c:2117`, `:2120` | terminal (Windows: the console window, held open); **stops the start**, after the launcher closed. The chosen card file is cut short, of another format, or (Windows) a link. No card is written. The player starts again and chooses another card on the launcher's Memory cards page, or converts the file. |
| `Card N: ` and one of the refusals of the next table | `launcher.cpp:724` | launcher, the line under the notice (Start is refused and the Memory cards page opens, where the same text stands under that card's field); both systems. A card this start uses cannot be used as it is. The player chooses another file with Browse, or clears the field for the default card. Nothing is saved or written. |
| `pc_game: setup error: --card2: PATH: Card 1 and Card 2 name the same card file`, `... a file of Card 1's card (its image, temporary file or lock) is a file of Card 2's card` (Windows: `the two cards have overlapping reserved names`, `the two cards are the same file`) | `card_host.c:536`, `:538`, `card_host_win.c:279`, `:280`, said at `pc_main.c:2117`, `:2120` | the same. Both slots name one file, or one slot's file is the other's temporary or lock file. The player starts again and gives the second slot another file on the Memory cards page. The other texts of the two card files (`card_host.c`: 67 `set_err` lines, `card_host_win.c`: 28 `error` lines) come out the same way, under `--card1:`, `--card2:` or `the memory cards:`, and are answered the same way. |
| `pc_game: setup error: the player settings: the file is also one of a memory card (its image, temporary file or lock)` (`the 1.0 player settings: ...`; `OPTION: the file is also one of the player settings` for an output option of the command line) | `pc_main.c:1144` (the names `:2103`) | terminal; **stops the start**. The settings name the settings file itself (or the 1.0 one) as a memory card, or a developer's output option names it: the game would write two things into one file. The player starts again and chooses a real card on the Memory cards page. The 2.0 and the 1.0 settings name being one file is not this refusal (the settings table above). |
| `pc_game: card N: there is no 1.0 card PATH: made a new, empty 2.0 card beside that name` | `pc_main.c:2134` | terminal (stdout); information, the start goes on. A player's first start, or a card path with no file yet. Nothing to do. |
| the launcher's Quit | `pc_main.c:1882` | the player closed the launcher: exit 0, no text |

### Under a card's field in the launcher (m7-cardbrowse20a)

The launcher's Memory cards page says under each card's field what the start will do with that path, for a typed path and for a file
chosen with Browse alike (`pc_card_look`, `src/pc/card/card_look.c`; the card host stays the judge at the start, and `pc_cardtest`
compares the two on every kind of file; whether the folders and files can be opened is asked of the card host's own opening,
`pc_cardhost_probe_player`, which opens and closes and makes nothing). The first seven lines are notes and the start goes on; the others are refusals: Start stays
in the launcher (the row `Card N: ` above). Nothing is written by the look. `NAME` is the file's name, `NAME-2.0` the 2.0 card
beside it.

| Text | Source | What it means for the player |
| --- | --- | --- |
| `This card holds N Mega Man Legends save(s) (US version). 2.0 copies it to "NAME-2.0" beside it at the first start and leaves this file unchanged.` | `card_look.c:346` | a card with saves the game will list |
| `There is no Mega Man Legends save from the US version on this card. It can still be used: 2.0 copies it to ...` | `card_look.c:343` | an empty card, or one with other games' or another region's saves |
| `This file has a memory card's size but is not a formatted card. It can be used: ... The game will offer to format the copy.` | `card_look.c:335` | 131,072 bytes that are no card |
| `"NAME-2.0" is already beside this file: 2.0 keeps playing on that card and does not copy "NAME" again. Neither file is overwritten.` | `card_look.c:303` | today's 2.0 card is kept |
| `2.0 keeps playing on its card "NAME-2.0" here. Nothing is overwritten.` | `card_look.c:307` | the same, the original file being gone |
| `There is no file "NAME" yet: 2.0 starts a blank card, "NAME-2.0".` | `card_look.c:312` | a new name |
| `Version 2.0 plays on its own copy of a card. At the first start it copies the file named here to NAME-2.0 beside it; the file itself is never changed.` | `launcher.cpp` (`draw_cards`) | the page's one sentence, always shown |
| `This file is N bytes. A memory card image is exactly 131,072 bytes (128 KB): choose a raw card file (.mcd, .mcr).` | `card_look.c:323` | **refusal**: wrong size |
| `This looks like a .gme file, not a raw memory card (it is N bytes). Export it as a raw 128 KB memory card (.mcd, 131,072 bytes) with a memory card manager, then choose that file.` (`.vmp`, `.psv`) | `card_look.c:321` | **refusal**: another format under a card's name |
| `A .gme file is not a raw memory card and cannot be used as it is. Export it as a raw 128 KB memory card ...` (`.vmp`, `.psv`) | `card_look.c:239` | **refusal**: another format, by its name |
| `"NAME" is one of 2.0's own card files (its name ends in -2.0). Choose the card without -2.0 in its name: 2.0 finds this file by itself and keeps playing on it.` | `card_look.c:231` | **refusal**: 2.0's own file |
| `"NAME-2.0" beside this card should be 2.0's own card, but it is not a memory card image. 2.0 does not touch it: move it away, or choose another card.` | `card_look.c:279` | **refusal**: the 2.0 name holds a folder, a link or a file of another size |
| `2.0's own card "NAME-2.0" beside this file cannot be read, so the game cannot play on it: allow reading it, move it away, or choose another card.` | `card_look.c:289` | **refusal**: the 2.0 card is there, of a card's size, and cannot be opened or read whole (no permission, a read that stops short or fails); the start would refuse it (`the card file is not readable and writable`, `cannot read the card file`) |
| `2.0's own card "NAME-2.0" beside this file is read-only, so the game cannot save on it: allow writing to it, move it away, or choose another card.` | `card_look.c:296` | **refusal**: the 2.0 card can be read but not written (its mode; on Windows its read-only mark); the start would refuse it the same way |
| `"NAME" is a folder, not a memory card file. Choose a file in it.`, `"NAME" on the way to this card is a file, not a folder.` | `card_look.c:267`, `:255` | **refusal** |
| `"NAME" is a link that leads nowhere, not a memory card file.`, `"NAME" on the way to this card is a link that leads nowhere.` | `card_look.c:271`, `:259` | **refusal**: a symbolic link without a target, as the card's name or as a folder on the way (the start: `a dangling symbolic link`) |
| `"NAME" cannot be looked at (no access to it or to its folder).`, `"NAME" cannot be read.` | `card_look.c:275`, `:330` | **refusal** |
| `The folder "NAME" on the way to this card cannot be opened for reading, so the game cannot use a card there: allow reading that folder, or choose a card in another folder.` | `card_look.c:146` | **refusal**: the card's folder, or a folder above it, does not let this user read it (Linux; the start: `cannot open the directory`). The files in it may be readable all the same: the game opens every folder on the way to its card. |
| `"NAME" on the way to this card is a link, not a real folder, and the game does not go through links to a card (a link that leads nowhere is one too): choose the card in its real folder.` | `card_look.c:151` | **refusal** (Windows): a folder on the way is a junction or a symbolic link, whether it leads to a folder or nowhere (the start: `this is a link to another folder`) |
| `"NAME" is a link that leads nowhere, not a memory card file.`, `"NAME" is a link, not a memory card file: choose a real card file, not a link to one.` | `card_look.c:157`, `:159` | **refusal** (Windows): the card's name is a link, wherever it leads; the first when the game finds no file under the name at all. A link that leads nowhere gets one of the two and is never called "no file yet" or a file of 0 bytes. |
| `"NAME-2.0" beside this card should be 2.0's own card, but it is a link. 2.0 does not touch it: move it away, or choose another card.` | `card_look.c:166` | **refusal** (Windows): the 2.0 name is a link |
| `"NAME" cannot be opened as a plain memory card file now (another program may have it open).`, `2.0's own card "NAME-2.0" beside this file cannot be opened as a plain memory card file now (another program may have it open): close that program, move the file away, or choose another card.` | `card_look.c:162`, `:171` | **refusal** (Windows): the start's own opening of the file fails for another reason than a link |
| `This path cannot be used for a memory card: REASON.`, `The game cannot get to this card (no access to it or to a folder on the way).` | `card_look.c:178`, `:181` | **refusal**: the card host cannot use the name at all (Windows, REASON in its words: a network or device path, a reserved name or character, a trailing dot or space), or cannot resolve it |
| `This names a folder. Add the card file's name.`, `This path is too long.` | `card_look.c:204`, `:208`, `:229` | **refusal** |
| `The selected path is too long.` | `launcher.cpp:825` | a chosen file's path does not fit the field; the field keeps what it had |

What the look does not say, because it is true only at the moment of the start: the card is in use by another running game (its
lock), its folder cannot be written, the 2.0 card is a second name of the chosen file (a hard link), or two cards name one file. The
card host says those at the start (the `--card1:` rows above).

The remaining `setup_error` calls (search 2) name developer options (`--ramhash`, `--spu-snaps`, `--flicker-log`, `--jev-log`,
`PC_*_DIR`, ...): no player's start has them.

## The searches

1. Texts: `grep -rnE '"[^"]*(\.ini|[Ss]ettings|config[ -]|player (settings|folder|files)|mml-pc)[^"]*"' src/pc --include=*.c --include=*.cpp --include=*.h`
   without the test programs (`grep -v "^src/pc/[a-z_/]*test"`): 59 lines at this commit (57 before the merges of m7-inimsg20ajoin, which brought the app folder's two lines in `user_paths.c`; 55 at m7-inimsg20a's last code commit, where
   this file said 53: the count of an earlier commit). Those that are not player texts are includes, path building in `user_paths.c`,
   the file's own comment lines, the launcher demo's test files, a window id; the others are in the tables above.
2. Refusals: `grep -rnE 'setup_error\(|pc_fatal|usage_error\(' src/pc --include=*.c --include=*.cpp`: 42 lines, all in `pc_main.c`
   (the function and 41 calls), and `grep -rnE 'SDL_ShowSimpleMessageBox|MessageBox[AW]?\(' src/pc`: 0 lines. The three refusals that
   do not go through `setup_error` are the bare `return 2` lines after a message at `pc_main.c:1909`, `:1927` and `:2028`.
3. What search 2 cannot see (m7-inimsg20afix1, the review's finding 15): a `setup_error` call says a text that a callee wrote, and the
   launcher refuses Start in its own words. The callees: `grep -nE 'set_err\(err' src/pc/card/card_host.c` (67 lines) and
   `grep -nE 'return error\(' src/pc/win/card_host_win.c` (32 lines), the card files' reasons; `grep -n 'snprintf(err' src/pc/game/pc_main.c`
   for the output conflict (`:1144`); the launcher: `grep -nE 'save_error = |disc_status = |card_message = ' src/pc/launcher/launcher.cpp`, and the lines under a card's field: `grep -n 'SAY(' src/pc/card/card_look.c`.

## Trying it

`tests/test_start_nowrite_live.py` starts the real game and the real launcher in made-up player folders whose settings are links, and
checks that every file is as before (m7-inimsg20afix1; the case tool `tools/pc/start_cases.py` of m7-inimsg20a left the tree with that
task: the standing check of a new player's start is m7-newstart20a's). `tests/test_start_messages.py`
does the same for the settings code alone, with the settings writers of every published program and 400 random files.
