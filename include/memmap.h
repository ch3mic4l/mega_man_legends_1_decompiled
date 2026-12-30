#ifndef MEMMAP_H
#define MEMMAP_H

/* Fixed addresses of the PS1 memory map. Every entry is an integer constant, never a pointer: a pointer-typed
 * value changes how cc1 orders the operands of an address add. Code that has to dereference one converts it
 * at the point of use with MEMMAP_PTR, so the native port can redefine that one macro to translate the
 * address instead of casting it. */

#ifdef VERSION_PC
#include "ps1ptr.h"
/* the native port translates: ps1_to_host covers both the RAM image and the scratchpad range (docs/PLAN.md 2.7) */
#define MEMMAP_PTR(addr) ps1_to_host((u32)(addr))
#else
#define MEMMAP_PTR(addr) ((void *)(addr))
#endif

/* the 2 MB of main RAM and its three mirrors (KUSEG is the physical address, KSEG0 the cached and KSEG1 the uncached
 * view; the native port's ps1_to_host takes KSEG0 and KSEG1, see docs/pc-port.md) */
#define PS1_RAM_SIZE 0x200000
#define PS1_RAM_MASK (PS1_RAM_SIZE - 1)
/* psx-spx "Memory Map": the 2 MB of RAM are mirrored through the first 8 MB of each segment (the BIOS's RAM size setting, on by
 * default); the native port's ps1_to_host maps that whole window of KSEG0 and KSEG1 onto the image */
#define PS1_RAM_MIRROR_SIZE (4 * PS1_RAM_SIZE)
#define PS1_KUSEG_BASE 0x00000000
#define PS1_KSEG0_BASE 0x80000000
#define PC_START_TEXT 0x81000000u
#define PC_START_TEXT_SIZE 1024
#define PS1_KSEG1_BASE 0xA0000000

/* A pointer from a KUSEG (physical) address: code that masks a stored address to its low bits (the ordering-table link mask, PSX_TAG_ADDR_MASK) reads
 * through KUSEG on the PS1; the native port's ps1_to_host does not take KUSEG, so it reads the KSEG0 alias of the same word. */
#ifdef VERSION_PC
#define PS1_KUSEG_P(T, v) ((T *)ps1_to_host((u32)(v) | PS1_KSEG0_BASE))
#else
#define PS1_KUSEG_P(T, v) ((T *)(v))
#endif

/* the 1 KB data cache used as scratchpad RAM; the game also uses offsets above 0x400 (up to 0x1D80), so the native
 * port backs PS1_SCRATCH_SIZE bytes */
#define PS1_SCRATCH_BASE 0x1F800000
#define PS1_SCRATCH_SIZE 0x2000
#define SCRATCHPAD(off) (PS1_SCRATCH_BASE + (off))

/* the ends of the two backward sweeps of 0x560-byte records Model_draw_jointed_pools_unflagged hands to Model_draw_jointed_unflagged (4 and 16 records, highest first; the records are not
 * identified: the sweeps overlap the 0x5A4-byte pool at 0x800C3580 and the 0x3C0-byte pool at 0x8009F108 with another stride, docs/hard/hard-m7-lane4g.md) */
#define JOINTREC_A_END 0x800C4B00
#define JOINTREC_B_END 0x800A4708
/* the 32-byte fog-factor table (Fog_depth_factors) as a numeric address, for Model_draw_jointed_unflagged only ([M27] exception, user 2026-12-03 TG1-Q1 (b)) */
#define FOG_FACTOR_TABLE 0x800C0DC0
/* the word that holds the draw timers' last VSync(1) reading (the symbol Draw_timer_last) as a numeric address, for the split macro PS1_DRAW_TIMER_LAST
 * (include/ps1ops.h) only: the original holds this address in a saved register as a lui/ori constant ([M27] exception, user 2026-12-03 FP6S-Q1 (a)) */
#define DRAW_TIMER_LAST 0x800D9BE4

