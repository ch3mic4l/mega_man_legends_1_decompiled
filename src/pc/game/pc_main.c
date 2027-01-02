/* The PC game program's entry point (docs/pc-port/closure.md, "Closure" and docs/pc-port/pc-game-start-up.md, "pc_game start-up"; M7 tasks 8 and 10).
 *
 *     pc_game [--play [--headless]] [--launcher | --no-launcher] [--cue FILE | --chd FILE] [--exe-sha1 HEX] [--frames N] [--ramhash FILE [--ramlines FILE] [--rammask FILE [--ramowned FILE]] [--checkpoints N] [--margin N]]
 *             [--window [--scale N] [--fullscreen] [--audio-latency MS] [--test-late FIRST:COUNT:US]... [--overlay-test-card]] [--skip-cutscene] [--dump-frame N FILE]... [--dump-at MOMENT FILE]...
 *             [--dump-gpu-at MOMENT FILE [--gpu-lead N]] [--exit-after-dumps] [--perf-log FILE] [--flicker-log FILE [--flicker-passes FIRST:LAST]]
 *             [--press MOMENT BUTTON[+BUTTON...][,HOLD]]... [--press-file FILE]... [--trace-state] [--trace-sound]
 *             [--jev-log FILE [--jev-from N] [--jev-step K] [--jev-end-pass N] [--jev-live STATE_FIFO ACTION_FIFO [--jev-wait S]]]
 *             [--mash-text] [--fast-loading] [--glyphs off|auto|YBAX|XABY|△○×□]
 *             [--card1 PATH | --no-card1] [--card1-scratch] [--card2 PATH | --no-card2] [--card2-scratch]
 *             [--play-timer]
 *             [--save-at MOMENT INDEX [--save-at ...] --save-card NAME [--save-card-from CARD] [--save-stage N ...] [--save-entry N ...] [--save-pos X,Y,Z,ANG ...]
 *              [--save-car STAGE,AREA ...]]
 *             [--state-at MOMENT STATE SUB] [--option KEY=VALUE]... [--no-options-pages] | --list-options | --version
 *             [--support-at MOMENT] [--audio-wav FILE] [--no-audio]
 *
 * No arguments, or --play with other options, loads user settings and opens a window (docs/playing.md). --play --headless keeps
 * the player's disc and card paths for bounded checks. Existing flag-only invocations keep their developer defaults and do not read config.
 * --option KEY=VALUE sets an option for this run, over the config file; --list-options prints them all (docs/playing.md, "Options").
 * --version (alone) prints what this build is (config/pc_version.yaml and the commit); every run's first line says the same.
 * --perf-log FILE (under build/; docs/playing.md, "Performance") records one CSV row per vblank, up to 216,000 rows (~one hour).
 * Headless logging installs the software GPU and is unpaced. Reaching the limit closes the log and play continues.
 * --drop-trace FILE (under build/; docs/pc-port/extern-object-bounds-and-decl-vs-decl-alias-hazards-m7-pcbounds1-r1-m7-pcbounds1fix-r1.md, "Drops last longer") writes one line per pass in which a drop lies in the effect pool, and the
 * pool's highest use at the end, a developer option.
 * --flicker-log FILE (under build/; docs/pc-port/video.md, "Flicker capture") records what flickered in each pass and why, a developer option;
 * --flicker-passes limits its lines to a range of passes. It draws with the software GPU and changes nothing of the game's state.
 *
 * What the PS1's boot does before the game's own code, done here by C: the disc image (--cue or --chd; developer default disks/us/MML.cue, else disks/us/MEGAMAN_LEGENDS.chd)
 * is opened read-only through the CD layer, ROCK_NEO.EXE is found through ISO 9660 and read through the libcd HLE (src/pc/cd/cd_exe.c,
 * which `pc_cdcheck` shares), its SHA-1 is compared with --exe-sha1 (the runner passes config/disc.us.yaml's), the text segment is
 * loaded into ps1ram at the header's address and the bss range cleared, and the loaded image is checked against the file. Then the R4
 * table, the kernel HLE's block and the clock are set up and the game's `main`, the function behind the marker symbol `main_TEXT_START`
 * (`Game_run_frame_loop`), is called. The closure's stubs stop the run at the first game function that is still asm or the first Psy-Q library
 * call that has no HLE: `pc_missing_func: <name> ...` / `pc_missing_lib: <name> ...` on stderr, then abort (docs/pc-port/closure.md, "How to
 * read a stop line"; `make pc-game` runs this and prints that line).
 *
 * --frames N (N >= 1) ends the run, exit 0 and the line `pc_game: frames N reached` on stdout, when N passes of the game's frame loop have
 * completed (PC_HOOK(frame) at the top of the loop of `main`: the call that starts pass N, so the N passes ran whole; docs/pc-port/pc-game-start-up.md,
 * "Idle hook"). The wait at the top of every pass spends one vertical blank of model time per spin (PC_HOOK(idle)), so the clock, the
 * VSyncCallback function and the CD events run. Without --frames the loop is unbounded (the --timeout of the runner is the only end).
 *
 * --ramhash FILE writes the PC side of the boot-rung RAM comparison (src/pc/runtime/ramhash.c): checkpoint 0 just before `main`, one per
 * entry of Cd_request_finish (PC_HOOK(checkpoint)), the file rewritten at each so an aborting run leaves the checkpoints it reached;
 * the program exits 0 when the stop rule is met (`--checkpoints N` takes 0..N, else the first title-loaded one plus `--margin`, default 1).
 * FILE lies under <repository root>/build (a relative one is relative to the root). --ramlines FILE (with --ramhash) also writes the hashes of
 * every 64-byte line of the RAM at every checkpoint, in a second file of the same rules (the narrowing of ramhash_compare.py).
 * --rammask FILE (with --ramhash) is the word mask tools/pc/ramhash_mask.py writes: the listed words of a scratch copy of the RAM are zeroed
 * (or reduced to their `keep` bits) before the hashes are made, as the Redux probe does from the same file (docs/pc-port/word-masks.md, "Word masks");
 * the file's SHA-1, checked against its header, is recorded in both results. --ramowned FILE (with --rammask) is the ownership record of the
 * mask's guarded (loader-leftover) words that tools/pc/redux_ramhash.py writes beside redux.json: per checkpoint, the words a load wrote
 * since checkpoint 0 on Redux, which are compared, not masked; a mask with guarded words needs it.
 *
 * --window and --dump-frame show the picture (src/pc/game/frontend.h; docs/pc-port/video.md, "Video"): an SDL3 window with the display area of the
 * software GPU's VRAM once per vblank and the pad on the keyboard and gamepad, and PNGs of the display area at given vblanks
 * (--dump-frame) or at given game moments (--dump-at pass:P / cd:N+K, docs/pc-port/same-moment-frames.md, "Same-moment frames"); --dump-gpu-at MOMENT FILE writes the GPU's
 * input up to a moment instead (docs/pc-port/gpu-input-capture.md, "GPU input capture"; --gpu-lead N passes before it the capture starts, default 3);
 * --exit-after-dumps ends the run (exit 0, `pc_game: dumps done`) once every one of them is written. Without them SDL's video is never
 * started. A --dump-frame the run ended before is exit 1 (`pc_game: --dump-frame N: the run ended at vblank M`).
 *
 * --press MOMENT BUTTON[+BUTTON...][,HOLD] (repeatable; up to 200,000 presses in all; src/pc/runtime/pad_script.h, docs/pc-port/clock-and-pad.md, "Scripted input") presses
 * pad buttons at a game moment (pass:P or cd:N+K, as --dump-at) for HOLD passes of the frame loop (default 6): the mask goes to port 1
 * through the pad core (pc_pad_set_mask) and the game reads it at the next vblank, the way it reads the SDL keyboard. Each press going
 * down and coming up prints a `pc_game: press K MOMENT BUTTONS down|up at pass=.. cd=.. since=..` line (the observations the Redux
 * comparison checks; MOMENT and BUTTONS are rendered from the parsed press, the buttons in the list's order, each once), and a change of
 * the pad mask a `pc_game: pad mask ...` line, both with the game's state words. Not with --window (the SDL input owns the mask there).
 * --press-file FILE (repeatable) adds the presses of a press script (tools/pc/pressscript.py: one `MOMENT BUTTON[+BUTTON...][,HOLD]` a line, `#`
 * comments), each line through the same parser as --press; the presses of --press and --press-file are numbered in the order of the arguments.
 * --pad-phase-trace FILE (opt-in, off by default; src/pc/runtime/pad_phase.h, docs/pc-reduxchain.md) reads `P pass=<P> raw=0x<HEX>` sample rows from a
 * Redux replay trace and commits scripted pad edges at Redux's `Pads_update` sample boundary in either direction (keeping the old mask through
 * `Pads_update` when Redux still sees it, or refreshing the pad buffer before `Pads_update` when Redux already sees the edge). Headless only, not
 * with --jev-record.
 * --trace-state prints a `pc_game: state ...` line at every top of the loop where Game_stage or the stage window's word changed (the run
 * to a menu), a `pc_game: main state S step N ...` line where the game record's state or sub byte (Game_work[0], [1]) changed, and a
 * `pc_game: seq 0/0 playing V ...` line where sequence 0 of access 0 started or stopped playing (what SsIsEos(0, 0) answers; D9 S13).
 * A `pc_game: stage visit ...` line records stage, window, area, live state and scripted play input when any of those fields changes.
 * --trace-sound prints the sound library's calls and the SPU's key events (D9 S13, the live side of tools/pc/libsnd_live.py): a
 * `pc_game: snd call vblank=V tick=T in=I FN A B C D` line at every recorded libsnd/libspu call (src/pc/runtime/snd.h, the arguments as
 * recorded), a `pc_game: snd key vblank=V tick=T in=I on|off mask=0x..` line at every SPU key on or off, and for each voice a key on
 * starts a `pc_game: snd voice vblank=V tick=T v=N start=0x.. pitch=0x.. adsr1=0x.. adsr2=0x.. vl=0x.. vr=0x..` line with the
 * registers it starts from. T is the sound tick (pc_snd_seq_now), I 1 inside the sound tick (the sequencer and the queued keys). A CC99
 * loop rewind (D9 S21) prints `pc_game: snd rewind vblank=V tick=T acc=A seq=S n=N`: T the sound tick of the loop end (the CC99 30 event)
 * that rewound sequence S of access A for the N-th time since its play; the line comes at that sequence's next event (V).
 *
 * --jev-log FILE (src/pc/game/jev_link.h; docs/emulator.md, "The PC backend"; under build/) logs the Jev probe's state line (`S pass=.. cd=..
 * stage=.. win=.. x=.. ...`) at every --jev-step-th top of the frame loop from --jev-from (defaults 6 and 0) and ends the run at the top of
 * --jev-end-pass; --jev-live STATE_FIFO ACTION_FIFO also sends each line down the first FIFO and waits (--jev-wait seconds, default 120) for the
 * player's reply on the second (`A BUTTON[+BUTTON]|- HOLD` presses, `Q why` ends the run), the protocol of redux/jev_probe.lua. Headless only.
 * --jev-record (also with --window and the presses above) logs the pad the game sees, `pad <pass> 0x<mask>`, the recorder of that probe: a
 * human's recording of a window run (tools/pc/jev_play.py record --backend pc --window); --jev-synth is its synthetic feed for the tests.
 *
 * The memory cards (src/pc/card/card_host.h; docs/pc-card.md, "Memory card", "T4: host side"): one raw 131,072-byte image file per card.
 * --card1 PATH names the import source (developer default mml-port/cards/card1.mcd), none with --no-card1. Card 2
 * is empty unless enabled. Persistent cards use a -2.0 sibling seeded once from that source or blank. Changes go to the sibling
 * (temporary file, fsync, rename), also at exit and on SIGINT/SIGTERM/SIGHUP; a second instance on the same card, an unwritable file or
 * directory, a wrong size and the .gme/.vmp/.psv formats are setup errors. --cardN-scratch plays the card from memory (a copy of its file if it
 * exists, else a blank card), writes nothing, creates nothing and says at exit that the changes were discarded. Automated runs
 * (tools/pc/game_run.py and the tools that start this program) always pass --card1 build/pc/cards/<name>.mcd --card1-scratch: they never
 * touch the user's card. Both cards are planned (looked at, nothing made) and checked against each other and against every output of the
 * run before anything is created; then the directories, locks and missing files are made (pc_cardhost_plan/commit).
 *
 * --save-at MOMENT INDEX --save-card NAME (INDEX 0..4; NAME one plain file name, the new card file in this repository's build/pc/cards/: opened from the
 * root one directory at a time without following a link and made relative to that descriptor, card_host.h pc_cardhost_plan_new; an existing name, a
 * name with a "/" and any --card1 option are refused, exit 2; --save-card-from CARD makes the new card a copy of the raw card image CARD, read
 * only, instead of a blank one, so a route that Continues from CARD saves on: m7-pcplay20) is the generator of a card with a save file (docs/pc-card-t9.md, "T9a"): at
 * the moment (pass:P / cd:N+K, as --press) the game's own save code runs on the state the game is in: the packer Save_image_build builds the
 * 0x1F00-byte image in Cd_sector_ring, Save_image_seal seals it with the checksums, and Card_file_write writes it to slot 0 as the file named
 * Save_file_names[INDEX] ("BASLUS-00603-DASH0n"), the three calls the save screen makes (Card_slot_save_load, step 3); then the program ends (exit 0,
 * `pc_game: saved ...`, and the card file written back as at any exit). --save-stage N (0..127) sets Game_stage to N just before the packer runs,
 * so the save is of stage N (the load screen names the stage from that byte; the opening scene the scripted New Game path stays in is stage 0,
 * whose label is "No data!"): everything else in the image is the live state of that moment. The card file is game output: under build/,
 * never committed. --save-at may be given up to five times (distinct INDEXes, increasing pass moments): the saves are made in that order, in
 * one run, into the one new card (docs/pc-card-t9.md, "T9i"), and the program ends after the last; --save-stage once applies to every save, or once
 * per --save-at (the k-th for the k-th). --save-entry N (0..127; given as --save-stage is) sets the title-controller entry D_800C1B61[0] to N just before
 * the packer runs, the entry a card made in the game has (the scripted New Game path leaves 1, and a stage whose entry table has one word, as stage 18's
 * D_80108410 has, then indexes past it: docs/hard/hard-m7-sweep72.md, "Stage 18"); without it the save holds the live entry, as before.
 * --save-pos X,Y,Z,ANG (four integers -32768..32767; given as --save-stage is) sets the player's position (Player_work +0x14, x y z) and angle
 * (rot.y, +0x56) just before the packer: the save keeps them and the load's unpacker makes them the spawn record's (D_800C3560.., D_800C356A),
 * where Continue puts the player. With --save-stage and --save-entry it makes a card that starts at a real spawn point of another stage
 * (tools/pc/stage_spawns.py picks one from the stage's own tables; docs/pc-stagecards.md); without it the save holds the live position.
 * --save-car STAGE,AREA (two integers 0..127; given as --save-stage is) parks the support car there just before the packer: the Game_work bytes
 * D_800C1B88 (the car is out: 1), D_800C1B89 (its stage) and D_800C1B8A (its area), which the save keeps (image +0x204..+0x206) and the spawn list
 * reads (Stage_spawn_entry_list spawns a kind-0x60 selector-0x11 entry, the car, only in that stage and area); Roll's own "Support Car" choice writes
 * the stage and area bytes the same way (Support_roll_car_menu: answer 0 is stage 3, area 1). Without it the save holds the live bytes
 * (docs/pc-playthrough.md, milestone 16).
 *
 * --state-at MOMENT STATE SUB (once; src/pc/runtime/state_at.h; docs/pc-card-t9.md, "T9l") is the harness that reaches a game screen no press reaches:
 * at the moment (pass:P / cd:N+K) it writes the state byte and the sub byte of the game record Game_work (STATE, SUB digits, 0..255) and, for STATE 6
 * (the card screens), zeroes the 0x14-byte screen record Card_screen_work; nothing else is touched, the run goes on (a `--press` then walks the screen)
 * and a `pc_game: state-at ...` line says what was written.
 *
 * --support-at MOMENT (once; src/pc/runtime/support_at.h; docs/pc-card-t9.md, "T9q") is the narrow harness for the SUPPORT screen: at the moment it writes the
 * value 1 in the request byte of the game record (D_800C1B91, what nine stage objects do) and nothing else, and only while the game is in state 3; the
 * game's own state-3 handler then takes it to state 5. In another state nothing is written and the program ends with `pc_game: setup error: ...`, exit 2. A moment the
 * run ended before (the frame bound came first) is exit 1: `pc_game: --support-at MOMENT: the run ended at pass P` and a line saying the request was never written.
 *
 * --audio-wav FILE and --no-audio are the sound output (src/pc/sdl/audio.h, src/pc/runtime/wav_out.h; docs/pc-port/clock-and-pad.md, "Sound output (D9 S7)"):
 * the frames the sound clock makes due (44,100 Hz s16 stereo, floor(ticks x 49 / 10), 735 a vblank) go to a WAV (FILE under build/, the rule of
 * --ramhash; its sizes rewritten after every write, so any exit leaves a complete WAV; a write error stops the WAV with one message, not the run)
 * and/or the SDL audio device. A headless run never opens a device; --window opens one unless --no-audio (a device that cannot be opened is a
 * warning, and the null sink below takes its place: P19). --no-audio without --audio-wav installs the null sink (audio.h, pc_audio_open_null; m7-pcplay2): the frames are rendered and
 * discarded and the sequencer ticks at the same pace, so SsIsEos turns and a death reaches GAME OVER and the title headless. With neither
 * --audio-wav nor --no-audio a headless run installs no sink (the sequencer never ticks).
 * At exit one `pc_game: audio: ...` line on stderr gives the frames, ticks, vblanks, WAV bytes and the device's dropped frames.
 *
 * --spu-snaps LIST DIR (D9 S20, src/pc/game/spu_snap.h; repeatable lists, one DIR): the reverb work area and the unit's buffer address at the
 * listed vblanks' sequencer ticks, under build/, for tools/pc/reverb_area.py. Read only; needs a sink (--audio-wav, --no-audio or a window's device).
 * D9 S17 (docs/pc-port/clock-and-pad.md, "Output timing (D9 S17)"): the device plays the ring through a rate control, so a slow game slows the audio
 * instead of cutting it; with a device a second line `pc_game: audio: output: ...` gives its underruns, stalls, ratio and latency.
 * --audio-latency MS (with the device; 20..180) sets its trough target (default 4 vblanks, 66.7 ms). --test-late FIRST:COUNT:US (with
 * --window; up to 4) makes the window's vblanks FIRST..FIRST+COUNT-1 US microseconds late each: the measured runs' slow host.
 * --skip-cutscene turns Skip cutscene on (docs/pc-port/video.md, "Skip cutscene"); in a headless run CROSS of the pad script is OK.
 * --overlay-test-card (with --window) draws the overlay layer's test card over the picture (docs/pc-port/video.md, "Overlay layer").
 *
 * Exit status: 0 the program ended (a --ramhash run that reached its stop rule); 2 it could not start (usage, no disc image or one
 * too short for its own directory and the EXE, another EXE than --exe-sha1, a malformed EXE, an unusable --ramhash path, checkpoint 0
 * not writable: one `pc_game: setup error: ...` line on stderr); a runtime fatal (`ps1: ...`, a closure stub, a later checkpoint that
 * cannot be written) is an abort. Exit 1: the frame bound ended the run before a requested dump or the --support-at moment was reached. */
