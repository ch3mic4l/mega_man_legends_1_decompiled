![Mega Man Legends 1 Decompiled](docs/images/banner.jpg)

# Mega Man Legends (PS1) decompilation

A **matching decompilation** of *Mega Man Legends* for the PlayStation (NTSC-U, SLUS-00603): C code that
compiles back to byte-identical copies of the game's executable and code overlays, and a **native PC port**
(Linux and Windows) built from the same source.

This branch (`master`) holds only this documentation. The code and its whole history are on the branches below.

**No game data is in this repository or its releases.** You need your own copy of the game as a disc image
(CHD or BIN/CUE), made from a disc you own, to build or play anything. See [LEGAL.md](LEGAL.md).

## Decompilation progress

| Functions done | Code done, by size | Final (FUNCTIONAL, tested) | Not started |
|---|---|---|---|
| **99.8%** (10,003 of 10,025) | **98.7%** | **22** functions | **0** |

- **Done:** the function rebuilds byte-identical to the original. This includes 11 functions that were hand-written in
  assembly in the original and stay assembly in the PS1 build.
- **Final (FUNCTIONAL, tested):** C that works and is tested, but is not byte-identical; no exact form is left to try.
  The PS1 build uses the original assembly for these, so the rebuilt game is still byte-identical.

| Part of the game | Functions | Done | Code done, by size | Final |
|---|---|---|---|---|
| Main program | 1,147 | 1,134 (98.9%) | 93.5% | 13 |
| Stage overlays | 8,710 | 8,702 (99.9%) | 99.7% | 8 |
| Shell overlays | 92 | 92 (100.0%) | 100.0% | 0 |
| Support overlay | 42 | 41 (97.6%) | 81.4% | 1 |
| Logo | 34 | 34 (100.0%) | 100.0% | 0 |
| **Whole game** | 10,025 | 10,003 (99.8%) | 98.7% | 22 |

### Every function in the game

