# Playing on macOS

This page covers the macOS player paths, disc selection, command-line overrides and backups. The
launcher pages, config keys, controls and troubleshooting in [Playing on Linux](playing.md) apply to
macOS too; the only difference is where player settings and cards live by default.

## Config and saves

On macOS the player files live in the standard Application Support folder for the app:

- Config: `~/Library/Application Support/Mega Man Legends PC/config.ini`
- Card 1: `~/Library/Application Support/Mega Man Legends PC/card1.mcd`
- Card 2 (when enabled): `~/Library/Application Support/Mega Man Legends PC/card2.mcd`

The config folder is created when you first save from the launcher or start directly; a blank card
file is created when the persistent card is first opened. The game opens the disc image read-only.
Disc and card paths in the config file that are not absolute are resolved from the config directory,
so relative paths stay inside `~/Library/Application Support/Mega Man Legends PC/`.

An absolute `XDG_CONFIG_HOME` or `XDG_DATA_HOME` overrides its own default root on macOS too, for
tests or portable setups. Those roots keep the Linux layout: `$XDG_CONFIG_HOME/mml-pc/config.ini`
and `$XDG_DATA_HOME/mml-pc/card1.mcd` (and `card2.mcd`). Empty or relative XDG values are ignored
and use the native Application Support location. The two variables are independent: setting only
one moves only that file group. `HOME` must be absolute when the native location is used.

## Disc selection and CLI overrides

Run the built program with no arguments (using its absolute path if you are outside the checkout) to
open the launcher and choose your CHD or BIN/CUE image under **Disc**:

```sh
/path/to/MML1/build/pc/pc_game
```

Start directly with a disc for one run:

```sh
/path/to/MML1/build/pc/pc_game --play --chd /path/to/MEGAMAN_LEGENDS.chd
# Or: --play --cue /path/to/MML.cue
```

`--chd` / `--cue` override the configured `[game] disc` value. `--launcher` opens the launcher even
when a disc is set; `--no-launcher` starts directly with the configured disc. If no disc is set,
the first-run message names the config file created under Application Support and shows how to set
`disc=` or pass `--chd` / `--cue`. `--no-launcher`, `--play --headless` and the launcher all use the
same native config and card paths.

Card overrides keep their existing behavior: `--card1 PATH` / `--card2 PATH` choose a card file for
one run, `--no-card1` / `--no-card2` disable a slot, and `--card1-scratch` / `--card2-scratch` play
from memory without writing the persistent card. In the config file, `[cards] card1=` and
`card2_path=` also accept relative paths beside the config file. Use `--card1-scratch` for a bounded
headless check that leaves your own card untouched:

```sh
/path/to/MML1/build/pc/pc_game --play --headless --frames 2 --card1-scratch \
  --chd /path/to/MEGAMAN_LEGENDS.chd
```

Developer invocations (`--card1` defaults from `tools/pc/game_run.py`, `make pc-game`, etc.) keep
their existing `mml-port/cards/` paths under the XDG data root; only player mode uses the
Application Support folder.

## Backups

Quit the game before backing up or replacing a card; the card is written back on exit. Copy
`config.ini` (controls, display, audio and launcher settings), `card1.mcd` and, if used,
`card2.mcd` from `~/Library/Application Support/Mega Man Legends PC/` to a backup location. To
restore, quit the game and copy the files back to the same folder, keeping the card files at their
full 131,072-byte size. Scratch cards (`--cardN-scratch`) never modify the files on disk.