/* the last word addresses Debug_move_memory_cursor accepts for its cursor: 0x80 bytes below the end of RAM, and the end of the scratchpad's first 0x380 bytes */
#define PS1_KSEG0_CURSOR_LIMIT 0x801FFF80
#define PS1_SCRATCH_CURSOR_LIMIT 0x1F800380

/* The overlay windows: the SHL arm-weapon overlays load at 0x800D8800, the stage overlays at 0x80100000, SUPPORT at 0x801D8000. An
 * address from here to the end of RAM names overlay code (or data), not main's: pc_ps1_fn's table covers main only (R4). */
#define PS1_OVL_WINDOW_FIRST 0x800D8800
/* The two entries of the SUPPORT overlay that main's state 5 (Support_screen_state) calls: its start-up and its per-frame step (the answer in the s16 it returns). */
#define SUPPORT_INIT_FN 0x801D8130
#define SUPPORT_FRAME_FN 0x801D816C
/* The marker-object maker of the stage-19 overlay (Stg_particle_emitter_spawn_warmed, func_8010E99C, src/ovl/st19/awards_and_effects.c): the PC hook marker_make calls it through this address (src/pc/runtime/hooks.c). */
#define ST19_MARKER_MAKE_FN 0x8010E99C
/* func_80118708 of the stage-6 overlay (src/ovl/st06/flyers_and_routes.c): the PC hook st06_ray_hit calls it through this address (src/pc/runtime/hooks.c). */
#define ST06_RAY_HIT_FN 0x80118708
/* Stg_spawn_type_0B of the stage-18 overlay (src/ovl/st18/takeoff.c): main's Scene_make_takeoff_pool_slot calls it when its record's state word is 0xA; the PC hook st18_pool_slot_make calls it through this address. */
#define ST18_POOL_SLOT_MAKE_FN 0x80101D94
/* The SUPPORT overlay's 4 KB work area at the top of its window: its start-up (Support_init) zeroes the words from SUPPORT_WORK_FIRST to SUPPORT_WORK_LAST inclusive; who uses it is not traced. */
#define SUPPORT_WORK_FIRST 0x801EF000
#define SUPPORT_WORK_LAST 0x801EFFFC
/* The SUPPORT overlay's state block (0xA4 bytes in the overlay's data, 0x801DC208..0x801DC2AB): its start-up zeroes the words from SUPPORT_STATE_FIRST to SUPPORT_STATE_LAST inclusive.
 * The first byte (Support_state_block) selects the handler. Its per-frame answer is the halfword Support_screen_result at +8.
 * Support_model_b_anim_request is the halfword at +0x94. Support_pending_screen_result is the byte at +0xA0. */
#define SUPPORT_STATE_FIRST 0x801DC208
#define SUPPORT_STATE_LAST 0x801DC2A8
/* The stage overlay window's first address: once a chunk is loaded there, its first word is the chunk's id (0x14 is the title's). */
/* Six words at the stage's fixed draw list (the +0x18 words of the record at 0x801F6030): each the address of a header (size byte, then the count in units of two and
 * the eight-byte items) that Light_fixed_models lights. Who writes the words is not traced. */
#define DRAW_LIST_FIRST 0x801F6048
/* The model block (form [header, n words, pairs...], run by Model_draw_block_mode1) that the scene set-up Scene_view_draw runs after copying its two scratchpad blocks; contents not identified. Name tentative. */
#define SCENE_MODEL_BLOCK 0x801F6080
#define PS1_STAGE_WINDOW 0x80100000

/* The animation tables Actor_anim_select indexes by animation number (a word each, the PS1 address of that animation's entry table); the
 * number's high nibble picks the table: 0-3, 4-5 (two tables, chosen by a record flag), 6-7 (same), else the last. Names tentative. */
#define ANIM_TABLE_0 0x800D9D00
#define ANIM_TABLE_4A 0x800DC300
#define ANIM_TABLE_4B 0x800DC780
#define ANIM_TABLE_6A 0x800DCB80
#define ANIM_TABLE_6B 0x800DD000
#define ANIM_TABLE_8 0x800DB800

