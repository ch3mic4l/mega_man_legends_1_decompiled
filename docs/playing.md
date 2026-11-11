# Playing on Linux

Build from your own NTSC-U Mega Man Legends disc (SLUS-00603), following
[Build and run from your own disc](building-from-your-disc.md#first-build). That guide covers CHD
and BIN/CUE inputs and the initial extraction needed for the build. The game opens your image read-only.

## First run

Run the built program with no arguments, using its absolute path if you are outside the checkout:

```sh
/path/to/MML1/build/pc/pc_game
```

The first run creates a commented config file and prints its path with instructions for choosing your
disc. Set `disc` there, then run again. The game opens a window with keyboard/gamepad input and sound.
Close the window or press Escape to quit; F11 toggles desktop fullscreen.

Known release blocker from the Linux dry run: closing a window can print `free(): invalid pointer`
and abort during audio cleanup, after `pc_game: window closed`. This reproduced both at the title
and after New Game. The backtrace reaches `SDL_DestroyAudioQueue` from `pc_audio_close` after video
shutdown has called `SDL_Quit`. Clean shutdown still needs a runtime fix before release.

At the title, press Return (Start), then use the arrow keys to choose New Game and Z (Cross)
to confirm the menus. Wait through the opening scene, or use Start to skip it. The first ruin
then shows the player, HUD and Roll's tutorial messages; Z also advances those messages.
Keep the default controls below in mind: the arrow keys move, and Q/W (L1/R1) turn.

If an X11 launch exits with `X_GLXCreateContext` / `BadValue` on a remote or restricted display,
try SDL's EGL context path and software renderer:

```sh
SDL_VIDEO_DRIVER=x11 SDL_VIDEO_FORCE_EGL=1 SDL_RENDER_DRIVER=software /path/to/MML1/build/pc/pc_game
```

This still opens a desktop window and uses the same player settings. If no desktop is available,
the bounded headless command at the end of this guide can check startup; it does not verify display,
keyboard/gamepad interaction or audible output.

To choose an image for one run, use player mode explicitly:

```sh
/path/to/MML1/build/pc/pc_game --play --chd /path/to/MEGAMAN_LEGENDS.chd
# Or: --play --cue /path/to/MML.cue
```

No arguments and `--play` use player settings. Existing invocations with flags and no `--play`, including
`make pc-game` and `tools/pc/game_run.py`, retain their developer defaults: headless unless `--window`,
repository disc fallback, and the existing card paths. Use `--play` when adding options to a player run.

## Config and saves

Config is `$XDG_CONFIG_HOME/mml-pc/config.ini`, falling back to `$HOME/.config/mml-pc/config.ini`.
Player card 1 is `$XDG_DATA_HOME/mml-pc/card1.mcd`, falling back to
`$HOME/.local/share/mml-pc/card1.mcd`. Empty or relative XDG directory values use the HOME fallback.
Config directories are created on first run; data directories and a blank card are created when the
persistent card is first opened. Back up the card while the game is closed. Card 2 is absent by default;
explicit `--card1 PATH` / `--card2 PATH`, scratch and disabled-card options still work (see
[Memory cards](pc-card.md#memory-card)). Developer card defaults remain under `mml-port/cards/`.

For example:

```ini
[game]
disc=/absolute/path/to/MEGAMAN_LEGENDS.chd
scale=2
fullscreen=false
audio_latency=67

[keyboard]
cross=Space
start=Return

[gamepad]
cross=south
l2=left_trigger
```

| `[game]` key | Value and default |
| --- | --- |
| `disc` | CHD or CUE filename; no default. Relative paths are relative to the config directory. `--chd` / `--cue` overrides it. |
| `scale` | Integer 1–8; default 2 (640 × 480 initially). `--scale N` overrides it. |
| `fullscreen` | `true` / `false` or `1` / `0`; default false. `--fullscreen` starts fullscreen; F11 toggles it. |
| `audio_latency` | Integer 20–180, in milliseconds; omitted uses the backend's 66.7 ms trough target. `--audio-latency MS` overrides it. |

Keys and section names are case-sensitive. Spaces around keys and values are trimmed; spaces inside
paths are preserved. Do not quote paths or use `~` expansion. Blank lines and whole lines starting with
`#` or `;` are ignored; trailing comments are not supported. Invalid entries warn on one line and use
the default. Unknown keys or sections also warn. Settings are loaded at startup, so restart after edits.

## Controls

The config keys in the first column work in both `[keyboard]` and `[gamepad]`. Missing entries keep
these defaults. Keyboard values are SDL scancode names, such as `Z`, `Space`, `Return`, `Right Shift`
or `Up`. Gamepad values are SDL mapping names, such as `a`, `b`, `x`, `y`, `back`, `start`, `leftstick`,
`rightstick`, `leftshoulder`, `rightshoulder`, `dpup`, `dpright`, `dpdown`, `dpleft`; the positional aliases
`south`, `east`, `west`, `north` and the axes `left_trigger`, `right_trigger` also work. `none` disables a
binding. Escape and F11 are reserved for the window.

| PS1 button / config key | Keyboard | SDL gamepad |
| --- | --- | --- |
| `up`, `right`, `down`, `left` | Arrow keys | D-pad; left stick also supplies directions |
| `cross` | Z | South (A) |
| `circle` | X | East (B) |
| `square` | A | West (X) |
| `triangle` | S | North (Y) |
| `l1`, `r1` | Q, W | Left, right shoulder |
| `l2`, `r2` | 1, 2 | Left, right trigger |
| `start` | Return or keypad Enter | Start |
| `select` | Right Shift | Back / Select |
| `l3`, `r3` | Unbound | Left, right stick click |

Each configured button replaces its default binding (including both Enter keys for Start). Several
buttons may share a source. Left-stick directions remain active alongside configured digital D-pad
bindings. The bindings change host input only; the game's controls and menus are unchanged.

For a bounded headless check using the player config and paths:

```sh
/path/to/MML1/build/pc/pc_game --play --headless --frames 2 --card1-scratch
```

This suppresses the configured window, scale, fullscreen and audio-device latency. The scratch-card
option keeps the persistent card untouched. Further developer options are in [commands.md](commands.md).
