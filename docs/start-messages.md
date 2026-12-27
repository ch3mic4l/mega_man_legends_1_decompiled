# What the start says, and what stops it

Everything the game or its launcher can say before the title screen about the settings file, the settings folder, the player's own
files or the disc, and every way the start ends or refuses (m7-inimsg20a). Lines are those of the commit that added this file; the
two searches at the end find them again.

**Rule.** No state of the settings file or its folder stops the start. A file that cannot be read as settings is kept, whole, under
another name beside itself (`config-2.0.ini.damaged`, then `.damaged-2`, ...; never over an existing file), the game starts as if
there were no file, and says so once: on the terminal and on a line above the launcher's Start button. A start that would skip the
launcher opens it that one time, because a window's start has no terminal. A disc that is gone leads to the launcher's disc page
with the reason. No text sends a player to a file when a menu can do it. Code: `src/pc/features/settings/settings_open.c`
(`pc_settings_open`), `src/pc/game/user_config.c` (`pc_user_config_damaged`), `src/pc/game/pc_main.c`, `src/pc/launcher/launcher.cpp`.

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
| `The settings file could not be read (WHY). The game starts with the default settings. The old file is kept as PATH` with WHY one of `it is a folder`, `it is not a text file`, `nothing in it is a setting`, or the system's reason (`Permission denied`) | `settings_open.c:89` | launcher line and terminal, once | the file was overwritten by another program, saved as something else, lost its rights, or a folder took its name | yes: the launcher opens, Start plays and writes a new file |
| `The settings file could not be read (it is a link to the 1.0 settings file). The game starts with the 1.0 settings. The old file is kept as PATH` | `settings_open.c:77` | the same | the player linked `config-2.0.ini` to `config.ini` (Linux) | yes: the link is kept under the other name, the 1.0 settings are copied |
| `The settings file could not be read (WHY) and could not be moved aside (WHY2). The game starts with the default settings and cannot save them.` | `settings_open.c:83` (`:63` for the link) | launcher line and terminal, every start | the folder takes no new name: read-only folder, no rights to it | yes: the first Start says the next row's text, the second plays |
| `The settings cannot be saved (cannot open config PATH: WHY). The game starts with the default settings.` (when the folder itself cannot be made: `cannot create player directory PATH: WHY`, `user_paths.c:100`) | `settings_open.c:97`, `pc_main.c:1885` | the same | the settings folder cannot be made or written: its place is a file, a read-only home | yes, the same way |
| `These settings could not be saved (WHY). Press Start again to play without saving them.` | `launcher.cpp:571` | launcher line under the notice | Start in the launcher when the file cannot be written | yes: Start again |
| `The 1.0 settings were not taken over (WHY).` | `settings_open.c:70` (WHY from `settings_import.c:66`, `:82`, `:87`, `:107`, `:110`) | launcher line and terminal | the 1.0 file cannot be read or copied | yes: defaults |
| `pc_game: config PATH:LINE: invalid KEY; using default` (`invalid section` for a section, `invalid line (expected key=value)` for a line without `=`) | `user_config.c:134` | terminal | a value out of range or of another kind; a key or a section this version does not know; a line cut in the middle of its key | yes: that value's default, the unknown line is passed over; the launcher's page sets a value |
| `pc_game: config PATH: SECTION.KEY has an input that another button needs; using default` | `features/options/bindings.c:231` | terminal | two buttons on one input | yes: the launcher's controls page |
| `pc_game: config PATH:LINE: KEY needs a drive and a folder (for example D:/Games/)`, `... two files fit this KEY: using "A" as version 1.0.1 did, not "B"` | `user_config.c:393`, `:396` | terminal | Windows: a path without a folder; letters 1.0 wrote differently | yes: the launcher's disc and card pages |
| `pc_game: settings copied once from the 1.0 file A to B` | `pc_main.c:1839` | terminal (stdout) | first 2.0 start beside a 1.0 | yes (information) |
| `pc_game: player config: PATH` | `pc_main.c:1842` | Windows console (stdout) | every Windows start | yes (information) |
| `pc_game: the settings could not be saved: WHY` | `pc_main.c:417` | terminal | an option changed in the game's Options screen cannot be written | yes: the game goes on, the option holds until it ends |
| `pc_game: setup error: player settings: WHY` | `pc_main.c:1826` | terminal; **stops the start** | no place for the player's files can be named: neither `HOME` nor `XDG_CONFIG_HOME` (Windows: nor `APPDATA`) is set, or the path is longer than the program's limit | no menu can help: there is no folder to keep a choice in. A desktop session always sets these. |

Unknown keys and sections get the terminal line above and are passed over (the launcher says nothing of them); an empty file, a
byte-order mark, UTF-16 (Notepad's "Unicode"), Windows line ends and a file cut in the middle are read as they are (a cut line
gives what is left of it, or its default).

## The disc