One square per function, grouped by part of the game: green is done, blue is final.
**[Open the map with names](https://raw.githubusercontent.com/ch3mic4l/mega_man_legends_1_decompiled/master/docs/images/function-map-hover.svg)** (or click the picture), then hover over a square to see the function's name, state and size.

[![Map with one square for each of the game's 10,025 functions: 10,003 done, 22 final](docs/images/function-map.svg)](https://raw.githubusercontent.com/ch3mic4l/mega_man_legends_1_decompiled/master/docs/images/function-map-hover.svg)

Measured on `mml1-2.0` on 2026-12-22.

### The 22 final functions

All 22 are decompiled to C, and the PC port runs that C. Each has a test that checks it behaves like the original. What is
missing is a C form that the original compiler turns into exactly the same bytes, so the PS1 build keeps the original
assembly for them. Together they are 32,292 bytes, 1.3% of the game's code.

| Function | Where | Bytes | What it does | Why |
|---|---|---:|---|---|
| [`Map_part_collide`](../../blob/mml1-2.0/src/main/collide_moji_hud.c) | Main program | 9,532 | Collision with one piece of the map: floors, ramps, walls and diagonal walls | A |
| [`Nearobj_pair_collide`](../../blob/mml1-2.0/src/main/nearobj_collide.c) | Main program | 2,060 | Collision test between two nearby objects, each treated as a sphere or a capsule | A |
| [`Support_draw_weapon_list`](../../blob/mml1-2.0/src/ovl/support/support_screen.c) | Support overlay | 2,920 | Updates and draws the weapon list of the Change Weapon and Enhance Weapon screens | A |
| [`Cd_state_read_chunks`](../../blob/mml1-2.0/src/main/cd_loader.c) | Main program | 3,236 | Disc loading: reads a file in chunks and passes each one on (textures, sound sequences and so on) | B |
| [`Cd_state_read_range`](../../blob/mml1-2.0/src/main/cd_loader.c) | Main program | 688 | Disc loading: reads a range of sectors from a file | B |
| [`Cd_read_buffer_start`](../../blob/mml1-2.0/src/main/cd_loader.c) | Main program | 228 | Disc loading: starts reading a file into memory, sector by sector | B |
| [`Backdrop_draw_layers`](../../blob/mml1-2.0/src/main/world_draw.c) | Main program | 1,320 | Scrolls and draws the background layers behind the scene | B |
| [`Model_block_draw`](../../blob/mml1-2.0/src/main/actor_math.c) | Main program | 984 | Draws one part of a 3D model as textured triangles and quads | C |
| [`Stg_spawn_pass_nodes`](../../blob/mml1-2.0/src/ovl/st1d/key_door.c) | st1d | 1,248 | Looks through the map tiles around the player and spawns the objects that belong there | C |
| [`Load_screen_spin_step`](../../blob/mml1-2.0/src/main/cd_loader.c) | Main program | 796 | Loading screen: one step of the spinning picture | D |
| [`Load_screen_close_ring`](../../blob/mml1-2.0/src/main/cd_loader.c) | Main program | 1,624 | Loading screen: the dark ring that closes in on the middle of the screen | D |
| [`Sound_init`](../../blob/mml1-2.0/src/main/cd_loader.c) | Main program | 436 | Starts the sound system and sets the default volumes | D |
| [`Sound_mixer_step`](../../blob/mml1-2.0/src/main/cd_loader.c) | Main program | 1,024 | Sound mixer, each frame: fades, volumes, mono or stereo, and reverb changes | D |
| [`StgFx_step_effect`](../../blob/mml1-2.0/src/main/stage_fx.c) | Main program | 592 | Runs one step of a stage effect, adds it to the nearby objects and can check how close the player is | D |
| [`Hud_draw_weapon_gauge`](../../blob/mml1-2.0/src/main/collide_moji_hud.c) | Main program | 520 | Draws the special weapon gauge on screen | D |
| [`Stg_scene_phase_step`](../../blob/mml1-2.0/src/ovl/st02/opening_flight_scene.c) | st02 | 360 | Opening flight: moves the scene's linked object and the screen colour over the first 180 frames | D |
| [`St03_step_area_2_scene_select`](../../blob/mml1-2.0/src/ovl/st03/area_spawns_and_forest_scenes.c) | st03 | 724 | Cardon Forest: picks the scene or the characters for an area from the story flags | D |
| [`St17_draw_sphere_quads`](../../blob/mml1-2.0/src/ovl/st17/point_actors_shots.c) | st17 | 496 | Air battle: draws an effect made of 12 flat squares on a sphere | D |
| [`St19_step_aim_release_child`](../../blob/mml1-2.0/src/ovl/st19/near_actors_and_gun_foes.c) | st19 | 912 | Old City: aims an enemy's body part at the player, and holds and releases the object attached to it | D |
| [`Stg_fx_sparks_update`](../../blob/mml1-2.0/src/ovl/st0e/switches_and_objects.c) | st0e | 864 | Moves and draws four sparks around their owner, and starts new ones (Cardon Ruins copy) | E |
| [`Stg_fx_sparks_update`](../../blob/mml1-2.0/src/ovl/st14/stage_objects.c) | st14 | 864 | The same function (Lake Ruins copy) | E |
| [`Stg_fx_sparks_update`](../../blob/mml1-2.0/src/ovl/st1a/effects.c) | st1a | 864 | The same function (Main Gate copy) | E |

Why each one stays as it is:

- **A:** very large, and the compiled code is still far from the original.
- **B:** the original works out its memory addresses in a way that could only be reached with special compiler settings for
  single symbols, which this project chose not to use.
- **C:** the last known idea was tried and did not match.
- **D:** no matching C form was found, by hand or by automatic search. What differs is, for example, the choice of registers or
  the order of instructions.
- **E:** one function that is in three stages. The form that gets closer breaks another function that already matches.

The details are in the [final report](../../blob/mml1-2.0/docs/hard/tail-final.md).

## Branches

| Branch | What it holds | How it changes |
|---|---|---|
| `master` | this documentation: what the project is, the releases, the branches, the license and the legal note | its own history, shared with no code branch |
| [`mml1-1.0`](../../tree/mml1-1.0) | the matching decompilation and the 1.0 PC port, with the project's whole history; the 1.0, 1.0.1, 1.0.2, 1.0.3, 1.0.4 and 1.0.5 tags are on it | finished with 1.0.5; only outside contributions (pull requests) still go in |
| [`mml1-2.0`](../../tree/mml1-2.0) | 1.0 plus the 2.0 features, for Linux and Windows | the only 2.0 branch; a difference between systems is a build switch, not a branch |

Merges go one way only: `mml1-1.0` into `mml1-2.0`. Nothing that changes what the game does goes into `mml1-1.0`,
and `master` is never merged with a code branch.

## Releases

| Release | Tag | Contents |
|---|---|---|
| [1.0.5 Linux](../../releases/tag/v1.0.5-linux) | `v1.0.5-linux` | `Mega Man Legends` (x86-64), `THIRD_PARTY_NOTICES.txt`, `LICENSE`, `README-FIRST.txt` |
| [1.0.5 Windows](../../releases/tag/v1.0.5-windows) | `v1.0.5-windows` | `Mega Man Legends.exe` (x86-64), the same notices, license and first-run note |

1.0.5 opens disc images made of a `.cue` with two `.bin` files (Track 1 and Track 2). The game is unchanged.
1.0.4 is a Windows-only fix: a new player without a settings file can start the game. The game is unchanged.
1.0.3 fixes one crash: skipping the City Hall scene early closed the game in every earlier version. Nothing else in the game is changed.
1.0.2 is a Windows-only fix: CUE/BIN discs picked with Browse open, and folders with special letters in their names work. The game is unchanged.
1.0.1 plays the same as 1.0. It has a new banner, and its source code has descriptive names for functions, data and files.
The earlier releases stay available: [1.0.4 Windows](../../releases/tag/v1.0.4-windows), [1.0.3 Linux](../../releases/tag/v1.0.3-linux), [1.0.3 Windows](../../releases/tag/v1.0.3-windows), [1.0.2 Windows](../../releases/tag/v1.0.2-windows), [1.0.1 Linux](../../releases/tag/v1.0.1-linux), [1.0.1 Windows](../../releases/tag/v1.0.1-windows), [1.0 Linux](../../releases/tag/v1.0-linux), [1.0 Windows](../../releases/tag/v1.0-windows).

Both versions play the unchanged game: every option is off by default and the PS1 rebuild stays byte-identical. The
release programs ask for your disc image on first start; nothing from the game ships with them.

## Plans for 2.0

2.0 is not released yet. It is being designed and built on [`mml1-2.0`](../../tree/mml1-2.0); the design notes are in
[`docs/design-2.0/`](../../tree/mml1-2.0/docs/design-2.0) there. 1.0 stays as it is and always remains available.

The rules for 2.0:

- Every 2.0 feature is an option in the game's menus. For the unchanged game, the 1.0 releases always stay available.
- The PS1 rebuild stays byte-identical on every branch. 2.0 code lives only in the PC port.
- The options live in the game's own menus. The launcher keeps only what must be set before the game starts.
- 2.0 keeps its own save files. It can import a 1.0 save, and never changes the 1.0 save.

The planned features:

| Feature | Plan |
|---|---|
| Options menu | inside the game's own menus |
| Mouse and keyboard | aim the buster with the mouse, with a crosshair while aiming; every key and mouse button can be reassigned; mouse sensitivity and invert options. The camera stays behind Mega Man, as in the original |
| Right thumb stick | aims like the mouse |
| Control schemes | switch between the original controls and the new ones. Button prompts in text boxes follow the chosen layout (YBAX, XABY or △○×□), or show the bound key on a keyboard, drawn with the project's own art |
| Run and shoot | fire the buster while running (special weapons still stop Mega Man); also available as a switch in the original controls |
| Skip cutscenes | Start shows a "Skip Cutscene" prompt; hold the button for 3 seconds. A skip still applies everything the scene does (story flags, items, zenny), and stops at any choice the scene asks for |
| Faster text | a press finishes a text box, the next press closes it |
| Fast loading | an option to drop the original disc's loading times |
| Save anywhere | save from the Start menu at any point except in boss fights and cutscenes; a load starts at the entrance of the area. A save point still saves the exact spot |
| Play timer | real play time, kept in the save: on screen bottom right as HH:MM:SS (optional), in the load menu and on the ending screen. It runs in the Start menu but pauses while the game loads, so a faster PC doesn't change the time. An imported 1.0 save is marked as imported |
| GPU renderer | full screen or windowed, drawn at the display's own resolution; text, menus and sprites stay pixel-sharp |
| Upscalers | AMD FSR 1, 2.3 and 3.1, each with a quality setting; a version your system can't run is shown greyed out with the reason. DLSS is not planned |
| 60 FPS | an option between "30 FPS (original)" and "60 FPS": the GPU renderer draws in-between frames, while the game itself still runs at 30 updates a second |
| Flicker fix | removes the original game's flicker in some cutscenes and camera positions; on by default with the GPU renderer, off with every 2.0 option off |

Source work that changes no bytes of the game, such as types for each kind of game object, continues on `mml1-1.0` and
reaches 2.0 through the one-way merge.

## Getting your own disc image

1. Use your own retail NTSC-U disc of *Mega Man Legends* (SLUS-00603).
2. Make an image of it with a disc-dumping tool on a computer with an optical drive, as CHD or as BIN/CUE.
3. Point the launcher at the image (release programs), or follow `docs/building-from-your-disc.md` on
   `mml1-1.0` to build from source. The build checks the image's hashes and refuses any other version.

The project does not provide, link to or help find disc images.

## Building from source

Check out `mml1-1.0` (or `mml1-2.0`) and follow its `README.md` and `docs/building-from-your-disc.md`.

## License

The project's own work is [MIT-licensed](LICENSE). The license grants no rights to the original game, its data or
third-party components; see [LEGAL.md](LEGAL.md).

## Credits

- The original game: Capcom (1997, 1998). This project is not affiliated with or endorsed by Capcom or Sony.
- Decompilation tools: [maspsx](https://github.com/mkst/maspsx), [asm-differ](https://github.com/simonlindholm/asm-differ),
  [decomp-permuter](https://github.com/simonlindholm/decomp-permuter), [objdiff](https://github.com/encounter/objdiff),
  the [old-gcc](https://github.com/decompals/old-gcc) compiler builds and [mkpsxiso](https://github.com/Lameguy64/mkpsxiso).
- PC port: [SDL3](https://www.libsdl.org/), [Dear ImGui](https://github.com/ocornut/imgui) and
  [libchdr](https://github.com/rtissera/libchdr); each keeps its own license (`THIRD_PARTY_NOTICES.txt` in a release).
- Hardware documentation: [psx-spx](https://psx-spx.consoledev.net/). Behaviour checks: [PCSX-Redux](https://github.com/grumpycoders/pcsx-redux),
  used as a black box.
- Names: [The Cutting Room Floor](https://tcrf.net/)'s published notes on the game, for naming only.
