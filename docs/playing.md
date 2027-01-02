# Playing on Linux

Build from your own NTSC-U Mega Man Legends disc (SLUS-00603), following
[Build and run from your own disc](building-from-your-disc.md#first-build). That guide covers CHD
and BIN/CUE inputs and the initial extraction needed for the build. The game opens your image read-only.

## First run

Run the built program with no arguments, using its absolute path if you are outside the checkout:

```sh
/path/to/MML1/build/pc/pc_game
```

The launcher opens on a normal desktop start. Choose your disc and select **Start** to save
your settings and open the game. Escape opens START in play and backs out one step in that menu. It also leaves the map, and goes back one step on the save screen, in the Support Car and in a shop's list. At a question it does what Triangle does: where the game lets you back out it takes the last answer (No), elsewhere nothing. Choose Quit game, then Yes to leave. At the title use Escape or Select for the same question. Escape backs out of Options and Continue. No keeps playing. Closing the window quits immediately. F11 toggles
desktop fullscreen. The taskbar and window switcher list the launcher and the game as
**Mega Man Legends 2.0**, with a blue `MML` icon (a source build's program is `build/pc/pc_game`; in the
release archive it is called `Mega Man Legends`). GNOME's dock
and app grid (and other desktops on Wayland) take the name and icon from a desktop entry instead;
see "Dock name and icon" below.

After Start the game reads its first files from the disc and has no picture of its own yet. During
that time the window shows **Loading...** at the bottom right, in the game's own font (read from your
disc). It goes away when the game draws its first picture. Later loads look as they do on the PlayStation.