| Text | Source | Seen | How a player gets there | Goes on without editing a file |
| --- | --- | --- | --- | --- |
| `Select a CHD or CUE image.` | `launcher.cpp:598` | launcher disc page | first start | yes: Browse |
| `file not found. Choose it again.` and the other reasons of the disc check (`Cannot verify this disc. Choose Mega Man Legends (USA).`, a CUE's own error) | `user_config.c` (`pc_user_disc_check`), shown by `launcher.cpp:612` | launcher disc page; the launcher opens for it also when it is switched off | the disc was moved, deleted, its drive is away | yes: Browse |
| `This path needs a drive and a folder (for example D:/Games/). Choose the disc again.` | `launcher.cpp:594` | launcher disc page | Windows: a path without a folder | yes: Browse |
| `pc_game: No disc chosen yet. Start without --no-launcher and --headless to choose one in the launcher, or give --chd FILE or --cue FILE. See GUIDE.` | `pc_main.c:1903` (`:1907` in a build without the launcher) | terminal; **stops the start** | no disc in the settings and the launcher switched off on the command line | yes: start without those options |
| `pc_game: PATH: REASON` | `pc_main.c:1921` | terminal; **stops the start** | `--headless` or `--no-launcher`, or a disc given with `--chd`/`--cue`, and the disc fails its check | with `--chd`/`--cue`: give the right file; without: start without those options |
| `pc_game: setup error: the disc image: "PATH" needs a drive and a folder (for example D:/Games/)` | `pc_main.c:1916` | terminal; **stops the start** | Windows, the launcher switched off on the command line | yes: start without those options |
| `pc_game: setup error: the disc image: PATH: REASON` | `pc_main.c:2022` | terminal; **stops the start** | the image passed its check and cannot be opened a moment later | start again |
| `pc_game: setup error: the disc image: no disc under the data root's disks/us; give --data-root, --cue or --chd` | `pc_main.c:2008` | terminal; **stops the start** | developer starts without `--play` | not a player's start |

## Other refusals before the title

| Text | Source | How a player gets there |
| --- | --- | --- |
| `pc_game: setup error: memory card: Card N: ...` (three texts: a path without a folder; a named card that is not there; a card whose file cannot be told) | `pc_main.c:1926`, `:1932`; texts `user_config.c:857`, `:861`, `:866` | the settings name a card file that is gone and the launcher did not open (switched off). With the launcher its card page refuses Start with the same text and offers the path. Not changed by m7-inimsg20a (carried). |
| `pc_game: setup error: --card1: PATH: the card is in use by another instance ...` (`--card2`) | `pc_main.c:2110`, `:2113` | a second copy of the game with the same card: the first goes on, the second ends. Meant: two programs must not write one card. |
| `pc_game: setup error: the memory cards: WHY` | `pc_main.c:2123` | the card file cannot be made (its folder takes no file) |
| `pc_game: setup error: launcher: WHY` | `pc_main.c:1874` | the launcher's window cannot be opened (no display, no video driver) |
| `pc_game: setup error: launcher disc path: PATH` | `pc_main.c:1862` | a `--chd`/`--cue` path longer than the limit |
| `pc_game: setup error: the picture: WHY` | `pc_main.c:2156` | the game's window or renderer cannot be made |
| `pc_game: setup error: data root: the path of the game's folder is too long. Move the folder to a shorter place, such as C:\Games` | `pc_main.c:1207` | Windows: the program's folder is very deep |
| `pc_game: setup error: start-up: cannot find the folder of the executable` | `pc_main.c:1252` | Linux release: `/proc/self/exe` cannot be read |
| `pc_game: setup error: ROCK_NEO.EXE: WHY` | `pc_main.c:2027` | the disc is not the game after all |
| a usage line | `usage()` in `pc_main.c` | a wrong option on the command line or in a shortcut |
| the launcher's Quit | `pc_main.c:1876` | the player closed the launcher: exit 0, no text |

The remaining `setup_error` calls (search 2) name developer options (`--ramhash`, `--spu-snaps`, `--flicker-log`, `--jev-log`,
`PC_*_DIR`, ...): no player's start has them.

## The searches

1. Texts: `grep -rnE '"[^"]*(\.ini|[Ss]ettings|config[ -]|player (settings|folder|files)|mml-pc)[^"]*"' src/pc --include=*.c --include=*.cpp --include=*.h`
   without the test programs (`grep -v "^src/pc/[a-z_/]*test"`): 53 lines. Those that are not player texts are includes, path building in
   `user_paths.c`, the file's own comment lines, the launcher demo's test files, a window id; the others are in the tables above.
2. Refusals: `grep -rnE 'setup_error\(|pc_fatal|usage_error\(' src/pc --include=*.c --include=*.cpp`: 42 lines, all in `pc_main.c`
   (the function and 41 calls), and `grep -rnE 'SDL_ShowSimpleMessageBox|MessageBox[AW]?\(' src/pc`: 0 lines. The three refusals that
   do not go through `setup_error` are the bare `return 2` lines after a message at `pc_main.c:1903`, `:1921` and `:2022`.

## Trying it

`tests/test_start_nowrite_live.py` starts the real game and the real launcher in made-up player folders whose settings are links, and
checks that every file is as before (m7-inimsg20afix1; the case tool `tools/pc/start_cases.py` of m7-inimsg20a left the tree with that
task: the standing check of a new player's start is m7-newstart20a's). `tests/test_start_messages.py`
does the same for the settings code alone, with the settings writers of every published program and 400 random files.
