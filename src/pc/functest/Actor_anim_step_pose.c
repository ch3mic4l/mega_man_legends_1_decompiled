/* Equivalence test of `Actor_anim_step_pose` (FAKEMATCH(frame-pad) since m7-mainpromo5; src/main/actor_anim.c): the animation tick of an actor record's
 * primary set of fields that reloads only the pose (the twin of Actor_anim_tick_b without Actor_pose_build_yaw): +0x94 the animation's entry table,
 * +0x98 the current entry, +0xA4 the word copied from it whose byte 1 (+0xA5) is the delay count; then Actor_anim_unpack_pose(record).
 * The expectation comes from the original asm, read instruction by instruction (Actor_anim_step_pose.s of the matching build's split):
 *
 *   - lbu delay,0xA5; lw entry,0x98; delay-1 stored back to 0xA5 (a byte: 0 wraps to 0xFF); the rest only when the byte is 0 (sll 24, bnez);
 *   - lb c,3(entry) (signed): c >= 0 -> the entry reread from 0x98, entry+8 stored at 0x98 and the word at entry+8 stored at 0xA4; c == -1 -> the
 *     byte at entry+1 stored at 0xA5; any other negative c -> anim(0x94) + (c & 0x7F) * 8 stored at 0x98 and the word there stored at 0xA4;
 *   - in every case then jal Actor_anim_unpack_pose with a0 = the record (unchanged), after all the stores above; nothing else is written.
 *
 * Actor_anim_unpack_pose is in the same object (a direct call, no --wrap can reach it), so it runs for real: the test gives it a frame table
 * tree (record +0xA0 -> 256 table words -> 256 frame words -> sixteen 0x80-byte packed frames, picked by the entry's byte 0) and compares the
 * whole scratchpad and record with a reference run: the record image the model expects, then the production Actor_anim_unpack_pose called on it
 * directly. A call made before the stores, or with another record, reads another frame and differs.
 * Two independent expectations of the record: (1) by construction: the three control classes (0..0x7F step, 0xFF repeat, 0x80..0xFE jump) as a
 * switch on the byte applied to a field snapshot; (2) `asm_model()`, the asm's branches in its own order on a shadow image. Neither calls the C.
 * The data is synthetic, in `ps1ram`: the record, a table of 8-byte entries and the frame tree at arbitrary offsets, random words, every control
 * byte value, delay counts around 0 and 1. The three RAM windows, the scratchpad and ft_gen_hook are saved first and restored exactly at the end
 * (checked), so the tests that run after this one see what they saw before. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "wraps.h"

#include <stdio.h>
#include <string.h>

void Actor_anim_step_pose(void *rec);
void Actor_anim_unpack_pose(u8 *actor);

#define REC_OFF 0x000C0000u /* an arbitrary record, 0xB0 bytes used */
#define REC_SZ 0xB0u
#define TAB_OFF 0x00100000u /* an arbitrary table of 0x600 bytes: 0xC0 entries, 0x40 of them below the entry used */
#define TAB_SZ 0x600u
#define TREE_OFF 0x00110000u /* the frame tree: 256 table words, then 256 frame words, then 16 packed frames of 0x80 bytes */
#define TREE_SZ (0x400u + 0x400u + 0x800u)
#define GUARD 0x20u
#define TABBASE (PS1_KSEG0_BASE + TAB_OFF)
#define TREEBASE (PS1_KSEG0_BASE + TREE_OFF)

static u32 rng_state = 0x32538u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 get32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}
static void put32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

/* the asm before the call, on a record image `r` and a table image `tab` */
static void asm_model(u8 *r, const u8 *tab) {
    u32 v0, v1, a2;
    v0 = r[0xA5]; /* PS1-layout */
    v1 = get32(r + 0x98); /* PS1-layout */
    v0 = v0 - 1;
    r[0xA5] = (u8)v0; /* PS1-layout */
    if ((u32)(v0 << 24) != 0)
        return;
    a2 = (u32)(s32)(s8)tab[v1 - TABBASE + 3];
    if ((s32)a2 >= 0) {
        v0 = get32(r + 0x98); /* PS1-layout */
        v1 = v0 + 8;
        put32(r + 0x98, v1); /* PS1-layout */
        v0 = get32(tab + (v0 + 8 - TABBASE));
        put32(r + 0xA4, v0); /* PS1-layout */
    } else if (a2 == 0xFFFFFFFFu) {
        v0 = tab[v1 - TABBASE + 1];
        r[0xA5] = (u8)v0; /* PS1-layout */
    } else {
        v0 = a2 & 0x7F;
        v1 = get32(r + 0x94); /* PS1-layout */
        v0 = v0 << 3;
        v1 = v1 + v0;
        put32(r + 0x98, v1); /* PS1-layout */
        v0 = get32(tab + (v1 - TABBASE));
        put32(r + 0xA4, v0); /* PS1-layout */
    }
}