At the title, press Return (Start) or click, then use W and S or the arrow keys to choose New Game and Space (Cross)
or a click to confirm the menus. Wait through the opening scene, or press Start once to skip it. The first ruin
then shows the player, HUD and Roll's tutorial messages; Space or a click also advances those messages.
Keep the default controls below in mind: W, A, S and D move, the mouse aims and its left button fires.
With control scheme 1.0 the arrow keys move, Q/W (L1/R1) turn and Z is Cross.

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
# A PBP: either option takes it
/path/to/MML1/build/pc/pc_game --play --chd /path/to/game.pbp
```

PBP files made by PSXPackager or popstation work; encrypted PBP files and those pop-fe makes by
default do not: use a CHD or CUE for those.

No arguments, `--play`, and `--launcher` use player settings. Existing developer invocations, including
`make pc-game` and `tools/pc/game_run.py`, retain their developer defaults: headless unless `--window`,
repository disc fallback, and the existing card paths. Use `--play` when adding options to a player run.

## Launcher

The launcher opens at 800x660. The banner spans the full window width at its own proportions
(267 px tall at the default width) and follows the window when you resize it; on a short window
the page area scrolls.

- **Disc** opens the system file picker, or the built-in browser when the system picker is
  unavailable. Choose your own US CHD, CUE or PBP, or choose a previously used image from the recent
  list. Start becomes available when the executable fingerprint matches.
- **Display** sets the monitor, pixel filter, aspect or scaling mode, window scale and fullscreen.
- **Audio** sets the device latency, volume and mute. Latency 0 uses the backend default.
- **Controls** captures the next keyboard key or controller input for a selected binding.
  Each button shows its input; a binding left at its default shows the default input (for
  example `Up`, `a`, or both of Start's keys, `Return, Keypad Enter`), and
  `None` when there is no default. An input another button has is swapped with it, and the page
  says so. Reset restores the default for one binding. Reset all restores the whole layout.
- **Memory cards** sets card 1's path and optionally enables card 2 with its own path.
  Relative paths are resolved beside the config file. **Browse** beside each field lists the
  card files of a folder (`.mcd`, and `.mcr`, `.mc` or `.bin` of a card's size), as on the disc page.
  Under the field the launcher says what the game will do with that file: see
  [Bring a save from an emulator](#bring-a-save-from-an-emulator).
- **Advanced → Renderer** selects the SDL driver (default `auto`). The game's **Graphics → Renderer** selects Original or High resolution on restart. Advanced also lets you skip the launcher on later starts and choose an **Upscaler** (Off, FSR 1, FSR 2.3 or FSR 3.1; choices that cannot be used show their reason) and, for FSR 2.3 and 3.1, the **Upscaler quality**.

Use Tab and Enter or the gamepad's directional pad and confirm button to navigate. For a
native file picker, close the picker first to return to the launcher. Quit, Escape and the
window close control leave the config file as it was.

Use `--launcher` to open the launcher even with a disc argument or with Skip enabled.
Holding Shift at startup also overrides Skip when the desktop driver exposes the startup
modifier state. Shift may go undetected if the game has no focused window, which is
expected on Wayland. Use `--launcher` in that case. An explicit `--chd` or `--cue`
starts directly by default. `--no-launcher` starts directly using the configured
disc if needed. Headless runs go directly to the game.

### My disc image is refused

If Skip is on and the saved disc no longer works, the launcher opens again.
Choose your US Mega Man Legends **.chd**, **.pbp** or the small **.cue** text file.
Extract archives first. For a CUE, check that each FILE name matches its BIN
exactly, including upper and lower case, and that all the files are readable.
Save UTF-16 sheets as UTF-8. A line number points to the part to check
against the original sheet.

The player accepts a MODE2/2352 data track and raw AUDIO tracks in one BIN or separate BIN files.
If the data track is incomplete, make a fresh copy from your disc. Changing
the numbers in the sheet won't move the data.

### Dock name and icon

GNOME's dock, the app grid and other Wayland desktops name a window after an installed desktop
entry that matches its app id (`org.mml1.MegaManLegends20`); without one they show a generic gear
icon. To add one, run once:

```sh
/path/to/pc_game --install-desktop
```

(in the release archive the program is `"Mega Man Legends"`). It writes the entry and its icons into
your own `$XDG_DATA_HOME` (default `~/.local/share`), without `sudo`; nothing is installed unless you
ask. It also puts a **Mega Man Legends 2.0** shortcut with the desktop icon (white **MML1** on cyan) on your
desktop (your desktop folder as `xdg-user-dir DESKTOP` names it, usually `~/Desktop`; without one it
says so and skips it). If GNOME shows the shortcut greyed out, right-click it and choose **Allow
Launching** (the install already asks `gio` to mark it trusted, which GNOME usually accepts). After
that, start the game from the app grid or the desktop (**Mega Man Legends 2.0**) or as before. The entry
starts the program that wrote it: if you move that program, run `--install-desktop` again from its
new place. `--uninstall-desktop` removes the entry, the icons and the desktop shortcut. GNOME may need
the app restarted, and on some setups a log-out, to pick up a new icon. The running game's own window
icon stays white **MML** on blue. Windows needs none of this: `Mega Man Legends.exe` carries the
desktop icon itself.

A program file cannot carry its own icon on Linux. Instead, each time the launcher opens on your
desktop, the program makes sure the 256-pixel desktop icon exists under
`$XDG_DATA_HOME/icons/hicolor/256x256/apps/` and sets it as the program file's custom icon
(`gio set ... metadata::custom-icon`, silently; nothing else is installed). GNOME Files shows it the
next time it reads the folder: press **F5** (or reopen the folder) if a Files window was already open;
if Files still shows an older picture, quit it with `nautilus -q` and open it again (it caches icon
images). Copying the program to another place starts without the icon until the launcher has opened
there once.

In a source checkout `make install-desktop` (and `make uninstall-desktop`) does the same for
`build/pc/pc_game`, without the desktop shortcut.

## Config and saves

Config is `$XDG_CONFIG_HOME/mml-pc/config-2.0.ini`, falling back to `$HOME/.config/mml-pc/config-2.0.ini`
(Windows with HOME unset: `%APPDATA%\mml-pc\config-2.0.ini`).

The game starts whatever state that file is in. If it cannot be read as settings (another program wrote over it), the game keeps it
beside itself as `config-2.0.ini.damaged`, makes a fresh file, starts with the default settings and says so once, on a line above
the launcher's Start button. A link to a good settings file somewhere else is read, and saved through, like a file of its own. If the
file is not the game's own to change (it is a link to a damaged or missing file, it is version 1.0's settings under a second name
or through a link, it is a folder or cannot be read, or it is damaged and cannot be moved aside), the game changes nothing on the
disk, plays with what it could read or the defaults, saves no settings that time and says so. A good settings file in a folder that
cannot be written is read as usual; when the game later tries to save a setting, it says that it could not, keeps the change for the
session, and tries again when you next close Options and when the game exits.
If the disc was moved or deleted, the launcher opens on its disc page: choose it again.
Every such message: [start-messages.md](start-messages.md).

### Beside an installed 1.0

You can keep 1.0 and play either one: put each in its own folder. Version 2.0 has its own settings file, memory cards, app menu
entry and desktop shortcut. If 2.0 has no settings yet, it can copy your 1.0 settings (`config.ini`, same folder).
Each card is imported separately when first used. If you enable card 2 later, its 1.0 saves can be copied then.
After import the copies are independent. Saving in 2.0 leaves your 1.0 files alone. To copy the 1.0 settings again, delete `config-2.0.ini`.
On a file system that cannot add a file without the risk of replacing one, 2.0 leaves the settings uncopied, says so in its output
and starts with its defaults.
On Windows, 1.0 and 1.0.1 wrote letters such as é differently. The copy keeps the cards and the disc 1.0 used. If the settings name
a card with such letters and neither its 1.0 nor its 2.0 card is there, or its drive is missing, 2.0 says so and makes no card: connect
the drive, put the card back, choose another path in the launcher, or start a new card of that name with `--card1 PATH`
(`--card2 PATH`).
On Windows a card or disc path needs a drive and a folder (`D:/Games/card.mcd`, not `D:card.mcd`). If the settings hold one without a
folder, the launcher opens and says so at that field, and Start stays off until a path this start needs is repaired; without the
launcher the start is refused. No card is made in its place.

Both window titles show **Mega Man Legends 2.0**. A preview also identifies itself in the title.
The launcher also shows the version and commit. Use `pc_game --version` to see the same details printed at startup.

### Where 2.0 saves

Card 1 is `$XDG_DATA_HOME/mml-pc/card1-2.0.mcd`, falling back to
`$HOME/.local/share/mml-pc/card1-2.0.mcd`. Windows also falls back to
`%APPDATA%\mml-pc` when HOME is unset. Card 2, if enabled, uses `card2-2.0.mcd`.
Back up these files while the game is closed.

Keep your existing card settings. The launcher, config and `--card1` or `--card2` take the
original name, such as `my.mcd` (an already suffixed name is refused). Version 2.0 saves beside it in `my-2.0.mcd`, even with all
options off. On first use it copies the whole original card, marking imported saves, or starts
blank if the original is missing (and says so in its text output). It leaves the original unchanged. If import fails, close
other instances and check the original file and available space before retrying.
Scratch mode never saves changes. Developer defaults remain under `mml-port/cards/`.

### Bring a save from an emulator

A save made with the US disc in an emulator can be played on. The card must be a raw memory card image: one file of exactly
131,072 bytes (128 KB), which is what most emulators write (`.mcd`, `.mcr`).

1. Close the emulator, so that its card file is complete.
2. In the launcher open **Memory cards** and press **Browse** beside Card 1. Go to the emulator's card folder and choose the card.
   DuckStation, for example, keeps its cards in the folder `memcards` of its data folder, as `shared_card_1.mcd` or, with a card
   per game, as `Mega Man Legends (USA)_1.mcd`.
3. Read the line under the field. `This card holds 1 Mega Man Legends save (US version).` is what you want to see. A card without
   such a save can be used too, as an empty one; the line says so.
4. Press Start and choose Continue on the title screen.

Version 2.0 never writes to the card you chose. At the first start it copies it to a file of its own beside it, with `-2.0` in the
name (`Mega Man Legends (USA)_1-2.0.mcd`), and saves there from then on; the emulator keeps its card as it was. The copy is made
once. If the `-2.0` file is already there, 2.0 keeps playing on it and does not copy again, and the launcher says so
(`... is already beside this file: 2.0 keeps playing on that card ...`): saves made in the emulator after the first copy do not
arrive. To bring them over, first move your `-2.0` card away (it holds your 2.0 saves), then start again.

What cannot be used, and what the launcher says at the field:

- A file that is not 131,072 bytes: it says the file's size. Choose the raw card file.
- A `.gme`, `.vmp` or `.psv` file (other tools' and consoles' save formats): export the card as a raw 128 KB memory card
  (`.mcd`) with a memory card manager, then choose that file.
- A file whose name ends in `-2.0`: that is 2.0's own card. Choose the card without `-2.0` in its name.
- A save of another region's disc is not listed by the game: only the US version's saves are.

A path typed into the field is checked the same way as a chosen one.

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
| `disc` | CHD, CUE or PBP filename; no default. Relative paths are relative to the config directory. `--chd` / `--cue` overrides it. |
| `scale` | Integer 1–8; default 2 (640 × 480 initially). `--scale N` overrides it. |
| `fullscreen` | `true` / `false` or `1` / `0`; default false. `--fullscreen` starts fullscreen; F11 toggles it. |
| `audio_latency` | Integer 20–180, in milliseconds; omitted uses the backend's 66.7 ms trough target. `--audio-latency MS` overrides it. |

| Section | Key | Value and default |
| --- | --- | --- |
| `[display]` | `monitor` | Integer 0–2,147,483,647. Default 0 for the primary display. Positive numbers select a display in SDL's enumeration order, starting at 1. A display that is missing at startup falls back to the primary. On Wayland the compositor places windowed windows. |
| `[display]` | `filter` | `nearest` (default) or `linear` for texture scaling. |
| `[display]` | `fit` | `4:3` (default) letterboxes the game picture. `integer` scales in whole multiples and `stretch` fills the window. |
| `[display]` | `renderer` | `auto` (default) or a renderer compiled into SDL. The Linux static build provides `opengl`, `opengles2`, `vulkan`, `gpu` and `software`. `SDL_RENDER_DRIVER` overrides this setting. Startup can fall back to software. |
| `[audio]` | `volume` | Integer 0–100, default 100. Controls the output device. |
| `[audio]` | `mute` | 0 (default) or 1 to silence the device. WAV recordings use the original samples. |
| `[cards]` | `card1` | Path to the first card. Empty by default, using the player card path above. `--card1 PATH` or `--no-card1` overrides it. |
| `[cards]` | `card2` | 0 (default) leaves port 2 empty. 1 enables it. `--card2 PATH` enables it for one run and `--no-card2` disables it. |
| `[cards]` | `card2_path` | Path to the second card when enabled. Empty by default, using `card2-2.0.mcd` beside the default card 1 path. |
| `[launcher]` | `skip` | Launcher preference, 0 (default) or 1. |
| `[launcher]` | `recent1` | Most recent disc path. Empty by default. |
| `[launcher]` | `recent2` | Second recent disc path. Empty by default. |
| `[launcher]` | `recent3` | Third recent disc path. Empty by default. |
| `[launcher]` | `recent4` | Fourth recent disc path. Empty by default. |
| `[launcher]` | `recent5` | Fifth recent disc path. Empty by default. |
| `[launcher]` | `recent6` | Sixth recent disc path. Empty by default. |
| `[launcher]` | `recent7` | Seventh recent disc path. Empty by default. |
| `[launcher]` | `recent8` | Eighth recent disc path. Empty by default. |
| `[mouse]` | `sensitivity` | Integer 10–500, in percent. Base mouse speed for 2.0, default 100. |
| `[mouse]` | `invert_y` | 0 (default) or 1 to swap up and down for mouse look. |
| `[gamepad]` | `stick_sensitivity` | Integer 10–500, in percent. Base right stick speed for 2.0, default 100. |
| `[gamepad]` | `stick_invert_y` | 0 (default) or 1 to swap up and down for right-stick look. |
| `[options]` | see below | The options below. |

Keys and section names are case-sensitive. Blank lines and whole lines starting with `#` or `;`
are ignored. Leading and trailing whitespace is trimmed from unquoted values. Spaces inside a path,
`=`, `#`, `;` and UTF-8 characters are literal. Relative paths resolve from the config directory.
Card and recent paths can use double quotes to keep edge whitespace or to escape a character with
`\"`, `\\`, `\n`, `\r` or `\t`. The existing `[game]` disc value is also literal unless the
preceding line is `# mml-pc: quoted disc paths`, which enables the same double-quoted path syntax for
that assignment. Shell expansion and trailing comments are unsupported. Invalid entries warn on one
line and use the default. Unknown keys or sections also warn. Settings are loaded at startup, so
restart after edits.