#include "audio.h"
#include "card_host.h"
#include "kernel.h"
#include "pc_card.h"
#include "cdqueue.h"
#include "cardwork.h"
#include "plwork.h"
#include "taskrec.h"
#include "clock.h"
#include "../features/play_timer.h"
#include <SDL3/SDL_events.h>
#include "../features/timer_display.h"
#include "r4.h"
#include "../features/run_shoot.h"
#include "../features/start_menu_save.h"

#include "cd_drive.h"
#include "cdring.h"
#include "cpu_time.h"
#include "cd_exe.h"
#include "frontend.h"
#include "framedump.h"
#include "fbcensus.h"
#include "classcensus.h"
#include "../features/flickcap/flickcap.h"
#include "gpu_select.h"
#include "vk/vk_backend.h"
#include "vk/vk_clock.h"
#include "fntwins.h"
#include "hooks.h"
#include "jev_link.h"
#include "outpath.h"
#include "pad.h"
#include "pad_phase.h"
#include "pad_script.h"
#include "pc_hooks.h"
#include "ramhash.h"
#include "runtime.h"
#include "scene.h"
#include "snd.h"
#include "sound_clock.h"
#include "spu.h"
#include "spu_snap.h"
#include "state_at.h"
#include "support_at.h"
#include "../psyq/libsnd_seq.h"
#include "wav_out.h"
#include "user_config.h"
#include "../features/renderer_opt.h"
#include "../features/settings/settings_open.h"
#include "../features/version/version.h"
#include "../features/fast_loading/fast_loading.h"
#include "../features/fix_flicker/fix_flicker.h"
#include "../features/fsr1/fsr1.h"
#include "../features/input/input.h"
#include "../features/skip/skip.h"
#include "../features/skip/skip_prompt.h"
#include "mojislot.h"
#include "../features/glyphs.h"
#include "../features/key_names.h"
#include "../features/fast_loading.h"
#include "../features/long_drops.h"
#include "../features/aim/aim.h"
#include "../features/aim/crosshair.h"
#include "../features/aim/targets.h"
#include "../features/precise/lookup.h"
#include "../features/interp/between.h"
#include "../features/interp/frame_rate.h"
#include "../features/upscale/live.h"
#include "../features/upscale/picture.h"
#include "../features/interp/steps.h"
#include "../features/interp/backdrop.h"
#include "../features/steady_models.h"
#include "../features/options/option_table.h"
#include "../features/options/options_screen.h"
#include "../features/options/bindings.h"
#ifdef PC_GAME_LAUNCHER
#include "../launcher/desktop_install.h"
#include "../launcher/launcher.h"
#endif
#include "video.h"

#include <limits.h>
#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define EXE_NAME "ROCK_NEO.EXE"

/* The root of the developer outputs (--ramhash, --dump-frame, --audio-wav, --spu-snaps, --save-card, the Jev feed: each confined to
 * <root>/build) and of the developer disc default (<root>/disks/us/). A Linux developer build bakes in its checkout (PC_REPO_ROOT, from
 * tools/pc/configure_pc.py). A release build (PC_RELEASE: build/pc/release/pc_game, the program `make dist-linux` ships, and
 * build/win/release/pc_game.exe; user ruling RP-Q2 (b), 2026-12-01) holds no build path: the root is the folder the executable is
 * in, found at start-up. On Windows every build takes that folder (or --data-root; posix_compat.h: pc_win_data_root), a drive-letter
 * path with '/' separators. Player mode uses neither (its disc and cards come from the player settings). */
#ifdef PC_RELEASE
#ifdef PC_REPO_ROOT
#error "a release build takes no PC_REPO_ROOT (tools/pc/configure_pc.py and tools/pc/win/configure_win.py, the release objects)"
#endif
#elif !defined(PC_REPO_ROOT)
#error "PC_REPO_ROOT must be defined (tools/pc/configure_pc.py passes it)"
#endif

#ifdef _WIN32
#define PC_DATA_ROOT pc_win_data_root()
static char win_default_cue[PATH_MAX], win_default_chd[PATH_MAX];
#define DEFAULT_CUE win_default_cue
#define DEFAULT_CHD win_default_chd
#define PLAYING_GUIDE "docs/playing.md"
#elif defined(PC_RELEASE)
#include <SDL3/SDL_filesystem.h>
static char dev_root[PATH_MAX];
static char release_cue[PATH_MAX + 32], release_chd[PATH_MAX + 32];
#define PC_DATA_ROOT dev_root
#define DEFAULT_CUE release_cue
#define DEFAULT_CHD release_chd
#define PLAYING_GUIDE "README-FIRST.txt beside pc_game"

/* dev_root = the executable's folder (SDL_GetBasePath, '/' separators, no trailing one); 0, or -1 with `err` filled */
static int dev_root_init(char *err, size_t err_size) {
    const char *base = SDL_GetBasePath();
    size_t n, k;
    if (base == NULL || (n = strlen(base)) == 0 || n >= sizeof(dev_root)) {
        snprintf(err, err_size, "cannot find the folder of the executable");
        return -1;
    }
    for (k = 0; k < n; k++) {
        dev_root[k] = base[k] == '\\' ? '/' : base[k];
    }
    dev_root[n] = 0;
    while (n > 1 && dev_root[n - 1] == '/') {
        dev_root[--n] = 0;
    }
    snprintf(release_cue, sizeof(release_cue), "%s/disks/us/MML.cue", dev_root);
    snprintf(release_chd, sizeof(release_chd), "%s/disks/us/MEGAMAN_LEGENDS.chd", dev_root);
    return 0;
}
#else
#define PC_DATA_ROOT PC_REPO_ROOT
#define DEFAULT_CUE PC_REPO_ROOT "/disks/us/MML.cue"
#define DEFAULT_CHD PC_REPO_ROOT "/disks/us/MEGAMAN_LEGENDS.chd"
#define PLAYING_GUIDE PC_REPO_ROOT "/docs/playing.md"
#endif

void Game_run_frame_loop(void);          /* main_TEXT_START: crt0's `main`, an alias in the matching build's link */

extern const Ps1FnTable pc_r4_main;      /* build/pc/closure/r4_main.c, generated by tools/pc/closure.py */
extern const Ps1OvlSet pc_r4_ovl;        /* build/pc/closure/r4_ovl.c: the overlays' tables, windows and ids */

/* the range crt0 clears, `D_80098158` / `D_800C5688` of the matching build's ELF (tools/pc/gen_syms.py, build/pc/syms.ld): the EXE header
 * has no bss range, crt0's first loop zeroes this one */
extern u8 pc_main_bss_start[], pc_main_bss_end[];
extern s8 Game_stage;                    /* main's data symbol, placed in ps1ram by syms.ld */
extern u8 Game_work[];                  /* Game_work: byte 0 the state, byte 1 the sub-state */
extern s8 D_800C1B61[];                  /* the title-controller entry point, [0] */
extern u8 D_800C4C48[];                  /* Scene_work, byte 0 is the active scene flag */

static PcRamhash *ramhash;
static PcFrontend *frontend;
static u32 frame_limit;                  /* --frames, 0 = none */
static PcAudioOut *audio;                /* the sound output (--audio-wav, the device of --window), NULL = none */
extern void (*pc_card_delay)(int active);

static int close_at_wait;

static void card_delay(int active) {
    int skip = pc_fast_card_delay(active);
    pc_audio_card_delay(audio, skip && !getenv("MML_SHOW_LOADING"));
    if (active && getenv("MML_CARD_TIMING")) {
        printf("card-wait %u %d\n", pc_clock_vblanks(), skip);
        if (close_at_wait) {
            SDL_Event event = {0};
            event.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED;
            if (!SDL_PushEvent(&event)) ps1_fatal("cannot queue card test close");
            printf("card-close queued\n");
            close_at_wait = 0;
        }
    }
}

static void report_spu_snaps(void) {
    fprintf(stderr, "pc_game: --spu-snaps: %d written%s\n", pc_spu_snap_written(), pc_spu_snap_failed() ? ", stopped by a write error" : "");
}

/* at every exit (atexit, registered after the frontend's so it runs before SDL is shut down): the sink out, the device closed, the WAV's final
 * sizes, and the summary line */
static void close_audio(void) {
    PcAudioOut *out = audio;

    audio = NULL;
    (void)pc_audio_close(out, 1);
}

/* Skip cutscene's view of the program (features/skip/skip.h). It reads the 2.0 actions itself unless the aim's pass start does. */
static int input_latched;                /* on_aim_pass is installed: control scheme 2.0 (change_scheme) */
static int skip_window, skip_prompt_up;

static int skip_ok_held(void) {
    if (!input_latched) pc_input_pass();
    return skip_window ? pc_input_ok_held() : (pc_pad_mask() & PC_PAD_CROSS) != 0; /* no window, no focus: the pad script's CROSS */
}

/* The Options pages' OK of its own (options_screen.h). No window: the pad script has no such input. */
static int options_ok(void) {
    return skip_window && pc_input_ok_alone();
}

static u16 skip_ok_bits(void) {
    return skip_window ? pc_input_ok_bits() : pc_pad_mask() & PC_PAD_CROSS;
}

/* The owner is asked again before every input (poll_input_owner), here first so that nothing older counts for the prompt. */
static void skip_prompt(int up) {
    skip_prompt_up = up;
    pc_input_set_screen(up ? PC_INPUT_TEXT : PC_INPUT_PLAY);
}

static void skip_unseen(int on) {
    pc_frontend_unseen(frontend, on);
}

static void on_skip_option(int before, int now) {
    static int started;

    (void)before;
    pc_input_want(PC_INPUT_SKIP, now ? PC_INPUT_OK : 0);
    if (started) {
        pc_skip_set(now);
    } else if (now) {
        started = 1;
        pc_skip_start(&(PcSkipHost){skip_ok_held, skip_ok_bits, skip_prompt, skip_unseen});
        pc_skip_prompt_start();
    }
}

static void on_mash_option(int before, int now) {
    (void)before;
    pc_mash_text_enable(now);
}

static int usage(const char *why) {
    fprintf(stderr, "pc_game: setup error: %s\n", why);
#ifdef _WIN32
    fprintf(stderr, "Windows: [--data-root DIR] (default: beside pc_game.exe)\n");
#endif
    fprintf(stderr, "usage: pc_game --install-desktop | --uninstall-desktop (alone: the Linux app menu entry)\n");
    fprintf(stderr, "usage: pc_game [--play [--headless]] [--launcher | --no-launcher] [--cue FILE | --chd FILE] [--exe-sha1 HEX] [--frames N] [--ramhash FILE [--ramlines FILE] [--rammask FILE [--ramowned FILE]] [--checkpoints N] [--margin N]]\n"
                    "                [--window [--scale N] [--fullscreen] [--audio-latency MS] [--test-late FIRST:COUNT:US]... [--overlay-test-card]] [--skip-cutscene] [--dump-frame N FILE]... [--dump-at MOMENT FILE]...\n"
                    "                [--dump-gpu-at MOMENT FILE [--gpu-lead N]] [--exit-after-dumps] [--perf-log FILE] [--flicker-log FILE [--flicker-passes FIRST:LAST]]\n"
                    "                [--drop-trace FILE] [--drop-spray PASS:SPEC[:DX]]... [--drop-switch PASS:on|off]...\n"
                    "                [--press MOMENT BUTTON[+BUTTON...][,HOLD]]... [--press-file FILE]... [--pad-phase-trace FILE] [--trace-state] [--trace-sound] [--aim-2.0]\n"
                    "                [--run-shoot]\n"
                    "                [--jev-log FILE [--jev-from N] [--jev-step K] [--jev-end-pass N] [--jev-live STATE_FIFO ACTION_FIFO [--jev-wait S]]\n"
                    "                           [--jev-foe] [--jev-foe-sel SEL[,SEL...]] [--jev-recs] [--jev-ramdump LIST] [--jev-wrec G:R[,G:R...]] [--jev-record [--jev-synth \"PASS|BUTTON[+BUTTON]|HOLD;...\"]]]\n"
                    "                [--mash-text] [--fast-loading] [--glyphs off|auto|YBAX|XABY|△○×□]\n"
                    "                [--card1 PATH | --no-card1] [--card1-scratch] [--card2 PATH | --no-card2] [--card2-scratch]\n"
                    "                [--save-anywhere]\n"
                    "                [--play-timer]\n"
                    "                [--save-pos X,Y,Z,ANG ...] (with --save-at: the saved player point and angle)\n"
                    "                [--save-car STAGE,AREA ...] (with --save-at: where the saved support car is parked)\n"
                    "                [--save-at MOMENT INDEX [--save-at ...] --save-card NAME [--save-card-from CARD] [--save-stage N ...] [--save-entry N ...]] [--state-at MOMENT STATE SUB]\n"
                    "                [--support-at MOMENT] [--audio-wav FILE] [--no-audio] [--spu-snaps LIST DIR] [--cd-timing off|cpu] [--stage-setup-charge | --no-stage-setup-charge]\n"
                    "                [--option KEY=VALUE]... [--no-options-pages] | --list-options | --version\n");
    return 2;
}

/* the player's settings file and what it holds; NULL in a developer run, which keeps no settings */
static PcUserConfig *kept_config;
static const char *kept_config_path;

/* the options pages closed: the rows changed there go into the file, those --option set for this run do not. 0: they are in the file, or
 * this run keeps none; -1: the file could not be written, and the pages hand the same rows over again later (options_screen.h) */
static int save_options(const unsigned char changed[PC_OPT_COUNT]) {
    char err[512];

    if (kept_config == NULL) return 0;
    if (changed[PC_OPT_RENDERER]) pc_renderer_opt_chosen();
    for (int i = 0; i < PC_OPT_COUNT; i++) {
        if (changed[i]) kept_config->options[i] = pc_option_stored((PcOptionId)i);
    }
    if (changed[PC_OPT_DISPLAY]) kept_config->fullscreen = pc_option_stored(PC_OPT_DISPLAY);
    if (changed[PC_OPT_SCALING]) kept_config->fit = (PcUserFit)pc_option_stored(PC_OPT_SCALING);
    if (changed[PC_OPT_FILTER]) kept_config->filter = (PcUserFilter)pc_option_stored(PC_OPT_FILTER);
    if (pc_user_config_save(kept_config_path, kept_config, err, sizeof(err)) != 0) {
        fprintf(stderr, "pc_game: the settings could not be saved: %s\n", err);
        return -1;
    }
    return 0;
}