/* by construction: the control byte's class applied to a field snapshot */
static void by_construction(u8 *r, const u8 *tab) {
    u32 entry = get32(r + 0x98 /* PS1-layout */), anim = get32(r + 0x94); /* PS1-layout */
    u8 delay = (u8)(r[0xA5] - 1); /* PS1-layout */
    u8 ctl;
    r[0xA5] = delay; /* PS1-layout */
    if (delay != 0)
        return;
    ctl = tab[entry - TABBASE + 3];
    if (ctl <= 0x7F) { /* step to the next entry */
        entry += 8;
        put32(r + 0x98, entry); /* PS1-layout */
        memcpy(r + 0xA4, tab + (entry - TABBASE), 4); /* PS1-layout */
    } else if (ctl == 0xFF) { /* repeat: the delay count again */
        r[0xA5] = tab[entry - TABBASE + 1]; /* PS1-layout */
    } else { /* jump to entry ctl - 0x80 of the animation */
        entry = anim + (u32)(ctl - 0x80) * 8;
        put32(r + 0x98, entry); /* PS1-layout */
        memcpy(r + 0xA4, tab + (entry - TABBASE), 4); /* PS1-layout */
    }
}

static u8 img[GUARD + REC_SZ + GUARD], model[GUARD + REC_SZ + GUARD], built[GUARD + REC_SZ + GUARD];
static u8 timg[GUARD + TAB_SZ + GUARD], tree[TREE_SZ];
static u8 spad[PS1_SCRATCH_SIZE], got_rec[GUARD + REC_SZ + GUARD], got_spad[PS1_SCRATCH_SIZE];
static u8 want_rec[GUARD + REC_SZ + GUARD], want_spad[PS1_SCRATCH_SIZE];
static u8 saved_rec[GUARD + REC_SZ + GUARD], saved_tab[GUARD + TAB_SZ + GUARD], saved_tree[TREE_SZ], saved_spad[PS1_SCRATCH_SIZE];

static void run_case(u8 ctl, u8 delay, int fill) {
    u32 k, idx = 1 + rng() % 0x40; /* an entry with 0x40 entries before it and after */
    u32 anim = TABBASE + (rng() % 8) * 8; /* the animation's table start: below the entry used */
    u8 *a = ps1ram + REC_OFF - GUARD, *ta = ps1ram + TAB_OFF - GUARD, *tr = ps1ram + TREE_OFF;
    u8 *sp = MEMMAP_PTR(SCRATCHPAD(0));
    int ok;

    for (k = 0; k < sizeof(img); k++)
        img[k] = fill == 0 ? 0x00 : fill == 1 ? 0xFF : (u8)rng();
    for (k = 0; k < sizeof(timg); k++)
        timg[k] = (u8)rng();
    for (k = 0; k < sizeof(spad); k++)
        spad[k] = (u8)rng();
    put32(img + GUARD + 0x94, anim);
    put32(img + GUARD + 0x98, TABBASE + idx * 8);
    put32(img + GUARD + 0xA0, TREEBASE); /* the frame tree's table words */
    img[GUARD + 0xA5] = delay;
    timg[GUARD + idx * 8 + 3] = ctl;
    memcpy(model, img, sizeof(img));
    memcpy(built, img, sizeof(img));
    asm_model(model + GUARD, timg + GUARD);
    by_construction(built + GUARD, timg + GUARD);
    FT_CHECK(memcmp(model, built, sizeof(img)) == 0); /* the model and the construction agree (a check of the test) */
    memcpy(ta, timg, sizeof(timg));
    memcpy(tr, tree, sizeof(tree));

    /* the reference: the model's record, then the production Actor_anim_unpack_pose on it */
    memcpy(a, model, sizeof(img));
    memcpy(sp, spad, sizeof(spad));
    Actor_anim_unpack_pose(ps1ram + REC_OFF);
    memcpy(want_rec, a, sizeof(img));
    memcpy(want_spad, sp, sizeof(spad));

    /* the function */
    memcpy(a, img, sizeof(img));
    memcpy(sp, spad, sizeof(spad));
    Actor_anim_step_pose(ps1ram + REC_OFF);
    memcpy(got_rec, a, sizeof(img));
    memcpy(got_spad, sp, sizeof(spad));

    ok = memcmp(got_rec, want_rec, sizeof(img)) == 0;
    if (!ok)
        for (k = 0; k < sizeof(img); k++)
            if (got_rec[k] != want_rec[k]) {
                fprintf(stderr, "Actor_anim_step_pose(ctl 0x%02X, delay %u, fill %d): byte 0x%X of the record image: got 0x%02X, want 0x%02X\n", ctl, delay, fill, k,
                        got_rec[k], want_rec[k]);
                break;
            }
    FT_CHECK(ok);
    FT_CHECK(memcmp(got_rec, model, sizeof(img)) == 0); /* the pose reload writes no record byte */
    ok = memcmp(got_spad, want_spad, sizeof(spad)) == 0;
    if (!ok)
        fprintf(stderr, "Actor_anim_step_pose(ctl 0x%02X, delay %u, fill %d): the scratchpad differs from the reference pose reload\n", ctl, delay, fill);
    FT_CHECK(ok);
    FT_CHECK(memcmp(ta, timg, sizeof(timg)) == 0); /* the table is only read */
    FT_CHECK(memcmp(tr, tree, sizeof(tree)) == 0); /* the frame tree is only read */
}