### Options

Each new feature of version 2.0 is an option. You set it in the game's own Options screen, on the title screen and in the START menu:
L2 and R2 turn from the game's settings (General) to the pages Controls, Graphics and Game. Up and Down choose a row; Left, Right or Cross
changes it; Triangle or Start leaves the screen, which also saves the changes. A grey row cannot be used, and the line at the bottom says why.
The Graphics page also has Display (window or full screen), Scaling and Filter, the same settings as `fullscreen`, `fit` and `filter`.

In the config file an option is one `key=value` line under `[options]`. A config file copied from 1.0 has no
such section and works unchanged: your own keys and buttons come along, and the options start with the defaults below.

**On first start**, you can aim with the mouse or right stick (control scheme 2.0), with a crosshair. Fix flicker is on, and so are all options on the Game page:
Run and shoot, Fast loading, Save anywhere, Pause in background, Skip cutscenes, Mash through text and Drops last longer.
To switch from 2.0 (mouse and stick aim) to 1.0 (original), open Options, then Controls. The change takes effect when you leave Options.
Choose the other settings separately: Fix flicker is on the Graphics page, the rest are on the Game page.
The game saves your choices in the config file and keeps them, even if a later version changes the defaults.

| Key | Values | Default | What it does |
| --- | --- | --- | --- |
| `controls.scheme` | `1.0` / `2.0` | `2.0` | Choose original controls or aim with the mouse or right stick. |
| `controls.mouse_sensitivity` | 1–10 | 5 | Each step is 20% of your base mouse speed in 2.0. |
| `controls.stick_sensitivity` | 1–10 | 5 | Each step is 20% of your base right stick speed in 2.0. |
| `controls.invert_stick` | `off` / `on` | `off` | Reverse your configured vertical stick direction in 2.0. |
| `controls.crosshair` | `off` / `on` | `on` | Show the crosshair in 2.0. Off hides it everywhere; aiming, shots and lock-on work the same. Color, size and opacity are greyed while it is off. |
| `controls.crosshair_color` | white / red / orange / yellow / green / cyan / blue / pink | white | Choose the ink color. The outline stays black. |
| `controls.crosshair_size` | 1..10 | 4 | Change the size of the crosshair. |
| `controls.crosshair_opacity` | 10 / 20 / 30 / 40 / 50 / 60 / 70 / 80 / 90 / 100 | 100 | Set the opacity of both the cross and its outline in percent. |
| `controls.button_pictures` | `shapes` / `ybax` / `xaby` / `auto` | `auto` | Choose shapes or controller letters. `auto` follows the controller. All four settings show assigned names while you use the keyboard or mouse. With the `high` renderer, button pictures in text boxes, the Options heading, Key bindings and the skip prompt are drawn sharp. A change shows at once. |
| `graphics.renderer` | `original` / `high` | `original` | `high` draws the game with your graphics card. It takes effect when the game is started again. If the card cannot do it, the game starts with the original renderer and the Options screen says why. Only in builds that include it. |
| `graphics.resolution` | `original` / `2x` / `3x` / `4x` / `6x` / `8x` / `display` | `original` | With the `high` renderer: how much finer the 3D scenes are drawn. `display` follows the size of your window. A change shows at once. |
| `graphics.smooth_edges` | `off` / `on` | `off` | With the `high` renderer, up to `4x`: draws the scene larger and shrinks it, so edges look smoother. It needs more graphics memory. A change shows at once. |
| `graphics.upscaler` | `off` / `fsr1` / `fsr2.3` / `fsr3.1` | `off` | `fsr1` enlarges the picture with smooth, sharpened edges (FSR 1), in place of `filter`. Where the picture already fills either dimension of the window, `filter` is used (4 times the original size in a window of 960x720, for example). With the original renderer it uses more of the processor, most of all in a large window, and softens text and menus too; with the High resolution renderer it runs on the graphics card and keeps text and menus sharp at `graphics.frame_rate` 30 (at 60 they are enlarged with the picture). `fsr2.3` and `fsr3.1` need the High resolution renderer, `graphics.frame_rate` 30 and a build that includes them. They build each picture of the 3D scene from several earlier ones, at the size of your window: edges are smooth and fine lines stay calm while you move. Text and menus stay as sharp as without them. Movies, menus and other flat screens are shown as usual. While the picture stands still, fine parts of it can shimmer slightly with either of them. On graphics built into the processor they can be too slow, and the game then runs in slow motion: on a laptop with Intel Iris Xe graphics (`4x`, `quality`, 30 FPS) it ran at about 42% of full speed with `fsr3.1` and about 63 to 69% with `fsr2.3`. With `off` it ran at full speed there, and with `fsr1` too, although `fsr1` had nothing to enlarge in that window. If the game slows down, choose `off`. If your graphics card stops one of them while you play, the game goes on without it and the Options screen says so. A change shows at once. |
| `graphics.upscaler_quality` | `native` / `quality` / `balanced` / `performance` / `ultra` | `native` | Only with `fsr2.3` or `fsr3.1`: how large the scene is drawn before it is enlarged. `native` draws at your `graphics.resolution`, the others draw smaller and need less of the graphics card. Nothing is ever drawn smaller than twice the original size, so at `original` and `2x` all five look the same. The Options screen shows both sizes. A change shows at once. |
| `graphics.fix_flicker` | `off` / `on` | `on` with either renderer | `on` stops shapes that lie below the screen from flashing across the picture every other frame, as they do when the door opens in the first scene and after the first boss. Only the drawing changes. Other, smaller flicker near walls stays. |
| `graphics.frame_rate` | `30` / `60` | `30` | With the `high` renderer: at `60` the picture moves twice as often. The game itself stays at 30 steps a second, so its speed, its sound and its play do not change. Menus, movies and loading screens stay at 30. `60` cannot be chosen while `graphics.upscaler` is `fsr2.3` or `fsr3.1`, and those two cannot be chosen at `60`. A change shows at once. |
| `graphics.steady_models` | `off` / `on` | `off` | With the `high` renderer: reduces wobble at 2x or above and at Original with Smooth edges on. Clipped shapes may still wobble. Text and menus stay as they are. A change shows at once. |
| `game.run_and_shoot` | `off` / `on` | `on` | Fire the buster while you walk and turn as usual. Holding lock-on (or the aim stance), special weapons and the kick still stop you. Takes effect when you leave the Options screen. |
| `game.fast_loading` | `off` / `on` | `on` | Shortens disc waits (memory card operations keep their original timing). In a windowed test, New Game took 2.5 seconds instead of 4.7 and the first door took 1.1 seconds instead of 2.0. Takes effect from the next load. |
| `game.save_anywhere` | `off` / `on` | `on` | Adds Save to the START menu, outside boss fights, locked rooms, the robot attack on Downtown and the last fight of the raid on City Hall. Continue starts at the entrance you used. A save made in the first ruin is listed as Ocean Tower. A save that 2.0-test5 or 2.0-test5.1 made in the middle of a fight is repaired when you continue: the attack on Downtown, the City Hall raid and the fight in Uptown start again, and the fight in the Woods counts as won, also if you have saved again somewhere else since (go to City Hall; the two scenes right after that fight are not shown). Takes effect when you leave the Options screen. |
| `game.play_timer` | `off` / `on` | `on` | Not on the Options screen: a line for the config file or `--option`. Your real play time (loads excluded) is always counted and kept in your saves. On shows it as “Real time” beside the game’s own time on the clear-time screen at the end; off hides that line. The menus and the save and load lists show the game’s own time only. “Imported” means timing began with the original save’s game clock. |
| `game.skip_cutscenes` | `off` / `on` | `on` | Press Start once to skip the opening after New Game. In other cutscenes press Start, then hold OK (the Cross button) for 3 seconds to skip the rest of it. It stops at every question for your answer. Most scenes run quickly behind a black screen, even on repeat viewings. Long scenes can take several seconds. Outside the opening, only repeats tested to leave the same game state use the game’s own shortcut. A prompt in the picture shows the button or key to hold (its picture follows `controls.button_pictures`) and a ring that fills; it goes away after 5 seconds without OK. |
| `game.mash_text` | `off` / `on` | `on` | Any of the four face buttons finishes a line of text or goes on to the next. To answer a question, let go of them for half a second or move the cursor first. |
| `game.long_drops` | `off` / `on` | `on` | After landing, drops can last twice as long (about 10 seconds plus 2 seconds of blinking). They can disappear sooner to make room for other items or effects. |
| `game.pause_background` | `off` / `on` | `on` | Pause the game, sound and play timer when you switch windows or minimise the game. When you return, release held controls before pressing them again. With this setting off, play continues and held gamepad controls work as soon as you return. |

