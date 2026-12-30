#!/usr/bin/env python3
"""The PC build's ninja file: `build/pc/build.ninja` (docs/PLAN.md section 2.7; docs/pc-port.md).

    .venv/bin/python tools/pc/configure_pc.py [--build-dir build/pc] [--elf build/us/main.elf]
    ninja -f build/pc/build.ninja -j16         # or `make pc`; `libs` builds the archives without SDL3

An own generator, apart from configure.py: the PC build shares no object, flag or file list with the matching build.
Host `gcc -m64` compiles

  * every PC-built game source (`src/**/*.c` except LOGO's and `src/pc/`, the files `make pc-check` checks) with the
    preprocessor flags of its unit (`config/compilers.yaml`, as tools/pc/pc_check.py reads them) and the PC flags
    `-std=gnu17 -DVERSION_PC -DNON_MATCHING -funsigned-char -fno-strict-aliasing -fwrapv -fno-pie -no-pie -fcommon
    -fdata-sections -ffunction-sections`, into `libgame.a` (an archive: an object enters a link only when something
    references it);
  * the runtime `src/pc/**` (not the test programs' directories), with `-Wall -Wextra -Werror`, into `libpcrt.a`
    (the address translation and arena, `src/pc/gpu/` the ordering-table walker and the software GPU, `src/pc/gte/`
    the GTE, `src/pc/cd/` the disc image reader and the CD drive model, `src/pc/runtime/` also the virtual clock and the
    pad core, `src/pc/psyq/` the Psy-Q HLE);
  * the SDL3 input `src/pc/sdl/` (keyboard and gamepad into the pad core) and `src/pc/features/input/` (2.0's look, OK and mouse), with the SDL3 headers, into `libpcsdl.a`: a
    separate archive, so that `libpcrt.a` and the programs without SDL3 never need the headers;
  * the self-test program `src/pc/selftest/`, linked with both archives, `syms.ld`, `arena.ld` and the static SDL3;
  * the GPU test program `src/pc/gputest/` (synthetic ordering tables), the software-GPU test program
    `src/pc/gpusoft/` (synthetic scenes, VRAM checked), the GTE test program `src/pc/gtetest/` (hand-derived
    register and command cases) and the CD test program `src/pc/cdtest/` (a synthetic disc image), each linked with
    `libpcrt.a` and `arena.ld` only: no SDL3, no game code;
  * the CD exit-test program `src/pc/cdcheck/` (`make pc-cd`: ROCK_NEO.EXE through the CD HLE), linked like those but
    with `syms.ld` too, because it reads two main data symbols; it is not part of the `pc` target;
  * the data-model programs: the chunk-load and walk test `src/pc/datatest/` (hand-built archives, no game data; part of the
    `pc` target) and the exit-test program `src/pc/datacheck/` (`make pc-data`: archives read from a disc image through the
    CD HLE, their chunks loaded into `ps1ram` and walked; not part of the `pc` target), both linked with `libpcrt.a` and
    `arena.ld` only (the loader and the walks, `src/pc/data/`, are runtime code);
  * the XA test program `src/pc/xatest/` (the decoder on hand-built sound groups and a synthetic image, no SDL3), the XA
    exit-test program `src/pc/xacheck/` (`make pc-xa`: every channel of an XA file through the CD layer and the decoder,
    no SDL3; not part of the `pc` target) and the XA player `src/pc/xaplay/` (the CD layer, the decoder and an SDL3 audio
    stream; linked with the static SDL3 and `libpcrt.a` only);
  * the clock-and-pad test program `src/pc/padtest/` (the virtual clock, the libetc and pad HLE and the pad core on a
    synthetic image, no SDL3) and the pad-input test program `src/pc/padinput/` (M6 exit test 5: synthetic key events and a
    virtual gamepad into the pad buffers, SDL3's dummy video driver; linked with `libpcsdl.a`, `libpcrt.a` and the static SDL3);
  * the thread-and-event test program `src/pc/threadtest/` (the coroutines, the kernel HLE and its block in `ps1ram`; no SDL3, no game
    data), linked with `libpcrt.a`, `libgame.a`, `syms.ld` and `arena.ld` under `--gc-sections`: it also runs the FUNCTIONAL
    `Thread_init_slots` (the game's slot set-up) against the HLE's block, the one game function it names;
  * the libgte test program `src/pc/libgtetest/` (the set-up calls through the GTE's register path, `rsin`/`rcos` on synthetic tables
    placed at the table's data symbol; its `--real` mode is `make pc-gtelib`'s C side), linked with `libpcrt.a`, `syms.ld` and
    `arena.ld`: no SDL3, no game code in the repository;
  * the sound-stub test program `src/pc/sndtest/` (the libsnd/libspu stubs on synthetic VAB heads; its `--replay` mode is
    `tools/pc/libsnd_check.py`'s C side), linked with `libpcrt.a` and `arena.ld`: no SDL3, no game code, no game data;
  * the software-SPU test program `src/pc/sputest/` (the SPU core of `src/pc/spu/`: decoder, voices and mixer, on hand-built
    ADPCM blocks), linked with
    `libpcrt.a` and `arena.ld`: no SDL3, no game code, no game data;
  * the game program `src/pc/game/` (`pc_game`, in the `pc` target): the entry point, `libgame.a`, `libpcrt.a`, `syms.ld` and the
    closure's stubs and R4 table. `tools/pc/closure.py` (the `closure` rule) reads `libgame.a`, `libpcrt.a` and the matching ELF
    and writes `<build>/closure/{stubs.c,r4_main.c,closure.json}` (rewritten only when their content changes: `restat`); both
    C files are compiled into `libpcstubs.a`, which the game link lists last, in one `--start-group` with the other two archives
    (docs/pc-port/closure.md, "Closure"). It links `libpcsdl.a` and the static SDL3 too (the window and the pad input; `--window` is the
    only thing that starts SDL's video: docs/pc-port/video.md, "Video");
  * the FUNCTIONAL equivalence test program `src/pc/functest/` (`pc_functest`: the real compiled FUNCTIONAL game functions on synthetic PS1-layout
    data in `ps1ram`, no game data; linked like `pc_game` with `libpcrt.a`, `libgame.a`, `libpcovl.a`, `libpcstubs.a` in one group,
    `syms.ld` and `arena.ld` under `--gc-sections`, no SDL3; docs/pc-port/functional-equivalence-tests.md, "FUNCTIONAL equivalence tests");
  * the memory-card test program `src/pc/cardtest/` (`pc_cardtest`: the image core `src/pc/card/mcd.c`, which lives in `libpcrt.a`, on formula images;
    its `--replay` mode is `tests/test_mcd_ref.py`'s C side), linked with `libpcrt.a` and `arena.ld` (the card HLE, `src/pc/psyq/libcard.c`, reads `ps1ram` for `_card_clear` and drives the kernel's event table): no SDL3, no game code, no game data;
  * the video test program `src/pc/videotest/` (the display area as RGB, the PNG writer and the confined frame output on synthetic
    VRAM, then the window on SDL's dummy video driver; linked with `libpcsdl.a`, `libpcrt.a` and the static SDL3, no game data).

`syms.ld` is tools/pc/gen_syms.py's output (data symbols that no object defines, placed in `ps1ram`). SDL3 is built
by tools/pc/build_sdl3.py into `<build>/sdl3/install`, from the source `make tools` fetched. `build/pc/` is separate
from `build/us/`; the matching build is not touched. It needs a built matching tree (`make`): the unit settings come
from splat's output and `syms.ld` from `build/us/main.elf`.

Exit 0; 2 for a setup error (no built tree, no sources).
"""
import argparse
import io
import os
import re
import shlex
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))

import jobs  # noqa: E402  (the one job cap, tools/pc/jobs.py)
import ninja_syntax  # noqa: E402
import pc_check  # noqa: E402
import version20  # noqa: E402

PYTHON = ".venv/bin/python"
SDL_MARKER = "bin/.sdl3-src.sha256"       # tools/fetch.py writes it when the source is installed
ARENA_LD = "src/pc/runtime/arena.ld"
LINK_ALIASES = "config/link_aliases.us.txt"  # tools/ovl_symbols.py, "Second link names": read by gen_syms.py
SELFTEST_DIR = "src/pc/selftest/"
GPUTEST_DIR = "src/pc/gputest/"
GPUSOFT_DIR = "src/pc/gpusoft/"
GTETEST_DIR = "src/pc/gtetest/"
LIBGTETEST_DIR = "src/pc/libgtetest/"
SNDTEST_DIR = "src/pc/sndtest/"
SPUTEST_DIR = "src/pc/sputest/"
VIDEOTEST_DIR = "src/pc/videotest/"
CDTEST_DIR = "src/pc/cdtest/"
CDCHECK_DIR = "src/pc/cdcheck/"
XATEST_DIR = "src/pc/xatest/"
XACHECK_DIR = "src/pc/xacheck/"
XAPLAY_DIR = "src/pc/xaplay/"
PADTEST_DIR = "src/pc/padtest/"
PADINPUT_DIR = "src/pc/padinput/"
DATATEST_DIR = "src/pc/datatest/"
DATACHECK_DIR = "src/pc/datacheck/"
SANTEST_DIR = "src/pc/santest/"
THREADTEST_DIR = "src/pc/threadtest/"
PCGAME_DIR = "src/pc/game/"
FUNCTEST_DIR = "src/pc/functest/"
CARDTEST_DIR = "src/pc/cardtest/"
SDL_SRC_DIR = "src/pc/sdl/"
VERSION_DIR = "src/pc/features/version/"         # the version label compiled into pc_game
INPUT_FEATURE_DIR = "src/pc/features/input/"     # the 2.0 input layer: pad_sdl.c calls it, so it is in libpcsdl.a too
AIM_FEATURE_DIR = "src/pc/features/aim/"         # 2.0 mouse and stick aim: it reads the input layer, so it is in libpcsdl.a with it
WIN_DIR = "src/pc/win/"       # the Windows build's stand-ins (tools/pc/win/configure_win.py, docs/pc-windows.md): never in a Linux tree
RUNTIME_PREFIX = "src/pc/"
SELFTEST_NAME = "pc_selftest"
GPUTEST_NAME = "pc_gputest"
GPUSOFT_NAME = "pc_gpusoft"
# the 2.0 Vulkan renderer (docs/design-2.0/renderer-plan.md, "Build ground"): opt-in, `MML_VK=1` in the environment. Without it
# src/pc/gpu/vk/ compiles to empty objects, but for the presenter's "not in this build" answers (present.c): no Vulkan header is needed by
# any build, and the comparison harness is not built.
VK_SRC_DIR = "src/pc/gpu/vk/"
# the game's side of FSR 2.3 and 3.1 drives the renderer's shift: with MML_VK=1 it is compiled as that directory's files are
UPSCALE_LIVE = "src/pc/features/upscale/live.c"
GPUVK_DIR = "src/pc/gpuvk/"
GPUVK_NAME = "pc_gpuvkcmp"
VK_ENV = "MML_VK"
VK_SHADERS = ("prim.vert", "prim.frag", "present.vert", "present.frag", "present_vram.frag", "shrink.frag", "overlay.frag", "easu.frag",
              "rcas.frag", "compose.frag", "reactive.vert", "reactive.frag")
GTETEST_NAME = "pc_gtetest"
LIBGTETEST_NAME = "pc_libgtetest"
SNDTEST_NAME = "pc_sndtest"
SPUTEST_NAME = "pc_sputest"
VIDEOTEST_NAME = "pc_videotest"
CDTEST_NAME = "pc_cdtest"
CDCHECK_NAME = "pc_cdcheck"
XATEST_NAME = "pc_xatest"
XACHECK_NAME = "pc_xacheck"
XAPLAY_NAME = "pc_xaplay"
PADTEST_NAME = "pc_padtest"
PADINPUT_NAME = "pc_padinput"
DATATEST_NAME = "pc_datatest"
DATACHECK_NAME = "pc_datacheck"
SANTEST_NAME = "pc_santest"
THREADTEST_NAME = "pc_threadtest"
PCGAME_NAME = "pc_game"
# the release program (`make dist-linux` ships it; user ruling RP-Q2 (b), 2026-12-01): pc_game's link with its own sources compiled with
# -DPC_RELEASE and no PC_REPO_ROOT, and no debug sections (their DW_AT_comp_dir is the build checkout); tools/pc/dist.py checks the result
# holds neither the checkout path nor the builder's home directory
PCGAME_RELEASE = "release/pc_game"
FUNCTEST_NAME = "pc_functest"
CARDTEST_NAME = "pc_cardtest"
RUNTIME_INCLUDES = ["-Iinclude", "-Isrc/pc/runtime", "-Isrc/pc/gpu", "-Isrc/pc/gte", "-Isrc/pc/cd", "-Isrc/pc/data", "-Isrc/pc/card", "-Isrc/pc/sdl", "-Isrc/pc/spu"]
# the include path of every src/pc/ object (rt_flags below); tools/rename_field.py preprocesses src/pc/ files with it
PC_SRC_INCLUDES = RUNTIME_INCLUDES + ["-Itools/libchdr/include"]
JOBS = jobs.PC_JOBS

# the PC build of the shared C (docs/PLAN.md 2.7, item 1). -std=gnu17: gcc 13's default, pinned because gcc 15 defaults to C23 (`f()` = no parameters, no old-style definitions). -fcommon: the PS1 compilers' tentative-definition model.
PC_FLAGS = ["-m64", "-std=gnu17", "-O2", "-g", "-DVERSION_PC", "-DNON_MATCHING", "-funsigned-char", "-fno-strict-aliasing",
            "-fwrapv", "-fno-pie", "-fcommon", "-fdata-sections", "-ffunction-sections"]
# -fno-inline for the functest-only copy of a translation unit that defines a function the tests replace: the function stays a call to its
# symbol, so the test double (Debug_text_format_number in Debug_text_append's test) sees every call, also those inside the defining translation unit (gcc at
# -O2 inlines a global function into a caller of the same file, which no test double can reach). The game's own objects (libgame.a,
# libpcovl.a, in the normal and the sanitizer graph) are not compiled with it.
# The call must also be an ordinary call to whatever the symbol becomes: -fipa-ra would keep a value in a register across a call of a local function that
# "does not clobber" it (the weakened original), and the strong double clobbers it; -fipa-cp and -fipa-sra would specialise the callee's parameters;
# -fipa-icf would fold two functions with the same body (Support_weapon_list_frame and Support_weapon_list_frame_2 of the SUPPORT overlay are both `Support_draw_weapon_list();`) into one, and a call of
# the one would reach the other's double. Pure/const and modref analysis must also be off:
# otherwise calls of empty native bodies (the stack-switch pair) disappear before objcopy weakens them.
# -fipa-vrp would carry the callee's return range into the caller: gcc 15 knew func_800D90B0 (SHL_05) returns 0 or 1 and dropped the
# caller's `(s16)` cast of the result, so the double's 0x10000 counted as a landing (2026-11-01, Ubuntu 26.04).
DOUBLE_NOINLINE = ["-fno-inline", "-fno-ipa-ra", "-fno-ipa-cp", "-fno-ipa-sra", "-fno-ipa-icf",
                   "-fno-ipa-pure-const", "-fno-ipa-modref", "-fno-ipa-vrp"]
