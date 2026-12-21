# Release 2.0: feature list and decisions

User decisions, 2026-12-01. Release 1.0 remains the pure game and always exists;
Release 2.0 is 1.0 plus optional features. This page records the consolidated
"The plan as it stands" of 2026-12-01, which takes precedence over the earlier
planning history. Implementation starts after the 1.0 tag.

These notes live on `mml1-2.0`, the one 2.0 branch for Linux and Windows; OS
differences are build switches. Byte-neutral work on the living `mml1-1.0`
branch reaches it through frequent one-way merges, `mml1-1.0` -> `mml1-2.0`.
Nothing that changes game behaviour merges back to `mml1-1.0`. Never name
anything new `mml2` (it reads as the sequel, Mega Man Legends 2). New names use `mml1-2.0`.

## Rules for 2.0

- Every 2.0 feature is an option. With all of them off, `mml1-2.0` replays the 1.0 release chain (373 milestones) with the
  same state, checked on every merge to it.
- The PS1 build's bytes never change on any branch (`make check`). 2.0 code lives in `src/pc/` and at `PC_HOOK()` sites.
- The options live inside the game's own menus. The launcher keeps only what must be set before the game starts.
- Vendor kits (AMD's DLLs, NVIDIA's DLSS kit) stay out of the repository; their licences are checked against `docs/legal.md`.
- No 2.0 code before the 1.0 tag. Design studies (documents only) may run now on idle coders.

Record types per object kind are source work with no player-visible switch.
They belong to the 2.0 plan and start after the tag, but change no PS1 bytes;
they land on `mml1-1.0` and reach 2.0 by the merge.

## Features and decisions

| Feature | Decided |
|---|---|
| Options menu | inside the game's menus |
| Keyboard and mouse: aim the buster and look with the mouse, map buttons to the mouse | as listed; design study first |
| Right thumb stick in the mouse's place; invert option; mouse sensitivity option | as listed; design study first |
| Switch between the 1.0 and 2.0 control schemes | as listed |
| Controller scheme (PlayStation, Xbox, Switch) changes the buttons shown in text boxes; keyboard shows the bound key | as listed; new glyph art must be our own |
| Full screen or windowed; game resolution | resolution through a GPU renderer that draws at the display's true resolution; Vulkan is the likely API (the study confirms) |
| Upscalers | one option listing every version the game carries; a version the player's system cannot run is greyed out with the reason, never hidden; quality level is a second setting |
| FSR | FSR 1 first, then FSR 2.3 and FSR 3.1. FSR 4 is out (Radeon only). FSR 3.1 built from source for Linux is still to be proved |
| DLSS | wanted, by version like FSR (a version is a model preset of NVIDIA's one library). Frame generation, ray reconstruction and Neural Rendering are out |
| Run and shoot | as listed; design study first |
| Fast loading | as listed (`--cd-timing off` exists) |
| Save anywhere | saves progress at any point; a load starts at the entrance of the area, not the exact spot; disabled in boss fights and cutscenes; a save entry in the main menu when the option is on; 2.0 keeps its own save files and can import a 1.0 save; a 1.0 save is never altered |
| Play timer | kept in the save file; on screen bottom right as HH:MM:SS, as an option, off in 1.0 mode; shown in the load menu when the player selects a save; shown on a screen after the last cutscene |
| Skip cutscene | as listed (Start shows "Skip Cutscene" and the OK button; hold 3 seconds with a circular bar); the skip must still apply everything the scene does |
| Button-mash through text boxes | as listed |
| Flicker in cutscenes, and when the camera moves into certain places | 2.0 work: it is the original's behaviour (the emulator shows it), not a 1.0 bug |
| Record types per object kind | part of the 2.0 plan, so it starts after the tag; it changes no bytes, so it lands on `mml1-1.0` and reaches 2.0 by the merge |

## Feature definitions in the user's words (2026-12-01)

> - An options menu with the following options:
>   - Keybindings
>     - Keyboard and Mouse support. In which I mean the player can use the mouse to aim mega man's blaster and look around,
>       and be able to map buttons to the mouse.
>     - Controller right thumb stick support. Use the right thumb stick in place of the mouse.
>     - An option for the player to switch between 1.0 and 2.0 control schemes
>     - An option for the player to change mouse sensitivity
>     - An option for the player to invert the right thumb stick
>     - An option for the player to change the controller scheme from playstation or Xbox or Switch controller and it updates
>       the keys shown in the text boxes.
>     - If the player is using a keyboard then the key the button is bound to should show in place of the controller button
>       in the text box
>   - Graphics settings
>     - Set full screen or windowed
>     - Set the game resolution
>     - Options for DLSS and AMD FSR support to upscale graphics to higher resolutions
>   - Game Options
>     - Enable run and shoot, right now Mega Man stops when he is shooting
>     - Fast loading so the game loads new levels as fast as possible
>     - Option to save anywhere, if this is enabled then there should be a save option that shows in the main menu
> - Add an in-game timer for how long the game has been running in the bottom right corner as HH:MM:SS
> - Player should be able to skip cut scenes. If the player presses the start button in the bottom right the screen it should
>   say "Skip Cutscene" and show the key mapped to the "OK" button and player should be able to hold the "OK" button and show
>   a circular loading bar around the button that if the player holds the button down for 3 seconds it can skip the cutscene
> - The player should be able to button mash through all the text boxes and it advances the text boxes and dialogue to the
>   next text box and next dialogue
> - Once the game is beaten and after the last cutscene plays there should be a screen that shows the in game timer
> - Fix the flickering in cutscenes
> - Fix the flickering caused by moving the camera into certain places

The later record-type decision was: "You can add the record type per object kind to the 2.0 plan."
The decisions in the table above refine these feature definitions.

## Design studies

Documents only before the tag. Each study's approved note lands beside this
README on `mml1-2.0`; the studies do not approve implementation or settle the
remaining technical feasibility questions by themselves.

- **controls** (`controls.md`): keyboard and mouse aiming, right stick, bindings, sensitivity, inversion, scheme switching, button glyphs and run-and-shoot.
- **skip** (`cutscene-skip.md`): cutscene skipping and text mashing, including every state effect of a skipped scene.
- **renderer** (`renderer.md`): native-resolution GPU rendering, fullscreen/windowed modes, upscalers and the cause of flicker; confirm the API and Linux FSR 3.1 feasibility.
- **renderer plan** (`renderer-plan.md`): after the study's approval: the Vulkan build ground, what the first stage draws, the comparison harness and its tolerance, and the rest of R1 and R2 in tasks of at most a day.
- **save** (`save-timer.md`): save anywhere, area-entrance loads, restrictions, separate 2.0 saves, 1.0 import and the persisted play timer.
- **glyphs** (`glyphs.md`): button pictures in text boxes: the glyph census, the cell-swap and wide-picture options, key caps and the art set.
- **foundation** (`foundation.md`): bringing `mml1-2.0` up to date with 1.0 and the standing merge rule, the 1.0 mode check, and record types per object kind as a retype project that needs the user's go.
- **menu** (`options-menu.md`): the options menu inside the game (entry from the title and START menus, how the page is drawn), the option table every feature registers in, its config keys and command-line form, the three pages with every entry's text, and the build order.
- **interpolation** (`interpolation.md`): the 60 FPS option (GPU-Q5b): which values are drawn in between two game passes and which never are, the three ways to do it compared, the delay and the mouse, the records it reads, and the work in tasks of at most a day.