```ini
[options]
controls.scheme=1.0
game.fast_loading=off
```

`pc_game --list-options` prints every option with its values, its default for a player and any restrictions.
Unavailable option values (marked "Not included in this build" or greyed out with a reason) cannot be chosen in the
Options screen; on the command line they are accepted and have no effect.
For one run, `--option KEY=VALUE` (as often as needed) overrides the config file; a key or value that does not
exist stops the program with a message.

## Controls

Instructions show the key or mouse button to press. On crowded lines, **L Shift** means left Shift,
**KP** means the numeric keypad, and **L-click** and **R-click** mean left and right click.
If right click holds both shoulders for lock-on, use the separate keys shown at the top of Options
to change pages. **Unbound** means you need to assign a control.

The config keys in the first column work in both `[keyboard]` and `[gamepad]`. Missing entries keep
these defaults. Keyboard values are SDL scancode names, such as `Z`, `Space`, `Return`, `Right Shift`
or `Up`. Gamepad values are SDL mapping names, such as `a`, `b`, `x`, `y`, `back`, `start`, `leftstick`,
`rightstick`, `leftshoulder`, `rightshoulder`, `dpup`, `dpright`, `dpdown`, `dpleft`; the positional aliases
`south`, `east`, `west`, `north` and the axes `left_trigger`, `right_trigger` also work. `none` disables a
binding. Escape and F11 are reserved. Escape cancels a binding wait.