static int trace_state;                  /* --trace-state */
static int wait_for_picture;
static int warn_upscaler;

static void warn_if_ignored(PcOptionId id) {
    int stored = pc_option_stored(id);
    const char *reason = pc_option_value_reason(id, stored);
    if (reason && pc_option(id) != stored)
        fprintf(stderr, "pc_game: --option %s has no effect: %s\n", pc_option_row(id)->key, reason);
}

/* "Upscaler quality" says what it draws at now and for which size of the picture in the window. */
static void quality_sizes(void) {
    const unsigned resolution = (unsigned)pc_render_scale_option();
    UpscaleSize size = {0, 0, 320u * resolution, 240u * resolution};

    (void)pc_upscale_output(320, 240, &size);
    pc_option_output((int)resolution, size.output_width, size.output_height);
}

static void refresh_upscalers(void) {
    static unsigned last;
    static int active;
    unsigned generation;
    struct VkDev *device;

    quality_sizes();
    /* The Vulkan presenter moves the renderer on the first game picture, not on window creation. */
    if (wait_for_picture && gpu_select_mode() == GPU_SELECT_VULKAN && !pc_render_scale_has_picture()) return;
    wait_for_picture = 0;
    if (gpu_select_mode() != GPU_SELECT_VULKAN) {
        if (active) pc_option_probe(NULL, upscale_probe);
        active = 0;
    } else if (vkback_upscaler(&device, &generation) && (!active || generation != last)) {
        active = 1;
        last = generation;
        uint64_t begin = trace_state ? pc_video_ticks_ms() : 0;
        pc_option_probe(device, upscale_probe);
        if (trace_state) fprintf(stderr, "pc_game: upscaler probe generation %u took %llu ms\n",
                                 generation, (unsigned long long)(pc_video_ticks_ms() - begin));
    }
    if (warn_upscaler) {
        warn_upscaler = 0;
        warn_if_ignored(PC_OPT_UPSCALER);
    }
}

static void on_options_pass(void) {
    pc_renderer_opt_pass();
    refresh_upscalers();
    pc_option_pass(Game_work[0], Game_work[1]);
    pc_long_drops_pass(pc_hooks_frames_completed() + 1, pc_clock_vblanks());
}

/* The option table comes into force: the config file's, and over them those of --option (given[row], already stored). */
static void start_options(const PcUserConfig *config, const char *config_path, const int given[PC_OPT_COUNT], int cd_timing_given, int window) {
    for (int i = 0; i < PC_OPT_COUNT; i++) {
        if (config != NULL && !given[i] && pc_option_in_config((PcOptionId)i)) {
            pc_option_set((PcOptionId)i, config->options[i]);
        }
    }
    if (config != NULL) {
        const int elsewhere[][2] = {{PC_OPT_DISPLAY, config->fullscreen}, {PC_OPT_SCALING, (int)config->fit}, {PC_OPT_FILTER, (int)config->filter}};

        for (size_t i = 0; i < sizeof(elsewhere) / sizeof(*elsewhere); i++) {
            if (!given[elsewhere[i][0]]) pc_option_set((PcOptionId)elsewhere[i][0], elsewhere[i][1]);
        }
    }
    if (!cd_timing_given) { /* --cd-timing fixes the timing of its run */
        pc_fast_loading_install();
    } else {
        pc_option_set(PC_OPT_FAST_LOADING, 0);
    }
    pc_fsr1_install();
    pc_fix_flicker_install();
    pc_steady_models_install();     /* why the row `graphics.steady_models` is greyed (the renderer, the scale) */
    pc_frame_rate_install();
    pc_option_on_change(PC_OPT_MASH_TEXT, on_mash_option);
    pc_renderer_opt_start(config_path);
    wait_for_picture = window;
    refresh_upscalers();
    if (window) {
        struct VkDev *device;
        unsigned generation;

        pc_option_await_device(vkback_upscaler(&device, &generation));
    }
    pc_option_start();
    pc_render_scale_start();
    for (int i = 0; i < PC_OPT_COUNT; i++) {
        if (!given[i]) continue;
        if (wait_for_picture && i == PC_OPT_UPSCALER && pc_option_stored(PC_OPT_UPSCALER) >= 2) warn_upscaler = 1;
        else warn_if_ignored((PcOptionId)i);
    }
    pc_hooks_set_features_pass(on_options_pass);
}

static int setup_error(const char *what, const char *why) {
    fprintf(stderr, "pc_game: setup error: %s: %s\n", what, why);
#ifdef _WIN32
    pc_win_hold_console();
#endif
    return 2;
}

/* --support-at: the stage objects' request for the SUPPORT screen (the game record's request byte set to 1) at a moment, once, in state 3 only */
static PcSupportAt support_at;
static const char *support_at_text; /* the moment as given */
static int have_support_at, support_at_done;

/* the frame bound is met: say so and end the program; exit 1 when a requested dump or the --support-at request was never reached (a recipe whose poke never ran must not look successful) */
static FILE *between_file;
static u32 between_first, between_last;
static u32 between_ranges[128][2];      /* --between-capture FIRST:LAST[,FIRST:LAST...]: growing, apart; the one being written is in the two above */
static unsigned between_range, between_range_count;

static int between_parse(const char *text) {
    while (between_range_count < 128) {
        u32 *range = between_ranges[between_range_count];
        const char *end = strchr(text, ',');
        char one[40];
        size_t size = end ? (size_t)(end - text) : strlen(text);

        if (size >= sizeof(one)) return -1;
        memcpy(one, text, size);
        one[size] = '\0';
        if (pc_flickcap_parse_passes(one, &range[0], &range[1]) || (between_range_count && range[0] <= range[-1] + 1)) return -1;
        between_range_count++;
        if (!end) {
            between_first = between_ranges[0][0];
            between_last = between_ranges[0][1];
            return 0;
        }
        text = end + 1;
    }
    return -1;
}

static void on_frames_reached(void) {
    int failed = pc_frontend_missed_dumps(frontend) != 0;
    if (between_file) {
        fprintf(stderr, "pc_game: --between-capture missed pass %u\n", between_first);
        failed = 1;
    }

    printf("pc_game: frames %u reached\n", frame_limit);
    fflush(stdout);
    if (have_support_at && !support_at_done) {
        fprintf(stderr, "pc_game: --support-at %s: the run ended at pass %u\n", support_at_text, pc_hooks_frames_completed());
        fprintf(stderr, "pc_game: --support-at: the moment was not reached, so the request was never written and the SUPPORT screen was never entered\n");
        failed = 1;
    }
    exit(failed ? 1 : 0);
}

extern u32 D_80098934[];  /* the address of the display buffer being filled (src/main/game.c) */

static void close_flicker_log(void) {
    if (pc_flickcap_stop() != 0) {
        fprintf(stderr, "pc_game: --flicker-log: the log could not be written whole\n");
    }
}

static void close_drop_trace(void) {
    if (pc_long_drops_trace_end() != 0) {
        fprintf(stderr, "pc_game: --drop-trace: the trace could not be written whole\n");
    }
}

static int parse_count(const char *s, int *out) {
    char *end;
    long v = strtol(s, &end, 10);

    if (*s == 0 || *end != 0 || v < 0 || v >= PC_RAMHASH_MAX_CHECKPOINTS) {
        return -1;
    }
    *out = (int)v;
    return 0;
}

/* a checkpoint of the RAM now; -1 with a message when the file cannot be written */
static int take_checkpoint(PcRamhashKind kind, char *err, size_t err_size) {
    u32 window = *PS1_P(const u32, PS1_STAGE_WINDOW);

    return pc_ramhash_checkpoint(ramhash, kind, pc_clock_vblanks(), window, (int)Game_stage, err, err_size);
}

/* the program ends normally once the stop rule is met */
static void exit_if_done(void) {
    if (pc_ramhash_done(ramhash)) {
        printf("pc_game: ramhash: %d checkpoints written to %s\n", pc_ramhash_count(ramhash), pc_ramhash_path(ramhash));
        fflush(stdout);
        exit(0);
    }
}

/* a later checkpoint (the game is running): a failure is a runtime failure */
static void on_cd_finish(void) {
    char err[PC_CD_ERR_SIZE];

    if (take_checkpoint(PC_RAMHASH_CD_FINISH, err, sizeof(err)) != 0) {
        ps1_fatal("ramhash: %s", err);
    }
    exit_if_done();
}

static const char *fbcensus_leg;         /* the last --press-file: names the framebuffer census's table (PC_FBCENSUS_DIR) */

static s32 fbcensus_stage(void) {
    return (u8)Game_stage;
}
static int trace_sound;                  /* --trace-sound */
static PcJevOptions jev;                 /* --jev-* */
static int have_jev;

/* --state-at: the game record's state and sub bytes (and the card screens' record) set at a moment, once; the run goes on */
static PcStateAt state_at;
static int have_state_at, state_at_done;
extern u8 Card_screen_work[];                  /* the card screens' record */

/* --save-at: the game's save code, on the state of the moment. Up to PC_SAVE_MAX saves, each its own --save-at (the card then holds
 * several files), done in the order given: the next moment is looked at once the one before it has been saved. */
#define PC_SAVE_MAX 5
typedef struct {
    PcMoment moment;
    int index;                           /* the file: Save_file_names[index] */
    int stage;                           /* Game_stage for the save, -1 = the live one */
    int entry;                           /* D_800C1B61[0] for the save, -1 = the live one */
    int has_pos;                         /* --save-pos given: pos[] for the save, else the live position */
    s16 pos[4];                          /* x, y, z, angle */
    int car_stage, car_area;             /* --save-car: where the support car is parked in the save, -1 = the live bytes */
} PcSave;
static PcSave saves[PC_SAVE_MAX];
static int nsaves;                       /* --save-at count */
static int saves_done;                   /* saved so far */
extern u32 Save_file_names[];                 /* the PS1 addresses of the five save files' names */
extern u8 D_800C1B88[];                  /* Game_work +0x78..+0x7A: the support car is out, its stage, its area */
void Save_image_build(void);                /* the packer */
void Save_image_seal(void);                /* the checksums */
s32 Card_file_write(s32 slot, const char *name, void *buf, s32 n);

/* --save-car's value: "STAGE,AREA", two decimal integers 0..127; 0 and out[] filled, or -1 */
static int parse_save_car(const char *text, int out[2]) {
    const char *p = text;
    int k;

    for (k = 0; k < 2; k++) {
        char *end;
        long v;

        if (*p < '0' || *p > '9') {          /* a digit: strtol would skip blanks and take a sign */
            return -1;
        }
        v = strtol(p, &end, 10);
        if (v > 127 || *end != (k == 1 ? 0 : ',')) {
            return -1;
        }
        out[k] = (int)v;
        p = end;
        p++;                                 /* past the ',' (the option string) */
    }
    return 0;
}

/* --save-pos's value: "X,Y,Z,ANG", four decimal integers in the s16 range; 0 and out[] filled, or -1 */
static int parse_save_pos(const char *text, s16 out[4]) {
    const char *p = text;
    int k;

    for (k = 0; k < 4; k++) {
        char *end;
        long v;

        if (*p != '-' && (*p < '0' || *p > '9')) {   /* a sign or a digit: strtol would skip blanks and take '+' */
            return -1;
        }
        v = strtol(p, &end, 10);
        if (end == p || v < -32768 || v > 32767 || *end != (k == 3 ? 0 : ',')) {
            return -1;
        }
        out[k] = (s16)v;
        p = end + 1;
    }
    return 0;
}

static u8 save_image[0x1F00]; /* save_now's copy of the built image */

static void save_now(const PcPassEvent *ev) {
    const PcSave *sv = &saves[saves_done];
    const char *name = PS1_P(const char, Save_file_names[sv->index]);
    s8 live = Game_stage;
    s8 live_entry = D_800C1B61[0];
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgPos live_pos = pl->pos;
    s16 live_ang = pl->rot.y;
    u8 live_car[3];
    s32 r;

    memcpy(live_car, D_800C1B88, sizeof(live_car));

    if (sv->stage >= 0) {
        Game_stage = (s8)sv->stage;
    }
    if (sv->entry >= 0) {
        D_800C1B61[0] = (s8)sv->entry;
    }
    if (sv->has_pos) {
        pl->pos.x = sv->pos[0];
        pl->pos.y = sv->pos[1];
        pl->pos.z = sv->pos[2];
        pl->rot.y = sv->pos[3];
    }
    if (sv->car_stage >= 0) {
        D_800C1B88[0] = 1;
        D_800C1B88[1] = (u8)sv->car_stage;
        D_800C1B88[2] = (u8)sv->car_area;
    }
    Save_image_build();
    Save_image_seal();
    /* m7-pcplay21: the image is written from a copy. Card_file_write waits a VSync (Card_ready_check), and at a moment when a CD read is
     * still streaming (a stage load: a save no player can make) the ring is refilled before the write, which then saves sector data
     * with no "SC" header (the 60100 card of P22, whose Continue list read a garbage location label and crashed). */
    memcpy(save_image, Cd_sector_ring.bytes, sizeof(save_image));
    r = Card_file_write(0, name, save_image, sizeof(save_image));
    printf("pc_game: saved %s on card 1 at pass=%u cd=%u since=%u vblank=%u stage=%d window=0x%08x: result %d\n", name, ev->pass, ev->cd,
           ev->since, pc_clock_vblanks(), (int)Game_stage, *PS1_P(const u32, PS1_STAGE_WINDOW), (int)r);
    fflush(stdout);
    saves_done++;
    if (r != 0 || saves_done == nsaves) {
        exit(r == 0 ? 0 : 1);
    }
    Game_stage = live;                   /* the run goes on to the next save: the game's own stage, entry and position again */
    D_800C1B61[0] = live_entry;
    pl->pos = live_pos;
    pl->rot.y = live_ang;
    memcpy(D_800C1B88, live_car, sizeof(live_car));
}

static void state_at_now(const PcPassEvent *ev) {
    int zeroed = pc_state_at_apply(&state_at, Game_work, Card_screen_work);

    state_at_done = 1;
    printf("pc_game: state-at state %u sub %u%s at pass=%u cd=%u since=%u vblank=%u stage=%d window=0x%08x\n", (unsigned)state_at.state,
           (unsigned)state_at.sub, zeroed ? " (screen record zeroed)" : "", ev->pass, ev->cd, ev->since, pc_clock_vblanks(), (int)Game_stage,
           *PS1_P(const u32, PS1_STAGE_WINDOW));
    fflush(stdout);
}

static void support_at_now(const PcPassEvent *ev) {
    char err[200];

    support_at_done = 1;
    if (pc_support_at_apply(Game_work, err, sizeof(err)) != 0) {
        fprintf(stderr, "pc_game: setup error: %s at pass=%u cd=%u since=%u vblank=%u stage=%d window=0x%08x\n", err, ev->pass, ev->cd, ev->since,
                pc_clock_vblanks(), (int)Game_stage, *PS1_P(const u32, PS1_STAGE_WINDOW));
        fflush(stdout);
        exit(2);
    }
    printf("pc_game: support-at request %u (state %u sub %u) at pass=%u cd=%u since=%u vblank=%u stage=%d window=0x%08x\n",
           (unsigned)Game_work[PC_SUPPORT_AT_REQUEST], (unsigned)Game_work[0], (unsigned)Game_work[1], ev->pass, ev->cd, ev->since, pc_clock_vblanks(),
           (int)Game_stage, *PS1_P(const u32, PS1_STAGE_WINDOW));
    fflush(stdout);
}

/* one line with the game's state words, for the press, release and state lines */
static void print_state(const char *what, const PcPassEvent *ev) {
    printf("pc_game: %s at pass=%u cd=%u since=%u vblank=%u stage=%d window=0x%08x\n", what, ev->pass, ev->cd, ev->since,
           pc_clock_vblanks(), (int)Game_stage, *PS1_P(const u32, PS1_STAGE_WINDOW));
    fflush(stdout);
}

/* --trace-state: record the museum quest's initial flags and each change at the loop top. */
static void trace_museum_flags(unsigned pass) {
    static u32 last = 0xFFFFFFFFu;
    int request = Sce_flag_test(0x36) != 0;
    int painter = Sce_flag_test(0x37) != 0;
    int lipstick = Sce_flag_test(0x549) != 0;
    int locked = Sce_flag_test(0x7E4) != 0;
    u32 flags = (u32)request | ((u32)painter << 1) | ((u32)lipstick << 2) | ((u32)locked << 3);

    if (flags != last) {
        printf("pc_game: museum flags pass=%u flag36=%d flag37=%d flag549=%d flag7e4=%d\n",
               pass, request, painter, lipstick, locked);
        last = flags;
    }
}