# (source, symbol): a game function the functional tests replace by a double of their own (a strong definition in src/pc/functest/): pc_functest
# links a second compilation of that source, with the symbol weakened, instead of the one in libgame.a
# An optional third item is the name the unweakened original stays reachable under (`__real_<symbol>`, an objcopy alias of its function section), for a
# double that forwards to the production function when no test replaces it (src/pc/functest/wraps.c).
# Several entries may name the same source: its one functest-only copy has each of their symbols weakened (Debug_text_format_number in world_draw.c, Bearing_between_svec and Bearing_between_vec in actor_math.c).
FUNCTEST_DOUBLES = [("src/main/game_states.c", "Sound_wait_for_fade_and_key_off", "real"),("src/main/game_states.c", "Player_place_at_spawn", "real"), ("src/main/collide_moji_hud.c", "Moji_write_number", "real"),
    ("src/main/game.c", "Game_buf_reset", "real"),
    ("src/main/stage_record_level.c", "Stage_reset_tagged_counter", "real"),
    ("src/main/stage_record_level.c", "Stage_count_tagged_records", "real"),
    ("src/main/memcard_save.c", "Moji_format_clear_time", "real"),
    ("src/main/collide_moji_hud.c", "Moji_read_u16", "real"),
    ("src/main/game.c", "Thread_request_reopen", "real"),
    ("src/main/cd_loader.c", "Cd_control_b_retry", "real"),
    ("src/main/cd_loader.c", "Cd_enqueue_4_id", "real"),
    ("src/main/weapon_attacks.c", "Weapon_kick_queue_contact", "real"),

    ("src/main/nearobj_collide.c", "Nearobj_pick_screen_centre", "real"),
    ("src/main/nearobj_collide.c", "Nearobj_pair_collide", "real"),
                    # Player draw/timing sequence; same-object doubles forward outside its fixture.
                    ("src/main/world_draw.c", "Tile_draw", "real"),
                    ("src/main/world_draw.c", "Tile_draw_subdivided", "real"), # Map_draw_queued_tiles's callee: src/pc/functest/Map_draw_queued_tiles.c logs its calls
                    ("src/main/world_draw.c", "Player_draw_prepare", "real"),
                    ("src/main/world_draw.c", "Player_draw_mesh_parts", "real"),
                    ("src/main/world_draw.c", "Actor_draw_pools_10C", "real"),
                    ("src/main/world_draw.c", "Actor_draw_pool_48", "real"),
                    ("src/main/world_draw.c", "Actor_draw_pool_50", "real"),

    ("src/main/world_draw.c", "Tile_split_quad", "real"),
                    ("src/main/actor_math.c", "Pool_shift_dual_positions", "real"), ("src/main/actor_math.c", "Pool_shift_selected_position", "real"), ("src/main/actor_math.c", "Pool_shift_short_position", "real"),
                    # Sound-command fixture: observe both same-object callees, forward when inactive.
                    ("src/main/cd_loader.c", "Sound_voice_can_start", "real"),
                    ("src/main/cd_loader.c", "Sound_voice_start", "real"),
                    # Game-frame sequence: same-object calls need real-forwarding doubles.
                    ("src/main/game_states.c", "Stack_switch_scratchpad", "real"),
                    ("src/main/game_states.c", "Actor_step_pool_C0", "real"),
                    ("src/main/game_states.c", "Actor_step_pool_40", "real"),
                    ("src/main/game_states.c", "Actor_step_pool_20", "real"),
                    ("src/main/game_states.c", "Actor_step_pool_60", "real"),
                    ("src/main/game_states.c", "Effect_step_stage_pool", "real"),
                    ("src/main/game_states.c", "Actor_step_pool_E0", "real"),
                    ("src/main/game_states.c", "Actor_step_pool_10", "real"),
                    ("src/main/game_states.c", "Effect_step_main_pool", "real"),
                    ("src/main/game_states.c", "Stack_restore_scratchpad", "real"),
                    ("src/main/shadow.c", "Shadow_draw_queued_quad", "real"), ("src/main/effect_scale_radial.c", "Effect_scale_spray_init", "real"), ("src/main/start_menu.c", "Start_pair_digits_draw", "real"), ("src/main/world_draw.c", "Debug_text_format_number"), ("src/main/world_draw.c", "Map_cell_cull", "real"), ("src/main/world_draw.c", "Map_scan_columns", "real"), ("src/main/world_draw.c", "Map_scan_rows", "real"), ("src/main/world_draw.c", "Map_draw_queued_tiles", "real"), ("src/main/world_draw.c", "Mesh_draw_indexed_colours", "real"), ("src/main/world_draw.c", "Mesh_draw_sequential_colours", "real"), ("src/main/world_draw.c", "Model_draw_jointed_block", "real"), ("src/main/actor_math.c", "Bearing_between_svec", "real"), ("src/main/actor_math.c", "Model_block_draw", "real"), ("src/main/actor_math.c", "Bearing_between_vec", "real"), ("src/main/model_jointed_unflagged.c", "Model_draw_jointed_unflagged", "real"),
                    ("src/main/actor_anim.c", "Math_steer_direction", "real"), ("src/main/nearobj_slots.c", "Player_start_hit_effect", "real"), ("src/main/nearobj_slots.c", "Nearobj_slot_take", "real"), ("src/main/camera.c", "Stage_hed_find_node"), ("src/main/camera.c", "Stage_idx_push_break_cell", "real"), ("src/main/camera.c", "Stage_idx_break_record", "real"), ("src/main/camera.c", "Stage_idx_debris", "real"), ("src/main/camera.c", "Camera_set_shake_from_distance", "real"),
                    # the camera aim: Scene_view_draw (cross-object) and Camera_scene_step (its own unit; src/pc/functest/Camera_scene_step.c) replace it through ft_hook_Camera_build_orbit_matrix
                    ("src/main/camera.c", "Camera_build_orbit_matrix", "real"),
                    # Camera_scene_step's other camera step (C in its own unit since m7-lastasm1; src/pc/functest/Camera_scene_step.c observes it through FTG_392CC)
                    ("src/main/camera.c", "Camera_step_behind_player", "real"),
                    ("src/main/collide_moji_hud.c", "Contact_probe_floor", "real"), ("src/main/collide_moji_hud.c", "Map_part_slope_height", "real"),
                    ("src/main/collide_moji_hud.c", "Contact_carry_position", "real"), ("src/main/collide_moji_hud.c", "Contact_push_out", "real"),
                    ("src/main/collide_moji_hud.c", "Map_part_collide", "real"),
                    # Light_bake_item_faces (the lit item), called by Light_fixed_models in its own unit (its test records the calls: wraps.c, FTG_3A918)
                    ("src/main/camera.c", "Light_bake_item_faces", "real"),
                    # the four callees of Stage_choice_setup (stage_choice_setup.c, its own -G0 unit since the eighth D1 amendment: MATCHING since m7-q34type1, its functest dropped; one hook, NULL now, ft_hook_Stage_choice_setup); Stage_choice_get and Stage_choice_set (FUNCTIONAL) stay in camera.c, Stage_apply_record_level and Stage_apply_city_hall_level (C, MATCHING) moved to stage_record_level.c
                    ("src/main/camera.c", "Stage_choice_get", "real"), ("src/main/camera.c", "Stage_choice_set", "real"), ("src/main/stage_record_level.c", "Stage_apply_record_level", "real"), ("src/main/stage_record_level.c", "Stage_apply_city_hall_level", "real"),
                    # the four callees of Actor_action_jump_land that live in its own translation unit (its test observes every call: wraps.c, ft_obs_pre/ft_obs_post)
                    ("src/main/actor_actions.c", "Actor_action_flags_reset", "real"), ("src/main/actor_actions.c", "Actor_action_set_flag0", "real"),
                    ("src/main/actor_actions.c", "Actor_anim_request", "real"), ("src/main/actor_actions.c", "Actor_stick_step", "real"),
                    # Actor_aim_pitch_from_input (m7-userpath30, C now): one of Actor_action_aim_target's callees in its own unit (wraps.c, FTE_41EF4)
                    ("src/main/actor_actions.c", "Actor_aim_pitch_from_input", "real"),
                    # Actor_aim_turn_step (m7-userpath31, FUNCTIONAL now) is one of Actor_action_aim_target's callees in its own unit (wraps.c, FTE_42094) and has its own test; its callee Actor_turn_accel
                    # (a stepping routine of the same unit) is replaced by a hook in that test (wraps.c, ft_hook_Actor_turn_accel)
                    ("src/main/actor_actions.c", "Actor_aim_turn_step", "real"), ("src/main/actor_actions.c", "Actor_turn_accel", "real"),
                    # Actor_turn_accel_from_input (m7-userpath27): observed and optionally skipped in Actor_action_held_turn's test
                    ("src/main/actor_actions.c", "Actor_turn_accel_from_input", "real"),
                    # Actor_manual_aim_requested (MATCHING) and Actor_turn_heading (MATCHING since m7-swfix21), callees of Actor_action_aim_target in its own unit (m7-userpath26; their hook is ft_hook_Actor_action_aim_target, wraps.c)
                    ("src/main/actor_actions.c", "Actor_manual_aim_requested", "real"), ("src/main/actor_actions.c", "Actor_turn_heading", "real"),
                    # the 3 x 3 split of the model-block renderers (Model_draw_entry_mode0's test observes its entry state in the test's two runs: wraps.c, ft_obs_pre_Model_split_quad)
                    ("src/main/world_draw.c", "Model_split_quad", "real"),
                    # the loader's chunk dispatcher Cd_state_read_chunks (src/pc/functest/Cd_state_read_chunks.c) records its four CD routines and Sound_stop_used_slots, all C in its own unit
                    # (ft_hook_ldr, wraps.c; Sound_stop_used_slots's other caller, Game_over_state, reaches the generic hook through the same double)
                    ("src/main/cd_loader.c", "Cd_pause_drive", "real"), ("src/main/cd_loader.c", "Cd_set_mode", "real"), ("src/main/cd_loader.c", "Cd_ring_read_start", "real"),
                    ("src/main/cd_loader.c", "Cd_request_finish", "real"), ("src/main/cd_loader.c", "Sound_stop_used_slots", "real"),
                    # Model_draw_block_mode1 (the model block), called by Scene_view_draw in its own unit (its test records the call: wraps.c, FTG_24E94)
                    ("src/main/world_draw.c", "Model_draw_block_mode1", "real"),
                    # Start_strip_digits_draw (the number drawer, FUNCTIONAL, with its own test), called by Start_status_strip_draw in its own unit (that test replaces it by a recording double: wraps.c, ft_hook_Start_strip_digits_draw)
                    ("src/main/start_menu.c", "Start_strip_digits_draw", "real"),
                    # Moji_start_slot_message (the text starter, FUNCTIONAL, test Moji_start_slot_message.c), called by Moji_draw_D6_text_request in its own unit (that test records the call: wraps.c, FTG_5382C) and by the SUPPORT
                    # overlay's step (support_Support_roll_talk_step.c, the same hook)
                    ("src/main/collide_moji_hud.c", "Moji_start_slot_message", "real"),
                    # Start_buster_bars_begin_blend, Start_choice_cycle, Start_load_bar_targets and Start_buster_bars_blend (MATCHING), called by Start_down_menu_step in its own unit (that test records the calls: wraps.c, FTG_60248, FTG_60EC0, FTG_61840, FTG_602A4)
                    ("src/main/start_menu.c", "Start_buster_bars_begin_blend", "real"),
                    ("src/main/start_menu.c", "Start_choice_cycle", "real"),
                    ("src/main/start_menu.c", "Start_load_bar_targets", "real"),
                    ("src/main/start_menu.c", "Start_buster_bars_blend", "real"),
                    # Island_map_draw (MATCHING) and Island_map_marker_draw (MATCHING), the SELECT menu's two draws, called by Island_map_step in its own unit (that test records the calls: wraps.c, FTG_627D8, FTG_62880)
                    ("src/main/island_map_debug.c", "Island_map_draw", "real"),
                    ("src/main/island_map_debug.c", "Island_map_marker_draw", "real"),
                    # the seven update and draw routines of the HUD records, called by Hud_step in its own unit (that test records the calls: wraps.c, FTG_5C868 .. FTG_5D0FC)
                    ("src/main/collide_moji_hud.c", "Hud_weapon_charge_dispatch", "real"), ("src/main/collide_moji_hud.c", "Hud_life_gauge_dispatch", "real"), ("src/main/collide_moji_hud.c", "Hud_draw_life_gauge", "real"),
                    ("src/main/collide_moji_hud.c", "Hud_draw_weapon_gauge", "real"), ("src/main/collide_moji_hud.c", "Hud_row_update", "real"), ("src/main/collide_moji_hud.c", "Hud_draw_object_bar", "real"),
                    ("src/main/collide_moji_hud.c", "Hud_draw_stage_health_bar", "real"),
    # mainretry5 fixture entries retained from lane4.
    ('src/main/world_draw.c', 'Map_window_draw', 'real'),
    ('src/main/world_draw.c', 'Map_draw_tiles', 'real'),
    ('src/main/world_draw.c', 'Map_draw_visible_models', 'real'),
    ('src/main/world_draw.c', 'Effect_draw_radial_mesh', 'real'),
    ('src/main/collide_moji_hud.c', 'Contact_move_target', 'real'),
    ('src/main/collide_moji_hud.c', 'Contact_test_object', 'real'),
    ("src/main/pool_bearing.c", "Pool_take_classE0_object", "real"),
    ("src/main/world_draw.c", "Model_draw_jointed_st17", "real"),
    ("src/main/world_draw.c", "Model_draw_jointed", "real"),
    ("src/main/cd_loader.c", "Cd_set_mix_volume", "real"),
    ("src/main/game.c", "Game_system_init", "real"),
    ("src/main/game.c", "Pads_update", "real"),
    ("src/main/game.c", "Debug_install_crash_handler", "real"),
    ("src/main/game.c", "Thread_slots_run", "real"),
    ("src/main/game.c", "Thread_open_slot", "real"),
    ("src/main/cd_loader.c", "Cd_flush_marked_image_pages", "real"),
    ("src/main/cd_loader.c", "Stage_image_upload", "real"),
    ("src/main/cd_loader.c", "Fade_draw_overlay", "real"),
    ("src/main/cd_loader.c", "Sound_frame_step", "real"),
    # Load_screen_spin_step's transform, called in its own unit: its test logs the call in order with the ten GetClut calls (src/pc/functest/Load_screen_spin_step.c)
    ("src/main/cd_loader.c", "Load_screen_transform_points", "real"),
    ("src/main/cd_loader.c", "Cd_supervise", "real"),
    ("src/main/world_draw.c", "Debug_draw_text", "real"),
    ("src/main/collide_moji_hud.c", "Moji_run_windows", "real"),
    ("src/main/memcard_save.c", "Screen_fx_step", "real")]
# a double that forwards to the production function when no test sets a hook (src/pc/functest/wraps.c, Stage_hed_find_node): the weakened symbol keeps its
# body, which the copy also exports under this name (objcopy --add-symbol at the start of the function's own section, -ffunction-sections)
FUNCTEST_REAL_ALIAS = {"Stage_hed_find_node": "ft_real_Stage_hed_find_node"}
# the callees pc_functest replaces by `ld --wrap` besides the three lists below (the rule of `linkfunctest` links them all; see the comment there for who uses which)
FUNCTEST_FIXED_WRAPS = ["Table_lookup_entry_support", "SsInit", "SsSetTableSize", "SsSetTickMode", "SsSetSerialAttr", "SpuSetEnv", "SsStart", "CdSyncCallback", "CdReadyCallback", "CdReset", "CdPosToInt", "Nearobj_pick_nearest", "VSync", "Shadow_draw_queue", "Effect_draw_queued_sprites", "pc_gte_cmd", "Game_format_play_time", "Player_step_input", "Actor_pools_update_distances", "Hud_step", "Contact_run_queue", "Player_records_update", "Camera_scene_step", "Nearobj_collide_pairs", "Stage_idx_drain_break_cells", "Map_step_stage_marker", "Scene_draw_step", "Backdrop_draw_layers", "Actor_draw_all", "Title_step_scene_objects", "Camera_aim_at_target", "Model_draw_jointed_pools", "Map_tile_in_stage_rect", "Math_aim_at_target_with_lead", "StgFx_spray", "Map_ground_height", "Map_probe_move_blocked", "Actor_probe_player_direction", "Stage_pickup_drop_row", "Sce_flag_test", "Backdrop_load_layers", "Map_cell_tile", "Stage_idx_swap_node", "Stage_spawn_entry_list",
                        "Scene_apply_environment", "Map_overlay_select_stage_row", "Scene_apply_area_lock_rows", "Actor_move_by_heading", "Sound_queue_command_at", "Pool_take_class60_actor", "Pool_take_class20_actor", "Offset_rotate_y",
                        # Shadow_queue_at_ground's height probe (shadow.c calls collide_moji_hud.c: cross-object; src/pc/functest/Shadow_queue_at_ground.c)
                        "Map_probe_floor",
                        # Moji_cmd_97_choice_select's test: Buster_sort_parts_by_stat4 (C since m7-userpath58) and Buster_sort_parts_by_stat1, Buster_sort_parts_by_stat2, Buster_sort_parts_by_stat3 (C since m7-userpath59), all in start_menu.c (cross-object), were asm stubs; the stand-ins print the stub's line (ft_hook_Buster_sort_parts_by_stat4 ..)
                        "Buster_sort_parts_by_stat4", "Buster_sort_parts_by_stat1", "Buster_sort_parts_by_stat2", "Buster_sort_parts_by_stat3",
                        # st05's Stg_init_support_choice_actor: the position rounding (src/pc/functest/st05_Stg_init_support_choice_actor.c; ft_hook_Position_add_rotated_offset)
                        "Position_add_rotated_offset",
                        # st00 Stg_anim_palette16_step's image copy (st00 calls cd_loader.c: cross-object; palette-copy hook; ft_hook_Memory_copy_blocks32)
                        "Memory_copy_blocks32",
                        # Full-angle pose builder used by st06_Stg_step_saved_path_return.
                        "Actor_pose_build_yxz",
                        # st05's St05_step_dash_to_point_face_player: the player probe (src/pc/functest/st05_St05_step_dash_to_point_face_player.c; ft_hook_Actor_probe_target_direction)
                        "Actor_probe_target_direction",
                        # st1a Stg_enemy_shot_fly_aimed's test: the actor record's hit probe (src/pc/functest/st1a_Stg_enemy_shot_fly_aimed.c; ft_hook_Contact_probe_actor)
                        "Contact_probe_actor",
                        # cone probe of st19 St19_step_aim_release_child
                        "Bearing_in_opposed_windows_vec",
                        # the turn and the pool free of st00's Stg_actor_charge_at_player (src/pc/functest/st00_Stg_actor_charge_at_player.c)
                        "Bearing_step_yaw", "Pool_defer_class20_free", "Pool_defer_classC0_free",
                        # the bearing turn of st13's Stg_start_hit_knockback (src/pc/functest/st13_Stg_start_hit_knockback.c; ft_hook_Bearing_turn_quadrant)
                        "Bearing_turn_quadrant",
                        # the five asm callees of Actor_action_aim_target (src/pc/functest/Actor_action_aim_target.c; one hook, ft_hook_Actor_action_aim_target; Actor_manual_aim_requested and Actor_turn_heading are C in its own unit: FUNCTEST_DOUBLES entries): two are asm in its own unit (the stubs are undefined there),
                        # Math_bearing_between_positions and Math_pitch_between_positions are in actor_math.c, Camera_set_aim_pitch in camera.c
                        "Camera_set_aim_pitch", "Math_bearing_between_positions", "Math_pitch_between_positions",
                        # Scene_view_draw itself (its own test calls it; the SUPPORT draw's test replaces it by a stand-in: src/pc/functest/support_Support_draw_frame.c)
                        "Scene_view_draw",
                        # the thirteen library calls of the sound mixer Sound_mixer_step (stubs of src/pc/psyq/libsnd.c and libcd.c: other objects; src/pc/functest/Sound_mixer_step.c, ft_hook_sndmix)
                        "SsSetMVol", "SsSetSerialVol", "CdMix", "SsSetMono", "SsSetStereo", "func_80070634", "func_80070694", "func_80070974", "SsSetReservedVoice",
                        "SsUtSetReverbType", "SsUtReverbOn", "SsUtSetReverbDepth", "SsSetRVol",
                        # the two slot calls of Sound_stop_used_slots (src/pc/functest/Sound_stop_used_slots.c, the same ft_hook_sndmix)
                        "func_80070114", "_SsSndPlay_8007013c",
                        # the five library calls of the loader's chunk dispatcher Cd_state_read_chunks (src/pc/functest/Cd_state_read_chunks.c, ft_hook_ldr)
                        "LoadImage", "SsVabClose", "SsVabOpenHeadSticky", "SsVabTransBodyPartly", "SsVabTransCompleted",
                        "Hud_row_take",
                        # the two camera calls of Camera_build_eye (camera.c, cross-object; src/pc/functest/Camera_build_eye.c, ft_hook_Camera_set_orbit_view / ft_hook_Camera_aim_scene_at_point)
                        "Camera_set_orbit_view", "Camera_aim_scene_at_point",
                        # the ten clut calls of Load_screen_spin_step (src/pc/psyq/libgpu.c: another object), logged in order with its transform; the wrap forwards (src/pc/functest/Load_screen_spin_step.c)
                        "GetClut",
                        # Model_block_draw.c models PS1 links for scratchpad packets only in its overlap rows.
                        "ps1_arena_off"]