2.0 is the default; choose 1.0 (original) under Options, Controls. The table below shows the keys of both. In 2.0 use WASD or the left stick to move and strafe, the mouse or right stick to aim,
Space to jump, left Shift to walk and E for the special weapon. For a quick turn, press Shift just after starting
to move sideways or backwards. Left click fires and right click holds R2 and L2 together for lock-on. On a controller hold R2.
The crosshair marks where a shot goes. With the mouse it is there whenever you can shoot. With a controller it shows while you aim (the right stick, the aim stance on R2, or a shot) and for a second after, and not while you only walk. To play without it, set Crosshair to Off under Options, Controls: nothing else changes.
While you hold lock-on, Mega Man turns to the nearest target and your shots go at it. When you let go, he keeps facing that way.
With Run and shoot on (the default) he can also run while he is locked on: left and right circle the target, back steps away from it, and he runs as fast
as without lock-on. He stands still when you let the movement keys go, and for a special weapon or a kick. With Run and shoot off he stands still while you hold lock-on.
With the mouse, your shots then return to the height you set with the mouse.
On a controller, pressing R2 or L2 levels your aim. If the target disappears while you still hold lock-on, shots go straight ahead
until you move the right stick up or down or lock on again.
The game's own Options screen (General page) also has a Lock-On setting: when it is switched off, lock-on never follows an enemy in either control scheme. Loading a save restores the Lock-On setting stored in that save.
The arrow keys move the choice in every menu and question, beside WASD; in play they do nothing. An arrow key you gave to a button is that button
everywhere, menus included.
Use 2 for the aim stance, Q for L2, F to fire and 3 and 4 for L1 and R1. Your explicit bindings take precedence.
For example, assigning `r1=E` in 2.0 moves the special weapon to 4, the usual key for R1.
In 2.0 with button layout 1, Left and Right still strafe when a swap moves them automatically
(marked `moved:` in settings), while a key you choose directly for Left or Right turns you.

