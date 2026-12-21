#ifndef SCENEREC_H
#define SCENEREC_H

#include "common.h"
#include "ps1ptr.h"

/* The scene record, 0xA8 bytes (PS1-layout): Scene_work (0x800C4C48, docs/key-facts.md; main's bss has it from D_800C4C48 up to the next
 * object D_800C4CF0) and the st01/st03/st05/st07 title controller record at D_800989F8, which has the same layout. One type since
 * m7-frenb1 (plan 2 row P1, the user's YES of 2026-12-18 to merging TitleCtl and SceneRec): TitleCtl (include/ovl/titlectl.h), StgHdlRec and
 * StgStepHdl (include/ovl/stgrec.h) and StgOwnerRec (include/ovl/st0a_decls.h) are other names of it. Where those views named the same
 * bytes differently, the merged member keeps SceneRec's name (TitleCtl `cb` and StgHdlRec/StgStepHdl `fA4` are fA4, StgHdlRec `countdown`
 * is f0C, TitleCtl obj/f28/f2C/obj2/f34..f50/f60 and StgHdlRec `link30` are slots[]); at +4 SceneRec's word could not cover TitleCtl's
 * bytes (their loads are lbu), so the bytes keep TitleCtl's names.
 * func_8001DDE4 (main's scene set-up) sets f00 = 1 and f01 = the mode (Scene_mode), clears the word at +4 (D_800C4C4C, the state),
 * f08..f0B, f0C, f10, f14, f18, f1C and fA4, and clears the 16 slot words. Main keeps its own scalar declarations (Scene_mode ...
 * Scene_script_record_address); the overlays read the record through their own `extern u8 D_800C4C48[]` with a `(SceneRec *)D_800C4C48`
 * view, or through the alias Scene_work (include/scene.h). Every address word is C1 (a PS1 address, followed with PS1_P). */
typedef struct {
    u8 active;          /* 0x00: 1 while the scene runs (set at set-up; the overlays clear it to end the scene) */
    u8 mode;          /* 0x01: the mode (Scene_mode) */
    u8 pad02[2];
    u8 state;        /* 0x04: the state byte (TitleCtl's; main clears the word D_800C4C4C) */
    u8 sub;          /* 0x05: the sub-state of a state */
    u8 f06;          /* 0x06 */
    u8 f07;          /* 0x07 (StgOwnerRec's f7) */
    u8 first_selector;          /* 0x08: the script record's byte 8 (D_800C4C50); 0xFF = no callback in the title controller */
    u8 second_selector;          /* 0x09: the script record's byte 9 (D_800C4C51) */
    u8 f0A;          /* 0x0A (D_800C4C52) */
    u8 f0B;          /* 0x0B (D_800C4C53), a frame counter in the title controller */
    s32 countdown;         /* 0x0C (D_800C4C54): a countdown in st00, st01, st03 and the stage start steps (StgHdlRec's `countdown`) */
    s32 record_frames;         /* 0x10: the scene counter word (D_800C4C58) */
    s32 script_total_frames;         /* 0x14: Scene_script_total_frames */
    s32 script_first_selector_frames;         /* 0x18: Scene_script_first_selector_frames */
    s32 script_second_selector_frames;         /* 0x1C: Scene_script_second_selector_frames (the stage triggers read it) */
    u8 pad20[4];
    u32 slots[16];   /* 0x24: C1, the slot table Scene_slot_actors (0x800C4C6C): object addresses, filled by Scene_alloc_actor_for_slot;
                      * slots[0] is the title's sprite object, slots[3] the link st02's scene handlers and st12 read */
    u32 f64;         /* 0x64: C1, an effect record (st00 passes it to Pool_release_small_effect) */
    u8 pad68[0x38];
    u32 fA0;         /* 0xA0: C1, the record St17_alloc_kind_effect makes for st17's linked object */
    u32 script_record;         /* 0xA4: C1, Scene_script_record_address: the script record (in the title controller St01_title_scene_cues:
                      * {u8 first; pad; u32 per-frame code; ...}; for the stage handlers a table of handler addresses) */
} SceneRec;
PS1_LAYOUT(SceneRec, 0xA8);

#endif /* SCENEREC_H */