# the callees of st05's Stg_step_title_continue that pc_functest reaches through the one generic hook of src/pc/functest/wraps.c (`ft_gen_hook`, FTG_ numbers in wraps.h): `ld --wrap`
# sends a call of each to __wrap_<name>, which calls the hook when a test sets it and else the production function (a cross-object call only: the callers are st05's object
# and no main object defines them next to a caller)
# The first three hand wrappers are gated on ft_st05_collision_wrap; the first also serves st1a's tone fixture.
FUNCTEST_GEN_WRAPS = ["Actor_reset_24_joint_scales", "Memory_range_zero", "Hud_rows_clear", "Stage_trigger_test", "Sound_request_mix_fade", "Scene_add_fade_step", "Contact_reflect_speed", "Actor_end_check", "Actor_work_clear", "Scene_reset_script_counters", "Camera_init_scene_motion", "Sound_queue_command", "Math_round_fixed_to_s16", "Scene_check_skip_request", "Player_clear_request", "Actor_has_weapon_action", "Camera_scene_reset", "Stage_enter_selected_area", "Hud_life_gauge_blink_hold", "SetDefDrawEnv", "SetDefDispEnv", "SetFarColor", "SetFogNear", "Pool_take_class40_actor", "Scene_spawn_preserving_slot", "pc_ps1_fn_as", "Scene_update_paired_slot_flags", "Scene_spawn_list", "Scene_clear_spawned_actor_tracking", "Scene_start_transition", "Map_cell_tile_attr",
                      "Cd_enqueue_2", "Stage_idx_save_choices", "Sound_key_off_voices_15_to_23", "Moji_start_stage_message", "Moji_work_stop_all", "Sce_flag_set", "Sce_flag_clear", "Scene_advance_script_record",
                      "psyq_rand", "Actor_anim_select_yaw_pose", "Actor_anim_select_no_yaw_pose", "Actor_anim_tick_b", "Actor_anim_step_pose", "Actor_pose_build_yaw", "Contact_move_actor", "Record_height_probe",
                      "Nearobj_append_single", "Nearobj_append_pair", "Chase_init", "Table_lookup_entry_stage",
                      # st1d Stg_actor_variant_init_alt's test (src/pc/functest/st1d_Stg_actor_variant_init_alt.c): the colour-table reset
                      "Actor_reset_13_joint_scales",
                      # st00 Stg_take_hit_stagger_or_defeat's test (src/pc/functest/st00_Stg_take_hit_stagger_or_defeat.c): the height probe
                      "Map_probe_record_ceiling",
                      # Game_over_state's test (src/pc/functest/Game_over_state.c)
                      "Screen_fx_clear_slots", "Cd_enqueue_6", "Cd_wait_idle", "Fade_start_task",
                      # st05 Stg_step_intro_player_walk's test (src/pc/functest/st05_Stg_step_intro_player_walk.c): the chunk request
                      # Load_screen_end_step's test (src/pc/functest/Load_screen_end_step.c)
                      "Thread_exit",
                      # Light_fixed_models's test (src/pc/functest/Light_fixed_models.c): the three GTE set-up calls
                      "SetBackColor", "SetLightMatrix", "SetColorMatrix",
                      # Support_draw_frame's test (src/pc/functest/support_Support_draw_frame.c): the draw record function Support_draw_models (C) calls
                      # Support_roll_change_weapon's test (src/pc/functest/support_Support_roll_change_weapon.c): the CD query and the two asm routines of the SUPPORT overlay it calls
                      "Cd_is_busy",
                      # Support_roll_enhance_weapon's test (src/pc/functest/support_Support_roll_enhance_weapon.c): two more asm routines of the overlay and four routines of main
                      "Moji_set_text_param", "Moji_stop_slot", "Game_zenny_add", "Player_refill_selected_weapon",
                      # Scene_door_phase2's test (src/pc/functest/Scene_door_phase2.c): the camera set-up Camera_reset_to_player (Actor_work_clear and Sce_flag_clear are above)
                      "Camera_reset_to_player",
                      # Support_roll_enhance_choice's test (src/pc/functest/support_Support_roll_enhance_choice.c): the price setter and the Zenny test of main (C), and Moji_stop_slot and the text starter from above
                      "Moji_set_price", "Game_zenny_cannot_pay",
                      # st05 Stg_turn_shoot_substate's test (src/pc/functest/st05_Stg_turn_shoot_substate.c): the pitch turn and the model-block routine of main (Bearing_step_yaw, Pool_take_class60_actor and Sound_queue_command_at have their own hooks)
                      "Bearing_step_pitch", "Chase_reset",
                      # st05 St05_actor_shadow_step's test (src/pc/functest/st05_func_8010A9EC.c): the effect starter of main (Stg_actor_shadow_take_hit, asm of the overlay, is a strong stand-in in wraps.c)
                      "Shadow_queue_actor",
                      # st1a Stg_actor_chaser_frame_update's and st13 Stg_actor_chaser_frame_update's tests (src/pc/functest/st1a_Stg_actor_chaser_frame_update.c, st13_Stg_actor_chaser_frame_update.c): main's block routine
                      "Chase_step_toward_player",
                      # st1a MainGate_setup_area_1_intro's test (src/pc/functest/st1a_MainGate_setup_area_1_intro.c, also st06_St06_setup_scene_spawn_two_actors.c for Scene_spawn_record): main's effect starters
                      "Stage_queue_sound_entry", "Scene_spawn_record", "Camera_step_scene_script", "Scene_step_script_record",
                      # Dbg_menu_step's and Mode_menu_step's tests (src/pc/functest/Dbg_menu_step.c, Mode_menu_step.c): the sound sync and the player-record copy (Debug_text_append runs for real)
                      "Stage_sync_player_sounds", "Actor_pad_masks_load",
                      # st12 Stg_intro_step's test (src/pc/functest/st12_Stg_intro_step.c, also st03 Stg_intro_step): the camera restore (its own hook, ft_hook_camera_end_restore)
                      "Camera_move_end_scene_restore", "Bearing_step_toward_angle", "Camera_is_blending", "Weapon_get_slot_range", "Nearobj_mask_clear", "Camera_get_shot_pitch",
                      # st08 St08_step_painter_talk_camera_on_kind_50's test (src/pc/functest/st08_St08_step_painter_talk_camera_on_kind_50.c): the scene-hold camera start (its own hook, ft_hook_camera_hold)
                      "Camera_move_start_scene_hold", "Camera_move_start",
                      # st05 St05_step_chase_mode's test (src/pc/functest/st05_St05_step_chase_mode.c): the block test of main both mode-table steps call
                      "Chase_step_toward_player_with_yaw",
                      # the second pick-up routine (Game_zenny_add is above), doubled for the Stage_effect_pickup_test fixture
                      "Player_change_life",
                      # Pool_free_below_entry_area's test (src/pc/functest/Pool_free_below_entry_area.c): the holders' reference clear and the five pool releases (ft_hook_pool; Pool_defer_class20_free has its own hook, above)
                      "Contact_clear_carry_links", "Pool_defer_class40_free", "Pool_defer_child_effect_free", "Pool_defer_class60_free", "Pool_release_small_effect", "Pool_defer_classE0_free",
                      # st1a: 80036A88 fade callback (ft_hook_fade), 8001D878 CD-ready (ft_hook_cd_ready, 80103CB8); tone is above
                      "Fog_set_far_color_and_near", "Cd_is_reading",
                      # st05 Stg_step_animation_block's test (src/pc/functest/st05_Stg_step_animation_block.c): the sound-effect starter and the effect-id lookup (ft_hook_anim; rand, Actor_anim_select_yaw_pose and Actor_anim_tick_b are above)
                      "Model_rows_copy_with_delta", "Math_pack_divmod_scaled",
                      # Support_draw_weapon_list's test (src/pc/functest/support_Support_draw_weapon_list.c): the line draw (C since m7-card-t9x: a FUNCTEST_OVL_DOUBLES entry, FTG_D), the model draw and the library's ScaleMatrix and RotMatrixY (wrappers written by hand in wraps.c: they return the matrix)
                      "Model_draw_placed", "ScaleMatrix", "RotMatrixY",
                      # RotMatrixZ uses the shared hook in wraps.c; st02's ground wrapper forwards while inactive.
                      "RotMatrixZ", "Shadow_queue_at_ground",
                      # Start_down_menu_step's test (src/pc/functest/Start_down_menu_step.c): the START-DOWN step's callees except the text starter, the four routines of its own unit (Start_buster_bars_begin_blend, Start_choice_cycle, Start_load_bar_targets, Start_buster_bars_blend: FUNCTEST_DOUBLES)
                      # and Sce_flag_test (FUNCTEST_FIXED_WRAPS, its own hook)
                      "Screen_fx_stop", "Cd_enqueue_7_file", "Screen_fx_start", "Moji_set_call_index",
                      # st00 Stg_interactive_object_state's test (src/pc/functest/st00_Stg_interactive_object_state.c): no asm routine of the overlay (func_80106974, Stg_interactive_object_available and Stg_interactive_object_facing_test are C since m7-userpath51/57: FUNCTEST_OVL_DOUBLES entries) and four routines of main
                      "Pool_apply_flags", "Moji_start_row_message", "Player_post_request", "Hit_queue_test",
                      # Stage_idx_damage's test (src/pc/functest/Stage_idx_damage.c): its two asm callees in its own unit (camera.c)
                      # Stage_idx_debris's test (src/pc/functest/Stage_idx_debris.c): the pool allocator and the angle functions (Camera_set_shake_from_distance is a FUNCTEST_DOUBLES entry); rand is above
                      "Pool_take_small_effect", "rcos", "rsin",
                      # Moji_cmd_E4_answer_swap's test (src/pc/functest/Moji_cmd_E4_answer_swap.c): the argument-less routine it calls after the list swap (the other callees are above)
                      "Buster_levels_rebuild",
                      # Camera_scene_step's test (src/pc/functest/Camera_scene_step.c): the camera's other step Camera_build_eye (scene_script.c; Camera_step_behind_player is C in its own unit since m7-lastasm1: a FUNCTEST_DOUBLES entry)
                      "Camera_build_eye",
                      # Stage_idx_apply_choices's test (src/pc/functest/Stage_idx_apply_choices.c): the stage 5 and 6 timers' set-up it calls first (stage_choice_setup.c, cross-object)
                      "Stage_choice_setup",
                      # st1d St1d_step_burst_then_fade's test (src/pc/functest/st1d_St1d_step_burst_then_fade.c): the HUD-row removal its state 1 calls (FAKEMATCH C in collide_moji_hud.c)
                      "Hud_row_remove_object",
                      # Start_weapon_charge_draw.c: sprite-table value (actorhelpers.h, cross-object);
                      # its digit drawer Start_pair_digits_draw is now a FUNCTEST_DOUBLES entry on master.
                      "Weapon_get_slot_max_charge",
                      # st08 Stg_update_bouncing_actor's test (src/pc/functest/st08_Stg_update_bouncing_actor.c): the stage record's collision step (main, cross-object); its other callees are above or FUNCTEST_OVL_DOUBLES
                      "Actor_anim_unpack_pose",
                      # (Moji_start_slot_message, the text starter, is a FUNCTEST_DOUBLES entry now: it is C in the unit of Moji_draw_D6_text_request (m7-userpath32) and of the SUPPORT test's callers)
                      # st0a Stg_launch_from_third_point's test (src/pc/functest/st0a_Stg_launch_from_third_point.c): the effect hand-over
                      "Stage_pickup_drop_first",
                      # st0a St0a_step_homing_object_fall's test (src/pc/functest/st0a_St0a_step_homing_object_fall.c): the list insert it ends in
                      "Hit_queue_target",
                      # st0b_Stg_waypoint_component_step.c: distance; st05_Stg_update_paired_actor.c: cone; st0b_Stg_update_multi_part_actor.c: bearing/sound;
                      # st08_Stg_update_score_scene.c: rank, message and scene calls; st05_Stg_hit_spin_step.c: sound.
                      "Math_horizontal_distance_squared", "Bearing_in_opposed_windows_svec", "Hud_life_gauge_blink_once", "Moji_set_timer_value", "Moji_set_number_value", "Sound_seq_slot_is_playing",
                      "Table_lookup_entry_alt", "Contact_carry_actor_pose",
                      "MulMatrix0",
                      "SquareRoot0",
                      "ratan2",
                      "RotMatrixX",
                      "Math_distance_3s16_rec",
                      "Fog_first_setup",
                      "Game_advance_pending_chapter",
                      "__real_Cd_control_b_retry",
                      "CdIntToPos",
                      "__main",
                      "DrawSync",
                      "ResetGraph",
                      "PutDispEnv",
                      "PutDrawEnv",
                      "DrawOTag",
                      "ClearOTagR",
                      "pc_hook_idle",
                      "__real_st14__St14_boss_enter_state_1",
                      "Hud_life_gauge_blink_clear"]
# the callees of Contact_test_object that its test replaces by recording doubles (src/pc/functest/Contact_test_object.c; own hooks in wraps.c, NULL in every other test): the asm helpers of
# collide_moji_hud.c except Contact_carry_position and Contact_push_out, which are C in Contact_test_object's own translation unit (since m7-card-t9n and m7-card-t9o: FUNCTEST_DOUBLES entries above; the others are cross-object references: the stubs are defined elsewhere), Math_rotate_point_about_pivot (stage_sounds.c) and the library's RotMatrixYXZ
FUNCTEST_HIT_WRAPS = ["MulMatrix2", "MulMatrix", "ApplyMatrix",
                      # st1a_Stg_draw_radial_bands.c: radial packet allocator.
                      "Effect_take_sprite_primitive",
                      # st1a_Stg_place_owner_orbit_sprite.c: anchor lookup; ApplyMatrixSV's hook has no user since
                      # st1a Stg_object_matrix_step matched (kept as a pass-through).
                      "ApplyMatrixSV", "Nearobj_lookup_id",
                      # Contact_test_object.c: hit and rotation; st05_Stg_hit_spin_step.c: rotation (RotMatrix).
                      "Math_rotate_point_about_pivot", "RotMatrixYXZ", "RotMatrix",
                      # st1a_Stg_homing_trail_step.c: hit and normalization, with production fallback when unset.
                      "Contact_probe_and_damage", "VectorNormalS", "OuterProduct0", "VectorNormal", "NormalColorCol", "TransposeMatrix", "ApplyMatrixLV"]