void functest_Actor_anim_step_pose(void) {
    unsigned ctl, rep, k;
    static const u8 delays[] = {1, 2, 0, 0x80, 0xFF, 7};
    u8 frames_seen[16] = {0};
    FtGenHook *saved_hook = ft_gen_hook;
    u8 *sp = MEMMAP_PTR(SCRATCHPAD(0));

    /* the shared RAM and scratchpad windows, restored exactly at the end */
    memcpy(saved_rec, ps1ram + REC_OFF - GUARD, sizeof(saved_rec));
    memcpy(saved_tab, ps1ram + TAB_OFF - GUARD, sizeof(saved_tab));
    memcpy(saved_tree, ps1ram + TREE_OFF, sizeof(saved_tree));
    memcpy(saved_spad, sp, sizeof(saved_spad));
    ft_gen_hook = NULL; /* Actor_anim_unpack_pose and Memory_copy_words run for real (their --wraps forward without a hook) */

    /* the frame tree: every table word points at the frame words, frame k at packed frame k & 15 */
    for (k = 0; k < 0x100; k++)
        put32(tree + k * 4, TREEBASE + 0x400);
    for (k = 0; k < 0x100; k++)
        put32(tree + 0x400 + k * 4, TREEBASE + 0x800 + (k & 15) * 0x80);
    for (k = 0x800; k < TREE_SZ; k++)
        tree[k] = (u8)rng();
    for (ctl = 0; ctl < 256; ctl++) {
        for (rep = 0; rep < sizeof(delays); rep++) {
            run_case((u8)ctl, delays[rep], (int)(rep % 3));
            frames_seen[ps1ram[get32(ps1ram + REC_OFF + 0x98) - PS1_KSEG0_BASE] & 15] = 1; /* PS1-layout */
        }
    }
    for (k = 0; k < 16; k++)
        FT_CHECK(frames_seen[k]); /* every packed frame was decoded at least once */
    memcpy(ps1ram + REC_OFF - GUARD, saved_rec, sizeof(saved_rec));
    memcpy(ps1ram + TAB_OFF - GUARD, saved_tab, sizeof(saved_tab));
    memcpy(ps1ram + TREE_OFF, saved_tree, sizeof(saved_tree));
    memcpy(sp, saved_spad, sizeof(saved_spad));
    ft_gen_hook = saved_hook;
    FT_CHECK(memcmp(ps1ram + REC_OFF - GUARD, saved_rec, sizeof(saved_rec)) == 0 && memcmp(ps1ram + TAB_OFF - GUARD, saved_tab, sizeof(saved_tab)) == 0 &&
             memcmp(ps1ram + TREE_OFF, saved_tree, sizeof(saved_tree)) == 0 && memcmp(sp, saved_spad, sizeof(saved_spad)) == 0 && ft_gen_hook == saved_hook);
}