/* The pose-frame tables Actor_anim_decode_frames indexes by animation number (a word each, the PS1 address of that animation's table of frames); the
 * number's high nibble picks the table like ANIM_TABLE_*. Names tentative. */
#define POSE_TABLE_0 0x800DD604
#define POSE_TABLE_4A 0x800ED600
#define POSE_TABLE_4B 0x800EF600
#define POSE_TABLE_6A 0x800F1600
#define POSE_TABLE_6B 0x800F3600
#define POSE_TABLE_8 0x800E9600
/* The word at this address holds the PS1 address of the table of 8-byte bone vectors Actor_pose_build passes to Actor_bone_pose_build. */
#define POSE_BONES_PTR 0x800DD600

/* The game's four kernel-thread slots and their stacks, resident in the top of main RAM (docs: src/main/game.c,
 * ThreadSlot): the routine table, the 0x80-byte slots, the word holding the address of the running slot, four
 * 0x400-byte stacks. */
#define THREAD_ROUTINES 0x801F8000
#define THREAD_SLOTS 0x801F8100
#define THREAD_SLOTS_LAST_BYTE 0x801F82FF
#define THREAD_CURRENT 0x801F8300
#define THREAD_STACKS 0x801FEC00

/* The stage archive's STG chunk (include/stagedata.h) at its fixed load address; Map_draw_queued_tiles reads a pointer from its word +0x18. */
#define STAGE_STG 0x80194000

/* An address outside the PS1's memory (a store there faults): Table_lookup_entry writes zero to it when its entry lookup finds nothing, a
 * deliberate crash. The native port's ps1_to_host aborts on it, which is the same loud stop.
 * User 2026-11-30 FM8-R R3: no game variable lives here, so M27 does not apply. */
#define ENTRY_NOT_FOUND_TRAP 0x87654321

/* The block (inclusive last byte) of main RAM the stage main step clears with Memory_range_zero when it loads a new sound bank
 * (a 0x6000-byte work area inside the stage overlay window; its contents are not identified). */
#define STAGE_CLEAR_FIRST 0x8015C000
#define STAGE_CLEAR_LAST 0x80161FFC

/* The stage archive's IDX chunk (include/stagedata.h, an array of 12-byte IdxRecord, record 0 null) at its fixed load address; the same
 * address as STAGE_CLEAR_FIRST, which is how the stage clear reaches it. func_80115A88 reads the node word of record n. */
#define STAGE_IDX 0x8015C000

/* The stage archive's HED chunk (include/stagedata.h, HedRecord pairs up to a {0, 0} terminator) at its fixed load address;
 * Stage_hed_find_node looks a key up in it. */
#define STAGE_HED 0x8013A000

/* The stage archive's HD2 chunk (include/stagedata.h, HedRecord pairs as in HED) at its fixed load address; Tile_draw_by_depth and
 * Map_draw_queued_tiles read the node word of its record (tile >> 2) & 0x1F for a tile with bit 7 set. */
#define STAGE_HD2 0x80139F00

/* The message data in the stage window that the stage overlays' request wrapper Moji_start_stage_message hands to the text starter Moji_start_slot_message
 * (contents not identified). Name tentative. */
#define STAGE_MSG_DATA 0x80153000

/* The text the SUPPORT screen's first step hands to the text starter Moji_start_slot_message (the address is in the window of the SUPPORT overlay's data; what it holds
 * is not identified). Name tentative. */
#define SUPPORT_TEXT 0x801E4000
/* The SUPPORT screen's first command buffer (its word at +0 is a command, the byte at +8 selects a handler; the second buffer is 0x801EE800). Name tentative. */
#define SUPPORT_CMD_A 0x801EE000
/* The second one (same layout as the first). Name tentative. */
#define SUPPORT_CMD_B 0x801EE800

/* The 0x400-byte block just below it that the actor pool reset (Pool_reset_actor_pools) clears (contents not identified). */
#define STAGE_CLEAR_LOW_FIRST 0x8015BC00
#define STAGE_CLEAR_LOW_LAST 0x8015BFFC