The same keys work in `[mouse]`, where 1.0 has no default bindings. Mouse values are `left`, `middle`, `right`,
`x1`, `x2` (the side buttons), `button6` to `button32`, `wheel_up` and `wheel_down`; one wheel notch is one short press.
A mouse binding adds to the keyboard and gamepad ones. Assigning `triangle=left` replaces the default left-click shot.
Set `square=none` to remove the mouse shot. Changing either L2 or R2 on the mouse breaks their default pairing.
Each scheme checks your bindings against its own defaults. If a swap would leave a keyless button, the game
ignores the conflicting line for that scheme. OK can share Cross's key.

All three sections also take `ok`. Hold OK at the skip prompt. The opening needs only Start. If you leave it unset, use the button assigned to `cross` or the left mouse button.
In 2.0 the game takes the mouse only while it aims: on the title screen, in its menu and Options, and until you first control
Mega Man after New Game or Continue, the pointer stays free and can leave the window. START, Options and the Quit question free it again.
The mouse OK button (left by default) presses Cross at PRESS START and in
menus, questions and dialogue that takes control, in both schemes. In 1.0 a mouse button you gave to a game button stays that button there. During radio messages you can still move, shoot and hold lock-on.
Loading keeps the previous controls, so holding fire through a door keeps firing. If a held button changes meaning, release it before pressing it again. Other held buttons keep working.

You can change all of this inside the game: on the Options screen (title or START menu) turn to Controls with R2 and open
`Key bindings`. Move to a cell, press Cross and then the new key, mouse button or controller button; Square clears the cell,
Select gives it its default back, `Reset all` does that for every row, and Triangle or `Back` returns. The game asks before it
swaps an input that another button has, and each change is written to the settings file at once. Cross, Triangle, Up, Down,
Start and R2 always keep a key or mouse button, so the menus and this page stay within reach without a controller.

The launcher's Controls page does not show the mouse, `ok` or look settings; set them in the config file or on that page. Its other cells show
the input that presses the button in the game, whatever wrote the file, and a key that another button has is swapped with it.

| PS1 button / config key | Keyboard in 2.0 | Keyboard in 1.0 | SDL gamepad |
| --- | --- | --- | --- |
| `up`, `right`, `down`, `left` | W, D, S, A | Arrow keys | D-pad; left stick also supplies directions |
| `cross` | Space | Z | South (A) |
| `circle` | Left Shift | X | East (B) |
| `square` | F | A | West (X) |
| `triangle` | E | S | North (Y) |
| `l1`, `r1` | 3, 4 | Q, W | Left, right shoulder |
| `l2`, `r2` | Q, 2 | 1, 2 | Left, right trigger |
| `start` | Return or keypad Enter | Return or keypad Enter | Start |
| `select` | Right Shift | Right Shift | Back / Select |
| `l3`, `r3` | Unbound | Unbound | Left, right stick click |

Each configured button replaces its default binding (including both Enter keys for Start). In each
section an input belongs to one button. If two lines name the same one, the button further down the list of
bindings gets its default back, and the program says so. If a line names another button's default, the two are swapped:
in scheme 1.0 with `cross=X`, Circle is on Z (the launcher shows it too). A button without a default (`l3`, `r3`)
has none to give: `l3=Q` is refused, and the program says so. Only `ok` may share: with `cross`, and in `[mouse]` with any button.
`cross`, `triangle`, `up`, `down`, `start` and `r2` always keep a key or mouse button of their own, so that the menus and the Key
bindings page can be reached without a gamepad: a line that leaves one of them with none gets the default key back, and the program
says so (for `r2` the right click it has together with `l2` under control scheme 2.0 does not count).
Left-stick directions remain active alongside configured digital D-pad
bindings. The bindings change host input only; the game's controls and menus are unchanged.

For a bounded headless check using the player config and paths:

```sh
/path/to/MML1/build/pc/pc_game --play --headless --frames 2 --card1-scratch
```

This skips display and audio-device settings. The scratch-card
option keeps the persistent card untouched. Further developer options are in [commands.md](commands.md).
A developer run (options without `--play`) starts with every option as in 1.0, whatever the table above says.

Window startup first probes SDL video and a hidden renderer in a child process. A fatal GLX error
in that probe makes the parent select EGL before its own SDL initialization. Returned failures
still retry EGL and then software rendering; startup logs the selected backend. The desktop
check is plain `SDL_VIDEO_DRIVER=x11 build/pc/pc_game` on the user's X11 session.

## Performance

