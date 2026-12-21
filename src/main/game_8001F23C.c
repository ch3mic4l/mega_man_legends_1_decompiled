#include "common.h"
#include "ps1ptr.h"
#include "ps1ops.h"
#include "vararg.h"
#include "debugtext.h"
#include "objhdr.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "psyq/libetc.h"
#include "gte.h"
#include "playerpos.h"
#include "bearing.h"
#include "meshdraw.h"
#include "scene.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "actorhit.h"
#include "gamehelpers.h"
#include "cdqueue.h"
#include "stgmodel.h"

extern u8 Stage_request_stage[], Stage_request_entry[]; /* the request bytes (include/stgreq_ids.h declares them as u8 scalars): unsized here, a scalar goes gp-relative under -G32 and the bytes lie out of the gp window */

/* DATA-OK: code, not data. The hex literals here are field offsets, scratchpad addresses, masks and GTE register numbers; the unit passed the
 * hygiene check's 1024-literal limit as more of its functions became C. */

/* The parts of Game_work (PS1-layout, 0x210 bytes) this file's routines touch (Stage_main_step, Stage_sync_player_sounds). */
typedef struct {
    u8 pad0[0x50];
    u8 mode;    /* 0x50: Game_work's mode byte (Stage_main_step: modes 5, 6 and 0xF leave b64/b65 alone) */
    u8 pad51[0x11];
    u16 frames; /* 0x62: counted up once per Stage_main_step */
    u8 b64;
    u8 b65;
    u8 pad66[0x2];
    s16 sound_bank;    /* 0x68 */
    s16 sound_entry;   /* 0x6A */
    u8 pad6C[0x4];
    s16 sound_last[3]; /* 0x70: the sound id last queued for each of Stage_sync_player_sounds's three settings */
    u8 pad76[0x8];
    u8 b7E;      /* 0x7E: cleared by Stage_enter_selected_area */
    u8 pad7F[0xF5];
    u32 tbl[16]; /* 0x174 */
    u8 pad1B4[0x5C];
} StepWork;
PS1_LAYOUT(StepWork, 0x210);
extern StepWork Game_work; /* Game_work */

typedef void StepFn(void);
extern s8 Game_stage[]; /* one byte; incomplete array keeps absolute addressing */
extern u8 D_800C1B92[]; /* inside Game_work (+0x82) */
extern s16 Stage_loaded_sound_entry[]; /* Game_work's sound_entry (+0x6A) by its own symbol, as Stage_enter_selected_area reads it */
extern u16 Stage_reverb_presets[]; /* per stage */
extern u32 Stage_sound_banks[]; /* per stage: PS1 address of an s16 array (bank id, then one id per entry point) */
extern u32 Stage_overlay_init_handlers[]; /* per stage: PS1 code address of the stage's step */
void Stage_refresh_entry_tables(void);
void Sound_select_reverb_preset(s32 preset_index);
void Memory_range_zero(void *first, void *last);
void Cd_yield_until_idle(s32 unused_mode);
void Stage_idx_hed_init(void);
void Stage_idx_apply_choices(void);
void Scene_transition_reset(s32 mode);
void Stage_image_set_stp_bits(void);

/* MATCHING (m7-swfix18; was FUNCTIONAL): the sound-bank ids are Game_work fields (sound_bank, sound_entry), the last bank is read before the
 * stage's bank table, the table address is read again for the entry's id, the stage variable is the clear loop's counter and the mode byte is
 * copied into the id variable (the last two from a permuter run). Measured in place (temporary edits, `tools/diff.py Stage_main_step`): the old C
 * 23 differing lines, 388 vs 396 B; the fields and the table read twice 15 lines, 400 vs 396 B; the last bank read first 4 lines (the loop
 * counter's register); the loop on the stage variable alone 15 lines (s0/s1 swapped; no declaration order of the five locals changes it);
 * both: MATCH. */
/* The stage main step: run the stage's set-up, load its sound bank when it changed, call the stage's step, then count
 * the frame and clear the eight-word table in Game_work. */