/* --trace-sound: the library's calls and the SPU's key events, one line each (the doc comment at the top) */
static void on_sound_call(PcSndFn fn, s32 a, s32 b, s32 c, s32 d) {
    printf("pc_game: snd call vblank=%u tick=%u in=%d %s %d %d %d %d\n", pc_clock_vblanks(), pc_snd_seq_now(), pc_snd_seq_in_tick(),
           pc_snd_name(fn), (int)a, (int)b, (int)c, (int)d);
}

static void on_sound_key(int on, u32 mask) {
    int v;

    printf("pc_game: snd key vblank=%u tick=%u in=%d %s mask=0x%06x\n", pc_clock_vblanks(), pc_snd_seq_now(), pc_snd_seq_in_tick(),
           on ? "on" : "off", (unsigned)mask);
    for (v = 0; on && v < PC_SPU_VOICES; v++) {
        PcSpuVoice p;

        if ((mask & (1u << v)) != 0 && pc_spu_voice_regs(v, &p) == 0) {
            printf("pc_game: snd voice vblank=%u tick=%u v=%d start=0x%05x pitch=0x%04x adsr1=0x%04x adsr2=0x%04x vl=0x%04x vr=0x%04x\n",
                   pc_clock_vblanks(), pc_snd_seq_now(), v, (unsigned)p.start, (unsigned)p.pitch, (unsigned)p.adsr1, (unsigned)p.adsr2,
                   (unsigned)p.vol_l, (unsigned)p.vol_r);
        }
    }
}

/* --trace-sound: the sequencer's events (pc_snd_seq_observe), for the loop rewinds. The observer runs before an event is applied, so the
 * CC99 30 that rewinds is seen before the count rises: its tick is kept, and the next event of that sequence prints the rewind. */
#define TRACE_ACC 32
#define TRACE_SEQ 32
static u32 trace_rewinds[TRACE_ACC][TRACE_SEQ], trace_loop_end[TRACE_ACC][TRACE_SEQ];

static void on_sound_event(int acc, int seq, u32 tick, u8 status, u8 a, u8 b) {
    u32 n;

    if (acc < 0 || acc >= TRACE_ACC || seq < 0 || seq >= TRACE_SEQ) {
        return;
    }
    n = pc_snd_seq_rewind_count(acc, seq);
    if (n > trace_rewinds[acc][seq]) {
        printf("pc_game: snd rewind vblank=%u tick=%u acc=%d seq=%d n=%u\n", pc_clock_vblanks(), (unsigned)trace_loop_end[acc][seq], acc,
               seq, (unsigned)n);
    }
    trace_rewinds[acc][seq] = n;         /* a new play starts again from 0 */
    if ((status >> 4) == 11 && a == 99 && b == 30) {
        trace_loop_end[acc][seq] = tick;
    }
}

static void motion_report(void) {
    pc_motion_report(stderr);
}

/* Interactive play needs load boundaries and glyph updates even without a script. */
static int between_draw;
static double between_at = 0.5;         /* --between-at K/N: as features/interp/show.c asks for step K of N */
static int between_trace;
static int between_backdrop;
static int report_progress;

static void on_feature_pass(const PcPassEvent *ev) {
    /* Short game_run.py checks need a heartbeat even on a static screen.
     * --trace-passes would hash all of PS1 RAM on every pass. */
    if (report_progress) {
        printf("pc_game: progress %u\n", (unsigned)ev->pass);
        fflush(stdout);
    }
    if (between_trace && !pc_between_trace(ev->pass)) {
        fprintf(stderr, "pc_game: --between-trace failed at pass %u\n", ev->pass);
        exit(1);
    }
    if (between_file && ev->pass >= between_first) {
        if (ev->pass != between_first || !pc_between_capture(between_file, ev->pass) ||
            (ev->pass == between_last && between_range + 1 == between_range_count && fclose(between_file))) {
            fprintf(stderr, "pc_game: --between-capture failed at pass %u\n", between_first);
            exit(1);
        }
        if (ev->pass < between_last) {
            between_first++;
        } else if (++between_range < between_range_count) {
            between_first = between_ranges[between_range][0];
            between_last = between_ranges[between_range][1];
        } else {
            between_file = NULL;
        }
    }
    /* A capture is held against the window's pictures (tools/pc/frame_rate_play.py), which judge the time at the walk. */
    pc_frame_rate_plan(ev->pass);
    pc_upscale_pass(pc_clock_vblanks());    /* 2.0, FSR 2.3 and 3.1: before the pass's answers and before 60 FPS takes the lists */
    if (between_draw || pc_motion_on()) pc_between_pass(pc_clock_vblanks(), between_last != 0);
    pc_motion_pass(Game_stage);         /* 2.0, developers (MML_VK_VELOCITY=1): the stage the velocity picture's counts go to */
    pc_steps_pass(ev->pass, pc_clock_vblanks());         /* developers (--steps-log): off, nothing */
    pc_frame_rate_pass(ev->pass, pc_clock_vblanks());    /* 2.0 "Frame rate"; off: nothing */
    pc_render_scale_pass(ev->pass);     /* --trace-passes (features/render_scale.h) */
    pc_fast_loading_restore(Game_work[0x82] & 1);
    pc_fast_loading_pass(Game_work[0], Game_stage);
    pc_glyph_refresh();
    pc_precise_pass(Game_stage);        /* 2.0, developers (--precise, --precise-trace): the stage its counts go to; off: nothing */
    pc_steady_models_pass(ev->pass, Game_stage);    /* 2.0 "Steady models": on or off as the option, the renderer and the scale stand */
}

/* 2.0 aim (--aim-2.0; src/pc/features/aim/aim.h): its handlers, and the top of each pass, where the features take the pass's input */
static const PcAimHooks aim_hooks = {pc_aim_player_input, pc_aim_stance_pitch, pc_aim_shot_pitch, pc_aim_manual, pc_aim_player_placed};

static PcInputSettings look_defaults = {100, 100, 0, 0};
extern MojiSlot Moji_work[];

/* The title task runs in the play state and has no text box of its own. Its record outlives it: New Game leaves the menu at step 5, Continue leaves
 * its card screen at step 4 (Title_menu_step, Title_continue_step). States 0 and 3 are its intro and demo, which run as scenes. */
static int title_up(void) {
    switch (Title_task_rec.b.state) {
    case 1: case 2: case 6: return 1;    /* PRESS START and its set-up; Options */
    case 4: return Title_task_rec.b.sub != 5;
    case 5: return Title_task_rec.b.sub != 4;
    default: return 0;
    }
}

static PcInputScreen input_screen(void) {
    if (pc_frontend_quit_open()) return PC_INPUT_MENU;
    if (Game_work[0] != 3 || pc_options_screen_up()) return PC_INPUT_MENU;    /* the title's Options screen is in state 3 */
    if (skip_prompt_up) return PC_INPUT_TEXT;
    if (title_up()) return PC_INPUT_MENU;
    const PL_WORK *pl = (const PL_WORK *)Player_work;
    /* Player_step_input takes port 1 only on the live, unscripted path.
     * A radio line does not interrupt it. A question does need Cross. */
    for (int i = 0; i < 5; i++) {
        u32 flags = Moji_work[i].flags;
        if ((flags & (1u << 31)) && ((flags & 0x800) || !(pl->f00 & pl->f06 & 1) || (pl->fBD & 0x60)))
            return PC_INPUT_TEXT;
    }
    return PC_INPUT_PLAY;
}

/* The mouse is taken only while it steers Mega Man. From the program's start, and again from the first pass with the title's task at work (its
 * intro and demos, PRESS START, its menu, Options and Continue's card screen), it is the player's own: free, the pointer visible. That lasts through
 * the load and whatever scene or prompt comes first, to the first pass in which the game read the pad for him (pc_aim_steered); from then on the
 * screen decides as before (input_screen). No look is collected meanwhile, so nothing done with the mouse before turns him when it is taken. */
static int mouse_steers;

static int title_at_work(void) {
    return Title_task_rec.b.state < 4 || title_up();
}

static void poll_input_owner(void) {
    /* Stage and area loads have no UI of their own. Keep the owner
     * from the last interactive pass, including on a fresh press. */
    static PcInputScreen owner = PC_INPUT_MENU;
    if (Game_work[0] != 1 && Game_work[0] != 2) owner = input_screen();
    if (title_at_work()) mouse_steers = 0;
    else if (pc_aim_steered()) mouse_steers = 1;
    pc_input_steer(mouse_steers);
    pc_input_set_screen(owner);
    pc_input_layout(Game_work[0x54]);
}

static void on_aim_pass(void) {
    PcInputSettings look = look_defaults;
    look.mouse_sensitivity = look.mouse_sensitivity * pc_option(PC_OPT_MOUSE_SENSITIVITY) / 5;
    look.stick_sensitivity = look.stick_sensitivity * pc_option(PC_OPT_STICK_SENSITIVITY) / 5;
    look.stick_invert_y ^= pc_option(PC_OPT_INVERT_STICK);
    pc_input_settings(&look);
    poll_input_owner();
    pc_aim_pass();      /* first: it closes the last pass, and may drop the look's fraction before the new look is taken (aim.h) */
    pc_frontend_sight_pass();   /* before the capture: it hands the window the marks of the passes before */
    pc_crosshair_capture();
    pc_input_pass();
}

static void change_scheme(int before, int now) {
    (void)before;
    mouse_steers = 0;       /* until the next pass that steers him says otherwise: the scheme may be chosen on the title, or in START */
    pc_input_steer(0);
    pc_input_scheme(now);
    pc_bindings_refresh();
    pc_aim_set(now);
    pc_crosshair_clear();
    input_latched = now;
    if (now) {
        pc_hooks_set_aim(&aim_hooks);
        pc_hooks_set_targets(pc_targets_keep_solids, pc_targets_keep_spheres);
        pc_hooks_set_pass_start(on_aim_pass);
    } else {
        pc_hooks_set_aim(NULL);
        pc_hooks_set_targets(NULL, NULL);
        pc_hooks_set_pass_start(NULL);
        pc_input_settings(&look_defaults);
        pc_input_set_screen(PC_INPUT_PLAY);
    }
}

static void change_run_shoot(int before, int now) {
    (void)before;
    pc_run_shoot_set(now);
}

/* the input observer, once per top of the frame loop, before the frontend's: the scripted presses and the state trace */
static void on_input_pass(const PcPassEvent *ev) {
    static s8 last_stage = 127;
    static u32 last_window = 0xFFFFFFFFu;
    static int last_area = -1, last_play = -1, last_input = -1;
    int changed = 0;
    u16 mask = 0;

    on_feature_pass(ev);
    if (saves_done < nsaves && pc_moment_met(&saves[saves_done].moment, ev)) {
        save_now(ev);
    }
    if (have_state_at && !state_at_done && pc_moment_met(&state_at.moment, ev)) {
        state_at_now(ev);
    }
    if (have_support_at && !support_at_done && pc_moment_met(&support_at.moment, ev)) {
        support_at_now(ev);
    }

    pc_jev_top(ev);                      /* the Jev player's state line and reply: a press it asks for is fired by the step below */
    if (pc_pad_script_count() != 0) {
        mask = pc_pad_script_step(ev, &changed);
        if (changed && mask) pc_glyph_script_pad();
        int n = pc_pad_script_event_count(), j;

        for (j = 0; j < n; j++) {
            const PcPadScriptEvent *e = pc_pad_script_event(j);
            char what[160];

            snprintf(what, sizeof(what), "press %d %s %s %s", e->index, e->moment, e->buttons, e->released ? "up" : "down");
            print_state(what, ev);
        }
        if (pc_jev_recording()) {
            pc_jev_script_mask(mask);    /* the recorder's pad source ORs it with the window's keys */
        }
        if (pc_pad_phase_active()) {
            pc_pad_phase_step(ev->pass, mask);
            if (changed) {
                char what[40];

                snprintf(what, sizeof(what), "pad mask 0x%04x (%s)", (unsigned)mask, mask != 0 ? "press" : "release");
                print_state(what, ev);
            }
        } else if (changed) {
            char what[40];

            pc_pad_set_mask(mask);
            snprintf(what, sizeof(what), "pad mask 0x%04x (%s)", (unsigned)mask, mask != 0 ? "press" : "release");
            print_state(what, ev);
        }
    }
    if (trace_state) {
        static int last_main = -1, last_step = -1, last_playing = -1;
        static int skipping;
        static u32 last_xa;
        PcCdStats drive;
        u32 window = *PS1_P(const u32, PS1_STAGE_WINDOW);
        int playing = pc_snd_seq_playing(0, 0);
        int area = (u8)D_800C1B61[0];
        const PL_WORK *pl = (const PL_WORK *)Player_work;
        int play = Game_work[0] == 3 && D_800C4C48[0] == 0 &&
                   (pl->f00 & pl->f06 & 1) && pl->life > 0;
        int input = play && (mask & (PC_PAD_UP | PC_PAD_DOWN | PC_PAD_LEFT | PC_PAD_RIGHT |
                                    PC_PAD_CROSS | PC_PAD_CIRCLE | PC_PAD_SQUARE | PC_PAD_TRIANGLE |
                                    PC_PAD_L1 | PC_PAD_R1 | PC_PAD_L2 | PC_PAD_R2)) != 0;

        pc_cd_get_stats(&drive);
        if (drive.xa_to_sink != last_xa) {
            if (!last_xa) print_state("first XA sector", ev);
            last_xa = drive.xa_to_sink;
        }
        if (getenv("MML_CARD_TIMING")) {
            extern s16 Fade_timer[];
            const ScreenWork *card = (const ScreenWork *)Card_screen_work;
            if (getenv("MML_CARD_WINDOW") && frame_limit) {
                PcAudioStats a = pc_audio_stats(audio);
                close_at_wait = getenv("MML_CARD_CLOSE") && card->state == 1 && card->sub == 5 &&
                                card->step == 3 && card->timer == 1;
                printf("card-audio %u %d %llu %llu %llu %llu %llu %llu %llu %llu\n", ev->pass, a.device,
                       (unsigned long long)a.frames_in, (unsigned long long)a.frames_device,
                       (unsigned long long)a.play_frames, (unsigned long long)a.silent_frames,
                       (unsigned long long)a.underruns, (unsigned long long)a.dropped,
                       (unsigned long long)a.skipped, (unsigned long long)a.muted);
            }
            printf("card-time %u %u %llu %u.%u %d %u.%u %d.%d.%d %d %d %d %d %u %d\n",
                   ev->pass, pc_clock_vblanks(), (unsigned long long)pc_video_ticks_ms(),
                   Game_work[0], Game_work[1], (int)Game_stage, Title_task_rec.b.state, Title_task_rec.b.sub,
                   card->state, card->sub, card->step, card->timer, !!Fade_timer[0], !!Cd_is_busy(),
                   playing, pc_card_model()->slot[0].generation, pc_fast_loading_skip());
        }
        if (skipping != pc_fast_loading_skip()) {
            skipping = !skipping;
            print_state(skipping ? "fast wait begin" : "fast wait end", ev);
        }
        if (Game_stage != last_stage || window != last_window ||
            area != last_area || play != last_play || input != last_input) {
            printf("pc_game: stage visit pass=%u stage=%d win=%u area=%d play=%d input=%d\n",
                   ev->pass, (int)Game_stage, window, area, play, input);
            last_area = area;
            last_play = play;
            last_input = input;
        }
        if (Game_stage != last_stage || window != last_window) {
            last_stage = Game_stage;
            last_window = window;
            print_state("state", ev);
        }
        if (Game_work[0] != last_main || Game_work[1] != last_step) {
            char what[40];

            last_main = Game_work[0];
            last_step = Game_work[1];
            snprintf(what, sizeof(what), "main state %d step %d", last_main, last_step);
            print_state(what, ev);
        }
        if (playing != last_playing) {   /* what SsIsEos(0, 0) answers: 1 while sequence 0 of access 0 plays */
            char what[40];

            last_playing = playing;
            snprintf(what, sizeof(what), "seq 0/0 playing %d", playing);
            print_state(what, ev);
        }
        trace_museum_flags(ev->pass);
    }
}

/* the --card* options of one slot */
typedef struct {
    const char *path;                    /* --cardN PATH */
    int none;                            /* --no-cardN */
    int scratch;                         /* --cardN-scratch */
} CardOpt;

/* the slot's card, looked at only (nothing is created or locked): 0, or -1 with a message */
static int plan_card(uint32_t slot, const CardOpt *o, int is_default, int player, char *err, size_t err_size) {
    char dflt[PATH_MAX];
    const char *path = o->path;

    if (o->none || (path == NULL && !is_default)) {
        return 0;
    }
    if (path == NULL) {
        /* card 1's default file; a scratch card with no home to look in is a blank one */
        if (pc_cardhost_default_path(dflt, sizeof(dflt), err, err_size) != 0) {
            if (!o->scratch) {
                return -1;
            }
        } else {
            path = dflt;
        }
    }
    /* Explicit developer scratch inputs are raw replay fixtures. */
    if (!path || (!player && o->scratch && o->path))
        return pc_cardhost_plan(slot, path, o->scratch, err, err_size);
    return pc_cardhost_plan_player(slot, path, o->scratch, err, err_size);
}

