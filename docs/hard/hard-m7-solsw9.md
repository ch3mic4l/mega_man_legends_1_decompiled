# m7-solsw9 r1: bounded FUNCTIONAL retries

Base: `b056cb15b`. Main's configured `-G32`, `-O2`; no compiler settings changed.
The initial figures are from `tools/diff.py FUNC --nonmatching` after `make expected`.
Candidate measurements rebuild `build/us/main.elf` when needed; a by-name measurement
is explicitly marked. No permuter, farm suite or local PC suite is run.
Rejected source changes are restored exactly; existing FUNCTIONAL bodies and fixtures stay.

## func_800131FC — unchanged FUNCTIONAL

Initial: 7 differing lines, score 35, 112 / 112 B. The initial body still contains
the refused zero-index local; its near identity is not an eligible promotion.

Tried a task pointer used for the initial state store, state read and typed handler
argument, with no constant index local. This uses the 2026-11-02 field-read plus typed
pass ruling. Result: 19 differing lines, score 843, 116 / 112 B (by name).
The earlier pointer-for-argument attempt is in `hard-m7-mainretry1.md`; this variant
also uses the pointer for the initial store and state read. The table and task
addresses are both held, unlike the original. Restored the original body.
Time: 3 minutes, including failed candidate setup and its corrected measurement.

## StgFx_spray — unchanged FUNCTIONAL

Initial and best retained: 25 differing lines, score 151, 764 / 764 B.
Earlier work: `hard-m7-mainbig2.md`, plus the mainretry3/mainrule1 census. The
remaining substantive mismatch is the saved-register/argument-copy order in the prologue.

New explicit forms measured:

| Form | Lines | Score | C / original B |
|---|---:|---:|---:|
| Ternary count clamp | 10 | 711 | 772 / 764 |
| Separate bounded `limit`, leaving the input count unchanged | 30 | 661 | 764 / 764 |
| Readonly probability-word local (`const u32 odds_v`) | 25 | 151 | 764 / 764 |
| Reuse `r` for the consumed odds draw and the later speed/type draw | 47 | 486 | 764 / 764 |
| Initialise the actual loop counter at its declaration, before `rand` | 49 | 888 | 768 / 764 |
| Separate loop bound initialised from count, then clamped by `if` | 27 | 206 | 764 / 764 |
| Separate clamped count and row locals, with the probability copy | 27 | 206 | 764 / 764 |
| Separate clamped count and row locals, direct probability argument | 27 | 206 | 764 / 764 |

The ternary measurement was by name; all others used a current matching linked ELF.
The random-sample reuse follows the 2026-11-02 ruling: no old value is read after
reassignment. It still differs. No mask-local or early-load ruling supplies a
missing operation in this prologue. Restored the original body and fixture.
Time: 10 minutes across the explicit candidates and inspection. No copies reported
by `tools/families.py`.

## Title_toggle_stage — unchanged FUNCTIONAL

Initial and retained: 10 differing lines, score 505, 100 / 100 B. Earlier
`hard-m7-mainsixteenth1.md` tried independent store reordering; the known match
uses an empty `do` separator, still refused. Do not repeat either form.

Tried complete then/else arms, each storing the stage number and both reset bytes
and calling the restart routine (2026-11-02 arm-duplication ruling): 13 lines,
score 910, 108 / 100 B. The compound condition `(task[3] ^= 1) != 0`, without
duplicated arms, gives the retained 10 lines / score 505 / 100 B. Neither changes
the scheduler's early constant/function-address materialization into the target's
order. Restored the original body and fixture. Time: 3 minutes.

## Stage_effect_pickup_test — unchanged FUNCTIONAL; new best plain form

Initial: 22 lines, score 810, 296 / 296 B. Earlier notes in
`hard-m7-mainold1.md`, `hard-m7-swfix24.md` and `hard-m7-mainnineteenth1.md`
cover the 2-D views and assigned-in-argument `row16` device. Neither was repeated.

The new form uses `u32` PS1 addresses for the reach and reward tables and translates
only at the halfword dereference. This also represents signed reward-row offsets
without forming a native pointer before a table symbol. The reach loaded as `u16`
is held in `s32`; the bounding comparisons stay unsigned. Reward address formation
uses an ordinary local and has no assignment inside a call argument.