/* The table (a count word, then entries) the entry lookup Table_lookup_entry searches for the stage-bank wrapper Table_lookup_entry_stage (contents not
 * identified; the other two wrappers use 0x80190000 and 0x801F2000). Name tentative. */
#define ENTRY_TABLE_STAGE 0x8016C000

/* The same lookup's table for the wrapper Table_lookup_entry_alt, whose only caller found so far is st05's St05_init_landing_actor (a stage object whose byte +3 is 1). Name tentative. */
#define ENTRY_TABLE_ALT 0x80190000
#define ENTRY_AREA_BELOW 0x8018FFFF /* the last address below the entry area that starts at ENTRY_TABLE_ALT: Pool_free_below_entry_area tests the pointer words of the pool records against it */

/* The same lookup's table for the wrapper Table_lookup_entry_support, whose only callers are the SUPPORT overlay's weapon-list set-up. Name tentative. */
#define ENTRY_TABLE_SUPPORT 0x801F2000

/* The message data the START screen's second step hands to the text starter Moji_start_slot_message (entry 0x1D) right after it has queued the read of file 0x16 of the file table
 * (Start_buster_screen_step; the address is the one the SUPPORT table above uses, so it is most likely where the file lands; contents not identified). Name tentative. */
#define START_TEXT 0x801F2000

/* Two 16-byte actor texture descriptors passed to Actor_texture_apply_uv_offset.
 * Each points to paired flat-textured triangle and quad packets. */
#define SHIFT_BLOCK_A 0x800F7820
#define SHIFT_BLOCK_B 0x800F7830

/* The chunk loader (Cd_state_read_chunks): sound banks (VAB) are kept in slots of 0x1820 bytes from VAB_AREA; sequence data
 * (record types 7 and 8) goes to addresses relative to SEQ_AREA. Names tentative. */
#define VAB_AREA 0x8014B000
#define SEQ_AREA 0x8013B000

/* The BIOS kernel's variables the game reads through KUSEG (`lw rX, 0x108($zero)`, so offsets into ps1ram, not KSEG0 addresses): the
 * word at 0x108 points to the process control block (word 0 of it: the current thread's TCB), the word at 0x110 to the table of thread
 * control blocks (the game steps through it 0xC0 bytes at a time). The native port keeps its own copy of the block at
 * PS1_KERNEL_BLOCK (docs/pc-port/kernel-and-events.md, "Kernel and events"): the PCB, then the TCB table. C code reads the words through their KSEG0
 * alias, MEMMAP_PTR(PS1_KSEG0_BASE + PS1_KVAR_TCB): ps1_to_host takes only KSEG0/KSEG1 and the scratchpad. */
#define PS1_KVAR_PCB 0x108
#define PS1_KVAR_TCB 0x110
#define PS1_KERNEL_BLOCK 0x80000800

/* LOGO.EXE's streaming buffers (src/logo/main.c) */

/* two banks of 0x25800 bytes (a 320x240 16bpp frame each), loaded in 20 strips of 0x1E00 */
#define LOGO_FRAME_BUF 0x80140000
/* two run-length buffers of 0x10000 bytes (bitstream for DecDCTvlc, input of DecDCTin), alternating */
#define LOGO_MDEC_BUF 0x80120000
/* four banks of 0x8000 bytes: the sectors of one frame are gathered here */
#define LOGO_STRIP_BUF 0x80100000
/* one CD sector (2048 bytes) is read here: a 32-byte header, then 2016 bytes of data */
#define LOGO_SECTOR_BUF 0x800F0000

/* The table at the start of the stage chunk's data (loaded with the stage; include/ovl/stgrect.h): one 8-byte entry per title-controller
 * entry D_800C1B61, read by the overlays' draw set-up (x, y, w, h bytes, then a word). Name tentative. */
#define STAGE_RECT_TABLE 0x80164004

/* The crash screen's two 0x20000-byte primitive banks (Debug_draw_crash_screen stores CRASH_PRIM_BUF + (buffer << 17) at scratchpad +0x70;
 * the second bank is 0x801D8000). */
#define CRASH_PRIM_BUF 0x801B8000

#endif /* MEMMAP_H */