# the two asm helpers of Player_start_hit_effect (the effect record's allocation and the animation lookup), replaced by recording doubles in src/pc/functest/Player_start_hit_effect.c (own hooks in wraps.c,
# NULL in every other test): the two effect helpers are asm in another object than their caller's (undefined there) and Weapon_dispatch_normal and Weapon_dispatch_special (Actor_action_step's stand-ins) are in another unit than its caller, so `ld --wrap` reaches them
FUNCTEST_FX_WRAPS = ["Pool_take_child_effect_slot", "Weapon_dispatch_normal", "Weapon_dispatch_special"]
# (overlay id, [functions]): C functions of an overlay that another function of the SAME overlay calls (m7-card-t9zj: st05's Stg_actor_shadow_take_hit, a callee of St05_actor_shadow_step; the swarm converted st05's Stg_spawn_list_by_index, Stg_scene_slot_start,
# Stg_scene_slot_stop and Stg_scene_slots_reset, callees of func_80103B10, and Stg_bind_window_node_to_tile, a callee of St05_apply_chapter_lock_rows under func_801008F4; m7-card-t9i st03's Stg_setup_area_locks, a callee of
# Stg_entry_setup); `ld --wrap` cannot reach such a call (the symbol is defined, not undefined: ovl_link merges the overlay into one object). check_wrap_reach fails the configure
# when a wrapped overlay function is C and called inside its overlay. pc_functest links a functest-only
# compilation of the overlay (-fno-inline, ovl_link-prefixed like the real one) with each function weakened and kept reachable as `__real_<id>__<name>`;
# src/pc/functest/wraps.c holds the strong `<id>__<name>` (FTG_D) that calls the generic hook or the production function
# st05_Stg_route_check_entry.c: retain its next-cell recording double after the callee becomes C (st05, and since m7-lastasm3 st06 and st08 for the two copies).
# st05_Stg_update_paired_actor.c: paired actor helpers; st05_Stg_hit_spin_step.c: hit/spin helpers.
FUNCTEST_OVL_DOUBLES = [("st08", ["St08_trial_round_over", "St08_set_trial_message_value", "St08_insert_trial_time_rank", "Stg_spawn_trial_round_objects", "St08_place_player_at_saved_pose_b"]), ("st0b", ["Stg_lake_trigger_row_reached", "Stg_spawn_lake_encounter_actor", "St0b_enter_mode_5_when_health_bar_empty"]), ("st07", ["Stg_clear_entry_word", "Stg_step_optional_actor_animation", "Stg_step_actor_animation_b", "Stg_step_actor_animation", "Stg_step_scheduled_actor", "Stg_step_scheduled_actor_alt", "Stg_reset_byte_scripts", "Stg_step_byte_scripts"]), ("st02", ["Stg_fx7_spawn", "St02_request_stage_2_entry", "Stg_particle_emitter_spawn_warmed", "Stg_scene_init_script", "Stg_run_row_handler", "Stg_draw_color_overlay"]), ("st06", ["St06_actor_append_near_object_b", "St06_spawn_list_into_slots", "Stg_run_queued_obj_slot", "Stg_near_move_speed", "Stg_near_walk_anim", "Stg_near_stand_anim", "Stg_cell_select_next", "St06_setup_intro_scene_cues", "Stg_run_row_handler", "Stg_step_model_row_halfword_script_pair_2A_40",
                                    "St06_select_scene_script_by_flag_629",
                                    "Stg_run_row_handler_b",
                                    "Stg_init_script_pair_cursor",
                                    "Stg_integrate_clamped_velocity",
                                    "Stg_throwable_hit_bounce",
                                    "Stg_throwable_set_break_fx",
                                  "Stg_near_actor_step",
                                  "Stg_actor_shadow_step", "St06_step_state_object_and_draw", "Stg_update_flyer"]), ("st05", ["St05_test_flag_200_and_arm_object", "St05_spawn_tron_talk_point_and_paprika", "St05_spawn_uptown_kind_32_pair", "Stg_run_queued_obj_slot_a", "Stg_distance_3s16", "Stg_integrate_clamped_velocity", "Stg_throwable_hit_bounce", "Stg_throwable_set_break_fx", "Stg_cell_select_next", "Stg_player_in_front_box", "Stg_near_stand_anim", "Stg_spawn_list_by_index", "Stg_run_queued_obj_handlers", "Stg_run_queued_obj_slot_b", "Stg_scene_slot_start", "Stg_scene_slot_stop", "Stg_scene_slots_reset", "Stg_bind_window_node_to_tile", "Stg_actor_shadow_take_hit", "St05_update_mode_object", "St05_update_support_choice_actor", "St05_spawn_kind3_fx_at_four_points", "St05_step_actor_response_transition", "Stg_route_point_event", "Stg_route_actor_hit_on_contact", "Stg_hoverer_chase_step_zero", "Stg_dispatch_f0B_handler", "St05_dispatch_f0C_handler_b", "St05_spawn_timed_offset_effect", "St05_paired_actor_take_hit", "St05_swap_route_descriptors", "St05_select_actor_exit_direction", "St05_select_adjacent_route_exit",
                                  "St05_step_halfword_table_pair",
                                  "St05_init_halfword_table_pair",
                                  "St05_spawn_eight_effects",
                                  "St05_spawn_eight_effects_above",
                                  "Stg_near_actor_step",
                                  "St05_set_trial_player_start_pose",
                                  "St05_spawn_kind_1F_rows", "St05_offset_actor_frame_update_b", "St05_offset_actor_frame_update", "St05_hopper_b_shadow_step", "St05_actor_shadow_step", "St05_end_message_step", "St05_set_message_value_by_count", "St05_test_gate_crossed", "St05_insert_trial_time", "Stg_near_move_speed", "Stg_near_walk_anim"]), ("st03", ["St03_init_dialog_actor_on_floor", "St03_forest_script_actor_run", "St03_slow_walk_actor_frame_update", "St03_fast_walk_actor_frame_update", "St03_fixed_point_walk_actor_frame_update", "Stg_setup_area_locks", "Stg_spawn_list_by_index", "Stg_run_queued_obj_handlers", "Stg_run_queued_obj_slot", "Stg_route_point_event", "Stg_route_actor_hit_on_contact", "Stg_hoverer_chase_step_zero",
                                  "Stg_near_actor_step", "Stg_near_move_speed", "Stg_near_walk_anim", "Stg_near_stand_anim"]), ("st00", ["St00_test_record_in_entry_box", "Stg_child_take_hit", "Stg_integrate_clamped_velocity", "Stg_throwable_hit_bounce", "Stg_throwable_set_break_fx", "Stg_turn_offset_by_heading", "Stg_interactive_object_setup", "Stg_interactive_object_available", "Stg_interactive_object_facing_test"]),
                        # st09_Stg_actor_hit_hop_launch.c: transition handlers.
                        ("st09", ["Stg_child_take_hit", "Stg_interactive_object_available", "Stg_turn_offset_by_heading", "Stg_actor_hop_wall_stop", "Stg_actor_airborne_move",
                                  "Stg_leaper_pick_action",
                                  "Stg_actor_variant_step",
                                  "Stg_interactive_object_setup",
                                  "Stg_interactive_object_facing_test",
                                  "Stg_take_hit_stun_threshold",
                                  "Stg_ground_check_flags",
                                  "Stg_actor_queue_near_record",
                                  "Stg_enemy_hit_step",
                                  "St09_three_mode_actor_run",
                                  "Stg_integrate_clamped_velocity",
                                  "Stg_throwable_hit_bounce",
                                  "Stg_throwable_set_break_fx", "Stg_take_hit_mark_children"]),
                        # st13_Stg_actor_chaser_frame_update.c: actor handlers.
                        ("st13", ["Stg_actor_ground_follow", "Stg_actor_return_to_chase", "Stg_turn_offset_by_heading", "Stg_take_hit_knock_back", "Stg_actor_chaser_check_wall_and_ground", "Stg_actor_queue_hit_test", "Stg_integrate_clamped_velocity", "Stg_throwable_set_break_fx", "Stg_throwable_hit_bounce", "Stg_leaper_pick_action", "Stg_interactive_object_setup", "Stg_interactive_object_facing_test", "Stg_interactive_object_available", "Stg_enemy_hit_step", "Stg_near_move_speed", "Stg_near_stand_anim", "Stg_near_walk_anim", "Stg_actor_variant_step", "Stg_scene_flag_wait_and_shrink",
                                  "Stg_actor_set_anim_keep_frame",
                                  "Stg_actor_enter_phase2_clip_01",
                                  "Stg_actor_start_spark_attack",
                                  "Stg_actor_start_charge",
                                  "Stg_near_actor_step"]),
                        # the 424 B family of st03 (walker424.h; src/pc/functest/st12_Stg_route_turn_advance.c, st1b_Stg_route_turn_advance.c, st19_Stg_route_turn_advance.c): the snap and step callees of the walker's heading step
                        ("st15", ["St15_set_stage15_entry_request", "Stg_clear_entry_word"]),
                        # st16_Stg_init_flight_model_A.c: the tail callees of the 116 B pair; st16_Stg_step_vertex_A_actor.c, st16_Stg_step_vertex_B_actor.c: the
                        # phase dispatchers and script callees of the two vertex steppers.
                        ("st16", ["Stg_select_flight_model_A_clip", "Stg_select_flight_model_B_clip", "Stg_dispatch_vertex_A_phase", "Stg_start_first_script_cursor", "Stg_start_second_script_cursor",
                                  "Stg_step_model_row_script_pair_33_37_a", "Stg_dispatch_vertex_B_phase", "Stg_start_first_script_cursor_b", "Stg_start_second_script_cursor_b", "Stg_start_first_script_cursor_c",
                                  "Stg_start_second_script_cursor_c", "Stg_step_model_row_script_pair_33_37_b", "Stg_clear_entry_word"]),
                        # Ending_init_entry_mode_actor's next-step callee (C, same overlay)
                        ("st1e", ["Ending_refresh_model_and_step_actor"]),
                        ("st0f", ["St0f_init_turn_sequence_actor", "Stg_talk_npc_wait_select", "Stg_select_city_hall_turn_dialogue",
                                  "Stg_near_actor_step", "Stg_entry_finish_tracking_and_flags"]),
                        ("shl_02", ["Stg_shot_fx_spawn", "Stg_near_obj_register"]),
                        ("shl_03", ["Shl03_spawn_impact", "Shl_spawn_trail_effect", "Shl03_register_collision"]),
                        ("shl_05", ["Shl05_update_distance_value", "Shl05_resolve_shot_contact"]),
                        ("shl_06", ["Shl06_spawn_impact", "Shl06_register_collision", "Shl06_copy_shot", "Shl06_launch_shot"]),
                        ("shl_04", ["Shl04_follow_contact_nop", "Shl04_update_follow_matrix", "Shl04_register_follow_collision"]),
                        ("shl_0b", ["Shl_update_effect_contact", "Shl_spawn_ending_effect"]),
                        ("shl_0d", ["Shl_test_player_effect_end", "Shl_probe_beam_path", "Shl_test_beam_contact", "Shl_update_beam_transform", "Shl_append_beam_segments"]),
                        ("st12", ["Stg_route_point_event", "Stg_route_actor_hit_on_contact",
                                  "Stg_near_actor_step"]),
                        # st03_Stg_near_mode2_pick.c (st06, st0c, st1a, st1b copies): each copy's speed/walk/idle helpers, recorded in call order (st06/st0c/st1a/st1b tuples).
                        ("st1b", ["Stg_entry_finish_tracking_and_flags", "Stg_near_move_speed", "Stg_near_walk_anim", "Stg_near_stand_anim", "Stg_route_point_event", "Stg_route_actor_hit_on_contact",
                                  "Flutter_begin_target_actor_talk", "Stg_near_actor_step"]),
                        # st19 St19_setup_stage_entry and St19_step_phase_02_stage_request (src/pc/functest/st19_St19_setup_stage_entry.c, st19_St19_step_phase_02_stage_request.c): the spawn routine and the sound-slot setter, C in their own translation unit
                        # st03_Stg_near_mode2_pick.c (st19 copy Stg_near_mode2_pick): its helpers Stg_near_stand_anim, Stg_near_walk_anim, Stg_near_move_speed.
                        ("st19", ["Stg_entry_finish_tracking_and_flags", "Stg_init_script_pair_cursor", "Stg_route_point_event", "Stg_route_actor_hit_on_contact", "Stg_select_halfword_script_pair", "Stg_select_script_pair", "Stg_script_pair_advance_player", "St19_load_stage_request", "Stg_step_model_row_halfword_script_pair_rows_10_12", "Stg_step_model_row_halfword_script_pair_2A_40",
                                    "Stg_near_actor_step", "St19_update_proximity_actor", "Stg_start_first_script_cursor", "Stg_start_second_script_cursor", "St19_dispatch_group_09_phase", "Stg_step_model_row_script_pair_rows_10_12", "Stg_start_first_script_cursor_b", "Stg_start_second_script_cursor_b", "St19_dispatch_group_0B_phase", "Stg_step_model_row_script_pair_2A_40",
                                  "Stg_near_stand_anim", "Stg_near_walk_anim", "Stg_near_move_speed"]),
                        # st1a_Stg_intro_effect_step.c: intro bursts; st1a_Stg_homing_trail_step.c: homing tail;
                        # st1a_Stg_actor_chaser_frame_update.c: actor steps; st1a_actor_init.c and st1a_St1a_init_actor_owner_states.c: entry;
                        # st1a_St1a_init_carrier_attachment.c: attachment; st1a_MainGate_arena_cue_07_draw_red_fan.c: fade;
                        # st1a_MainGate_step_camera_entry.c: camera; st1a_Stg_cutscene_player_track_step.c: track;
                        # st1a_Stg_init_scaled_motion.c and st1a_Stg_step_scaled_motion.c: scaled motion.
                        ("st1a", ["Stg_interactive_object_available", "Stg_actor_hop_wall_stop", "Stg_actor_airborne_move", "Stg_near_move_speed", "Stg_near_walk_anim", "Stg_near_stand_anim", "Stg_turn_offset_by_heading", "MainGate_step_player_script_cursors", "Stg_foe_step_combat_actor", "Stg_take_hit_knock_back", "Stg_actor_queue_hit_test", "Stg_actor_chaser_check_wall_and_ground", "Stg_hoverer_chase_step_zero", "St1a_init_record_eighth_scale", "MainGate_step_kind_13_scene_indexed_mode", "St1a_start_script_track_0_b", "St1a_start_script_track_1_b", "MainGate_set_matrix_from_velocity", "MainGate_spawn_arena_effect", "MainGate_draw_red_fan", "MainGate_set_stage1A_entry_request_at", "Stg_sequence_pair_select_second_9714", "Stg_sequence_pair_select_first_9714", "Stg_sequence_pair_step_player_b", "Stg_sequence_pair_select_first", "Stg_sequence_pair_select_second", "MainGate_set_stage17_entry_request", "MainGate_queue_scaled_motion_near_object", "MainGate_queue_homing_trail_near_object", "MainGate_spawn_warmed_particle_emitter", "MainGate_spawn_spinning_particle", "MainGate_draw_screen_fade", "Stg_interactive_object_setup", "Stg_interactive_object_facing_test", "Stg_enemy_hit_step", "Stg_take_hit_stun_threshold", "Stg_ground_check_flags", "Stg_actor_queue_near_record",
                                    "St1a_step_model_row_script_pair_rows_0D_0F",
                                    "Stg_start_first_script_cursor_c",
                                    "Stg_start_second_script_cursor_c",
                                    "Stg_start_first_script_cursor_d",
                                    "Stg_start_second_script_cursor_d",
                                    "Stg_start_first_script_cursor_e",
                                    "Stg_start_second_script_cursor_e",
                                    "Stg_start_first_script_cursor_b",
                                    "Stg_start_second_script_cursor_b",
                                    "Stg_step_model_row_script_pair_7E",
                                    "Stg_actor_start_spark_attack",
                                    "Stg_actor_return_to_chase",
                                    "Stg_actor_start_charge",
                                    "Stg_actor_enter_phase2_clip_01",
                                    "Stg_actor_set_anim_keep_frame",
                                    "Stg_step_model_row_script_pair_3F",
                                    "MainGate_init_timed_actor",
                                    "Stg_step_model_row_script_pair_rows_10_12",
                                    "Stg_step_model_row_script_pair_2A_40",
                                    "Stg_near_actor_step",
                                    "Stg_start_first_script_cursor",
                                    "Stg_start_second_script_cursor",
                                    "MainGate_dispatch_actor_track_cue",
                                    "MainGate_start_cursor_script",
                                    "Stg_start_first_script_cursor_f",
                                    "Stg_start_second_script_cursor_f",
                        ]),
                        # the 772 B family of st03 (src/pc/functest/st03_Stg_hoverer_chase_player.c): the moved-check callee of each copy
                        ("st0e", ["Stg_step_model_row_sequence_pair", "Stg_turn_offset_by_heading", "Stg_leaper_pick_action", "St0e_test_pos_in_zone_box", "Stg_hoverer_chase_step_zero", "St0e_step_cardon_scene_actor", "St0e_apply_child_hit_damage", "St0e_update_move_contact_flags", "St0e_add_actor_near_entry", "Stg_actor_variant_step", "Stg_init_script_pair_cursor", "Stg_scene_flag_wait_and_shrink", "Stg_interactive_object_setup", "Stg_interactive_object_facing_test", "Stg_interactive_object_available"]),
                        # the 372 B family (src/pc/functest/st0d_Stg_aim_state_start.c): the table loader and the row-table maker it calls, in its own overlay (st0d and st0b)
                        ("st0d", ["Stg_configure_boat_shop_tile", "St0d_set_stage_entry_request", "St0d_load_boat_shop_stage_request", "Stg_aim_load_path_step", "Stg_rowtab_create",
                                  "Stg_start_first_script_cursor",
                                  "Stg_start_second_script_cursor",
                                  "Stg_start_first_script_cursor_b",
                                  "Stg_start_second_script_cursor_b",
                                  "Stg_step_model_row_script_pair_7E",
                                  "Stg_step_model_row_script_pair_3F",
                                  "Stg_step_scene_animation",
                                  "St0d_step_model_row_script_7E",
                                  "Stg_start_first_script_cursor_c",
                                  "Stg_near_actor_step", "Stg_entry_finish_tracking_and_flags"]),
                        # st0b_Stg_waypoint_component_step.c: waypoint steps; st0b_Stg_update_multi_part_actor.c: component steps; st0b_Stg_init_lake_multipart_actor.c: its component-step callee Stg_update_multi_part_actor.
                        ("st0b", ["Stg_integrate_clamped_velocity", "Stg_throwable_hit_bounce", "Stg_throwable_set_break_fx", "Stg_aim_load_path_step", "Stg_rowtab_create", "St0b_spawn_burst_near_player", "Stg_spawn_lake_actor_forward_burst", "St0b_apply_multi_part_damage", "Stg_emit_lake_actor_effect", "St0b_spawn_kind_12_actor", "St0b_spawn_kind_C_actor",
                                    "Stg_init_script_pair_cursor_c",
                                    "Stg_init_script_pair_cursor",
                                    "Stg_init_script_pair_cursor_d",
                                    "Stg_init_script_pair_cursor_b",
                                    "Stg_step_model_row_halfword_script_pair_rows_10_12",
                                    "Stg_step_model_row_halfword_script_pair_rows_10_12_b",
                                    "Stg_step_model_row_halfword_script_pair_2A_40_a",
                                    "Stg_step_model_row_halfword_script_pair_2A_40_b",
                                    "St0b_step_lake_multipart_companion",
                                    "St0b_set_actor_or_parts_tint",
                                    "Stg_update_multi_part_actor",
                                    # st03_Stg_near_mode2_pick.c: func_80107F78's speed/walk/idle helpers, recorded in call order
                                    "Stg_near_move_speed", "Stg_near_walk_anim", "Stg_near_stand_anim"]),
                        ("st14", ["Stg_integrate_clamped_velocity", "Stg_throwable_hit_bounce", "Stg_throwable_set_break_fx", "Stg_turn_offset_by_heading", "Stg_hoverer_chase_step_zero", "Stg_step_model_row_sequence_pair", "St14_boss_enter_state_1", "St14_queue_near_object_joint", "Stg_init_script_pair_cursor", "Stg_actor_variant_step", "Stg_scene_flag_wait_and_shrink", "Stg_interactive_object_setup", "Stg_interactive_object_facing_test", "Stg_interactive_object_available", "Stg_take_hit_stun_threshold", "Stg_ground_check_flags", "Stg_actor_queue_near_record",
                                  "St14_boss_test_hit_and_enter_state_4_or_5",
                                  "St14_boss_enter_state_6",
                                  "St14_boss_enter_turn_cue_state",
                                  "St14_boss_enter_charge_state",
                                  "St14_boss_apply_hits",
                                  "St14_boss_update_near_slots",
                                  "St14_boss_update_contact_flags",
                                  "Stg_apply_scene_area_locks"]),
                        # st1d Stg_interactive_object_talk's test (src/pc/functest/st1d_Stg_interactive_object_talk.c): the init routine its state 0 calls and the answer routine its state 1 calls, in its own overlay
                        ("st1d", ["Stg_turn_offset_by_heading", "Stg_interactive_object_setup", "Stg_interactive_object_facing_test", "Stg_actor_variant_step_alt", "Stg_actor_variant_step", "Stg_interactive_object_available", "Stg_clear_entry_word"]),
                        # st08_Stg_update_bouncing_actor.c: move step; st08_Stg_update_score_scene.c: score-scene helpers (same overlay).
                        ("st08", ["St08_setup_area_locks", "Stg_cell_select_next", "Stg_fx_matrix_build", "St08_add_struck_object_near_entry", "St08_add_actor_near_entry_raised", "Stg_route_point_event", "Stg_route_actor_hit_on_contact", "St08_insert_score_rank", "St08_set_uptown_entry_request", "Stg_step_score_round", "Stg_spawn_score_scene_objects", "St08_set_message_value_by_count",
                                  "Stg_near_actor_step", "Stg_near_move_speed", "Stg_near_walk_anim", "Stg_near_stand_anim"]),
                        ("st04", ["St04_step_scene_mark_walker",
                                  "Stg_watcher_frame_update",
                                  "Stg_near_actor_step", "Stg_near_move_speed", "Stg_near_walk_anim", "Stg_near_stand_anim"]),
                        ("st0a", ["Stg_integrate_clamped_velocity", "Stg_throwable_hit_bounce", "Stg_throwable_set_break_fx", "St0a_setup_area_locks", "Stg_turning_actor_check_attack", "St0a_servbot_run",
                                  "St0a_reset_timer_from_table", "St0a_init_scripted_actor_timer_rows",
                                  "Stg_near_actor_step",
                                  "Stg_actor_shadow_step"]),
                        ("st0c", ["Stg_near_move_speed", "Stg_near_walk_anim", "Stg_near_stand_anim", "Stg_run_row_handler", "Stg_cue_player_run", "Stg_turning_actor_check_attack", "Stg_route_point_event", "Stg_route_actor_hit_on_contact", "Stg_actor_shadow_take_hit", "Stg_entry_finish_tracking_and_flags",
                                  "Stg_actor_shadow_step",
                                  "Stg_near_actor_step"]), ("st10", ["Stg_turning_actor_check_attack", "Stg_actor_shadow_take_hit",
                                  "Stg_actor_shadow_step",
                                  "Stg_watcher_frame_update"]), ("st11", ["Stg_entry_finish_tracking_and_flags", "Stg_turning_actor_check_attack", "Stg_actor_shadow_take_hit", "Stg_near_move_speed", "Stg_near_stand_anim", "Stg_near_walk_anim", "Stg_shot_fx_spawn", "Stg_near_obj_register",
                                  "Stg_actor_shadow_step",
                                  "Stg_near_actor_step"]),
                        ("st17", ["St17_choose_effect_cycle_flags", "St17_spawn_kind_07_at_selected_point", "St17_spawn_kind_07_effect_in_row_slot", "Stg_start_first_script_cursor_f", "Stg_start_second_script_cursor_f", "Stg_step_model_row_script_pair_2A_40_b",
                                  "St17_text_pair_select_first_c", "St17_text_pair_select_second_c", "St17_group_0B_step_text_cursors",
                                  "Stg_start_first_script_cursor", "Stg_start_second_script_cursor", "Stg_step_model_row_script_pair_33_37_a",
                                  "St17_set_point_brightness", "Stg_row_table_alloc",
                                  "St17_step_actor_script_pair", "Stg_step_model_row_halfword_script_pair_2A_40", "St17_alloc_kind_effect", "St17_spawn_flyby_fx_set_18",
                                  "Stg_init_script_pair_cursor",
                                  "Stg_start_first_script_cursor_e",
                                  "Stg_start_second_script_cursor_e",
                                  "Stg_step_model_row_script_pair_2A_40_a",
                                  "St17_text_pair_select_first_b",
                                  "St17_text_pair_select_second_b",
                                  "St17_group_09_step_text_cursors",
                                  "Stg_start_first_script_cursor_c",
                                  "Stg_start_second_script_cursor_c",
                                  "Stg_step_model_row_script_pair_rows_10_12_a",
                                  "Stg_start_first_script_cursor_d",
                                  "Stg_start_second_script_cursor_d",
                                  "Stg_step_model_row_script_pair_rows_10_12_b",
                                  "Stg_start_first_script_cursor_b",
                                  "Stg_start_second_script_cursor_b",
                                  "Stg_step_model_row_script_pair_33_37_b",
                                  "St17_text_pair_select_first",
                                  "St17_text_pair_select_second",
                                  "St17_group_06_step_text_cursors",
                                  "Stg_select_halfword_script_pair",
                                  "St17_step_cursor_effect_group", "St17_finish_entry_setup_idle"]),
                        # the controller's next step each Stg_entry_setup copy ends with (src/pc/functest/st0a_Stg_entry_setup.c); the
                        # tails of st0d, st0f, st14, st15, st16, st17 and st1d are in their overlays' tuples above
                        ("st1c", ["Stg_clear_entry_word"]), ("st18", ["Stg_clear_entry_word"]), ("st1e", ["Stg_clear_entry_word"]),
                        # the SUPPORT screen's draw and its camera interpolation, called by the step functions in their own overlay (Support_roll_talk_step's test: src/pc/functest/support_Support_roll_talk_step.c)
                        ("support", ["Support_roll_change_weapon", "Support_roll_enhance_weapon", "Support_roll_item_ok", "Support_develop_items", "Support_roll_car_leave", "Support_draw_frame", "Support_interpolate_view", "Support_roll_menu_talk", "Support_roll_weapons_menu", "Support_roll_item_menu", "Support_roll_car_menu", "Support_data_save_step", "Support_weapon_list_frame", "Support_weapon_list_frame_2", "Support_build_weapon_list", "Support_draw_weapon_gauge", "Support_roll_change_weapon_cursor", "Support_roll_enhance_weapon_cursor", "Support_roll_enhance_choice"]),
                        ("shl_0a", ["Shl_spawn_shell_burst",
                                    "Shl_update_shell_contact"]),
                        ("st1c", ["Stg_near_actor_step"]),
                        # st05 St05_step_phase_object_modes's test (src/pc/functest/st05_St05_step_phase_object_modes.c): its five same-file helpers (ft_hook_st05_phase_obj in wraps.c);
                        # St05_is_outside_walk_bounds, the same-file callee of St05_tick_timer_and_test_walk_bounds, for that function's test (st05_St05_tick_timer_and_test_walk_bounds.c)
                        ("st05", ["St05_apply_hit_damage", "St05_tick_timer_and_test_walk_bounds", "St05_step_turn_angle_ramp", "St05_turn_tilt_or_sway", "St05_ease_height_to_selected_level", "St05_is_outside_walk_bounds"]),
                        # Stg_slot_emitter_spiral_step's test (src/pc/functest/stg_slot_emitter_spiral_step.c): the same-overlay draw of st0b and st0d (FTG_D in wraps.c)
                        ("st0b", ["Stg_draw_slot_pair_spiral"]), ("st0d", ["Stg_draw_slot_pair_spiral"]),
                        # St05_step_attack_actor_shadow's test (src/pc/functest/st05_St05_step_attack_actor_shadow.c): its same-overlay effect (FTG_DR in wraps.c)
                        ("st05", ["St05_append_attack_near_objects"])]