| Explicit form | Lines | Score | C / original B |
|---|---:|---:|---:|
| Integer addresses, word-sized reach, separate `twice` local | 18 | 345 | 296 / 296 |
| Reuse entry offset for the reward-row offset | 46 | 1615 | 292 / 296 |
| Inline `reach * 2` in the three bounds | 16 | 285 | 296 / 296 |
| Entry-first spelling of the final address addition | 16 | 285 | 296 / 296 |
| Reverse the kind branch spelling | 24 | 570 | 296 / 296 |
| Best candidate in the normal matching build | **3** | **220** | **296 / 296** |
| Unsigned entry offset in the normal build | 3 | 220 | 296 / 296 |
| Early return after the zenny call in the normal build | 3 | 220 | 296 / 296 |

The first five measurements are NON_MATCHING scratch builds. The normal-build
probe separates relocation-name noise from the remaining three instructions: an
extra entry-offset copy into `t1`, and the operand order of the two final address
adds. Reuse follows the 2026-11-02 ruling; integer address arithmetic and the
ordinary branch forms need no scheduling device. No exact match, so the original
FUNCTIONAL body and fixture were restored. Time: 8 minutes.

### Best pickup candidate, recorded for a future pass

This is the measured three-line miss, not production code or a MATCHING claim.

```c
void Stage_effect_pickup_test(u8 *rec) {
    u32 table = PS1_A(Pickup_reach);
    StgPos *pos = (StgPos *)(rec + 0x38); /* PS1-layout */
    u32 kind_row = table + rec[3] * 8;
    s32 entry = rec[0xA] * 2;
    s32 dx = D_800B51C4[0] - pos->x;
    s32 reach = *PS1_P(u16, entry + kind_row);
    u32 address;
    u32 rise;

    if ((u32)(dx + reach + 0x32) > (u32)(reach * 2 + 0x64)) {
        return;
    }
    if ((u32)(reach * 2 + 0x64) < (u32)(D_800B51C8[0] - pos->z + reach + 0x32)) {
        return;
    }
    rise = (u32)(D_800B51C6[0] - pos->y + reach);
    if (reach * 2 + 0x96 < rise) {
        return;
    }
    rec[8] = 5;
    if (rec[3] == 0) {
        address = PS1_A(Pickup_amounts) + Game_stage_mode[0] * 0x10;
        address = entry + address;
        Game_zenny_add(*PS1_P(u16, address), 0, 0);
    } else {
        address = PS1_A(Pickup_life_amounts) + Game_stage_mode[0] * 0x10;
        address = entry + address;
        func_80043340(*PS1_P(u16, address), 0);
    }
}
```

## func_8004441C — unchanged FUNCTIONAL

Initial and retained: 115 differing lines, score 1360, 1308 / 1296 B. Earlier
`hard-m7-mainfifteenth1.md` and `hard-m7-mainbig5.md` cover direct halfwords,
fade-table types, declaration orders and shared-step/index forms.

Tried the velocity/acceleration pair as an actual `FxMotion` member at +0x44 of
`StgInitRec`, with `PS1_LAYOUT(FxMotion, 4)`, and `FxMotion *step = &fx->motion`.
The initializer's two field accesses were updated to the nested member solely
for this scratch measurement. This is the typed-sub-record ruling with two
distinct fields, and the two honest record pointers of 2026-11-03. The result is
unchanged: 115 lines, score 1360, 1308 / 1296 B. A preceding cast-only view gave
the same figures; the embedded member probe avoids relying on that view's
sub-object extent. All type and body changes were restored. Time: 4 minutes.

## func_80012BC4 — unchanged FUNCTIONAL

Initial and retained: 29 lines, score 1445, 192 / 188 B. The existing cursor
and kernel-table forms are in `hard-m7-swfix20.md`, with the older best-13-line
record in `hard-m7-mainninth1.md`.