s32 Stage_main_step(void) {
    s32 stage = Game_stage[0];
    s32 entry = D_800C1B61[0];
    s32 id, snd, last;
    u8 mode; /* the mode byte, read once for both tests (as s32 or u32: 15 differing lines, formlint) */
    StepWork *w = &Game_work;

    Stage_refresh_entry_tables();
    Sound_select_reverb_preset(Stage_reverb_presets[stage]);
    last = Game_work.sound_bank;
    id = PS1_P(s16, Stage_sound_banks[stage])[0];
    if (last != id) {
        Game_work.sound_bank = id;
        Memory_range_zero(MEMMAP_PTR(STAGE_CLEAR_FIRST), MEMMAP_PTR(STAGE_CLEAR_LAST));
        Cd_enqueue_6(id);
        snd = PS1_P(s16, Stage_sound_banks[stage])[entry + 1];
        Game_work.sound_entry = snd;
        if (snd >= 0) {
            Cd_enqueue_6(snd);
        }
        Cd_yield_until_idle(0);
        Stage_idx_hed_init();
        Stage_idx_apply_choices();
    }
    PS1_FN(StepFn, Stage_overlay_init_handlers[stage])();
    Scene_transition_reset(D_800C1B92[0] & 1);
    w->frames++;
    mode = w->mode;
    id = mode;
    if ((u32)(id - 5) >= 2 && (s8)mode != 0xF) {
        w->b65 = 1;
        w->b64 = 1;
    }
    for (stage = 7; stage >= 0; stage--) {
        w->tbl[stage] = 0;
    }
    Stage_image_set_stp_bits();
    return 0;
}

extern s8 D_800C356C[]; /* beyond the gp window: an incomplete array only so the NON_MATCHING build links */
extern u8 D_800C4C48[];
extern u32 Stage_overlay_entry_handlers[]; /* per stage: PS1 code address of the stage's step */
void Pool_apply_flags(s32 a, s32 b);
void Pool_flush_pending_frees(void);
void Stage_reset_low_work(void);
void Hit_queues_reset(void);
void Nearobj_state_clear(void);
void Debug_menu_clear_root_word(void);
void Fade_build_darkened_palettes(void);

/* Dispatches the current stage overlay entry and resets transient work for the new area.
 * While the area ID is valid, requests its sound file and refreshes shared pools.
 * Updates the player mode bytes, then clears low stage work, hit queues and near-object state. */
s32 Stage_enter_selected_area(void) {
    s32 stage = Game_stage[0];
    s32 area_index = D_800C1B61[0];
    StepWork *work = &Game_work;
    PL_WORK *player = (PL_WORK *)Player_work;
    s32 sound_id;

    Stage_refresh_entry_tables();
    if (D_800C356C[0] != -1) {
        sound_id = PS1_P(s16, Stage_sound_banks[stage])[area_index + 1];
        if (sound_id >= 0 && work->sound_entry != sound_id) {
            Cd_enqueue_6(sound_id);
            work->sound_entry = sound_id;
        }
        Stage_sync_player_sounds();
        Cd_yield_until_idle(0);
        Pool_apply_flags(0x3FE, 0x80);
        Pool_flush_pending_frees();
    }
    PS1_FN(StepFn, Stage_overlay_entry_handlers[stage])();
    if (D_800C4C48[0] == 0) {
        *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74)) = 0;
        if (D_800C356C[0] != -1) {
            PS1_SET_BYTE_QUAD(player->kind, player->f09, player->f0A, player->f0B, 0, 0, 0, 0);
            player->fBD &= 0xBF;
        }
    }
    if (*(s8 *)&player->f44E >= 0) { /* signed loads (lb), as the asm; NEEDED: the plain reread changes 20 listing lines, 440 -> 452 B */
        if (*(s8 *)&player->f44E != 0) {
            if (player->f44F != 0) {
                player->f170 = player->f172;
            } else {
                player->f170 = 0;
            }
            player->f171 = player->f173;
        } else {
            player->f170 = 0;
            player->f171 = 0;
        }
    }
    Stage_reset_low_work();
    Hit_queues_reset();
    Nearobj_state_clear();
    Debug_menu_clear_root_word();
    Fade_build_darkened_palettes();
    work->b7E = 0;
    Sce_flag_clear(0x1FF);
    return 0;
}

/* Queues the stage entry file with Cd_enqueue_6. With the corresponding flags set, frees entry-area pools first and records the ID at
 * Game_work +0x6A. The halfword parameter agrees with the original's narrowing before the store and the call. */
void Stage_queue_sound_entry(s16 sound_id, s32 free_entry_pools, s32 remember_entry) {
    if (free_entry_pools) {
        Pool_free_below_entry_area();
    }
    if (remember_entry) {
        Stage_loaded_sound_entry[0] = sound_id;
    }
    Cd_enqueue_6(sound_id);
}