# warnings: sensible for decompiled code (its leftovers are not errors), but the two cast warnings that mean
# "an address stored in an int" stay errors, as in make pc-check
GAME_WARN = ["-Wall", "-Wno-unused-variable", "-Wno-unused-but-set-variable", "-Wno-unused-function",
             "-Werror=int-to-pointer-cast", "-Werror=pointer-to-int-cast"]
OWN_WARN = ["-Wall", "-Wextra", "-Werror"]
LINK_FLAGS = ["-m64", "-no-pie"]
# the sanitizer tree (`--sanitize`, build/pc-san): ASan + UBSan on every PC-built object and in every link. UBSan failures abort
# (no recover), so a finding fails the run; the frame pointer keeps the traces readable.
SAN_CHECKS = "address,undefined"
SAN_LINK_FLAGS = [f"-fsanitize={SAN_CHECKS}", "-fno-sanitize-recover=undefined"]
# the compiler's fortified libc calls (Ubuntu's default _FORTIFY_SOURCE) would answer an overrun before ASan's interceptors see it
SAN_FLAGS = SAN_LINK_FLAGS + ["-fno-omit-frame-pointer", "-U_FORTIFY_SOURCE"]
SAN_BUILD_DIR = "build/pc-san"
# the call-map tree (`--callmap`, build/pc-callmap; m7-callmap1): main's game objects get gcc's function-entry hooks, pc_game links the hooks
# (src/pc/callmap/, in no other tree's source lists). No inlining, no sibling calls and no identical-code folding, so that every C function of
# main is entered by a call of its own symbol from its real caller (the hook's call site). Never in the normal or the sanitizer tree.
CALLMAP_BUILD_DIR = "build/pc-callmap"
CALLMAP_DIR = "src/pc/callmap/"
CALLMAP_FLAGS = ["-finstrument-functions", "-fno-inline", "-fno-optimize-sibling-calls", "-fno-ipa-icf"]
SAN_SDL_DIR = "build/pc/sdl3"      # SDL3 is not instrumented and not rebuilt: the san tree links the normal tree's install


def game_cflags(unit_flags, pc_flags=PC_FLAGS):
    """The gcc flags a game source of the PC build compiles with, before -c: PC_FLAGS (or the sanitizer build's), GAME_WARN, then the
    unit's own preprocessor flags (`unit_flags`, pc_check.gcc_flags form). The one construction: generate() and game_cpp_command()."""
    return pc_flags + GAME_WARN + unit_flags


def game_cpp_command(cpp_flags):
    """The PC build's gcc command (no -c, -o or input) for a game unit whose compilers.yaml cpp flags are `cpp_flags`: tools/fakematch.py's
    PC preprocessor view, so a branch the build selects through its flags (-O2's __OPTIMIZE__, -funsigned-char's __CHAR_UNSIGNED__,
    -std=gnu17's __STDC_VERSION__, VERSION_PC, NON_MATCHING) is the branch the proof sees (m7-checkhard2 r1 P5)."""
    return ["gcc", *game_cflags(pc_check.host_cpp_flags(cpp_flags))]


class SetupError(Exception):
    """Environment or usage error (exit status 2)."""


def check_pc_submodules(root, callmap):
    # Farm source snapshots omit .git and are checked against the pins when packed.
    if not (root / ".git").exists():
        return
    required = {"tools/libchdr": "CMakeLists.txt"}
    if not callmap and (root / "src/pc/launcher/launcher.cpp").is_file():
        required["tools/imgui"] = "imgui.cpp"
    fix = "git submodule update --init --recursive --checkout --"
    if os.environ.get("MML_PORTABLE_CODE"):
        # A portable code job (tools/mjs/portable_code_entry.py) re-creates each pinned submodule from its archive as a new commit
        # of the pinned tree and stops unless that tree id equals the pin: verified, but not registered, so `git submodule
        # status` cannot read it (MJS 261213-061457-c266fe). The files must still be there.
        missing = [path for path, source in required.items() if not (root / path / source).is_file()]
        if missing:
            raise SetupError(f"{' '.join(missing)} missing in the portable code job's checkout")
        return
    try:
        status = subprocess.run(["git", "submodule", "status", "--", *required], cwd=root,
                                capture_output=True, text=True, check=True)
    except (OSError, subprocess.CalledProcessError) as exc:
        raise SetupError(f"cannot read PC submodule pins: run `{fix} {' '.join(required)}`") from exc
    current = {line[1:].split()[1] for line in status.stdout.splitlines() if line.startswith(" ")}
    stale = [path for path, source in required.items()
             if path not in current or not (root / path / source).is_file()]
    if stale:
        paths = " ".join(stale)
        raise SetupError(f"{paths} missing or at the wrong commit: run `{fix} {paths}`")


_C_LEXEME = re.compile(r"""/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*'""", re.S)


def _strip_comments(text):
    """`text` without C comments (block and line) and with the contents of string and character literals blanked (the quotes stay, so the token boundaries do), newlines kept so
    that line numbers stay. One pass over the lexemes, so a quote inside a comment and a comment marker inside a string both stay inert."""
    def mask(m):
        t = m.group(0)
        if t.startswith("/*"):
            return "\n" * t.count("\n")
        if t.startswith("//"):
            return ""
        return t[0] + " " * (len(t) - 2) + t[-1] if len(t) >= 2 and t[-1] == t[0] else t
    return _C_LEXEME.sub(mask, text)


_NOT_A_TYPE = {"return", "else", "do", "case", "goto", "sizeof", "typedef", "if", "while", "for", "switch"}


def _is_call(text, m):
    """True when the match `m` (`name(`) in comment-free `text` is a call, False for a prototype or a definition. Token based, not line based: the text before the name back to
    the previous `;`, `{`, `}` or preprocessor line is a declaration's type (words and `*` only, no `return`/`else`/...) and the closing `)` is followed by `;` or `{`; anything
    else (`return f();`, `x = f();`, `if (c) f();`, `int g(void) { return f(); }` on one line, a bare `f();`) is a call."""
    start = max(text.rfind(c, 0, m.start()) for c in ";{}") + 1
    pp = [q for q in re.finditer(r"^[ \t]*#[^\n]*", text[:m.start()], re.M) if q.end() > start]
    if pp:
        start = pp[-1].end()
    prefix = text[start:m.start()]
    depth, i = 1, m.end()
    while i < len(text) and depth:
        depth += {"(": 1, ")": -1}.get(text[i], 0)
        i += 1
    after = text[i:].lstrip()[:1]
    words = re.findall(r"\w+", prefix)
    if re.fullmatch(r"[\w\s\*]+", prefix) and words and not _NOT_A_TYPE & set(words) and after in (";", "{"):
        return False
    return True