/* Every file the run can write: the run's own outputs [0, nouts), then the cards' files, then the picture files (check_outputs adds those). With a
 * suffix, an entry is the stem of files numbered as the run goes (stem + number + suffix). */
#define OUT_OWN (PC_RAMHASH_NAMES + 10)
static PcOutName out_name[OUT_OWN + PC_CARDHOST_NAMES + PC_FRONTEND_MAX_DUMPS + 1];
static const char *out_option[OUT_OWN], *out_suffix[OUT_OWN];
static int nouts;

/* One more output, only looked at (wav_out.h: the rule of the RAM writer's files): FILE, or FILE + number + `suffix`. 0, or -1 after
 * reporting a setup error. */
static int add_output(const char *option, const char *file, const char *suffix) {
    char err[512];

    if (pc_wav_resolve(PC_DATA_ROOT, file, &out_name[nouts], err, sizeof(err)) != 0) {
        setup_error(option, err);
        return -1;
    }
    out_option[nouts] = option;
    out_suffix[nouts++] = suffix;
    return 0;
}

static int settings_out = -1; /* the place of the player's settings in out_name, with the 1.0 settings behind it */

static int same_output(int own, int other) {
    if (out_suffix[own] != NULL) {
        return pc_out_name_numbered(&out_name[other], &out_name[own], out_suffix[own]);
    }
    if (other < nouts && out_suffix[other] != NULL) {
        return pc_out_name_numbered(&out_name[own], &out_name[other], out_suffix[other]);
    }
    return pc_out_name_same(&out_name[own], &out_name[other]);
}

/* The one place that compares the run's outputs, each pair by its resolved place, before any is opened (the cards' files as their directories
 * are now). Returns the count of names a picture file may not be, or -1 after reporting a setup error. */
static int check_outputs(const PcFrontendOptions *fe_opts, char *err, size_t err_size) {
    int navoid = nouts + pc_cardhost_reserved(out_name + nouts, PC_CARDHOST_NAMES), total = navoid, i, k;

    if (pc_frontend_check(fe_opts, PC_DATA_ROOT, out_name, navoid, err, err_size) != 0) {
        setup_error("the picture", err);
        return -1;
    }
    for (k = 0; k < fe_opts->ndumps + (fe_opts->perf_file != NULL); k++) {
        if (pc_wav_resolve(PC_DATA_ROOT, k < fe_opts->ndumps ? fe_opts->dump_file[k] : fe_opts->perf_file, &out_name[total++], err, err_size) != 0) {
            setup_error("the picture", err);
            return -1;
        }
    }
    for (i = 0; i < nouts; i++) {
        for (k = i + 1; k < total; k++) {
            /* the 2.0 and the 1.0 settings name may be one file (a link): then neither is written (settings_open.h), and that pair is no
             * conflict. Each still stands against every other output. */
            if (settings_out >= 0 && i == settings_out && k == settings_out + 1) continue;
            if (same_output(i, k)) {
                snprintf(err, err_size, "the file is also one of %s", k < nouts ? out_option[k] : k < navoid
                         ? "a memory card (its image, temporary file or lock)" : "the picture files (--dump-*, --perf-log)");
                setup_error(out_option[i], err);
                return -1;
            }
        }
    }
    return navoid;
}

#ifdef PC_GAME_LAUNCHER
/* --install-desktop / --uninstall-desktop: the app menu entry and icons, then exit (no disc, settings or window) */
static int desktop_command(int install) {
#ifdef _WIN32
    (void)install;
    printf("pc_game: not needed on Windows\n");
    return 0;
#else
    char err[512];

    if ((install ? pc_desktop_install(err, sizeof(err)) : pc_desktop_uninstall(err, sizeof(err))) != 0) {
        fprintf(stderr, "pc_game: %s: %s\n", install ? "--install-desktop" : "--uninstall-desktop", err);
        return 1;
    }
    return 0;
#endif
}
#endif

static uint64_t virtual_ms(void) {
    return pc_clock_now() / 9; /* 9000 ticks per second */
}

static void report_timer(void) {
    char text[32];
    Card20Extra time = pc_timer_read();
    pc_timer_format(text, sizeof(text), time);
    fprintf(stderr, "pc_game: play time %s%s\n", text, time.flags & CARD20_IMPORTED ? " (imported)" : "");
}

#ifdef __MINGW32__
/* The CRT must have walked the executable's constructor list exactly once before entering main. */
static volatile unsigned startup_count;

static void __attribute__((constructor)) startup_probe(void) {
    ++startup_count;
}
#endif