extern s8 Player_headgear_setting[], D_800B5322[]; /* Player_work bytes (outside the gp window: []) */
extern u8 Player_start_setting_flags[];
extern s16 Stage_player_headwear_sound_ids[], Stage_player_mode_sound_ids[], Stage_player_slot_sound_ids[]; /* sound ids by a Player_work setting */

/* MATCHING (m7-swfix18; was FUNCTIONAL): the three ids last requested are Game_work fields (StepWork.sound_last, +0x70/+0x72/+0x74), not
 * objects of their own: cc1 keeps the address of the first in a register (lui/addiu, its load and the store through it) and reaches the
 * other two by lui each time only when all three are members of the one Game_work record. As three []-declared objects (Game_sound_last_headwear/82/84)
 * the C was 19 differing lines, 212 vs 224 B (cc1 put all three addresses in a register). */
/* Keeps three sound ids in step with the player's settings (the bytes at Player_headgear_setting, Player_start_setting_flags (halved) and D_800B5322, the last only
 * from 2 on): when the id the setting selects differs from the one last requested, remembers it and queues it with Cd_enqueue_6. */
void Stage_sync_player_sounds(void) {
    s32 id;

    id = Stage_player_headwear_sound_ids[Player_headgear_setting[0]];
    if (Game_work.sound_last[0] != id) {
        Game_work.sound_last[0] = id;
        Cd_enqueue_6(id);
    }
    id = Stage_player_mode_sound_ids[(s8)Player_start_setting_flags[0] >> 1]; /* the setting is a signed byte read as u8 (without the (s8): 11 differing lines, 224 -> 216 B) */
    if (Game_work.sound_last[1] != id) {
        Game_work.sound_last[1] = id;
        Cd_enqueue_6(id);
    }
    if (D_800B5322[0] >= 2) {
        id = Stage_player_slot_sound_ids[D_800B5322[0]];
        if (Game_work.sound_last[2] != id) {
            Game_work.sound_last[2] = id;
            Cd_enqueue_6(id);
        }
    }
}

extern s16 Stage_loaded_sound_bank[]; /* the loaded sound-bank id */
extern s16 Stage_loaded_sound_entry[]; /* the second id */
extern u32 Stage_sound_banks[]; /* per stage: PS1 address of an s16 array (bank id, then one id per entry point) */

/* The requested stage selects a bank and one file ID per entry point.
 * Queue the bank first if it differs from the loaded bank. Once the bank
 * is loaded, skip absent entry files and the already loaded entry file. */
void Stage_queue_sound_file(void) {
    s16 *stage_sound_ids = PS1_P(s16, Stage_sound_banks[Stage_request_stage[0]]);
    s32 id = stage_sound_ids[0];
    s32 entry = Stage_request_entry[0];

    if (Stage_loaded_sound_bank[0] == id) {
        id = stage_sound_ids[entry + 1];
        if (id < 0 || Stage_loaded_sound_entry[0] == id) {
            return;
        }
    }
    Cd_enqueue_7_file(id);
}

typedef void StageFn(void);
extern s8 Game_stage[]; /* one byte; incomplete array keeps absolute addressing */
extern u32 Stage_entry_setup_handlers[]; /* per stage: PS1 code address of the stage's routine */
void Stage_copy_halfwords(s32 stage);

/* Refreshes the stage's configured halfword lists before running the stage-specific callback in Stage_entry_setup_handlers
 * (the Stage_set_*_sound_id(s) setters, or Stage_idle_entry_setup for stages without one).
 * Both variants of the main stage step call this before their scene logic. */
void Stage_refresh_entry_tables(void) {
    Stage_copy_halfwords(Game_stage[0]);
    PS1_FN(StageFn, Stage_entry_setup_handlers[Game_stage[0]])();
}

typedef struct {
    s32 count; /* halfwords to copy */
    u32 src;   /* PS1 address */
    u32 dst;   /* PS1 address */
} StageCopy;
PS1_LAYOUT(StageCopy, 12);
extern StageCopy Stage_halfword_copies[]; /* per stage */