def check_wrap_reach(root, game, wraps=None, doubles=None):
    """`ld --wrap=<sym>` redirects only an UNDEFINED reference. A wrapped function that is C (a definition in the sources) and has a caller in the same place resolves the
    call there and the wrapper never runs: the production function executes on the test's data (make pc-test aborts in ps1_to_host, or the call log differs). "The same
    place" is the whole overlay for `<id>__<name>` (ovl_link merges the overlay's objects into one before the test link, and the wrappers of the overlay's own callees are for
    its own functions' calls): any call inside the overlay of a wrapped C function is an error. For a main function it is the translation unit (libgame.a keeps its objects
    apart): a main wrap is an error when the function is C and EVERY caller is in its own unit, because then the wrap reaches nothing; a main function that also has callers
    elsewhere stays wrapped for them (several tests, other callers) and its same-unit calls run for real, which the test of a function of that unit must account for
    (FUNCTEST_DOUBLES). Returns a list of messages, one per wrapped symbol with the problem (empty: all reachable). `doubles`: the symbols FUNCTEST_DOUBLES and
    FUNCTEST_OVL_DOUBLES already handle (weakened, not wrapped)."""
    wraps = (FUNCTEST_FIXED_WRAPS + FUNCTEST_GEN_WRAPS + FUNCTEST_HIT_WRAPS + FUNCTEST_FX_WRAPS) if wraps is None else wraps
    if doubles is None:
        doubles = {d[1] for d in FUNCTEST_DOUBLES} | {f"{oid}__{x}" for oid, xs in FUNCTEST_OVL_DOUBLES for x in xs}
    cache = {}

    def text_of(rel):
        if rel not in cache:
            cache[rel] = _strip_comments((root / rel).read_text(errors="replace"))
        return cache[rel]

    problems = []
    for w in wraps:
        if w in doubles:
            continue
        oid, name = w.split("__", 1) if "__" in w and w.split("__", 1)[0] in {r.split("/")[2] for r in game if r.startswith("src/ovl/")} else (None, w)
        define = re.compile(rf"^[A-Za-z_][\w \t\*]*\b{re.escape(name)}\s*\([^;{{}}]*\)\s*\{{", re.M)
        call = re.compile(rf"\b{re.escape(name)}\s*\(")

        def callers_in(rels):
            found = []
            for r in rels:
                t = text_of(r)
                if any(_is_call(t, m) for m in call.finditer(t)):
                    found.append(r)
            return found

        if oid is not None:
            scope = [r for r in game if r.startswith(f"src/ovl/{oid}/")]
            defined = [r for r in scope if define.search(text_of(r))]
            callers = callers_in(scope) if defined else []
            where = f"overlay {oid}"
        else:
            scope = [r for r in game if not r.startswith("src/ovl/")]
            defined = [r for r in scope if define.search(text_of(r))]
            allc = callers_in(game) if defined else []
            callers = allc if allc and all(c in defined for c in allc) else []
            where = "its own unit"
        if defined and callers:
            problems.append(f"--wrap={w}: {name} is C ({', '.join(defined)}) and called only in {where} ({', '.join(callers)}): the call is resolved there, no --wrap reaches it, "
                            f"the production function runs on the test's data. Fix: add it to FUNCTEST_OVL_DOUBLES (overlay) or FUNCTEST_DOUBLES (main), drop it from the wrap lists "
                            f"(FUNCTEST_FIXED_WRAPS / _GEN_ / _HIT_ / _FX_WRAPS) and make its wrapper in src/pc/functest/wraps.c an FTG_D (the type of the production definition)")
    return problems


def pc_sources(root):
    """Repo-relative paths of every `src/**/*.c`, sorted: game sources (not LOGO's, not src/pc/) first, then the
    runtime (src/pc/ without the test programs' directories and the SDL3 input), then the SDL3 input's, the self-test's, the
    GPU test's, the software-GPU test's, the GTE test's, the CD test's, the CD exit test's, the XA test's, the XA exit
    test's, the XA player's, the clock-and-pad test's, the pad-input test's, the data test's and the data exit test's.
    the sanitizer controls' (built in the sanitizer tree only), the thread test's, the game program's, the libgte test's, the sound-stub test's, the software-SPU test's, the video test's, the FUNCTIONAL equivalence test's and the memory-card test's.
    Returns (game, runtime, sdl, selftest, gputest, gpusoft, gtetest, cdtest, cdcheck, xatest, xacheck, xaplay, padtest,
    padinput, datatest, datacheck, santest, threadtest, pcgame, libgtetest, sndtest, sputest, videotest, functest, cardtest)."""
    every = sorted(p.relative_to(root).as_posix() for p in (root / "src").rglob("*.c"))
    (game, runtime, sdl, selftest, gputest, gpusoft, gtetest, cdtest, cdcheck, xatest, xacheck, xaplay, padtest,
     padinput, datatest, datacheck, santest, threadtest, pcgame, libgtetest, sndtest, sputest, videotest, functest, cardtest) = ([] for _ in range(25))
    by_dir = [(SELFTEST_DIR, selftest), (GPUTEST_DIR, gputest), (GPUSOFT_DIR, gpusoft), (GTETEST_DIR, gtetest),
              (CDTEST_DIR, cdtest), (CDCHECK_DIR, cdcheck), (XATEST_DIR, xatest), (XACHECK_DIR, xacheck),
              (XAPLAY_DIR, xaplay), (PADTEST_DIR, padtest), (PADINPUT_DIR, padinput), (DATATEST_DIR, datatest),
              (DATACHECK_DIR, datacheck), (SANTEST_DIR, santest), (THREADTEST_DIR, threadtest), (PCGAME_DIR, pcgame),
              (LIBGTETEST_DIR, libgtetest), (SNDTEST_DIR, sndtest), (SPUTEST_DIR, sputest), (VIDEOTEST_DIR, videotest), (FUNCTEST_DIR, functest), (CARDTEST_DIR, cardtest), (SDL_SRC_DIR, sdl), (INPUT_FEATURE_DIR, sdl), (AIM_FEATURE_DIR, sdl), (VERSION_DIR, pcgame)]
    for rel in every:
        if rel == VK_SRC_DIR + "ffx_loader.c":
            continue  # explicit opt-in only
        top = rel.split("/")[1]
        if top == "logo" or rel.startswith(CALLMAP_DIR) or rel.startswith(WIN_DIR) or rel.startswith(GPUVK_DIR):
            continue        # GPUVK_DIR: the Vulkan comparison harness, built only with MML_VK=1 (vk_build)
        for prefix, bucket in by_dir:
            if rel.startswith(prefix):
                bucket.append(rel)
                break
        else:
            (runtime if rel.startswith(RUNTIME_PREFIX) else game).append(rel)
    return (game, runtime, sdl, selftest, gputest, gpusoft, gtetest, cdtest, cdcheck, xatest, xacheck, xaplay, padtest,
            padinput, datatest, datacheck, santest, threadtest, pcgame, libgtetest, sndtest, sputest, videotest, functest, cardtest)


def split_overlays(game):
    """(main sources, {overlay id: sources}) of the game sources `pc_sources` returns: `src/ovl/<id>/...` is overlay `<id>`'s (the 44 units of
    config/overlays.us.yaml), everything else main's. The main ones go into `libgame.a`; each overlay is linked apart (tools/pc/ovl_link.py)."""
    main, overlays = [], {}
    for rel in game:
        parts = rel.split("/")
        if len(parts) > 3 and parts[1] == "ovl":
            overlays.setdefault(parts[2], []).append(rel)
        else:
            main.append(rel)
    return main, overlays


def title_flags(b, rel):
    if rel in ("src/pc/game/pc_main.c", "src/pc/sdl/video.c", "src/pc/launcher/launcher.cpp"):
        return [f"-I{b}/gen", "-DPC_CONFIGURED_TITLE"]
    return []


def version_include(b, rel):
    """The include path of the generated pc_build_version.h (tools/pc/version20.py), for version.c."""
    return [f"-I{b}/gen"] if rel.startswith(VERSION_DIR) else []


def unique(flags):
    """`flags` without repeats, order kept."""
    seen, out = set(), []
    for f in flags:
        if f not in seen:
            seen.add(f)
            out.append(f)
    return out


def data_elfs(root, elf="build/us/main.elf", game=None):
    """Main and overlay ELFs consumed by gensyms, in order (LOGO is not PC-built)."""
    if game is None:
        game = pc_sources(root)[0]
    _, overlays = split_overlays(game)
    ovl_dir = Path(elf).parent / "ovl"
    return [elf, *((ovl_dir / f"{oid}.elf").as_posix() for oid in sorted(overlays))]


def repo_root_define(root):
    """The `-DPC_REPO_ROOT="<absolute root>"` flag as one shell word that survives ninja (`$` doubled) and the C string literal."""
    path = str(Path(root).resolve()).replace("\\", "\\\\").replace('"', '\\"')
    return shlex.quote('-DPC_REPO_ROOT="%s"' % path).replace("$", "$$")


def vk_source(rel):
    return rel.startswith(VK_SRC_DIR) or rel == UPSCALE_LIVE


def upscale_object(edge, b, vk, fsr, target):
    flags = ["-std=c++20", "-O2", "-ffunction-sections", "-fdata-sections"]
    if fsr:
        import fsr_link
        kit = fsr_link.checked(target) / "src/kit/Kits/FidelityFX"
        flags += ["-DVERSION_PC", "-DMML_VK", "-DMML_FSR", "-D_Static_assert=static_assert",
                  "-Wno-literal-suffix", "-Iinclude", "-Isrc/pc/gpu/vk", f"-I{vk['sdk']}/include",
                  f"-I{kit}/api/include", f"-I{kit}/upscalers/include"]
        if target == "linux":
            flags += ["-D__declspec(x)=", "-fno-pie"]
    return edge(f"{b}/obj/src/pc/features/upscale/upscale.o", "cxx", "src/pc/features/upscale/upscale.cpp",
                variables={"cxxflags": shlex.join(flags).replace("$", "$$")})


def fsr_build(n, b, vk, target, prefix=""):
    if os.environ.get("MML_FSR", "") in ("", "0"):
        return []
    import fsr_link
    try:
        return fsr_link.configure(n, b, vk, target, PYTHON, prefix)
    except (fsr_link.sdk.Problem, OSError) as e:
        raise SetupError(str(e)) from e


def vk_build(root, env=None):
    """The Vulkan build's inputs when `MML_VK=1` is in the environment, else None: the folder tools/pc/vk_sdk.py keeps outside
    the checkout (headers, shader compiler), complete for the pinned entries of tools/tools.lock. The input is explicit: with
    MML_VK=1 and no complete folder the configure step stops and names the command, never a silent build without the renderer."""
    env = os.environ if env is None else env
    if env.get(VK_ENV, "") in ("", "0"):
        return None
    import vk_sdk
    try:
        entries = vk_sdk.lock_entries(Path(root) / "tools/tools.lock")
        sdk = vk_sdk.sdk_dir(entries, env=env, root=root)
    except vk_sdk.Problem as e:
        raise SetupError(f"{VK_ENV}=1: {e}")
    lacks = vk_sdk.missing(sdk, entries)
    if lacks:
        raise SetupError(f"{VK_ENV}=1 but the Vulkan build folder {sdk} is incomplete ({'; '.join(lacks)}): run `make pc-vk-sdk` "
                         f"(tools/pc/vk_sdk.py fetch, then build)")
    return {"sdk": str(sdk), "glslang": str(vk_sdk.compiler(sdk)),
            "sources": sorted(p.relative_to(root).as_posix() for p in (Path(root) / GPUVK_DIR).glob("*.c"))}


def shader_headers(n, edge, b, vk):
    """Generate the same Vulkan headers, with the depth, velocity and reactive variants, for both platforms."""
    headers = []
    n.rule("glsl", command=f"{vk['glslang']} -V --quiet $defines --vn $vn -o $out $in", description="GLSL $in")
    for shader in VK_SHADERS:
        stem = shader.replace(".", "_")
        source = f"{VK_SRC_DIR}shaders/{shader}"
        headers.append(edge(f"{b}/vk/{stem}.spv.h", "glsl", source, variables={"vn": f"{stem}_spv"}))
        if shader in ("prim.vert", "prim.frag"):
            headers.append(edge(f"{b}/vk/depth_{stem}.spv.h", "glsl", source,
                                variables={"vn": f"depth_{stem}_spv", "defines": "-DDEPTH_PICTURE"}))
            headers.append(edge(f"{b}/vk/velocity_{stem}.spv.h", "glsl", source,
                                variables={"vn": f"velocity_{stem}_spv", "defines": "-DVELOCITY_PICTURE"}))
        if shader == "prim.frag":
            headers.append(edge(f"{b}/vk/reactive_{stem}.spv.h", "glsl", source,
                                variables={"vn": f"reactive_{stem}_spv", "defines": "-DREACTIVE_PICTURE"}))
    return headers