The asm holds the initial status word in its own register through the slot loop.
A named `const u32 initial_status = 0x40000404` at the declaration, used for the
TCB status stores, follows the 2026-11-01 named-constant ruling. It gives the
same 29 lines / score 1445 / 192 B. Reading the kernel word through the existing
`PS1_KUSEG_P` macro as well gives 36 lines / score 1755 / 184 B. No compiler
setting or kernel macro was changed. The slot/stack register choices and the
store/reload remain; no volatile view or increment/decrement device was tried.
Restored the original body and fixture. Time: 3 minutes.

## StgFx_refill_spray_entries — unchanged FUNCTIONAL

Initial: 131 lines, score 12525, 208 / 528 B. Earlier unrolled forms and the
missing frame are in `hard-m7-mainseventh1.md` and `hard-ptrorder.md:471`.

Tried a real five-element sample-index array, initialised with the five wrapped
phase offsets, with twenty explicit per-type stores. Every array element is
used for all four types; there is no unused local or artificial padding. The
six-entry replication tail uses typed array cursors with four explicit source
reads/stores per entry (2026-11-01 array-cursor ruling). Result: 101 lines,
score 4060, 548 / 528 B, with a 0x40 frame and real array stores, against the
original's 0x28 frame. This is closer in size than the retained loop rewrite,
but does not match. No pad, combined-sibling frame justification or old B/C
statement-order form was introduced. Restored the original body and fixture.
Time: 3 minutes.

## func_800137D4 — unchanged FUNCTIONAL

Initial and retained: 13 lines, score 275, 188 / 188 B. The earlier 2-D row,
local-index, operand-order and literal-address probes are documented in
`hard-m7-swfix18.md` and `hard-m7-mainninth1.md`; they were not repeated alone.

New forms measured:

| Form | Lines | Score | C / original B |
|---|---:|---:|---:|
| Integer PS1 address for the table head, tail from that pointer | 28 | 505 | 184 / 188 |
| Integer PS1 head address with the existing 2-D tail expression | 13 | 275 | 188 / 188 |
| A layout-checked `BigOt` containing the actual 4096-word array | 28 | 505 | 184 / 188 |

The integer address form was motivated by the pickup probe, and introduces no
raw link masks or compiler setting. The record view represents a whole table;
no oversized scalar, padding-only view or early one-use pointer was introduced.
The old base/index register swap remains, or commoning the two end addresses
removes an instruction the original has. Restored the original body and fixture.
Time: 4 minutes. Non-pool related bodies `func_80015DB4` and SUPPORT
`func_801D8490` were not edited; neither is a reported exact-asm family copy in
the families census for this pool.

## func_800441CC — unchanged FUNCTIONAL

Initial and retained: 65 lines, score 2925, 572 / 592 B. Previous typed-position,
complete-player, squared-distance, kind-dispatch and shared-draw-tail attempts
are in `hard-m7-mainsecond2.md`, `hard-m7-mainretry4.md` and
`hard-m7-mainretry5.md`.

Tried a readonly named `count_mask` for the low 24 bits of `D_800B5338`, read both
normally and complemented in the existing count-update expression. The asm has
the full mask in its own register. The result is unchanged: 65 lines / score
2925 / 572 B. This does not use the new non-const-mask exception or substitute a
scalar extern for an array. The dispatcher reloads record fields after its
opaque handler call, as before; the early-load ruling does not justify moving
those loads. Restored the original body and fixture. Time: 2 minutes.

## func_80046B34 — unchanged FUNCTIONAL

Initial and retained: 65 lines, score 1875, 1032 / 1028 B. Previous type-row,
record/scale views and narrow-counter forms are in `hard-m7-maintwentyfirst1.md`,
`hard-m7-mainbig5.md` and `hard-m7-lane6.md`.

Tried reusing the first row index, once its row pointer is made, as the first
spray's effect-type index. The variable is neutrally named `index`, and its old
value is never read after the reassignment (2026-11-02 local-reuse ruling).
Result: 76 lines, score 2236, 1032 / 1028 B.

Also tried integer PS1 address formation for the horizontal and vertical speed
reads, translating at each halfword dereference. This represents the documented
type-4 read beyond the four horizontal coefficients as a physical address,
without inventing a larger C array (`hard-ptrorder.md:425`). Result: the retained
65 lines / score 1875 / 1032 B. No early-address pointer, field-view widening or
compiler setting was introduced. Restored the original body and fixture.
Time: 3 minutes.