/* Copy the stage's list of halfwords from its source to its destination. */
void Stage_copy_halfwords(s32 stage) {
    s32 i;

    /* as the asm, the source and destination words are loaded again for every element, before the halfword is read and stored, the count after
     * (through a StageCopy pointer cc1 keeps the record's address in a register: 24 lines) */
    for (i = 0; i < Stage_halfword_copies[stage].count; i++) {
        u16 *src = PS1_P(u16, Stage_halfword_copies[stage].src);
        u16 *dst = PS1_P(u16, Stage_halfword_copies[stage].dst);

        dst[i] = src[i];
    }
}

/* Empty. The per-stage routine of stages 0-2 (Stage_entry_setup_handlers words 0-2) and an ObjCall handler (Actor_kind_handlers[4], [9] and [13], the words at
 * 0x80089830, 0x80089844 and 0x80089854); the argument is unused. Effect_kind_handlers's own low words hold it too, but its dispatcher indexes it only
 * by kinds 0x80 and up, which never reach them. */
void Stage_idle_entry_setup(ObjHdr *h) {
}

extern s8 D_800C1B62[]; /* inside Game_work (+0x52); unsized so it is not addressed through $gp */
extern s16 Stage_cardon_forest_bank_id, Stage_cardon_forest_entry_0_sound_id, Stage_cardon_forest_entry_1_sound_id, Stage_cardon_forest_entry_2_sound_id; /* the Cardon Forest bank and first three entry file IDs */
/* Chooses the Cardon Forest bank and first three entry file IDs by the saved selector at Game_work +0x52: 0 stores 0x32 or, with scenario flag 0xC clear, 0x31 in the first halfword and
 * leaves the other three; 1 stores 0x32 and 0x36 in the three; 2..5 0x32 and 0x34; anything else (negative, 6 and up) 0x32 and 0x35.
 * A switch, as its sibling Stage_set_city_hall_sound_ids (an if-chain lays the arms out in another order: 18 differing lines). */
void Stage_set_cardon_forest_sound_ids(void) {
    switch (D_800C1B62[0]) {
    case 0:
        if (Sce_flag_test(0xC) != 0) {
            Stage_cardon_forest_bank_id = 0x32;
        } else {
            Stage_cardon_forest_bank_id = 0x31;
        }
        break;
    case 1:
        Stage_cardon_forest_bank_id = 0x32;
        Stage_cardon_forest_entry_2_sound_id = 0x36;
        Stage_cardon_forest_entry_1_sound_id = 0x36;
        Stage_cardon_forest_entry_0_sound_id = 0x36;
        break;
    case 2:
    case 3:
    case 4:
    case 5:
        Stage_cardon_forest_bank_id = 0x32;
        Stage_cardon_forest_entry_2_sound_id = 0x34;
        Stage_cardon_forest_entry_1_sound_id = 0x34;
        Stage_cardon_forest_entry_0_sound_id = 0x34;
        break;
    default:
        Stage_cardon_forest_bank_id = 0x32;
        Stage_cardon_forest_entry_2_sound_id = 0x35;
        Stage_cardon_forest_entry_1_sound_id = 0x35;
        Stage_cardon_forest_entry_0_sound_id = 0x35;
        break;
    }
}

INCLUDE_RODATA("asm/us/main/nonmatchings/game_8001F23C", D_800102B0);

extern s16 Stage_apple_market_bank_id, Stage_apple_market_entry_0_sound_id;

/* Chooses the Apple Market sound bank and first entry file ID by the saved selector at Game_work +0x52.
 * Selector 0 uses scene flags 6 and 0x59 to choose the bank and leaves the entry alone. Other selectors set both IDs. */
void Stage_set_apple_market_sound_ids(void) {
    switch (D_800C1B62[0]) {
    case 0:
        if (Sce_flag_test(6) != 0 && Sce_flag_test(0x59) == 0) {
            Stage_apple_market_bank_id = 0x3D;
        } else {
            Stage_apple_market_bank_id = 0x3C;
        }
        break;
    case 1:
        Stage_apple_market_bank_id = 0x3C;
        Stage_apple_market_entry_0_sound_id = 0x3F;
        break;
    case 2:
    case 3:
        Stage_apple_market_bank_id = 0x3C;
        Stage_apple_market_entry_0_sound_id = 0x40;
        break;
    case 4:
    case 5:
        Stage_apple_market_bank_id = 0x3C;
        Stage_apple_market_entry_0_sound_id = 0x41;
        break;
    case 11:
        Stage_apple_market_bank_id = 0x3C;
        Stage_apple_market_entry_0_sound_id = 0x43;
        break;
    default:
        Stage_apple_market_bank_id = 0x3C;
        Stage_apple_market_entry_0_sound_id = 0x42;
        break;
    }
}