def generate(root, build_dir, flags_of, elf, out, sanitize=False, repo_root=None, callmap=False):
    """Write the ninja file for the tree `root` into the text stream `out`. `build_dir`: repo-relative (posix);
    `flags_of(rel)`: the unit's preprocessor flags (VERSION_PC form) of a game source; `elf`: the matching build's main
    ELF (repo-relative); `repo_root`: the root baked into PC_REPO_ROOT (default `root`: a tree built elsewhere, such as
    the farm's, names the tree its programs will run in). Returns the list of every edge's output, for tests."""
    b = build_dir.rstrip("/")
    ovl_dir = (Path(elf).parent / "ovl").as_posix()       # the matching build's overlay ELFs and payloads
    sdl = SAN_SDL_DIR if sanitize or callmap else f"{b}/sdl3"     # the call-map tree shares the normal install too
    pc_flags = PC_FLAGS + SAN_FLAGS if sanitize else PC_FLAGS
    link_flags = LINK_FLAGS + SAN_LINK_FLAGS if sanitize else LINK_FLAGS
    sdl_install = f"{sdl}/install"
    sdl_stamp = [f"{sdl_install}/lib/libSDL3.a", f"{sdl_install}/include/SDL3/SDL.h",
                 f"{sdl_install}/lib/pkgconfig/sdl3.pc"]
    (game, runtime, sdl_src, selftest, gputest, gpusoft, gtetest, cdtest, cdcheck, xatest, xacheck, xaplay, padtest,
     padinput, datatest, datacheck, santest, threadtest, pcgame, libgtetest, sndtest, sputest, videotest, functest, cardtest) = pc_sources(root)
    if not game and not runtime:
        raise SetupError("no PC-built sources under src/")
    if callmap and sanitize:
        raise SetupError("--callmap and --sanitize are separate trees")

    n = ninja_syntax.Writer(out, width=120)
    n.comment("generated by tools/pc/configure_pc.py: do not edit")
    n.variable("ninja_required_version", "1.7")
    n.newline()
    chdr_dir = f"{b}/chdr"
    from build_libchdr import ARCHIVES
    chdr_libs = [f"{chdr_dir}/{name}" for name in ARCHIVES]
    n.variable("chdr", " ".join(chdr_libs))
    # CMake can leave all four archives untouched when an outer build input changes.
    n.rule("chdr", command=f"{PYTHON} tools/pc/build_libchdr.py --build {chdr_dir} "
           f"{'--sanitize ' if sanitize else ''}-j $${{PC_JOBS:-{JOBS}}}",
           description="LIBCHDR (static, bundled codecs)", restat=True)
    n.rule("cc", command="gcc $cflags -MMD -MF $out.d -c $in -o $out", depfile="$out.d", deps="gcc",
           description="CC $in")
    n.rule("cxx", command="g++ $cxxflags -MMD -MF $out.d -c $in -o $out", depfile="$out.d", deps="gcc",
           description="CXX $in")
    n.rule("ar", command="rm -f $out && ar rcs $out $in", description="AR $out")
    # an overlay: ld -r of its objects, every symbol it defines (and every reference to a function of its own ELF) prefixed <id>__
    n.rule("ovlink", command=f"{PYTHON} tools/pc/ovl_link.py --id $id --elf $elf --out $out $in", description="OVL $id")
    # the overlays' second link names (config/link_aliases.us.txt, tools/ovl_symbols.py): the same file the PS1 overlay links read
    n.rule("gensyms", command=f"{PYTHON} tools/pc/gen_syms.py --elf {elf} --aliases {LINK_ALIASES} --out $out $ovl_elfs $in",
           description="GEN $out")
    n.rule("sdl3", command=f"{PYTHON} tools/pc/build_sdl3.py --src bin/sdl3-src --build {sdl} -j $${{PC_JOBS:-{JOBS}}}",
           description=f"SDL3 (static, nice 19, at most {JOBS} jobs; `make PC_JOBS=N` lowers it)", pool="console")
    # the SDL3 libraries' flags come from the install's own pkg-config file, at link time (it does not exist before)
    sdl_pc = f"PKG_CONFIG_PATH={sdl_install}/lib/pkgconfig pkg-config --static --libs sdl3"
    # with MML_FSR=1 every program links as C++: AMD's library and upscale.o need its runtime
    linker = "gcc" if os.environ.get("MML_FSR", "") in ("", "0") else "g++ -static-libstdc++ -static-libgcc"
    n.rule("link", command=f"{linker} {' '.join(link_flags)} -o $out $objs $libs $chdr $syms -T {ARENA_LD} $$({sdl_pc}) -lm",
           description="LINK $out")
    # a test program without SDL3 (and without game code): the runtime archive and the arena script
    n.rule("linkrt", command=f"{linker} {' '.join(link_flags)} -o $out $objs $libs $chdr -T {ARENA_LD} -lm",
           description="LINK $out")
    # a test program that never touches ps1ram (the card core works on host buffers): the archive alone, no arena script (its ASSERTs need
    # `ps1ram`, which an archive member is only pulled in for by a reference)
    n.rule("linkplain", command=f"{linker} {' '.join(link_flags)} -o $out $objs $libs $chdr -lm", description="LINK $out")
    # the same, with the generated data symbols (a program that reads main's data through them) and still no SDL3
    n.rule("linksyms", command=f"{linker} {' '.join(link_flags)} -o $out $objs $libs $chdr $syms -T {ARENA_LD} -lm",
           description="LINK $out")
    # the thread test: the runtime archive, the game archive and the data symbols, with the unreferenced sections dropped: the objects are
    # built with -ffunction-sections, so only the game functions the test names (and what they call) are linked, not the whole game
    n.rule("linkgame", command=f"{linker} {' '.join(link_flags)} -Wl,--gc-sections -o $out $objs $libs $chdr $syms -T {ARENA_LD} -lm",
           description="LINK $out")
    # the game program: the archives in one group (the closure's stubs and R4 table in libpcstubs.a come last: no result may depend on
    # the order, the stub list leaves out everything a C object defines), the unreferenced sections dropped as in the thread test, and
    # the static SDL3 (the window and the pad input, src/pc/sdl/: only `pc_game --window` starts its video)
    n.rule("linkpcgame", command=f"$driver {' '.join(link_flags)} -Wl,--gc-sections -o $out $objs -Wl,--start-group $libs -Wl,--end-group $chdr "
                                 f"$syms -T {ARENA_LD} $$({sdl_pc}) -lm", description="LINK $out")
    n.rule("linkpcgame_release", command=f"$driver {' '.join(link_flags)} -Wl,--gc-sections -Wl,--strip-debug -o $out $objs -Wl,--start-group "
                                         f"$libs -Wl,--end-group $chdr $syms -T {ARENA_LD} $$({sdl_pc}) -lm", description="LINK $out")
    # the FUNCTIONAL equivalence test: the game link without SDL3 (no window, no pad input)
    # Debug_text_format_number (the number formatter) is replaced by Debug_text_append's test double, src/pc/functest/Debug_text_append.c: the formatter is defined in the
    # same object as its caller, which `ld --wrap` does not reach, so a functest-only compilation of that source (-fno-inline) goes into the test
    # link with the symbol weakened (objcopy) and the test file's strong definition wins; the game's own object is the normal one
    n.rule("weaken", command="objcopy --weaken-symbol=$sym $alias $in $out", description="WEAKEN $sym in $in")
    # HEAD alone need not change any object. Check provenance on every Ninja run;
    # restat keeps the existing binary/stamp when the build state is unchanged.
    n.rule("buildstate", command=f"{PYTHON} tools/pc/build_rev.py --state $out", description="REV $out", restat=True)
    # --wrap=Map_probe_move_blocked, Actor_probe_player_direction, Stage_pickup_drop_row (Math_steer_direction is a FUNCTEST_DOUBLES entry since m7-userpath18) the nine callees of st05's `Stg_entry_setup` (was `func_801008F4`) (st05_Stg_entry_setup_dbl.c), the three of st00's Stg_actor_back_off_and_fire not in FUNCTEST_GEN_WRAPS (Actor_move_by_heading, Sound_queue_command_at and, through the real Stg_actor_spawn_shot (was func_80104078), Pool_take_class60_actor; Contact_move_actor and Record_height_probe are in both, one wrapper with its own hook and the generic one; st00_Stg_actor_back_off_and_fire.c) and FUNCTEST_GEN_WRAPS (the callees of st05's Stg_step_title_continue, St05_step_phase_object_frame and St05_init_kind0_stage_object, st05_Stg_step_title_continue.c, st05_St05_step_phase_object_frame.c, st05_St05_init_kind0_stage_object.c): hooks for a test that replaces a callee (src/pc/functest/wraps.c): without a hook the wrapper calls the
    # real function, so every other test sees the callee as before
    n.rule("linkfunctest", command=f"{linker} {' '.join(link_flags)} -Wl,--gc-sections {' '.join('-Wl,--wrap=' + w for w in FUNCTEST_FIXED_WRAPS)} {' '.join('-Wl,--wrap=' + w for w in FUNCTEST_GEN_WRAPS)} {' '.join('-Wl,--wrap=' + w for w in FUNCTEST_HIT_WRAPS)} {' '.join('-Wl,--wrap=' + w for w in FUNCTEST_FX_WRAPS)} -o $out $objs -Wl,--start-group $libs -Wl,--end-group $chdr "
                                   f"$syms -T {ARENA_LD} " + ("-T src/pc/functest/san_large.ld " if sanitize else "") + "-lm"
                                   # the build revision beside the binary (m7-farmid1fix: functest_farm.py's verdict names it only for this binary's hash)
                                   f" && {PYTHON} tools/pc/build_rev.py --write $out", description="LINK $out")
    # the closure (tools/pc/closure.py): the stubs for what libgame.a needs and no C object defines, the R4 table, a JSON. It reads the
    # archives and rewrites a file only when its content changed (restat), so an unrelated commit does not relink the game
    n.rule("closure", command=f"{PYTHON} tools/pc/closure.py --build-dir {b} --elf {elf} --ovl-elf-dir {ovl_dir} --out {b}/closure",
           description="CLOSURE", restat=True)
    # the XA player: the runtime archive, the arena script and the static SDL3, no game code and no data symbols
    n.rule("linksdl", command=f"{linker} {' '.join(link_flags)} -o $out $objs $libs $chdr -T {ARENA_LD} $$({sdl_pc}) -lm",
           description="LINK $out")
    n.rule("launcher_link", command=f"g++ {' '.join(link_flags)} -static-libstdc++ -static-libgcc "
           f"-Wl,--gc-sections -o $out $in -Wl,--start-group $libs -Wl,--end-group $chdr "
           f"$$({sdl_pc}) -lm", description="LINK $out")
    n.rule("copy_notice", command="cp $in $out", description="NOTICE $out")
    n.rule("desktop_entry", command="$in $dir $exec", description="DESKTOP $dir")
    # a committed file's bytes as a generated C array under build/ (the launcher banner, docs/images/banner.jpg)
    n.rule("embed", command=f"{PYTHON} tools/pc/embed_file.py $in $out $symbol", description="EMBED $out")
    n.newline()

    outputs = []

    def edge(out_, rule, inputs, **kw):
        if rule.startswith("link") or rule == "launcher_link":
            kw["implicit"] = [*kw.get("implicit", []), *chdr_libs]
            libs = kw.get("variables", {}).get("libs", "").split()
            if fsr and f"{b}/libpcrt.a" in libs and fsr[0] not in libs:
                # m7-fsrlive20afix1: any program of libpcrt.a can take upscale.o in (as on Windows), so each gets AMD's library, which needs
                # the archive's ffx_loader.o in turn: a group, but for the rules that have one around $libs already
                libs = " ".join([*libs, *fsr])
                kw["variables"] = {**kw["variables"], "libs": libs if rule in ("linkfunctest", "launcher_link") else f"-Wl,--start-group {libs} -Wl,--end-group"}
                kw["implicit"] += fsr
        n.build(out_, rule, inputs, **kw)
        outputs.append(out_)
        return out_

    n.build(sdl_stamp, "sdl3", SDL_MARKER, implicit=["tools/pc/build_sdl3.py"])
    outputs.extend(sdl_stamp)
    chdr_inputs = [str(p.relative_to(root)) for p in sorted((Path(root) / "tools/libchdr").rglob("*"))
                   if p.is_file() and (p.suffix in (".c", ".h", ".txt", ".cmake") or p.name == ".git")]
    from build_libchdr import SAN_EXEMPT
    n.build(chdr_libs, "chdr", ["tools/pc/build_libchdr.py", *([SAN_EXEMPT] if sanitize else []), *chdr_inputs])
    outputs.extend(chdr_libs)
    n.newline()

    def objects(sources, flags, order_only=None):
        objs = []
        for rel in sources:
            fl = flags(rel)
            objs.append(edge(f"{b}/obj/{rel[:-2]}.o", "cc", rel, variables={"cflags": " ".join(unique(fl))},
                             order_only=order_only))
        return objs

    main_game, overlay_game = split_overlays(game)
    problems = check_wrap_reach(root, game)
    if problems:
        raise SetupError("the functest link wraps a function that is C and called where --wrap cannot reach it:\n  " + "\n  ".join(problems))
    game_objs = objects(main_game, lambda rel: game_cflags(flags_of(rel), pc_flags) + (CALLMAP_FLAGS if callmap else []))
    # the overlays: the same flags, one linked object per overlay with its symbols prefixed (the 2,947 names the windows share cannot
    # clash), all in libpcovl.a; the closure's tables and stubs name them by the prefixed symbols
    ovl_objs = []
    _, *ovl_elfs = data_elfs(root, elf, game)
    for oid, ovl_elf in zip(sorted(overlay_game), ovl_elfs):
        src_objs = objects(overlay_game[oid], lambda rel: game_cflags(flags_of(rel), pc_flags))
        ovl_objs.append(edge(f"{b}/ovl/{oid}.o", "ovlink", src_objs, implicit=[ovl_elf, "tools/pc/ovl_link.py"],
                             variables={"id": oid, "elf": ovl_elf}))
    rt_flags = pc_flags + OWN_WARN + PC_SRC_INCLUDES
    if sanitize:    # ASan does not instrument a common symbol (a tentative definition under -fcommon): the runtime's globals are checked
        rt_flags = rt_flags + ["-fno-common"]
    # the Vulkan renderer's sources: with MML_VK=1 they see the pinned headers (outside the checkout) and the SPIR-V the pinned
    # compiler makes of src/pc/gpu/vk/shaders/ (C headers under <build>/vk); without it they are empty translation units
    vk = vk_build(root)
    fsr = fsr_build(n, b, vk, "linux")
    vk_flags, vk_headers = [], []
    if vk:
        vk_headers = shader_headers(n, edge, b, vk)
        vk_flags = ["-DMML_VK", "-isystem", f"{vk['sdk']}/include", f"-I{b}/vk"]
    if fsr:
        vk_flags.append("-DMML_FSR")
        runtime.append(VK_SRC_DIR + "ffx_loader.c")
    rt_objs = objects([r for r in runtime if not vk_source(r)], lambda rel: rt_flags)
    rt_objs += objects([r for r in runtime if vk_source(r)], lambda rel: rt_flags + vk_flags, order_only=vk_headers or None)
    rt_objs.append(upscale_object(edge, b, vk, fsr, "linux"))
    gv_objs = objects(vk["sources"], lambda rel: rt_flags + vk_flags + [f"-I{VK_SRC_DIR[:-1]}"], order_only=vk_headers) if vk else []
    gt_objs = objects(gputest, lambda rel: rt_flags)
    gte_objs = objects(gtetest, lambda rel: rt_flags)
    # the output confinement (src/pc/runtime/outpath.c) of pc_xacheck, pc_game's --ramhash and the writer's test in pc_cdtest is bound to
    # this repository, not to the current directory: the root is baked in
    root_define = repo_root_define(root if repo_root is None else repo_root)
    # pc_selftest checks the sound output's WAV path rule (src/pc/runtime/wav_out.c) and writes its test WAVs under build/
    st_objs = objects(selftest, lambda rel: rt_flags + [root_define, f"-I{sdl_install}/include"], order_only=sdl_stamp[1])
    gs_objs = objects(gpusoft, lambda rel: rt_flags + [root_define])     # --play-scenes writes VRAM images, so it is confined to build/
    cdt_objs = objects(cdtest, lambda rel: rt_flags + [root_define])
    cdc_objs = objects(cdcheck, lambda rel: rt_flags)
    xat_objs = objects(xatest, lambda rel: rt_flags)
    xac_objs = objects(xacheck, lambda rel: rt_flags + [root_define])
    xap_objs = objects(xaplay, lambda rel: rt_flags + [f"-I{sdl_install}/include"], order_only=sdl_stamp[1])
    pdt_objs = objects(padtest, lambda rel: rt_flags)
    sdlin_objs = objects(sdl_src, lambda rel: rt_flags + title_flags(b, rel) + [f"-I{sdl_install}/include"], order_only=sdl_stamp[1])
    pdi_objs = objects(padinput, lambda rel: rt_flags + [f"-I{sdl_install}/include"], order_only=sdl_stamp[1])
    dtt_objs = objects(datatest, lambda rel: rt_flags)
    dtc_objs = objects(datacheck, lambda rel: rt_flags)
    san_objs = objects(santest, lambda rel: rt_flags) if sanitize else []
    tht_objs = objects(threadtest, lambda rel: rt_flags)
    launcher = "src/pc/launcher"
    with_launcher = not callmap and (root / launcher / "launcher.cpp").is_file()
    pcg_objs = objects(pcgame, lambda rel: rt_flags + title_flags(b, rel) + (version_include(b, rel) or [root_define]) +
                       (["-DPC_GAME_LAUNCHER"] if with_launcher else []))
    release_objs = []
    if pcgame and not sanitize and not callmap:
        # PCGAME_RELEASE's own objects: no root define, -DPC_RELEASE (pc_main.c finds its root at start-up through SDL_GetBasePath)
        for rel in pcgame:
            fl = rt_flags + title_flags(b, rel) + ["-DPC_RELEASE", f"-I{sdl_install}/include"] + version_include(b, rel) + (["-DPC_GAME_LAUNCHER"] if with_launcher else [])
            release_objs.append(edge(f"{b}/obj-release/{rel[:-2]}.o", "cc", rel, variables={"cflags": " ".join(unique(fl))},
                                     order_only=sdl_stamp[1]))
    if callmap:     # the hooks, in pc_game's link only (the call-map tree)
        pcg_objs += objects(sorted(p.relative_to(root).as_posix() for p in (root / CALLMAP_DIR).glob("*.c")), lambda rel: rt_flags)
    lgt_objs = objects(libgtetest, lambda rel: rt_flags)
    snt_objs = objects(sndtest, lambda rel: rt_flags)
    spt_objs = objects(sputest, lambda rel: rt_flags)
    # Fixture RAM snapshots can total more than 2 GiB.  Address their large
    # static arrays with the medium model so they do not push ps1ram out of
    # reach of the small-model runtime and game objects.
    # GCC 13 RTL DSE drops live snapshot stores before an inlined memcpy
    # (st19_Stg_near_actor_init: expected[16] = flags[d], then RAM copy,
    # then expected[16] |= 2). Keep fixture setup intact; game objects and
    # their functest-only doubles retain their ordinary optimization flags.
    fnt_objs = objects(functest, lambda rel: rt_flags + ["-mcmodel=medium", "-fno-dse"])
    crt_objs = objects(cardtest, lambda rel: rt_flags + [root_define])     # the host-side part works in build/pc/cardtest-work
    vdt_objs = objects(videotest, lambda rel: rt_flags + [root_define, f"-I{sdl_install}/include"], order_only=sdl_stamp[1])
    n.newline()

    libgame = edge(f"{b}/libgame.a", "ar", game_objs)
    libpcovl = edge(f"{b}/libpcovl.a", "ar", ovl_objs) if ovl_objs else None
    libpcrt = edge(f"{b}/libpcrt.a", "ar", rt_objs)
    libpcsdl = edge(f"{b}/libpcsdl.a", "ar", sdlin_objs) if sdl_src else None
    chd_check_objs = objects(["tools/pc/chd_check.c"], lambda rel: rt_flags)
    edge(f"{b}/pc_chdcheck", "linkplain", chd_check_objs, implicit=[libpcrt],
         variables={"objs": " ".join(chd_check_objs), "libs": libpcrt})
    # the self-test objects are not inputs: they need the SDL3 headers, and a test program defines no game symbol
    syms = edge(f"{b}/syms.ld", "gensyms", game_objs + rt_objs, implicit=[elf, "tools/pc/gen_syms.py", "tools/ovl_symbols.py", LINK_ALIASES, *ovl_elfs],
                variables={"ovl_elfs": " ".join(f"--overlay-elf {e}" for e in ovl_elfs)})
    n.newline()
    n.build("libs", "phony", [libgame, libpcrt, syms])
    # the closure: three generated files, the stubs and the table compiled into libpcstubs.a (a sibling call keeps the stub out of the
    # abort's backtrace; -fno-builtin: a stub may carry a library function's name)
    closure_dir = f"{b}/closure"
    closure_out = [f"{closure_dir}/stubs.c", f"{closure_dir}/r4_main.c", f"{closure_dir}/r4_ovl.c", f"{closure_dir}/closure.json"]
    n.build(closure_out, "closure", [libgame, *ovl_objs],
            implicit=[libpcrt, elf, *ovl_elfs, *[e[:-4] + ".bin" for e in ovl_elfs], "objdiff.json", "tools/pc/closure.py", "tools/pc/gen_syms.py", "tools/ovl_symbols.py", LINK_ALIASES, "tools/pc/redux_fncov.py",
                      "tools/progress.py"])
    outputs.extend(closure_out)
    stub_flags = unique(rt_flags + ["-fno-builtin", "-foptimize-sibling-calls"])
    stub_objs = [edge(f"{closure_dir}/stubs.o", "cc", closure_out[0], variables={"cflags": " ".join(stub_flags)}),
                 edge(f"{closure_dir}/r4_main.o", "cc", closure_out[1], variables={"cflags": " ".join(stub_flags)}),
                 edge(f"{closure_dir}/r4_ovl.o", "cc", closure_out[2], variables={"cflags": " ".join(stub_flags)})]
    libpcstubs = edge(f"{b}/libpcstubs.a", "ar", stub_objs)
    progs = []
    extra = []      # the programs `make pc-cd`, `make pc-xa`, `make pc-data` build (and the controls): in `pc` only in the sanitizer tree
    if selftest:
        st_libs = [libpcsdl, libpcrt, libgame] if libpcsdl else [libpcrt, libgame]    # libpcsdl: the sound output (src/pc/sdl/audio.c)
        progs.append(edge(f"{b}/{SELFTEST_NAME}", "link", st_objs,
                          implicit=[*st_libs, syms, ARENA_LD, *sdl_stamp],
                          variables={"objs": " ".join(st_objs), "libs": " ".join(st_libs), "syms": syms}))
    if gputest:
        progs.append(edge(f"{b}/{GPUTEST_NAME}", "linkrt", gt_objs, implicit=[libpcrt, ARENA_LD],
                          variables={"objs": " ".join(gt_objs), "libs": libpcrt}))
    if gpusoft:
        progs.append(edge(f"{b}/{GPUSOFT_NAME}", "linkrt", gs_objs, implicit=[libpcrt, ARENA_LD],
                          variables={"objs": " ".join(gs_objs), "libs": libpcrt}))
    if gv_objs:     # MML_VK=1: the Vulkan comparison harness (gpu_soft and gpu_vk from the runtime archive; no SDL3, no game code)
        progs.append(edge(f"{b}/{GPUVK_NAME}", "linkrt", gv_objs, implicit=[libpcrt, ARENA_LD],
                          variables={"objs": " ".join(gv_objs), "libs": libpcrt}))
    if gtetest:
        progs.append(edge(f"{b}/{GTETEST_NAME}", "linkrt", gte_objs, implicit=[libpcrt, ARENA_LD],
                          variables={"objs": " ".join(gte_objs), "libs": libpcrt}))
    if cdtest:
        progs.append(edge(f"{b}/{CDTEST_NAME}", "linkrt", cdt_objs, implicit=[libpcrt, ARENA_LD],
                          variables={"objs": " ".join(cdt_objs), "libs": libpcrt}))
    if cdcheck:    # not in `pc`: `make pc-cd` builds it
        extra.append(edge(f"{b}/{CDCHECK_NAME}", "linksyms", cdc_objs, implicit=[libpcrt, syms, ARENA_LD],
             variables={"objs": " ".join(cdc_objs), "libs": libpcrt, "syms": syms}))
    if xatest:
        progs.append(edge(f"{b}/{XATEST_NAME}", "linkrt", xat_objs, implicit=[libpcrt, ARENA_LD],
                          variables={"objs": " ".join(xat_objs), "libs": libpcrt}))
    if xaplay:
        progs.append(edge(f"{b}/{XAPLAY_NAME}", "linksdl", xap_objs, implicit=[libpcrt, ARENA_LD, *sdl_stamp],
                          variables={"objs": " ".join(xap_objs), "libs": libpcrt}))
    if padtest:
        progs.append(edge(f"{b}/{PADTEST_NAME}", "linkrt", pdt_objs, implicit=[libpcrt, ARENA_LD],
                          variables={"objs": " ".join(pdt_objs), "libs": libpcrt}))
    if padinput and libpcsdl:
        progs.append(edge(f"{b}/{PADINPUT_NAME}", "linksdl", pdi_objs, implicit=[libpcsdl, libpcrt, ARENA_LD, *sdl_stamp],
                          variables={"objs": " ".join(pdi_objs), "libs": f"{libpcsdl} {libpcrt}"}))
    if datatest:
        progs.append(edge(f"{b}/{DATATEST_NAME}", "linkrt", dtt_objs, implicit=[libpcrt, ARENA_LD],
                          variables={"objs": " ".join(dtt_objs), "libs": libpcrt}))
    if threadtest:
        progs.append(edge(f"{b}/{THREADTEST_NAME}", "linkgame", tht_objs, implicit=[libpcrt, libgame, syms, ARENA_LD],
                          variables={"objs": " ".join(tht_objs), "libs": f"{libpcrt} {libgame}", "syms": syms}))
    if libgtetest:
        progs.append(edge(f"{b}/{LIBGTETEST_NAME}", "linksyms", lgt_objs, implicit=[libpcrt, syms, ARENA_LD],
                          variables={"objs": " ".join(lgt_objs), "libs": libpcrt, "syms": syms}))
    if sndtest:
        progs.append(edge(f"{b}/{SNDTEST_NAME}", "linkrt", snt_objs, implicit=[libpcrt, ARENA_LD],
                          variables={"objs": " ".join(snt_objs), "libs": libpcrt}))
    if sputest:
        progs.append(edge(f"{b}/{SPUTEST_NAME}", "linkrt", spt_objs, implicit=[libpcrt, ARENA_LD],
                          variables={"objs": " ".join(spt_objs), "libs": libpcrt}))
    if cardtest:
        progs.append(edge(f"{b}/{CARDTEST_NAME}", "linkrt", crt_objs, implicit=[libpcrt, ARENA_LD],
                          variables={"objs": " ".join(crt_objs), "libs": libpcrt}))
    if with_launcher:
        imgui = "tools/imgui"
        cpp_flags = ["-m64", "-std=c++17", "-O2", "-g", "-fno-pie", "-fdata-sections", "-ffunction-sections",
                     f"-I{sdl_install}/include", f"-I{imgui}", f"-I{imgui}/backends"]
        if sanitize:
            cpp_flags += SAN_FLAGS
        upstream = [f"{imgui}/{name}" for name in (
            "imgui", "imgui_draw", "imgui_tables", "imgui_widgets",
            "backends/imgui_impl_sdl3", "backends/imgui_impl_sdlrenderer3")]

        def launcher_object(source, target, extra_flags):
            return edge(f"{b}/obj/{target}.o", "cxx", f"{source}.cpp", order_only=sdl_stamp[1],
                        variables={"cxxflags": " ".join([*cpp_flags, *extra_flags, *title_flags(b, source + '.cpp')])})

        imgui_objects = [launcher_object(rel, rel, []) for rel in upstream]
        libimgui = edge(f"{b}/libimgui.a", "ar", imgui_objects)
        launcher_object_file = launcher_object(f"{launcher}/launcher", f"{launcher}/launcher", OWN_WARN)
        desktop_object = launcher_object(f"{launcher}/desktop_install", f"{launcher}/desktop_install", OWN_WARN)
        # the banner drawn above the launcher pages: the committed README art, embedded at build time (no copy in src/)
        banner_c = edge(f"{b}/gen/launcher_banner.c", "embed", "docs/images/banner.jpg",
                        implicit=["tools/pc/embed_file.py"], variables={"symbol": "pc_launcher_banner_jpg"})
        banner_object = edge(f"{b}/obj/gen/launcher_banner.o", "cc", banner_c,
                             variables={"cflags": " ".join(["-m64", "-std=gnu17", "-O2", "-fno-pie", "-fdata-sections",
                                                            *OWN_WARN])})
        launcher_test = launcher_object(f"{launcher}/launcher", f"{launcher}/launcher_test",
                                        [*OWN_WARN, "-DPC_LAUNCHER_TEST"])
        demo = launcher_object(f"{launcher}/demo", f"{launcher}/demo", OWN_WARN)
        demo_libs = [libimgui, libpcsdl, libpcrt]
        notice = edge(f"{b}/LICENSE.imgui.txt", "copy_notice", f"{imgui}/LICENSE.txt")
        # the demo's settings code takes Windows' path calls from demo.cpp (PC_OLD_PATH_TEST), which can leave any errno behind them
        config_test = edge(f"{b}/obj/src/pc/game/user_config_test.o", "cc", "src/pc/game/user_config.c",
                           variables={"cflags": " ".join(unique(rt_flags + ["-DPC_OLD_PATH_TEST"]))})
        config_objects = ([config_test, f"{b}/obj/src/pc/game/user_paths.o"] +
                          [f"{b}/obj/src/pc/features/settings/{name}.o" for name in ("settings_import", "settings_open")])
        progs.append(edge(f"{b}/pc_launcher_demo", "launcher_link", [demo, launcher_test, desktop_object, banner_object, *config_objects],
                          implicit=[*demo_libs, *sdl_stamp], order_only=notice,
                          variables={"libs": " ".join(demo_libs)}))
        if pcgame and not sanitize:
            # the desktop entry and icons for `make install-desktop` (tools/pc/install_desktop.py), named after PC_APP_ID
            # (src/pc/sdl/app_identity.h): written under build/ only, never installed by the build
            entry_tool = edge(f"{b}/pc_desktop_entry", "launcher_link",
                              [launcher_object(f"{launcher}/desktop_entry", f"{launcher}/desktop_entry", OWN_WARN), desktop_object],
                              implicit=[libpcsdl, *sdl_stamp], variables={"libs": libpcsdl})
            desktop_id = re.search(r'#define PC_APP_ID "([^"]+)"', (Path(root) / "src/pc/sdl/app_identity.h").read_text()).group(1)
            desktop_outs = [f"{b}/desktop/applications/{desktop_id}.desktop",
                            *(f"{b}/desktop/icons/hicolor/{px}x{px}/apps/{desktop_id}.png" for px in (48, 128, 256))]
            n.build(desktop_outs, "desktop_entry", entry_tool,
                    variables={"dir": f"{b}/desktop", "exec": shlex.quote(str((Path(repo_root or root) / b / PCGAME_NAME).resolve()))})
            outputs.extend(desktop_outs)
            progs.extend(desktop_outs)   # so the default `make pc` builds them and `make install-desktop` works on a clean build
    if pcgame:
        game_libs = [*([libpcsdl] if libpcsdl else []), libpcrt, libgame, *([libpcovl] if libpcovl else []), libpcstubs]
        driver = "gcc"
        if with_launcher:
            pcg_objs.extend([launcher_object_file, desktop_object, banner_object])
            game_libs.append(libimgui)
            driver = "g++ -static-libstdc++ -static-libgcc"
        if fsr:
            game_libs.extend(fsr)
            driver = "g++ -static-libstdc++ -static-libgcc -Wl,-u,ffxCreateContext"
        progs.append(edge(f"{b}/{PCGAME_NAME}", "linkpcgame", pcg_objs, implicit=[*game_libs, syms, ARENA_LD, *sdl_stamp],
                          order_only=[notice] if with_launcher else [],
                          variables={"objs": " ".join(pcg_objs), "libs": " ".join(game_libs), "syms": syms,
                                     "driver": driver}))
        if release_objs:
            rel_objs = release_objs + ([launcher_object_file, desktop_object, banner_object] if with_launcher else [])
            progs.append(edge(f"{b}/{PCGAME_RELEASE}", "linkpcgame_release", rel_objs, implicit=[*game_libs, syms, ARENA_LD, *sdl_stamp],
                              order_only=[notice] if with_launcher else [],
                              variables={"objs": " ".join(rel_objs), "libs": " ".join(game_libs), "syms": syms,
                                         "driver": driver}))
    if functest:
        state = f"{b}/functest-build-state"
        n.build(f"{b}/force-build-state", "phony")
        edge(state, "buildstate", f"{b}/force-build-state", implicit=["tools/pc/build_rev.py"])
        ft_libs = [libpcrt, libgame, *([libpcovl] if libpcovl else []), libpcstubs]
        ft_objs = list(fnt_objs)
        dbl_syms = {}
        for rel, sym, *keep in FUNCTEST_DOUBLES:       # a functest-only compilation of the source that defines a function the tests replace, symbol weakened
            dbl_syms.setdefault(rel, []).append((sym, bool(keep)))
        for rel, entries in dbl_syms.items():
            if f"{b}/obj/{rel[:-2]}.o" in game_objs:
                dbl = edge(f"{b}/functest/{Path(rel).stem}.dbl.o", "cc", rel,
                           variables={"cflags": " ".join(unique(pc_flags + DOUBLE_NOINLINE + GAME_WARN + flags_of(rel)))})
                wvars = {"sym": " --weaken-symbol=".join(sym for sym, _ in entries)}
                aliases = [f"__real_{sym}" if keep else FUNCTEST_REAL_ALIAS.get(sym) for sym, keep in entries]
                if any(aliases):
                    wvars["alias"] = " ".join(f"--add-symbol {a}=.text.{sym}:0,global,function" for (sym, _), a in zip(entries, aliases) if a)
                ft_objs.append(edge(f"{b}/functest/{Path(rel).stem}.weak.o", "weaken", dbl, variables=wvars))
        ovl_dbl_syms = {}
        for oid, syms_ in FUNCTEST_OVL_DOUBLES:        # an overlay listed twice (two lanes' entries) gets one set of edges
            ovl_dbl_syms.setdefault(oid, []).extend(x for x in syms_ if x not in ovl_dbl_syms.get(oid, ()))
        for oid, syms_ in ovl_dbl_syms.items():        # the same for an overlay: its objects recompiled without inlining, linked and prefixed, the functions weakened
            if oid in overlay_game:
                dbls = [edge(f"{b}/functest/{oid}/{Path(rel).stem}.dbl.o", "cc", rel,
                             variables={"cflags": " ".join(unique(pc_flags + DOUBLE_NOINLINE + GAME_WARN + flags_of(rel)))}) for rel in overlay_game[oid]]
                ovl_dbl = edge(f"{b}/functest/{oid}.dbl.ovl.o", "ovlink", dbls, implicit=[f"{ovl_dir}/{oid}.elf", "tools/pc/ovl_link.py"],
                               variables={"id": oid, "elf": f"{ovl_dir}/{oid}.elf"})
                pre = [f"{oid}__{x}" for x in syms_]
                ft_objs.append(edge(f"{b}/functest/{oid}.weak.o", "weaken", ovl_dbl,
                                    variables={"sym": " --weaken-symbol=".join(pre),
                                               "alias": " ".join(f"--add-symbol __real_{x}=.text.{x[len(oid) + 2:]}:0,global,function" for x in pre)}))
        progs.append(edge(f"{b}/{FUNCTEST_NAME}", "linkfunctest", ft_objs, implicit=[*ft_libs, syms, ARENA_LD, state, "tools/pc/build_rev.py", *(["src/pc/functest/san_large.ld"] if sanitize else [])],
                          variables={"objs": " ".join(ft_objs), "libs": " ".join(ft_libs), "syms": syms}))
    if videotest and libpcsdl:
        progs.append(edge(f"{b}/{VIDEOTEST_NAME}", "linksdl", vdt_objs, implicit=[libpcsdl, libpcrt, ARENA_LD, *sdl_stamp],
                          variables={"objs": " ".join(vdt_objs), "libs": f"{libpcsdl} {libpcrt}"}))
    if datacheck:    # not in `pc`: `make pc-data` builds it
        extra.append(edge(f"{b}/{DATACHECK_NAME}", "linkrt", dtc_objs, implicit=[libpcrt, ARENA_LD],
                          variables={"objs": " ".join(dtc_objs), "libs": libpcrt}))
    if santest and sanitize:    # the negative controls: only in the sanitizer tree, and not in `pc` either (`make pc-san-test`)
        extra.append(edge(f"{b}/{SANTEST_NAME}", "linkrt", san_objs, implicit=[libpcrt, ARENA_LD],
                          variables={"objs": " ".join(san_objs), "libs": libpcrt}))
    if xacheck:    # not in `pc`: `make pc-xa` builds it
        extra.append(edge(f"{b}/{XACHECK_NAME}", "linkrt", xac_objs, implicit=[libpcrt, ARENA_LD],
                          variables={"objs": " ".join(xac_objs), "libs": libpcrt}))
    if sanitize:    # `make pc-san` builds everything `make pc-san-test` runs
        progs += extra
    if progs:
        n.build("pc", "phony", progs)
        n.default("pc")
    else:
        n.default("libs")
    return outputs