The current port models 60 fields per second: 16.667 ms per field. The virtual clock checks that
contract in `src/pc/runtime/clock.c`; many game passes span two fields. In a window,
`src/pc/sdl/video.c` disables SDL renderer vsync and uses `SDL_DelayNS` to pace presentation at that
rate. After drawing, it waits for the later of the absolute deadline and the previous
completion plus 15 ms minus the shortest of the last eight present times (capped at 15 ms).
This estimates a 15 ms gap between completions while allowing time for the renderer. If a
present completes more than two fields (33.333 ms) after its deadline, the schedule re-anchors
one field from completion.
`reanchors` counts these events, including those caused by the synthetic `--test-late` delay.
Sustained overload can still lower the attained rate. Headless developer runs advance virtual
time without wall-clock pacing.

Fast loading is on by default (`game.fast_loading`). Switched off, loading follows the original CD timing. Since 2026-12-01 that includes the CPU time the game
spends setting up a stage (the stage set-up charge, m7-cdcharge5), so a stage's first disc
reads finish when they did on the console. `build/pc/pc_game --no-stage-setup-charge` turns this off
(the behaviour before 2026-12-01, kept for comparisons); `--cd-timing off` turns off all modelled
CPU time.

For a timing capture, build the PC program and run from the checkout:

```sh
mkdir -p build/pc/perf
nice .venv/bin/python tools/pc/game_run.py --frames 1200 --timeout 120 \
  -- --window --perf-log build/pc/perf/title.csv
.venv/bin/python tools/pc/perf_report.py build/pc/perf/title.csv --first 100
```

Add `--press-file config/pc_play_area2.press` before `--` and use `--frames 4300 --timeout 300` for
the New Game route through area 2. In player mode, `pc_game --play --perf-log ABSOLUTE_PATH` keeps
the player's settings; the log destination must still be under this checkout's `build/` directory.
Recording is opt-in; normal play does not sample these clocks or write a performance log.

The CSV contains one row per virtual field. In a window, `interval_ns` measures consecutive
`SDL_RenderPresent` completion timestamps; compositor scanout and input-to-display latency are not
measured. `game_cpu_ns` counts game-thread CPU between frontend observers, including the software
GPU and sound mixer. `thread_cpu_ns` also includes the frontend's CPU work. Both exclude sleeping
and the CSV write itself. `render_present_ns` is wall time for RGB conversion, event handling,
texture upload, drawing and presentation, excluding the timer wait in `wait_ns`. The first row has
no preceding interval or CPU sample and the summary excludes it. A headless capture installs the
software GPU too, but has no presentation, render time or timer wait; its intervals are observer
intervals, not display intervals.