extern s16 Stage_downtown_entry_0_sound_id;
/* Chooses the first Downtown entry file ID from the scene flags: 0x4F when Sce_flag_test(0x204) is set and
 * Sce_flag_test(0x206) is clear; else 0x4E when 0x212 is set and 0x213 is clear; else 0x4C when
 * 0x200 is set; else by the s8 D_800C1B62[0]: 0 gives 0x4B when flag 2 is set and flag 1 is clear,
 * otherwise 0x4A; 1 gives 0x4D; 2 to 5 give 0x50; 6 and 7 give 0x51; 11 gives 0x53; any other
 * value gives 0x52. */
void Stage_set_downtown_entry_sound_id(void) {
    s32 sound_id;

    if (Sce_flag_test(0x204) != 0 && Sce_flag_test(0x206) == 0) {
        sound_id = 0x4F;
    } else if (Sce_flag_test(0x212) != 0 && Sce_flag_test(0x213) == 0) {
        sound_id = 0x4E;
    } else if (Sce_flag_test(0x200) != 0) {
        sound_id = 0x4C;
    } else {
        switch (D_800C1B62[0]) {
        case 0:
            if (Sce_flag_test(2) != 0 && Sce_flag_test(1) == 0) {
                sound_id = 0x4B;
            } else {
                sound_id = 0x4A;
            }
            break;
        case 1:
            sound_id = 0x4D;
            break;
        case 2:
        case 3:
        case 4:
        case 5:
            sound_id = 0x50;
            break;
        case 6:
        case 7:
            sound_id = 0x51;
            break;
        case 11:
            sound_id = 0x53;
            break;
        default:
            sound_id = 0x52;
            break;
        }
    }
    Stage_downtown_entry_0_sound_id = sound_id;
}

extern s16 Stage_city_hall_entry_0_sound_id, Stage_city_hall_entry_2_sound_id; /* the first and third City Hall entry file IDs */
/* Chooses the first and third City Hall entry file IDs by the saved selector at Game_work +0x52: 0 stores 0x59 in the first and, by scenario flag 0x630, 0x61 or 0x5F in the second; 1 stores 0x5A in the
 * first; 2..5 0x5B; anything else (negative, 6 and up) 0x5C. */
void Stage_set_city_hall_sound_ids(void) {
    switch (D_800C1B62[0]) {
    case 0:
        Stage_city_hall_entry_0_sound_id = 0x59;
        if (Sce_flag_test(0x630) != 0) {
            Stage_city_hall_entry_2_sound_id = 0x61;
        } else {
            Stage_city_hall_entry_2_sound_id = 0x5F;
        }
        break;
    case 1:
        Stage_city_hall_entry_0_sound_id = 0x5A;
        break;
    case 2:
    case 3:
    case 4:
    case 5:
        Stage_city_hall_entry_0_sound_id = 0x5B;
        break;
    default:
        Stage_city_hall_entry_0_sound_id = 0x5C;
        break;
    }
}

extern s8 D_800C1B62[]; /* inside Game_work (+0x52); unsized so it is not addressed through $gp */
extern u16 Stage_attract_demo_entry_5_sound_id, Stage_attract_demo_entry_6_sound_id, Stage_attract_demo_entry_7_sound_id, Stage_attract_demo_entry_8_sound_id; /* four consecutive halfwords, set to the same value */
/* MATCHING (m7-swfix19; was FUNCTIONAL, 6 lines off): each branch stores its own constant four times, and cc1 merges the two tails of stores
 * into one (the value in v0). One value local stored once (a ?:, if/else or a switch) keeps the value in a0 instead: 6 differing lines. */
/* Sets sound file IDs for attract-demo entry indices 5 through 8 to 0x67 when the saved selector at Game_work +0x52 is 6, else to 0x66. */
void Stage_set_attract_demo_sound_ids(ObjHdr *unused) {
    if (D_800C1B62[0] == 6) {
        Stage_attract_demo_entry_8_sound_id = 0x67;
        Stage_attract_demo_entry_7_sound_id = 0x67;
        Stage_attract_demo_entry_6_sound_id = 0x67;
        Stage_attract_demo_entry_5_sound_id = 0x67;
    } else {
        Stage_attract_demo_entry_8_sound_id = 0x66;
        Stage_attract_demo_entry_7_sound_id = 0x66;
        Stage_attract_demo_entry_6_sound_id = 0x66;
        Stage_attract_demo_entry_5_sound_id = 0x66;
    }
}