int main(int argc, char **argv) {
#ifdef _WIN32
    /* Windows' C runtime gives stderr a buffer of 4096 bytes when it is a file or a pipe, not a console: a line would lie there until
     * the buffer fills or the program ends (the renderer's line was not in the log 20 s after the window opened; m7-winfull20a, B).
     * Elsewhere stderr never has a buffer. */
    setvbuf(stderr, NULL, _IONBF, 0);
#endif
    if (getenv("MML_CARD_TIMING")) setvbuf(stdout, NULL, _IONBF, 0);
#ifdef __MINGW32__
    if (startup_count != 1) {
        fprintf(stderr, "pc_game: expected one startup constructor call, got %u\n", startup_count);
        return 1;
    }
#endif
#ifdef PC_GAME_LAUNCHER
    if (argc == 2 && (strcmp(argv[1], "--install-desktop") == 0 || strcmp(argv[1], "--uninstall-desktop") == 0)) {
        return desktop_command(strcmp(argv[1], "--install-desktop") == 0);
    }
#endif
    int silent = 0; /* --list-options prints the table alone */
    int version_only = 0; /* --version alone: the line below and nothing else */
    for (int a = 1; a < argc; a++) {
        silent |= strcmp(argv[a], "--list-options") == 0;
        version_only |= argc == 2 && strcmp(argv[a], "--version") == 0;
    }
    if (!silent) printf("%s %s\n", PC_APP_PREFIX, pc_version());
    if (version_only) return 0;
    /* the first line is the version alone (tools/pc/beside10.py matches the whole of it); what was built in follows on a line of its own */
    if (!silent) printf("renderers: original%s\n", pc_renderer_vulkan_built() ? ", vulkan" : "");
#ifdef _WIN32
    /* Resolve before defaults or any output option is processed. Explicit --data-root overrides
     * the portable layout (the directory containing this executable); cwd is irrelevant. */
    int root_seen = 0;
    for (int a = 1; a < argc; a++) {
        if (strcmp(argv[a], "--data-root") == 0) {
            if (root_seen++ || a + 1 == argc || pc_win_set_data_root(argv[++a]) != 0) {
                return usage("--data-root needs one existing directory");
            }
        }
    }
    if (PC_DATA_ROOT == NULL ||
        snprintf(win_default_cue, sizeof(win_default_cue), "%s/disks/us/MML.cue", PC_DATA_ROOT) >= (int)sizeof(win_default_cue) ||
        snprintf(win_default_chd, sizeof(win_default_chd), "%s/disks/us/MEGAMAN_LEGENDS.chd", PC_DATA_ROOT) >= (int)sizeof(win_default_chd)) {
        return setup_error("data root", "the path of the game's folder is too long. Move the folder to a shorter place, such as C:\\Games");
    }
    printf("pc_game: data root: %s\n", PC_DATA_ROOT);
#endif
    const char *cue = DEFAULT_CUE, *want_sha = NULL, *ramhash_file = NULL, *ramlines_file = NULL, *rammask_file = NULL, *ramowned_file = NULL;
    int checkpoints = 0, margin = 1, i, disc_option = 0;
    char err[512];                  /* room for two long paths in a message of the output checks */
    const char *save_card = NULL;   /* --save-card: the generator's card, a plain name in build/pc/cards/ */
    const char *save_card_from = NULL; /* --save-card-from: the card --save-card starts as (a copy; Continue reads it), else blank */
    int save_stage_text[PC_SAVE_MAX], nsave_stages = 0;      /* the --save-stage values, in order */
    int save_entry_text[PC_SAVE_MAX], nsave_entries = 0;     /* the --save-entry values, in order */
    s16 save_pos_text[PC_SAVE_MAX][4];                       /* the --save-pos values, in order */
    int nsave_poses = 0;
    int save_car_text[PC_SAVE_MAX][2], nsave_cars = 0;       /* the --save-car values, in order */
    int navoid;                     /* how many of out_name a picture file may not be */
    const char *audio_wav = NULL;   /* --audio-wav FILE */
    const char *pad_phase_trace = NULL; /* --pad-phase-trace FILE (opt-in Redux pad-sample boundary, off by default) */
    int no_audio = 0;               /* --no-audio: no device with --window; without --audio-wav, the null sink */
    u32 audio_target = 0;           /* --audio-latency MS as frames, 0 = the default (audio.h) */
    float audio_gain = 1.0f;
    PcExeLoad exe;
    PcFrontendOptions fe_opts;
    const char *flicker_log = NULL, *flicker_passes = NULL, *drop_trace = NULL;
    const char *between_path = NULL;
    int between_name = -1;
    const char *pace_log = NULL;
    int pace_name = -1;
    const char *steps_log = NULL, *steps_parts = NULL;
    int steps_name = -1;
    int drop_name = -1;
    u32 flicker_first = 1, flicker_last = 0;
    int flicker_name = -1;          /* the flicker log's place in out_name */
    const char *spu_snap_dir = NULL; /* --spu-snaps' DIR */
    char out_file[PATH_MAX];
    PcUserPaths user_paths = {0};
    PcUserConfig user_config;
    int show_timer = 0;
    int player = argc == 1, headless = 0, config_created = 0;
    int glyph_switch = 0;
    int option_given[PC_OPT_COUNT] = {0}, cd_timing_given = 0, options_pages = 1;

#ifdef PC_GAME_LAUNCHER
    PcLauncherRequest launcher_request = PC_LAUNCHER_AUTO;
#endif
    CardOpt card[2] = {{NULL, 0, 0}, {NULL, 0, 0}};
    int blank[2];                       /* a card with no 1.0 card and no 2.0 card yet: this start makes it, and says so */

#if defined(PC_RELEASE) && !defined(_WIN32)
    if (dev_root_init(err, sizeof(err)) != 0) {
        return setup_error("start-up", err);
    }
#endif
    pc_renderer_opt_args(&argc, argv);      /* 2.0: --renderer (features/renderer_opt.h) */
    pc_steady_models_args(&argc, argv);     /* 2.0 "Steady models": its developer switches (features/steady_models.h) */
    pc_frontend_options_init(&fe_opts);

    /* --cd-timing: cpu by default since 2026-11-11 (the user's decision; m7-cdflip1): the CPU-time model on and no Seek bit, as on Redux.
     * `--cd-timing off` gives the earlier default back (no CPU time, psx-spx's Seek bit) for comparisons. */
    pc_cpu_time_enable(1);
    pc_cd_set_seek_bit(0);
    /* The stage set-up charge (cpu_time.h, m7-cdphase1): on by default since 2026-12-01 (m7-cdcharge5: the charged release chain 373/373,
     * the user's CC2-Q1 (b) and CC4-Q1 (a)); `--no-stage-setup-charge` gives the pre-2026-12-01 default back for comparisons. */
    pc_cpu_setup_charge_enable(1);

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--between-draw") == 0) {
            between_draw = 1;
        } else if (strcmp(argv[i], "--pace-log") == 0 && i + 1 < argc) {
            pace_log = argv[++i];
        } else if (strcmp(argv[i], "--steps-log") == 0 && i + 1 < argc) {
            if (steps_log != NULL) return usage("--steps-log given twice");
            steps_log = argv[++i];
        } else if (strcmp(argv[i], "--steps-parts") == 0 && i + 1 < argc) {
            if (steps_parts != NULL) return usage("--steps-parts given twice");
            steps_parts = argv[++i];
        } else if (strcmp(argv[i], "--frame-rate-at") == 0 && i + 1 < argc) {
            if (!pc_frame_rate_add_change(argv[++i])) return usage("--frame-rate-at takes PASS:30 or PASS:60, passes growing, at most 64");
        } else if (strcmp(argv[i], "--between-at") == 0 && i + 1 < argc) {
            const char *at = argv[++i];

            if (at[0] < '1' || at[0] > '3' || at[1] != '/' || at[2] <= at[0] || at[2] > '4' || at[3] != '\0')
                return usage("--between-at takes K/N, 1/2 to 3/4");
            between_at = (double)(at[0] - '0') / (at[2] - '0');
        } else if (strcmp(argv[i], "--between-backdrop") == 0) {
            between_backdrop = 1;
        } else if (strcmp(argv[i], "--between-trace") == 0) {
            between_trace = 1;
        } else if (strcmp(argv[i], "--between-capture") == 0 && i + 2 < argc) {
            if (between_path || between_parse(argv[i+1]))
                return usage("give --between-capture FIRST:LAST[,FIRST:LAST...] FILE once, at most 128 ranges, growing and with a pass between them");
            between_path = argv[i+2];
            i += 2;
        } else if (strcmp(argv[i], "--play") == 0) {
            player = 1;
#ifdef PC_GAME_LAUNCHER
        } else if (strcmp(argv[i], "--launcher") == 0 || strcmp(argv[i], "--no-launcher") == 0) {
            if (launcher_request != PC_LAUNCHER_AUTO) {
                return usage("give only one --launcher or --no-launcher");
            }
            launcher_request = strcmp(argv[i], "--launcher") == 0 ? PC_LAUNCHER_FORCE : PC_LAUNCHER_BYPASS;
            if (launcher_request == PC_LAUNCHER_FORCE || argc == 2) {
                player = 1;
            }
#endif
#ifdef _WIN32
        } else if (strcmp(argv[i], "--data-root") == 0 && i + 1 < argc) {
            i++; /* validated before defaults were constructed */
#endif
        } else if (strcmp(argv[i], "--mash-text") == 0) {
            pc_option_set(PC_OPT_MASH_TEXT, 1);
            option_given[PC_OPT_MASH_TEXT] = 1;
        } else if (strcmp(argv[i], "--glyphs") == 0 && i + 1 < argc) {
            if (pc_glyph_option(argv[++i]) != 0) return usage("unknown button layout");
            glyph_switch = 1;
        } else if (strcmp(argv[i], "--headless") == 0) {
            headless = 1;
        } else if (strcmp(argv[i], "--fullscreen") == 0) {
            fe_opts.fullscreen = 1;
        } else if ((strcmp(argv[i], "--cue") == 0 || strcmp(argv[i], "--chd") == 0) && i + 1 < argc) {
            if (disc_option) {
                return usage("give only one --cue or --chd");
            }
            disc_option = 1;
            cue = argv[++i];
        } else if (strcmp(argv[i], "--exe-sha1") == 0 && i + 1 < argc) {
            want_sha = argv[++i];
            if (strlen(want_sha) != 40) {
                return usage("--exe-sha1 is not 40 hex digits");
            }
        } else if (strcmp(argv[i], "--frames") == 0 && i + 1 < argc) {
            if (pc_hooks_parse_frames(argv[++i], &frame_limit) != 0) {
                return usage("--frames is not a count of at least 1");
            }
        } else if (strcmp(argv[i], "--aim-2.0") == 0) {
            pc_option_set(PC_OPT_SCHEME, 1);
            option_given[PC_OPT_SCHEME] = 1;
        } else if (strcmp(argv[i], "--play-timer") == 0) {
            show_timer = 1;
        } else if (strcmp(argv[i], "--ramhash") == 0 && i + 1 < argc) {
            ramhash_file = argv[++i];
        } else if (strcmp(argv[i], "--ramlines") == 0 && i + 1 < argc) {
            ramlines_file = argv[++i];
        } else if (strcmp(argv[i], "--rammask") == 0 && i + 1 < argc) {
            rammask_file = argv[++i];
        } else if (strcmp(argv[i], "--ramowned") == 0 && i + 1 < argc) {
            ramowned_file = argv[++i];
        } else if (strcmp(argv[i], "--checkpoints") == 0 && i + 1 < argc) {
            if (parse_count(argv[++i], &checkpoints) != 0) {
                return usage("--checkpoints is not a count");
            }
        } else if (strcmp(argv[i], "--margin") == 0 && i + 1 < argc) {
            if (parse_count(argv[++i], &margin) != 0) {
                return usage("--margin is not a count");
            }
        } else if (strcmp(argv[i], "--window") == 0) {
            fe_opts.window = 1;
        } else if (strcmp(argv[i], "--perf-log") == 0 && i + 1 < argc) {
            if (fe_opts.perf_file != NULL) return usage("--perf-log given twice");
            fe_opts.perf_file = argv[++i];
            vkclock_on();
        } else if (strcmp(argv[i], "--drop-trace") == 0 && i + 1 < argc) {
            if (drop_trace != NULL) return usage("--drop-trace given twice");
            drop_trace = argv[++i];
        } else if (strcmp(argv[i], "--drop-spray") == 0 && i + 1 < argc) {
            unsigned at_pass, spec;
            int dx = 0, used_chars = 0;
            const char *text = argv[++i];

            if (sscanf(text, "%u:%x%n:%d%n", &at_pass, &spec, &used_chars, &dx, &used_chars) < 2 || text[used_chars] != '\0' || at_pass == 0 ||
                dx < -4096 || dx > 4096) {
                return usage("--drop-spray is not PASS:SPEC[:DX] (PASS from 1, SPEC in hex, DX -4096 to 4096)");
            }
            if (pc_long_drops_spray(at_pass, spec, dx) != 0) return usage("--drop-spray given more than 64 times");
        } else if (strcmp(argv[i], "--drop-switch") == 0 && i + 1 < argc) {
            unsigned at_pass;
            int used_chars = 0;
            const char *text = argv[++i];

            if (sscanf(text, "%u:%n", &at_pass, &used_chars) < 1 || used_chars == 0 || at_pass == 0 ||
                (strcmp(text + used_chars, "on") != 0 && strcmp(text + used_chars, "off") != 0)) {
                return usage("--drop-switch is not PASS:on or PASS:off (PASS from 1)");
            }
            if (pc_long_drops_switch(at_pass, strcmp(text + used_chars, "on") == 0) != 0) return usage("--drop-switch given more than 8 times");
        } else if (strcmp(argv[i], "--flicker-log") == 0 && i + 1 < argc) {
            if (flicker_log != NULL) return usage("--flicker-log given twice");
            flicker_log = argv[++i];
        } else if (strcmp(argv[i], "--flicker-passes") == 0 && i + 1 < argc) {
            flicker_passes = argv[++i];
            if (pc_flickcap_parse_passes(flicker_passes, &flicker_first, &flicker_last) != 0) {
                return usage("--flicker-passes is not FIRST:LAST (passes, 1 or more)");
            }
        } else if (strcmp(argv[i], "--scale") == 0 && i + 1 < argc) {
            if (pc_frontend_set_scale(&fe_opts, argv[++i], err, sizeof(err)) != 0) {
                return usage(err);
            }
        } else if (strcmp(argv[i], "--dump-frame") == 0 && i + 2 < argc) {
            if (pc_frontend_add_dump(&fe_opts, argv[i + 1], argv[i + 2], err, sizeof(err)) != 0) {
                return usage(err);
            }
            i += 2;
        } else if (strcmp(argv[i], "--exit-after-dumps") == 0) {
            fe_opts.exit_after_dumps = 1;
        } else if (strcmp(argv[i], "--dump-at") == 0 && i + 2 < argc) {
            if (pc_frontend_add_moment(&fe_opts, argv[i + 1], argv[i + 2], err, sizeof(err)) != 0) {
                return usage(err);
            }
            i += 2;
        } else if (strcmp(argv[i], "--dump-gpu-at") == 0 && i + 2 < argc) {
            if (pc_frontend_add_gpu_moment(&fe_opts, argv[i + 1], argv[i + 2], err, sizeof(err)) != 0) {
                return usage(err);
            }
            i += 2;
        } else if (strcmp(argv[i], "--press") == 0 && i + 2 < argc) {
            if (pc_pad_script_add(argv[i + 1], argv[i + 2], err, sizeof(err)) != 0) {
                return usage(err);
            }
            i += 2;
        } else if (strcmp(argv[i], "--press-file") == 0 && i + 1 < argc) {
            if (pc_pad_script_add_file(argv[i + 1], err, sizeof(err)) < 0) {
                return usage(err);
            }
            fbcensus_leg = argv[i + 1];
            i += 1;
        } else if (strcmp(argv[i], "--save-anywhere") == 0) {
            pc_option_set(PC_OPT_SAVE_ANYWHERE, 1);
            option_given[PC_OPT_SAVE_ANYWHERE] = 1;
        } else if (strcmp(argv[i], "--run-shoot") == 0) {
            pc_option_set(PC_OPT_RUN_AND_SHOOT, 1);
            option_given[PC_OPT_RUN_AND_SHOOT] = 1;
        } else if (strcmp(argv[i], "--pad-phase-trace") == 0 && i + 1 < argc) {
            if (pad_phase_trace != NULL) {
                return usage("--pad-phase-trace given twice");
            }
            pad_phase_trace = argv[++i];
        } else if (strcmp(argv[i], "--trace-state") == 0) {
            trace_state = 1;
            pc_save_anywhere_trace(1);
        } else if (strcmp(argv[i], "--no-options-pages") == 0) {
            options_pages = 0; /* the Options screen as in 1.0, for comparisons */
        } else if (strcmp(argv[i], "--trace-sound") == 0) {
            trace_sound = 1;
        } else if (strcmp(argv[i], "--spu-snaps") == 0 && i + 2 < argc) {
            if (pc_spu_snap_parse(argv[i + 1], err, sizeof(err)) != 0) {
                return usage(err);
            }
            if (pc_spu_snap_dir(PC_DATA_ROOT, argv[i + 2], err, sizeof(err)) != 0) {
                return setup_error("--spu-snaps", err);
            }
            spu_snap_dir = argv[i + 2];
            i += 2;
        } else if (strcmp(argv[i], "--audio-wav") == 0 && i + 1 < argc) {
            audio_wav = argv[++i];
        } else if (strcmp(argv[i], "--no-audio") == 0) {
            no_audio = 1;
        } else if (strcmp(argv[i], "--fast-loading") == 0) {
            pc_option_set(PC_OPT_FAST_LOADING, 1);
            option_given[PC_OPT_FAST_LOADING] = 1;
        } else if (strcmp(argv[i], "--cd-timing") == 0 && i + 1 < argc) {
            /* m7-cdlag3: the CPU-time model (src/pc/runtime/cpu_time.h) and Redux's CD status; cpu is the default (above), off the pre-2026-11-11 one */
            const char *mode = argv[++i];
            int cpu;

            if (strcmp(mode, "cpu") == 0) {
                cpu = 1;
            } else if (strcmp(mode, "off") == 0) {
                cpu = 0;
            } else {
                return usage("--cd-timing is not off or cpu");
            }
            cd_timing_given = 1;
            pc_cpu_time_enable(cpu);
            pc_cd_set_seek_bit(!cpu);
            if (!cpu) {
                printf("pc_game: cd timing: off (no CPU-time charges, Seek bit shown; the pre-2026-11-11 default, m7-cdflip1)\n");
            }
        } else if (strcmp(argv[i], "--option") == 0 && i + 1 < argc) {
            int row = pc_option_command(argv[++i], err, sizeof(err));

            if (row < 0) {
                return usage(err);
            }
            option_given[row] = 1;
        } else if (strcmp(argv[i], "--list-options") == 0) {
            pc_option_list(stdout);
            return 0;
        } else if (strcmp(argv[i], "--stage-setup-charge") == 0) {
            /* the default since 2026-12-01 (m7-cdcharge5; opt-in from m7-cdcharge1): kept so explicit callers and older scripts run */
            pc_cpu_setup_charge_enable(1);
        } else if (strcmp(argv[i], "--no-stage-setup-charge") == 0) {
            /* m7-cdcharge5: the stage set-up takes no modelled time, the pre-2026-12-01 default (for comparisons and the uncharged routes) */
            pc_cpu_setup_charge_enable(0);
            printf("pc_game: stage set-up charge: off (the pre-2026-12-01 default, m7-cdcharge5)\n");
        } else if (strcmp(argv[i], "--audio-latency") == 0 && i + 1 < argc) {
            /* D9 S17: the device side's trough target in ms (audio.h) */
            const char *t = argv[++i];
            unsigned long ms = 0;

            for (; *t >= '0' && *t <= '9' && ms <= PC_AUDIO_LATENCY_MS_MAX; t++) {
                ms = ms * 10u + (unsigned long)(*t - '0');
            }
            if (*t != 0 || t == argv[i] || ms < PC_AUDIO_LATENCY_MS_MIN || ms > PC_AUDIO_LATENCY_MS_MAX) {
                return usage("--audio-latency is not a count of ms in 20..180");
            }
            audio_target = (u32)(ms * 441u / 10u);
        } else if (strcmp(argv[i], "--overlay-test-card") == 0) {
            fe_opts.overlay_test_card = 1;
        } else if (strcmp(argv[i], "--skip-cutscene") == 0) {
            pc_option_set(PC_OPT_SKIP_CUTSCENES, 1);
            option_given[PC_OPT_SKIP_CUTSCENES] = 1;
        } else if (strcmp(argv[i], "--test-late") == 0 && i + 1 < argc) {
            if (pc_frontend_add_late(&fe_opts, argv[++i], err, sizeof(err)) != 0) {
                return usage(err);
            }
        } else if (strncmp(argv[i], "--jev-", 6) == 0) {
            /* the Jev player's options (jev_link.h); a count is digits only, 0..2147483647 */
            const char *name = argv[i] + 6;
            char *end;
            unsigned long long v = 0;
            u32 *dst = NULL;

            if (!have_jev) {
                pc_jev_options_init(&jev);
                have_jev = 1;
            }
            if (strcmp(name, "log") == 0 && i + 1 < argc) {
                jev.log = argv[++i];
            } else if (strcmp(name, "record") == 0) {
                jev.record = 1;
            } else if (strcmp(name, "foe") == 0) {
                jev.foe = 1;
            } else if (strcmp(name, "ramdump") == 0 && i + 1 < argc) {
                /* m7-replaydiv1: ps1ram at the listed passes, `P` or `A-B`, comma-separated (jev_link.h) */
                const char *t = argv[++i];

                do {
                    unsigned long long a = strtoull(t, &end, 10), b = a;

                    if (*t < '0' || *t > '9' || end == t) {
                        return usage("--jev-ramdump is not a list of passes P or ranges A-B (comma-separated, at most 64)");
                    }
                    if (*end == '-') {
                        t = end;
                        t++;
                        b = strtoull(t, &end, 10);
                        if (*t < '0' || *t > '9' || end == t) {
                            return usage("--jev-ramdump is not a list of passes P or ranges A-B (comma-separated, at most 64)");
                        }
                    }
                    if (a == 0 || b < a || b > 0x7FFFFFFFull || (*end != 0 && *end != ',') || jev.ram_n == JEV_RAMDUMP_MAX) {
                        return usage("--jev-ramdump is not a list of passes P or ranges A-B (1 <= A <= B, comma-separated, at most 64)");
                    }
                    jev.ram_from[jev.ram_n] = (u32)a;
                    jev.ram_to[jev.ram_n++] = (u32)b;
                    t = end;
                    if (*t == ',') {
                        t++;
                    }
                } while (*end == ',');
            } else if (strcmp(name, "recs") == 0) {
                jev.recs = 1;               /* m7-segroute60: every pool record on the state line (jev_link.h) */
            } else if (strcmp(name, "foe-sel") == 0 && i + 1 < argc) {
                /* m7-pcplay11: the foe from the pool D_8009F108 by selector (jev_foe.h): "0x1C" or "0x1C,0x1A" */
                const char *t = argv[++i];

                do {
                    v = strtoull(t, &end, 0);
                    if (*t < '0' || *t > '9' || end == t || v > 255 || (*end != 0 && *end != ',')) {
                        return usage("--jev-foe-sel is not a list of selectors 0..255 (comma-separated, decimal or 0x hex)");
                    }
                    jev.foe_sel[v >> 5] |= 1u << (v & 31);
                    t = end;
                    if (*t == ',') {
                        t++;
                    }
                } while (*end == ',');
                jev.foe_records = 1;
            } else if (strcmp(name, "wrec") == 0 && i + 1 < argc) {
                /* m7-uptown2: stage window records on the state line, `G:R[,G:R...]` (group 0..3, record 0..0x7FF) */
                const char *t = argv[++i];

                do {
                    unsigned long long g = strtoull(t, &end, 0), r;

                    if (*t < '0' || *t > '9' || end == t || g > 3 || *end != ':') {
                        return usage("--jev-wrec is not a list of GROUP:RECORD (group 0..3, record 0..0x7FF)");
                    }
                    t = end;
                    t++;
                    r = strtoull(t, &end, 0);
                    if (*t < '0' || *t > '9' || end == t || r > 0x7FF || (*end != 0 && *end != ',') || jev.wrec_n == JEV_WREC_MAX) {
                        return usage("--jev-wrec is not a list of GROUP:RECORD (group 0..3, record 0..0x7FF, at most 8)");
                    }
                    jev.wrec[jev.wrec_n++] = (u16)(g << 11 | r);
                    t = end;
                    if (*t == ',') {
                        t++;
                    }
                } while (*end == ',');
            } else if (strcmp(name, "synth") == 0 && i + 1 < argc) {
                jev.synth = argv[++i];
            } else if (strcmp(name, "live") == 0 && i + 2 < argc) {
                jev.state_fifo = argv[i + 1];
                jev.action_fifo = argv[i + 2];
                i += 2;
            } else if (i + 1 < argc && (strcmp(name, "from") == 0 || strcmp(name, "step") == 0 || strcmp(name, "end-pass") == 0 ||
                                        strcmp(name, "wait") == 0)) {
                dst = strcmp(name, "from") == 0 ? &jev.from : strcmp(name, "step") == 0 ? &jev.step : strcmp(name, "wait") == 0 ? &jev.wait_s : &jev.end_pass;
                v = strtoull(argv[i + 1], &end, 10);
                if (*argv[i + 1] < '0' || *argv[i + 1] > '9' || *end != 0 || v > 2147483647ULL) {
                    return usage("--jev-from/-step/-end-pass/-wait is not a count (digits, at most 2147483647)");
                }
                *dst = (u32)v;
                i += 1;
            } else {
                return usage("unknown or incomplete argument");
            }
        } else if (strcmp(argv[i], "--card1") == 0 && i + 1 < argc) {
            card[0].path = argv[++i];
        } else if (strcmp(argv[i], "--card2") == 0 && i + 1 < argc) {
            card[1].path = argv[++i];
        } else if (strcmp(argv[i], "--no-card1") == 0) {
            card[0].none = 1;
        } else if (strcmp(argv[i], "--no-card2") == 0) {
            card[1].none = 1;
        } else if (strcmp(argv[i], "--card1-scratch") == 0) {
            card[0].scratch = 1;
        } else if (strcmp(argv[i], "--card2-scratch") == 0) {
            card[1].scratch = 1;
        } else if (strcmp(argv[i], "--save-at") == 0 && i + 2 < argc) {
            char *end;
            long idx = strtol(argv[i + 2], &end, 10);
            int k;

            if (nsaves == PC_SAVE_MAX) {
                return usage("--save-at at most 5 times (one per save file)");
            }
            if (pc_moment_parse(argv[i + 1], &saves[nsaves].moment, err, sizeof(err)) != 0) {
                return usage(err);
            }
            if (*argv[i + 2] == 0 || *end != 0 || idx < 0 || idx > 4) {
                return usage("--save-at INDEX is not 0..4");
            }
            for (k = 0; k < nsaves; k++) {
                if (saves[k].index == (int)idx) {
                    return usage("--save-at INDEX twice: each save is its own file");
                }
            }
            saves[nsaves].index = (int)idx;
            saves[nsaves].stage = -1;
            saves[nsaves].entry = -1;
            saves[nsaves].has_pos = 0;
            saves[nsaves].car_stage = -1;
            saves[nsaves].car_area = -1;
            nsaves++;
            i += 2;
        } else if (strcmp(argv[i], "--save-card") == 0 && i + 1 < argc) {
            save_card = argv[++i];
        } else if (strcmp(argv[i], "--save-card-from") == 0 && i + 1 < argc) {
            save_card_from = argv[++i];
        } else if (strcmp(argv[i], "--save-stage") == 0 && i + 1 < argc) {
            char *end;
            long n = strtol(argv[i + 1], &end, 10);

            if (*argv[i + 1] == 0 || *end != 0 || n < 0 || n > 127) {
                return usage("--save-stage is not 0..127");
            }
            if (nsave_stages == PC_SAVE_MAX) {
                return usage("--save-stage at most 5 times");
            }
            save_stage_text[nsave_stages++] = (int)n;
            i += 1;
        } else if (strcmp(argv[i], "--save-entry") == 0 && i + 1 < argc) {
            char *end;
            long n = strtol(argv[i + 1], &end, 10);

            if (*argv[i + 1] == 0 || *end != 0 || n < 0 || n > 127) {
                return usage("--save-entry is not 0..127");
            }
            if (nsave_entries == PC_SAVE_MAX) {
                return usage("--save-entry at most 5 times");
            }
            save_entry_text[nsave_entries++] = (int)n;
            i += 1;
        } else if (strcmp(argv[i], "--save-pos") == 0 && i + 1 < argc) {
            if (nsave_poses == PC_SAVE_MAX) {
                return usage("--save-pos at most 5 times");
            }
            if (parse_save_pos(argv[i + 1], save_pos_text[nsave_poses]) != 0) {
                return usage("--save-pos is not X,Y,Z,ANG (four integers -32768..32767)");
            }
            nsave_poses++;
            i += 1;
        } else if (strcmp(argv[i], "--save-car") == 0 && i + 1 < argc) {
            if (nsave_cars == PC_SAVE_MAX) {
                return usage("--save-car at most 5 times");
            }
            if (parse_save_car(argv[i + 1], save_car_text[nsave_cars]) != 0) {
                return usage("--save-car is not STAGE,AREA (two integers 0..127)");
            }
            nsave_cars++;
            i += 1;
        } else if (strcmp(argv[i], "--state-at") == 0 && i + 3 < argc) {
            if (have_state_at) {
                return usage("--state-at once");
            }
            if (pc_state_at_parse(argv[i + 1], argv[i + 2], argv[i + 3], &state_at, err, sizeof(err)) != 0) {
                return usage(err);
            }
            have_state_at = 1;
            i += 3;
        } else if (strcmp(argv[i], "--support-at") == 0 && i + 1 < argc) {
            if (have_support_at) {
                return usage("--support-at once");
            }
            if (pc_support_at_parse(argv[i + 1], &support_at, err, sizeof(err)) != 0) {
                return usage(err);
            }
            have_support_at = 1;
            support_at_text = argv[i + 1];
            i += 1;
        } else if (strcmp(argv[i], "--gpu-lead") == 0 && i + 1 < argc) {
            if (pc_frontend_set_gpu_lead(&fe_opts, argv[++i], err, sizeof(err)) != 0) {
                return usage(err);
            }
        } else {
            return usage("unknown or incomplete argument");
        }
    }
    for (i = 0; i < 2; i++) {
        if (card[i].none && (card[i].path != NULL || card[i].scratch)) {
            return usage(i == 0 ? "--no-card1 excludes --card1 and --card1-scratch" : "--no-card2 excludes --card2 and --card2-scratch");
        }
    }
    if (nsave_stages != 0 && nsaves == 0) {
        return usage("--save-stage needs --save-at");
    }
    if (nsave_stages > 1 && nsave_stages != nsaves) {
        return usage("--save-stage once (for every save) or once per --save-at (the k-th for the k-th)");
    }
    if (nsave_entries != 0 && nsaves == 0) {
        return usage("--save-entry needs --save-at");
    }
    if (nsave_entries > 1 && nsave_entries != nsaves) {
        return usage("--save-entry once (for every save) or once per --save-at (the k-th for the k-th)");
    }
    if (nsave_poses != 0 && nsaves == 0) {
        return usage("--save-pos needs --save-at");
    }
    if (nsave_poses > 1 && nsave_poses != nsaves) {
        return usage("--save-pos once (for every save) or once per --save-at (the k-th for the k-th)");
    }
    if (nsave_cars != 0 && nsaves == 0) {
        return usage("--save-car needs --save-at");
    }
    if (nsave_cars > 1 && nsave_cars != nsaves) {
        return usage("--save-car once (for every save) or once per --save-at (the k-th for the k-th)");
    }
    for (i = 0; i < nsaves; i++) {
        if (nsave_poses != 0) {
            saves[i].has_pos = 1;
            memcpy(saves[i].pos, save_pos_text[nsave_poses == 1 ? 0 : i], sizeof(saves[i].pos));
        }
        if (nsave_stages != 0) {
            saves[i].stage = save_stage_text[nsave_stages == 1 ? 0 : i];
        }
        if (nsave_cars != 0) {
            saves[i].car_stage = save_car_text[nsave_cars == 1 ? 0 : i][0];
            saves[i].car_area = save_car_text[nsave_cars == 1 ? 0 : i][1];
        }
        if (nsave_entries != 0) {
            saves[i].entry = save_entry_text[nsave_entries == 1 ? 0 : i];
        }
        if (i > 0 && !saves[i].moment.after_cd && !saves[i - 1].moment.after_cd && saves[i].moment.pass <= saves[i - 1].moment.pass) {
            return usage("--save-at pass moments must be in increasing order");
        }
    }
    if (save_card != NULL && nsaves == 0) {
        return usage("--save-card needs --save-at");
    }
    if (save_card_from != NULL && save_card == NULL) {
        return usage("--save-card-from needs --save-card");
    }
    if (nsaves != 0 && save_card == NULL) {
        return usage("--save-at needs --save-card NAME, the new card file it writes (in build/pc/cards/)");
    }
    if (nsaves != 0 && (card[0].path != NULL || card[0].none || card[0].scratch)) {
        return usage("--save-at takes card 1 from --save-card: no --card1, --no-card1 or --card1-scratch with it");
    }
    if (!player && card[1].scratch && card[1].path == NULL) {
        return usage("--card2-scratch needs --card2 PATH (card 2 is empty by default)");
    }
    if (ramhash_file == NULL && (checkpoints != 0 || margin != 1)) {
        return usage("--checkpoints and --margin need --ramhash");
    }
    if (rammask_file != NULL && ramhash_file == NULL) {
        return usage("--rammask needs --ramhash");
    }
    if (ramowned_file != NULL && rammask_file == NULL) {
        return usage("--ramowned needs --rammask");
    }
    if (ramlines_file != NULL && ramhash_file == NULL) {
        return usage("--ramlines needs --ramhash");
    }
    if (fe_opts.gpu_lead != 0) {
        int has_gpu = 0, k;

        for (k = 0; k < fe_opts.ndumps; k++) {
            has_gpu |= fe_opts.dump_gpu[k];
        }
        if (!has_gpu) {
            return usage("--gpu-lead needs --dump-gpu-at");
        }
    }
    if (cd_timing_given && option_given[PC_OPT_FAST_LOADING]) {
        return usage("give only one --cd-timing or --option game.fast_loading");
    }
    if (headless && (!player || fe_opts.window)) {
        return usage("--headless needs --play and excludes --window");
    }
    pc_option_player_start(player); /* before the launcher: its Controls page shows the default scheme's keys */
    if (player) {
        int *create_config = &config_created;
        int disc_checked = 0;
#ifdef PC_GAME_LAUNCHER
        if (headless && launcher_request == PC_LAUNCHER_FORCE) {
            return usage("--launcher needs a window");
        }
        if (!headless && launcher_request != PC_LAUNCHER_BYPASS) {
            create_config = NULL;
        }
#endif
        int imported = 0;
#ifdef PC_GAME_LAUNCHER
        const int explicit_disc = disc_option;
#endif

        char settings_notice[2 * PC_USER_PATH_MAX + 512];

        if (pc_user_paths(&user_paths, err, sizeof(err)) != 0) {
            return setup_error("player settings", err);
        }
        /* no state of the settings file stops the start; when it is not ours to write, no save of this run writes
         * (features/settings/settings_open.h: the guard is in pc_user_config_save itself) */
        pc_settings_open(&user_paths, &user_config, create_config, &imported, err, sizeof(err), settings_notice, sizeof(settings_notice));
        if (*settings_notice) {
            fprintf(stderr, "pc_game: %s\n", settings_notice);
#ifdef PC_GAME_LAUNCHER
            pc_launcher_notice(settings_notice);
#endif
        }
        if (imported == 2) {
            printf("pc_game: %s\n", err);
        } else if (imported) {
            printf("pc_game: settings copied once from the 1.0 file %s to %s\n", user_paths.config_1_0, user_paths.config);
        }
#ifdef _WIN32
        printf("pc_game: player config: %s\n", user_paths.config);
        if (!disc_option && (access(DEFAULT_CUE, R_OK) == 0 || access(DEFAULT_CHD, R_OK) == 0)) {
            cue = access(DEFAULT_CUE, R_OK) == 0 ? DEFAULT_CUE : DEFAULT_CHD;
            disc_option = 1;
        }
#endif
#ifdef PC_GAME_LAUNCHER
        int open_launcher = !headless && pc_launcher_should_open(launcher_request, disc_option, user_config.skip,
                launcher_request == PC_LAUNCHER_AUTO && (disc_option || user_config.skip) && pc_launcher_shift_held());
        /* A saved Skip or an automatically discovered disc must leave a way to browse again. */
        if (!headless && !open_launcher && !explicit_disc && launcher_request == PC_LAUNCHER_AUTO) {
            const char *saved = disc_option ? cue : user_config.disc;
            disc_checked = *saved && !pc_user_path_no_folder(saved) && pc_user_disc_check(saved, err, sizeof(err)) == 0;
            open_launcher = !disc_checked;
            /* what the start has to say about the settings is read in the launcher: a window's start has no terminal */
            if (*settings_notice) open_launcher = 1;
        }
        if (open_launcher) {
            int result;
            if (disc_option && pc_user_resolve_path(cue, user_config.disc) != 0) {
                return setup_error("launcher disc path", cue);
            }
#ifndef _WIN32
            pc_desktop_file_icon(); /* the desktop icon on this program file in Files: silent, best effort */
#endif
            struct VkDev *device;
            unsigned generation;
            pc_option_before_device(vkback_upscaler(&device, &generation));
            result = pc_launcher_run(&user_config, user_paths.config,
                                     (nsaves == 0 && !card[0].none && card[0].path == NULL ? 1u : 0u) |
                                     (!card[1].none && card[1].path == NULL ? 2u : 0u), err, sizeof(err));
            if (result < 0) {
                return setup_error("launcher", err);
            }
            if (result == PC_LAUNCHER_QUIT) {
                return 0;
            }
            cue = user_config.disc;
            disc_checked = 1;
        } else if (!create_config && access(user_paths.config, F_OK) != 0 && errno == ENOENT) {
            PcUserConfig made;
            /* the settings stay as read; a folder that takes no file was named above */
            if (pc_user_config_load(user_paths.config, &made, &config_created, err, sizeof(err)) != 0 && !*settings_notice) {
                fprintf(stderr, "pc_game: The settings cannot be saved (%s). The game starts with the default settings.\n", err);
            }
        }
#endif
        fe_opts.window = !headless;
        if (!headless) {
            fe_opts.player_config = &user_config;
            if (fe_opts.scale == 0) fe_opts.scale = user_config.scale;
            fe_opts.fullscreen |= user_config.fullscreen;
            if (audio_target == 0 && !no_audio) audio_target = (u32)(user_config.audio_latency * 441u / 10u);
            audio_gain = user_config.mute ? 0.0f : user_config.volume / 100.0f;
        }
        look_defaults = (PcInputSettings){
            .mouse_sensitivity = user_config.mouse_sensitivity, .stick_sensitivity = user_config.stick_sensitivity,
            .mouse_invert_y = user_config.mouse_invert_y, .stick_invert_y = user_config.stick_invert_y};
        if (!disc_option) {
            if (user_config.disc[0] == 0) {
#ifdef PC_GAME_LAUNCHER
                fprintf(stderr, "pc_game: No disc chosen yet. Start without --no-launcher and --headless to choose one in the launcher, "
                                "or give --chd FILE (.chd or .pbp) or --cue FILE. See %s.\n",
                        PLAYING_GUIDE); /* the root is an argument: a % in a clone's name is not a conversion */
#else
                fprintf(stderr, "pc_game: No disc chosen yet. Give --chd FILE (.chd or .pbp) or --cue FILE. See %s.\n", PLAYING_GUIDE);
#endif
#ifdef _WIN32
                pc_win_hold_console();
#endif
                return 2;
            }
            if (pc_user_path_no_folder(user_config.disc)) {
                snprintf(err, sizeof(err), "\"%.200s\" " PC_USER_NO_FOLDER, user_config.disc);
                return setup_error("the disc image", err);
            }
            cue = user_config.disc;
        }
        if (!disc_checked && pc_user_disc_check(cue, err, sizeof(err)) != 0) {
            fprintf(stderr, "pc_game: %s: %s\n", cue, err);
            return 2;
        }
        if (nsaves == 0 && !card[0].none && card[0].path == NULL) {
            if (pc_user_card_unsure(&user_config, 0, err, sizeof(err))) {
                return setup_error("memory card", err);
            }
            card[0].path = user_config.card1[0] != 0 ? user_config.card1 : user_paths.card1;
        }
        if (user_config.card2 && !card[1].none && card[1].path == NULL) {
            if (pc_user_card_unsure(&user_config, 1, err, sizeof(err))) {
                return setup_error("memory card", err);
            }
            card[1].path = user_config.card2_path[0] != 0 ? user_config.card2_path : user_paths.card2;
        }
        if (card[1].scratch && card[1].path == NULL) {
            return usage("--card2-scratch needs --card2 PATH or an enabled player card 2");
        }
    }
    pc_option_on_change(PC_OPT_SCHEME, change_scheme);
    pc_option_on_change(PC_OPT_RUN_AND_SHOOT, change_run_shoot);
    start_options(player ? &user_config : NULL, player && !option_given[PC_OPT_RENDERER] ? user_paths.config : NULL,
                  option_given, cd_timing_given, fe_opts.window);
    if (player) pc_bindings_start(&user_config, user_paths.config); /* after the options: the mouse's defaults follow the control scheme */
    pc_glyph_install(glyph_switch);
    pc_key_names_install();
    pc_save_label_install();
    if (player) {
        kept_config = &user_config;
        kept_config_path = user_paths.config;
    }
    if (fe_opts.window) {
        if (option_given[PC_OPT_DISPLAY]) fe_opts.fullscreen = pc_option(PC_OPT_DISPLAY);
        else if (fe_opts.fullscreen) pc_option_set(PC_OPT_DISPLAY, 1);
    }
    if (fe_opts.fullscreen && !fe_opts.window) {
        return usage("--fullscreen needs a window");
    }
    if (fe_opts.scale != 0 && !fe_opts.window && !pc_render_scale_headless()) {
        return usage("--scale needs --window");
    }
    if (fe_opts.nlate > 0 && !fe_opts.window) {
        return usage("--test-late needs --window");
    }
    if (fe_opts.overlay_test_card && !fe_opts.window) {
        return usage("--overlay-test-card needs --window");
    }
    if (flicker_passes != NULL && flicker_log == NULL) {
        return usage("--flicker-passes needs --flicker-log");
    }
    for (int k = 0; flicker_log != NULL && k < fe_opts.ndumps; k++) {
        if (fe_opts.dump_gpu[k]) {
            return usage("--flicker-log and --dump-gpu-at both record the GPU's input: use one of them");
        }
    }
    if (audio_target != 0 && (!fe_opts.window || no_audio)) {
        return usage("--audio-latency needs --window with its audio device");
    }
    if (have_jev && fe_opts.window && !jev.record) {
        return usage("--jev-* needs a headless run (the SDL input of --window owns the pad mask), except --jev-record");
    }
    if (pc_pad_script_count() != 0 && fe_opts.window && !jev.record && !pc_render_scale_dump_shown()) {
        return usage("--press and --press-file need a headless run (the SDL input of --window owns the pad mask), --jev-record or --dump-shown");
    }
    if (pad_phase_trace != NULL) {
        if (fe_opts.window) {
            return usage("--pad-phase-trace needs a headless run");
        }
        if (have_jev && jev.record) {
            return usage("--pad-phase-trace cannot be used with --jev-record");
        }
        if (pc_pad_phase_load(pad_phase_trace, err, sizeof(err)) != 0) {
            return usage(err);
        }
        printf("pc_game: pad phase trace: %s (%d samples)\n", pad_phase_trace, pc_pad_phase_count());
    }
    if (fe_opts.exit_after_dumps && (fe_opts.ndumps == 0 || fe_opts.window || ramhash_file != NULL)) {
        return usage("--exit-after-dumps needs --dump-frame or --dump-at, and neither --window nor --ramhash");
    }
    if (!disc_option && !player) {
        FILE *default_cue = fopen(DEFAULT_CUE, "rb");
        if (default_cue != NULL) {
            fclose(default_cue);
        } else if (errno == ENOENT) {
            cue = DEFAULT_CHD;
            FILE *default_chd = fopen(DEFAULT_CHD, "rb");
            if (default_chd == NULL && errno == ENOENT) {
#ifdef _WIN32
                return setup_error("the disc image", "no disc under the data root's disks/us; give --data-root, --cue or --chd");
#else
                /* setup_error's form; the paths are run-time strings in a release build, so no literal concatenation */
                fprintf(stderr, "pc_game: setup error: the disc image: neither %s nor %s exists; give --cue FILE or --chd FILE from "
                                "your own disc\n", DEFAULT_CUE, DEFAULT_CHD);
                return 2;
#endif
            }
            if (default_chd != NULL) {
                fclose(default_chd);
            }
        }
    }
    if (pc_cd_open_image(cue, err, sizeof(err)) != 0) {
        fprintf(stderr, "pc_game: setup error: the disc image: %s: %s\n", cue, err);
        return 2;
    }
    if (pc_exe_boot_load(EXE_NAME, want_sha, ps1_from_host(pc_main_bss_start), ps1_from_host(pc_main_bss_end), &exe, err,
                         sizeof(err)) != 0) {
        return setup_error(EXE_NAME, err);
    }
    /* every output of the run is looked at, and compared with every other, before anything is created, opened, truncated or removed: the RAM
     * writer's results, the cards' files (image, temporary and lock of each; a scratch card's file too: it is never written but it is the
     * user's), then each dump destination against all of them and against each other. The cards are only looked at here (no directory, file
     * or lock is made before every input of the run is accepted). */
    if (ramhash_file != NULL && pc_ramhash_names(PC_DATA_ROOT, ramhash_file, ramlines_file, out_name, &nouts, err, sizeof(err)) != 0) {
        return setup_error("--ramhash/--ramlines", err);
    }
    for (int k = 0; k < nouts; k++) {
        out_option[k] = "--ramhash/--ramlines";
    }
    if (between_at != 0.5 && !between_draw) return usage("--between-at needs --between-draw");
    if (between_backdrop && !between_draw) return usage("--between-backdrop needs --between-draw");
    pc_backdrop_log(between_backdrop);
    if (between_path) {
        if (!between_draw || fe_opts.exit_after_dumps)
            return usage("--between-capture needs --between-draw and no --exit-after-dumps");
        between_name = nouts;
        if (add_output("--between-capture", between_path, NULL)) return 2;
    }
    if (pace_log != NULL) {
        pace_name = nouts;
        if (add_output("--pace-log", pace_log, NULL) != 0) return 2;
    }
    if (steps_parts != NULL && steps_log == NULL) return usage("--steps-parts needs --steps-log");
    if (steps_log != NULL) {
        steps_name = nouts;
        if (add_output("--steps-log", steps_log, NULL) != 0) return 2;
        if (steps_parts != NULL && add_output("--steps-parts", steps_parts, NULL) != 0) return 2;     /* the entry behind it */
    }
    flicker_name = nouts + (audio_wav != NULL);
    if ((audio_wav != NULL && add_output("--audio-wav", audio_wav, NULL) != 0) ||
        (flicker_log != NULL && add_output("--flicker-log", flicker_log, NULL) != 0) ||
        (have_jev && jev.log != NULL && add_output("--jev-log", jev.log, NULL) != 0)) {
        return 2;
    }
    if (drop_trace == NULL) {
        /* developer: a folder for the traces of many runs (a survey of every recorded route), DIR/<the last press file's name>.<pid>.droptrace */
        const char *dir = getenv("PC_DROP_TRACE_DIR");
        static char path[PATH_MAX];

        if (dir != NULL && *dir != '\0') {
            const char *leg = fbcensus_leg != NULL ? fbcensus_leg : "run";

            if (strrchr(leg, '/') != NULL) leg = strrchr(leg, '/') + 1;
            if (snprintf(path, sizeof(path), "%s/%s.%d.droptrace", dir, leg, (int)getpid()) >= (int)sizeof(path)) {
                return setup_error("PC_DROP_TRACE_DIR", "the path is too long");
            }
            drop_trace = path;
        }
    }
    {
        const char *at_scene = getenv("PC_DROP_SWITCH_SCENE");

        if (at_scene != NULL && strcmp(at_scene, "1") == 0) pc_long_drops_switch_at_scene();
    }
    if (drop_trace != NULL) {
        drop_name = nouts;
        if (add_output("--drop-trace", drop_trace, NULL) != 0) return 2;
    }
    if (have_jev && jev.log != NULL && jev.ram_n != 0) {
        if (snprintf(out_file, sizeof(out_file), "%s.", jev.log) >= (int)sizeof(out_file) || add_output("--jev-ramdump", out_file, ".ram") != 0) {
            return 2;
        }
    }
    if (pc_spu_snap_wanted() && spu_snap_dir != NULL) {
        if (snprintf(out_file, sizeof(out_file), "%s/snaps.txt", spu_snap_dir) >= (int)sizeof(out_file) || add_output("--spu-snaps", out_file, NULL) != 0 ||
            snprintf(out_file, sizeof(out_file), "%s/spuram-", spu_snap_dir) >= (int)sizeof(out_file) || add_output("--spu-snaps", out_file, ".bin") != 0) {
            return 2;
        }
    }
    if (player) {       /* the user's own settings file, outside build/ as a rule: not confined */
        const char *settings[2] = {user_paths.config, user_paths.config_1_0};

        settings_out = nouts;
        for (i = 0; i < 2; i++) {       /* and the 1.0 file beside it, which nothing here may write */
            snprintf(out_name[nouts].path, sizeof(out_name[nouts].path), "%s", settings[i]);
            if (realpath(settings[i], out_name[nouts].real) == NULL) {
                snprintf(out_name[nouts].real, sizeof(out_name[nouts].real), "%s", settings[i]);
            }
            out_option[nouts++] = i == 0 ? "the player settings" : "the 1.0 player settings";
        }
    }
    pc_card_reset();
    if (nsaves != 0) {
        /* the generator's card: a new file named in build/pc/cards/, planned and later made relative to that directory's descriptor, which is
         * opened from the repository root one component at a time without following a link (card_host.h: pc_cardhost_plan_new) */
        if (pc_cardhost_plan_new(0, PC_DATA_ROOT, "build/pc/cards", save_card, err, sizeof(err)) != 0) {
            return setup_error("--save-card", err);
        }
        if (save_card_from != NULL && pc_cardhost_seed_new(0, save_card_from, err, sizeof(err)) != 0) {
            return setup_error("--save-card-from", err);
        }
    } else if (plan_card(0, &card[0], 1, player, err, sizeof(err)) != 0) {
        return setup_error("--card1", err);
    }
    if (plan_card(1, &card[1], 0, player, err, sizeof(err)) != 0) {
        return setup_error("--card2", err);
    }
    navoid = check_outputs(&fe_opts, err, sizeof(err));
    if (navoid < 0) {
        return 2;
    }
    for (i = 0; i < 2; i++) {
        blank[i] = player && card[i].path != NULL && pc_cardhost_blank((uint32_t)i);
    }
    if (pc_cardhost_commit(err, sizeof(err)) != 0) {
        return setup_error("the memory cards", err);
    }
    for (i = 0; i < 2; i++) {
        if (blank[i]) {
            printf("pc_game: card %d: there is no 1.0 card %s: made a new, empty 2.0 card beside that name\n", i + 1, card[i].path);
        }
    }
    /* the cards' directories are pinned now (made, locked, opened): the outputs once more, against the names as those directories are today */
    navoid = check_outputs(&fe_opts, err, sizeof(err));
    if (navoid < 0) {
        return 2;
    }
    pc_cardhost_install();
    if (ramhash_file != NULL) {
        ramhash = pc_ramhash_open(PC_DATA_ROOT, ramhash_file, ramlines_file, checkpoints, margin, exe.sha1, err, sizeof(err));
        if (ramhash == NULL) {
            return setup_error("--ramhash/--ramlines", err);
        }
        if (rammask_file != NULL && pc_ramhash_set_mask(ramhash, rammask_file, err, sizeof(err)) != 0) {
            return setup_error("--rammask", err);
        }
        if (ramowned_file != NULL && pc_ramhash_set_owned(ramhash, ramowned_file, err, sizeof(err)) != 0) {
            return setup_error("--ramowned", err);
        }
        pc_hooks_set_checkpoint(on_cd_finish);
    }
    if (flicker_log != NULL && gpu_select_mode() == GPU_SELECT_VULKAN) {
        /* before the window opens: what the recorder cannot record there is refused, in one line (flickcap.h) */
        return setup_error("--flicker-log", PC_FLICKCAP_NEEDS_ORIGINAL);
    }
    if (pc_frontend_wanted(&fe_opts)) {
        fe_opts.automated = frame_limit || have_jev || pc_pad_script_count() || ramhash_file || audio_wav ||
                            flicker_log || spu_snap_dir || drop_trace || fe_opts.perf_file ||
                            fe_opts.ndumps || fe_opts.nlate || fe_opts.overlay_test_card || pc_render_scale_dump_shown();
        frontend = pc_frontend_start(&fe_opts, PC_DATA_ROOT, out_name, navoid, err, sizeof(err));
        if (frontend == NULL) {
            return setup_error("the picture", err);
        }
    }
    {
        /* the framebuffer census (developer hook, src/pc/gpu/fbcensus.h; tools/pc/vk_fbcensus.py): only when the environment names a
         * folder. Start the renderer once for both recorders. A census without a writer never becomes active. */
        const char *fbdir = getenv("PC_FBCENSUS_DIR");

        if (fbdir != NULL && *fbdir != '\0') {
            static const FbCensusContext fbctx = {pc_hooks_frames_completed, fbcensus_stage};

            if (fbcensus_begin_dir(fbdir, fbcensus_leg, &fbctx, err, sizeof(err)) != 0) {
                return setup_error("PC_FBCENSUS_DIR", err);
            }
        }
        int pictures = pace_log != NULL || pc_frame_rate_60() || pc_frame_rate_changes();      /* 60 FPS without a window: tests */

        if (frontend == NULL && (fbcensus_active() || flicker_log != NULL || between_draw || between_trace || pictures ||
                                 steps_log != NULL || pc_motion_wanted())) {
            gpu_select_reset();
            gpu_select_install();
        }
        if (frontend == NULL && pictures) {
            pc_clock_set_vblank_observer(pc_frontend_headless_vblank);
        }
    }
    if (classcensus_begin_dir(getenv("PC_CLASSCENSUS_DIR"), fbcensus_leg, pc_hooks_frames_completed, err, sizeof(err)) != 0) {
        return setup_error("PC_CLASSCENSUS_DIR", err);      /* the class census (developer hook, src/pc/gpu/classcensus.h) */
    }
    if (flicker_log != NULL) {
        FILE *f = pc_out_open(out_name[flicker_name].path, err, sizeof(err));

        if (f == NULL) {
            return setup_error("--flicker-log", err);
        }
        if (pc_flickcap_start(f, D_80098934, flicker_first, flicker_last, err, sizeof(err)) != 0) {
            fclose(f);
            return setup_error("--flicker-log", err);
        }
        atexit(close_flicker_log);
    }
    if (pace_log != NULL) {
        FILE *f = pc_out_open(out_name[pace_name].path, err, sizeof(err));

        if (f == NULL) return setup_error("--pace-log", err);
        setvbuf(f, NULL, _IOFBF, 65536);
        pc_frame_rate_log(f);
        atexit(pc_frame_rate_close);
    }
    if (steps_log != NULL) {
        if (between_draw || pc_motion_wanted() || getenv("PC_CLASSCENSUS_DIR") != NULL) {
            return setup_error("--steps-log", "not together with --between-draw, MML_VK_VELOCITY or PC_CLASSCENSUS_DIR");
        }
        FILE *f = pc_out_open(out_name[steps_name].path, err, sizeof(err));

        if (f == NULL) return setup_error("--steps-log", err);
        if (!pc_steps_begin(f)) return setup_error("--steps-log", "no memory for the table");
        if (steps_parts != NULL) {
            FILE *parts = pc_out_open(out_name[steps_name + 1].path, err, sizeof(err));

            if (parts == NULL) return setup_error("--steps-parts", err);
            setvbuf(parts, NULL, _IOFBF, 1 << 20);
            pc_steps_parts(parts);
        }
        atexit(pc_steps_close);
    }
    if (between_draw && !pc_between_enable(between_at)) {
        return setup_error("--between-draw", "cannot allocate the interpolation history");
    }
    if (between_draw) atexit(pc_between_report);
    /* the velocity picture (features/interp/motion.h; plan row P6): after --between-draw, which must ask for its private picture first */
    if (pc_motion_wanted() && !pc_motion_enable()) {
        return setup_error("MML_VK_VELOCITY", "cannot allocate the interpolation history");
    }
    if (pc_motion_on()) atexit(motion_report);
    if (between_path) {
        between_file = pc_out_open(out_name[between_name].path, err, sizeof(err));
        if (!between_file) return setup_error("--between-capture", err);
    }
    if (drop_trace != NULL) {
        FILE *f = pc_out_open(out_name[drop_name].path, err, sizeof(err));

        if (f == NULL) {
            return setup_error("--drop-trace", err);
        }
        pc_long_drops_trace(f);
        atexit(close_drop_trace);
    }
    if (have_jev && pc_jev_start(&jev, PC_DATA_ROOT, err, sizeof(err)) != 0) {
        return setup_error("--jev-log", err);
    }
    report_progress = getenv("MML_PC_PROGRESS") != NULL;
    if (pc_pad_script_count() != 0 || trace_state || nsaves != 0 || have_state_at || have_support_at || have_jev) {
        pc_hooks_set_input_observer(on_input_pass);
    } else {
        pc_hooks_set_input_observer(on_feature_pass);
    }
    if (pc_pad_phase_active()) {
        pc_hooks_set_pads_update(pc_pad_phase_before_sample);
    }
    if (options_pages) {
        pc_options_screen_install(save_options); /* after the pad phase's handler, which it calls first */
        pc_options_screen_ok(options_ok);
        atexit(pc_options_screen_end);
    }
    if (fe_opts.window) pc_frontend_menu_install();
    skip_window = fe_opts.window;
    pc_input_set_owner_poll(poll_input_owner);
    pc_option_on_change(PC_OPT_SKIP_CUTSCENES, on_skip_option);  /* here, so that its handler stands in front of the Options pages' */
    if (trace_sound) {
        pc_snd_observe_calls(on_sound_call);
        pc_spu_observe_keys(on_sound_key);
        pc_snd_seq_observe(on_sound_event);
    }
    pc_hooks_set_frame_limit(frame_limit, on_frames_reached);
    pc_r4_install(&pc_r4_main);
    pc_r4_install_overlays(&pc_r4_ovl);
    pc_r4_install_twins(pc_fn_twins, pc_fn_twins_count);
    if (no_audio && audio_wav == NULL) {
        /* --no-audio alone: the null sink (audio.h), rendered and discarded at the real sink's pace, so the sequencer ticks */
        audio = pc_audio_open_null();
        if (audio == NULL) {
            return setup_error("--no-audio", "out of memory");
        }
        atexit(close_audio);
    } else if (audio_wav != NULL || (fe_opts.window && !no_audio)) {
        /* the sound output (audio.h): a headless run never opens a device, --window does unless --no-audio; neither a device nor a WAV nor
         * --no-audio, no sink. A device that cannot be opened is a warning (the run goes on without it, on the null output when there is
         * no WAV: the sequencer still ticks, P19); a WAV that cannot be created is a setup error. */
        PcWavOut *wav = NULL;

        if (audio_wav != NULL && (wav = pc_wav_open(PC_DATA_ROOT, audio_wav, err, sizeof(err))) == NULL) {
            return setup_error("--audio-wav", err);
        }
        if (wav != NULL && pc_wav_arm_signal(wav) != 0) {   /* the sizes on SIGINT/SIGTERM/SIGHUP and ps1_fatal too (wav_out.h) */
            fprintf(stderr, "pc_game: audio: %s: no signal finalizer slot: its sizes are kept on exit only\n", pc_wav_path(wav));
        }
        audio = pc_audio_open_with_gain(fe_opts.window && !no_audio, audio_target, wav, audio_gain, err, sizeof(err));
        if (err[0] != 0) {
            fprintf(stderr, "pc_game: audio: %s: the run goes on without the device\n", err);
        }
        if (audio != NULL) {
            atexit(close_audio);
        }
    }
    pc_frontend_audio(frontend, audio);
    pc_card_delay = card_delay;
    pc_kernel_init();
    pc_clock_reset();
    if (player || show_timer || pc_timer_visible() || pc_card_model()->slot[0].player_card || pc_card_model()->slot[1].player_card) {
        /* Scripted card twins keep real window pacing but share the headless play clock. */
        int card_test = frame_limit && have_jev && getenv("MML_CARD_TIMING") && getenv("MML_CARD_WINDOW");
        pc_timer_init(fe_opts.window && !card_test ? pc_video_ticks_ms : virtual_ms);
    }
    if (show_timer) atexit(report_timer);
    if (audio != NULL) {
        /* before the first vblank: the sound clock anchored now, so the frames put are floor(ticks x 49 / 10) of this run (sound_clock.h) */
        pc_sound_reset();
        pc_audio_install(audio);
        /* D9 S15: the drive's XA sectors (the door scene's stream) decoded into the SPU's CD input; with no output they stay with
         * the drive's default sink, which counts and drops them */
        pc_audio_install_xa(audio);
        if (pc_spu_snap_install(err, sizeof(err)) != 0) {
            return setup_error("--spu-snaps", err);
        }
        if (pc_spu_snap_wanted()) {
            atexit(report_spu_snaps);
        }
    } else if (pc_spu_snap_wanted()) {
        return setup_error("--spu-snaps", "needs a sound sink (--audio-wav FILE, --no-audio, or --window with a device)");
    }
    if (ramhash != NULL) {
        /* checkpoint 0 comes before any game code: its output failing is a setup error, like the open above */
        if (take_checkpoint(PC_RAMHASH_MAIN, err, sizeof(err)) != 0) {
            return setup_error("--ramhash", err);
        }
        exit_if_done();
    }
    Game_run_frame_loop();
    return 0;
}