With the `high` renderer the columns after `reanchors` say where a picture's time goes (all 0 without it): `draw_wait_ns` and
`show_wait_ns` (the renderer and the presenter wait for the card), `draw_card_ns`, `copy_card_ns`, `read_card_ns`, `blit_card_ns` and
`show_card_ns` (the card's own time; the middle three are parts of the first; with `--dump-shown` `read_card_ns` also holds the copy of each shown picture, a part of the last), `submit_ns`, `acquire_ns`, `handover_ns` (giving the finished
picture to the window system), the counts `submits`, `copies`, `reads`, `lost` (steps the card's clock missed) and the window's size.
For measuring only, `MML_VK_HANDOVER=0` in the environment leaves the hand-over out: the window stays empty.

`queued_frames` is the device ring depth in 44,100 Hz stereo sample frames (divide by 44.1 for ms).
`device` says whether an audio device is active. `underruns`, `stalls` and `dropped` are cumulative
backend counters: empty-ring incidents, faded stops, and discarded sample frames. A zero count
with `device=0` does not establish audio playback quality. The summary reports counter increments
inside the selected fields, plus final totals, and nearest-rank p50/p95/p99/max for times and queue
depth. Filters `--first`, `--last`, `--stage` and `--window` are inclusive; window IDs accept `0x`.
The summary also reports mean fields/s, minimum interval, intervals below 15 ms, re-anchor
increments and ending-minus-starting queue depth. Older logs without `reanchors` remain readable;
their re-anchor count is unknown.
The log stops at 216,000 rows (about one hour at 60 Hz, typically ~30 MB, at most 150 MB),
closes with one stderr message, and play continues. An interrupted capture can leave an incomplete buffered tail, which the summary refuses.

A historical desktop measurement on 2026-11-11 (Ryzen 9 5900XT, Wayland/OpenGL, scale 2, live audio)
compared the old timer with the completion-anchored timer. These are field intervals, not game-pass
times or guarantees for other systems:

| Scene / sampled fields | p95 ms before / after | maximum ms before / after | intervals below 15 ms before / after |
|---|---|---|---|
| Title / 2,200 | 19.619 / 17.871 | 32.507 / 31.695 | 863 / 0 |
| New Game through area 2 / 8,400 | 24.388 / 17.767 | 52.292 / 304.546 | 3,750 / 0 |

Mean intervals rose from 16.667 to 17.397 ms at title and from 16.672 to 17.440 ms on the area 2
route: catch-up bursts disappeared, while the timer's presentation cost lowered the attained rate.
The area 2 after capture still recorded three audio fade/stall events, with zero empty-ring underruns
or dropped frames. Its longest delay spent 288.114 ms in frontend/render work but only 3.742 ms of
thread CPU. A supplementary quiet replay with temporary SDL phase wrappers recorded no audio
events, with maximum intervals of 33.227 ms before and 30.872 ms after; no wrapped SDL call exceeded
50 ms. This does not resolve the earlier delay's cause or establish smooth audio in every scene.
Baseline logger revision: `7b91543bf`; final timing revision: `c3b90c79a`.

The subsequent absolute-deadline measurement (m7-pcperf2, timing revision `04bb90fc4`) used the
merged game at `cfbcd57d9`, Wayland/OpenGL, scale 2 and live audio. Both timers used CPUs 16-23
and `LP_NUM_THREADS=4`; the before binary substituted only the merged base's video implementation,
keeping the new timing-struct ABI. Each row covers 8,400 fields (about 140 seconds). These controlled
reruns supersede the historical numbers for the current timer; they do not reproduce its host load.

| Scene | fields/s before / after | after p50 / p95 / p99 / max ms | queue drift before / after (sample frames) |
|---|---|---|---|
| Title | 59.340955 / 60.000006 | 16.666 / 16.718 / 16.748 / 18.856 | +217 / +12 |
| New Game through area 2 | 59.231385 / 60.000072 | 16.666 / 16.714 / 16.750 / 19.351 | +144 / +220 |
| Continue, stage 16 | 59.295980 / 59.999989 | 16.666 / 16.720 / 16.761 / 21.230 | +40 / +264 |
| Continue, stage 3 | 59.245522 / 59.999975 | 16.666 / 16.708 / 16.741 / 18.484 | -269 / +431 |
| Continue, stage 27 | 59.021396 / 60.000031 | 16.666 / 16.717 / 17.219 / 23.043 | +70 / -25 |
| Longer stage-3 replay | 59.148123 / 60.000003 | 16.666 / 16.719 / 16.880 / 20.114 | +97 / +26 |
| Kattelox press-file replay | 59.259064 / 60.000017 | 16.666 / 16.709 / 16.747 / 18.656 | +133 / -24 |

All after selections met 60 Hz within 0.1%, with zero intervals below 15 ms, re-anchors, underruns,
audio stalls or dropped samples. Their queues peaked at 4,128 frames. Endpoint queue differences
include device callback timing and do not establish a long-term drift rate. The seven paired game
event recordings were byte-identical. Kattelox used `config/pc_play_kattelox.press` through pass
27,000, with passes 22,800-26,999 selected in stage 3, window `0x16`.

The earlier 304.546 ms area-2 delay was not reproduced. Temporary wrappers around texture creation,
upload, draw, present, event polling, delay and `realloc` found no call over 20 ms during the selected
area-2 interval, under either concurrent tool tests or a quiet replay. Quiet maximum interval was
18.644 ms; concurrent maximum was 30.277 ms. A separate before-timer stage-27 run did stall for
326.343 ms (309.891 ms frontend/render wall time, 8.829 ms thread CPU), so the symptom is not tied
to area-2 loading. The evidence suggests an intermittent display/driver or scheduling wait; it does
not distinguish shader work, upload synchronization or compositor blocking. No production rendering
change is justified by this evidence. The bounded recovery handles a synthetic 288 ms present stall
with one re-anchor and no burst; it does not prevent an external stall itself.

Raw captures, command manifests, binary hashes, phase wrappers and summaries are retained locally
under `build/pc/perf/m7-pcperf2/`; the task report records the full validation range.

The m7-soak3 paired headless run at `a0abad7b6` completed three hours per scenario, then
30 minutes per scenario with owned CPU pressure workers, on farm node `white-box`. The route
completed 23/3 cycles and the save/menu scenario 14/2 cycles (isolated/loaded). Independent
controller processes now enqueue presses without a game-side wait; separate sampler processes
scan files and validate saves. Recorded route presses keep their exact future pass targets.

| Scenario | duration | gaps >50 ms | maximum gap ms | minutes outside 60 Hz +/-1% | verdict |
|---|---|---|---|---|---|
| Route, no owned load | 3 h | 38 | 165.739 | 2 of 179 | FAIL |
| Save/menu, no owned load | 3 h | 30 | 166.623 | 2 of 179 | FAIL |
| Route, owned load | 30 min | 0 | none >50 | 9 of 29 | FAIL |
| Save/menu, owned load | 30 min | 0 | none >50 | 7 of 29 | FAIL |

The earlier soak2 had 10/11 isolated gaps and 1/0 loaded gaps. Its review identified 19 of
22 gaps as synchronous sampler/controller waits. That rendezvous is removed, but the new run
does not pass release timing. Of its 68 gaps, 66 occur together at elapsed 9532-9576 seconds
with 41.982-160.941 ms of game-thread runnable delay. That includes the large times attributed
to the nonblocking input queue: being descheduled inside a queue call is still possible.
"No owned load" does not mean an exclusive farm host. The remaining route gaps, at 1034.634
and 8017.725 seconds, are core waits with zero measured runnable delay and no proven call.
Wrapped libc I/O takes at most 0.012484 ms in any gap; all gaps have zero minor/major faults.
The earlier CD/card stalls were not reproduced, so no production stall fix is justified.
Resolving the two core waits is a medium follow-up: trace syscall entry/exit and sleep stacks,
including stdio flush/open/close paths not covered by the current wrappers, then repeat the
paired acceptance run. The existing budgets remain unchanged.

All four runs meet the measured memory, descriptor, file-size and virtual-clock budgets;
late RSS/heap slopes stay below 0.053 MiB/h, descriptors stay at 12 in the last half, and
virtual drift and null-sink audio counters remain zero. These are bounded route/save/attract
checks. Desktop video, real audio underruns and hardware clock drift remain user checks.
Telemetry, manifests and every gap's phases are retained under
`build/pc/soak3-r1/evidence/farm/build/pc/`; the task report records checks and the full range.