extern s16 Stage_uptown_entry_0_sound_id;
/* Chooses Uptown's first entry file ID from the saved selector at Game_work +0x52: 0..5 gives 0x69, 6 and 7 give 0x6A, anything else (negative, 8 and up) 0x6B. */
void Stage_set_uptown_entry_sound_id(ObjHdr *unused) {
    s32 sound_id;

    switch (D_800C1B62[0]) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        sound_id = 0x69;
        break;
    case 6:
    case 7:
        sound_id = 0x6A;
        break;
    default:
        sound_id = 0x6B;
        break;
    }
    Stage_uptown_entry_0_sound_id = sound_id;
}

extern s16 Stage_clozer_woods_sub_gate_entry_0_sound_id;
/* Chooses the Clozer Woods sub-gate's first entry file ID from the saved selector at Game_work +0x52: 0 and 1 give 0x76, 2..5 give 0x77, anything else 0x78. */
void Stage_set_clozer_woods_sub_gate_entry_sound_id(ObjHdr *unused) {
    s32 sound_id;

    switch (D_800C1B62[0]) {
    case 0:
    case 1:
        sound_id = 0x76;
        break;
    case 2:
    case 3:
    case 4:
    case 5:
        sound_id = 0x77;
        break;
    default:
        sound_id = 0x78;
        break;
    }
    Stage_clozer_woods_sub_gate_entry_0_sound_id = sound_id;
}

extern s16 Stage_lake_jyun_entry_0_sound_id, Stage_lake_jyun_entry_2_sound_id, Stage_lake_jyun_entry_3_sound_id; /* the first, third and fourth Lake Jyun entry file IDs */
/* Chooses three Lake Jyun entry file IDs by the saved selector at Game_work +0x52 and the scenario flags 0x1C and 0x1B. With the byte 5: flag 0x1C stores 0x7A, 0x7C and -1 in the
 * three; else flag 0x1B stores -1 in all three; else the last two get 0x7A. Any other byte stores 0x7B in the last two and leaves the first. */
void Stage_set_lake_jyun_sound_ids(void) {
    s32 sound_id;

    if (D_800C1B62[0] == 5) {
        if (Sce_flag_test(0x1C) != 0) {
            Stage_lake_jyun_entry_0_sound_id = 0x7A;
            Stage_lake_jyun_entry_2_sound_id = 0x7C;
            Stage_lake_jyun_entry_3_sound_id = -1;
            return;
        }
        if (Sce_flag_test(0x1B) != 0) {
            Stage_lake_jyun_entry_3_sound_id = -1;
            Stage_lake_jyun_entry_2_sound_id = -1;
            Stage_lake_jyun_entry_0_sound_id = -1;
            return;
        }
        sound_id = 0x7A;
    } else {
        sound_id = 0x7B;
    }
    Stage_lake_jyun_entry_3_sound_id = sound_id;
    Stage_lake_jyun_entry_2_sound_id = sound_id;
}

extern s16 Stage_south_cardon_bank_id;
/* Chooses the South Cardon sound bank by the saved selector at Game_work +0x52: 1..3 give 0x82 while scene flag 0x30 is clear and 0x81
 * once it is set, anything else 0x81. The flag's answer goes into `sound_id` first, as in Music_set_stage1A_sequences: with a separate temporary it takes another register. */
void Stage_set_south_cardon_sound_bank(ObjHdr *unused) {
    s32 saved_selector = D_800C1B62[0];
    s32 sound_id;

    /* The expanded tests keep the original branch shape: `saved_selector > 0` for the outer test gives 3 differing lines (80 B against 84), `saved_selector > 0 && saved_selector < 4` flattened gives 7 lines (76 B). */
    if (saved_selector != 0 && saved_selector >= 0) {
        if (saved_selector < 4) {
            sound_id = Sce_flag_test(0x30);
            if (sound_id == 0) {
                sound_id = 0x82;
            } else {
                sound_id = 0x81;
            }
        } else {
            sound_id = 0x81;
        }
    } else {
        sound_id = 0x81;
    }
    Stage_south_cardon_bank_id = sound_id;
}