def main(argv=None):
    ap = argparse.ArgumentParser(description="Write the PC build's ninja file.")
    ap.add_argument("--build-dir", default=None, help="the PC build tree (default build/pc; build/pc-san with --sanitize)")
    ap.add_argument("--sanitize", action="store_true", help="the ASan+UBSan tree: every object and link instrumented (SDL3 shared with build/pc)")
    ap.add_argument("--callmap", action="store_true", help="the call-map tree (default build/pc-callmap): main's game objects with "
                    "-finstrument-functions and pc_game with the hooks of src/pc/callmap/ (tools/pc/callmap.py)")
    ap.add_argument("--elf", default="build/us/main.elf", help="the matching build's main ELF (default build/us/main.elf)")
    ap.add_argument("--repo-root", default=None, help="the absolute root baked into PC_REPO_ROOT (default this tree): for a "
                    "build made elsewhere (tools/pc/pc_farm_build.py) whose programs run in that root")
    args = ap.parse_args(argv)
    if args.build_dir is None:
        args.build_dir = SAN_BUILD_DIR if args.sanitize else CALLMAP_BUILD_DIR if args.callmap else "build/pc"
    try:
        check_pc_submodules(ROOT, args.callmap)
        elf = Path(args.elf)
        if not (ROOT / elf).is_file():
            raise SetupError(f"{args.elf} not found: run `make` first (the PC build reads the matching build's symbol "
                             f"table and unit settings)")
        text = io.StringIO()
        generate(ROOT, args.build_dir, lambda rel: pc_check.gcc_flags(ROOT, rel), args.elf, text, sanitize=args.sanitize,
                 repo_root=args.repo_root, callmap=args.callmap)
    except (SetupError, pc_check.SetupError) as e:
        print(f"configure_pc: error: {e}", file=sys.stderr)
        return 2
    path = ROOT / args.build_dir / "build.ninja"
    path.parent.mkdir(parents=True, exist_ok=True)
    # in one step: another test may be reading the old one (`ninja -t commands`)
    whole = path.with_name(f"build.ninja.{os.getpid()}")
    whole.write_text(text.getvalue())
    os.replace(whole, path)
    version20.write_header(args.build_dir, ROOT)
    if not (ROOT / SDL_MARKER).is_file():
        print(f"configure_pc: warning: {SDL_MARKER} missing: `make tools` fetches the SDL3 source; until then only "
              f"`ninja -f {args.build_dir}/build.ninja libs` builds", file=sys.stderr)
    print(f"configure_pc: wrote {args.build_dir}/build.ninja")
    return 0


if __name__ == "__main__":
    sys.exit(main())