extern s16 Stage_boat_shop_entry_0_sound_id;
/* Chooses the Boat Shop's first entry file ID from the saved selector at Game_work +0x52: 0..4 give 0x85, 5 gives 0x86, anything else 0x87. */
void Stage_set_boat_shop_entry_sound_id(ObjHdr *unused) {
    s32 sound_id;

    switch (D_800C1B62[0]) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
        sound_id = 0x85;
        break;
    case 5:
        sound_id = 0x86;
        break;
    default:
        sound_id = 0x87;
        break;
    }
    Stage_boat_shop_entry_0_sound_id = sound_id;
}

extern s16 Stage_city_hall_return_entry_2_sound_id;
extern s8 D_800C1B62[]; /* inside Game_work (+0x52); unsized so it is not addressed through $gp */
/* Chooses the third City Hall return entry file ID by the saved selector at Game_work +0x52: 0x8E for 0, 0x8F for 1 to 5, 0x90 for 6 and 7, 0x91 for any other
 * value. The argument is not read. */
void Stage_set_city_hall_return_entry_sound_id(ObjHdr *unused) {
    s32 sound_id;

    switch (D_800C1B62[0]) {
    case 0:
        sound_id = 0x8E;
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        sound_id = 0x8F;
        break;
    case 6:
    case 7:
        sound_id = 0x90;
        break;
    default:
        sound_id = 0x91;
        break;
    }
    Stage_city_hall_return_entry_2_sound_id = sound_id;
}

extern s16 Stage_yass_plateau_bank_id, Stage_yass_plateau_entry_0_sound_id;
/* Chooses the Yass Plateau bank and first entry file IDs by the saved selector at Game_work +0x52: the first is 0x93 for 1 and 0x94 otherwise; the second is 0x95 for 0 and 1, 0x96 for 2..4, 0x97 otherwise. */
void Stage_set_yass_plateau_sound_ids(ObjHdr *unused) {
    s32 entry_sound_id;

    if (D_800C1B62[0] == 1) {
        Stage_yass_plateau_bank_id = 0x93;
    } else {
        Stage_yass_plateau_bank_id = 0x94;
    }
    switch (D_800C1B62[0]) {
    case 0:
    case 1:
        entry_sound_id = 0x95;
        break;
    case 2:
    case 3:
    case 4:
        entry_sound_id = 0x96;
        break;
    default:
        entry_sound_id = 0x97;
        break;
    }
    Stage_yass_plateau_entry_0_sound_id = entry_sound_id;
}

extern s16 Stage_clozer_woods_bank_id, Stage_clozer_woods_entry_0_sound_id;
/* Chooses the Clozer Woods bank and first entry file IDs by the saved selector at Game_work +0x52: the first is 0x9D for 1 and 0x9E otherwise; the second is 0x9F for 0 and 1, 0xA0 for 2..4, 0xA1 otherwise. */
void Stage_set_clozer_woods_sound_ids(ObjHdr *unused) {
    s32 entry_sound_id;

    if (D_800C1B62[0] == 1) {
        Stage_clozer_woods_bank_id = 0x9D;
    } else {
        Stage_clozer_woods_bank_id = 0x9E;
    }
    switch (D_800C1B62[0]) {
    case 0:
    case 1:
        entry_sound_id = 0x9F;
        break;
    case 2:
    case 3:
    case 4:
        entry_sound_id = 0xA0;
        break;
    default:
        entry_sound_id = 0xA1;
        break;
    }
    Stage_clozer_woods_entry_0_sound_id = entry_sound_id;
}

extern s16 Stage_cardon_forest_flutter_entry_0_sound_id, Stage_cardon_forest_flutter_entry_1_sound_id, Stage_cardon_forest_flutter_entry_2_sound_id;
/* Chooses three entry file IDs for Cardon Forest at the Flutter by the saved selector at Game_work +0x52: 0..3 store 0xC3 in all three, 4 and 11 store 0xC4, any other value stores nothing. */
void Stage_set_cardon_forest_flutter_sound_ids(ObjHdr *unused) {
    s32 sound_id;

    switch (D_800C1B62[0]) {
    case 0:
    case 1:
    case 2:
    case 3:
        sound_id = 0xC3;
        break;
    case 4:
    case 11:
        sound_id = 0xC4;
        break;
    default:
        return;
    }
    Stage_cardon_forest_flutter_entry_2_sound_id = sound_id;
    Stage_cardon_forest_flutter_entry_1_sound_id = sound_id;
    Stage_cardon_forest_flutter_entry_0_sound_id = sound_id;
}
