# m7-opusform8: F234 owner record and F133 indexed lever

Task m7-opusform8 r1 (lane6, Claude Opus 5.5, 2026-12-05). Two FUNCTIONAL bodies, both kept FUNCTIONAL, no body edit
committed. Every figure below (except the two linked MATCH checks named in the F234 section) is `tools/diff.py FUNC --nonmatching` (the FUNCTIONAL C compiled in place of the
`INCLUDE_ASM`) from batched MJS trial jobs at `85ada4fac6` (job IDs in the task report); each trial applied one edit
to the C file, measured it, and restored the file. No variant was committed.

## F234 st1a `Stg_place_owner_orbit_sprite` (536 B)

### The records it reads (offset, width, other readers)

| Record | Field | Width / access | Other readers |
| --- | --- | --- | --- |
| sprite (`StgFx`, the 0x48-byte class-0x80 pool record) | +0x0B shade step | `lbu` | `MainGate_count_down_owner_orbit_sprite` (`f0B -= 2`), `MainGate_init_owner_orbit_sprite` (`= 0x10`) |
| | +0x0C owner id | `lb` (signed id to `func_80036294`) | the three `MainGate_*_owner_orbit_sprite` handlers |
| | +0x0D texture row | `lb`, index of two word tables | none |
| | +0x0E size row | `lb`, index of an 8-byte row table, re-read for every use | none |
| | +0x0F u/v row | `lb` (`s8 f0F`), index of a byte-pair table | `MainGate_step_owner_orbit_sprite` (`f0F++`, wraps at 3), init (`rand() & 1`) |
| | +0x14 / +0x18 | word stores (`0x3DC0002E`, `0x2E000000 \| shade * 0x10101`) | |
| | +0x1C / +0x1E / +0x20 | halfword position (copied, then moved) | |
| | +0x22 / +0x23, +0x24, +0x26 | `sb`, `sh`, `sh` (+0x26 is the low half of a table word) | |
| owner (`StgRec`, what `func_80036294` returns for the id) | +0x38 / +0x3A / +0x3C | `lhu` x 3 (`StgPos f38`) | `MainGate_step_owner_orbit_sprite` reads `f00 & 1` and `f38.y` |
| player (`Scene_slot_actors[0]`, a `StgRec`) | +0x14 / +0x18 | `lh` (`pos.x`, `pos.z`) | |
| scene record (`D_800C4C48`) | +0x08 | `lhu` at a fixed address, twice | 16 overlay sites read the same halfword |

Tables (sizes from the data split's labels): `D_80138DE8` 5 rows of 8 bytes (`s16` size, `s16` radius read `lh` for
the `mult`, `u16` height read `lhu`, 2 bytes unused), indexed by `(s8)f0E`; `D_80138D6C` 3 u/v byte pairs (by `f0F`,
which the step handler wraps below 3); `D_80138DC8` and `D_80138DD8` 4 words each (by `(s8)f0D`). `D_80138DEA`,
`D_80138DEC` and `D_80138D6D` are interior addresses of those rows, not objects of their own; this function is
their only reader.

### Forms (each a full body, typed tables `OrbitPlace D_80138DE8[]`, `OrbitUV D_80138D6C[]`, no casts on the tables)

| Form | Result |
| --- | --- |
| BASE body (cast table reads, merged scene range test) | 59 lines, 500 / 536 B (frame 0x28 against 0x20) |
| typed tables, two scene `if`s through `STG_GET_BYTE_PAIR_HALF(scene->f08, scene->f09)` | 40 lines, 536 B |
| the same, shade ORs in four other orders | 48-56 lines, 540 B |
| statement order: the `f26` table store before the shade (seven orders tried) | **25 lines**, 536 B (others 40-55) |
| that order, scene halfword as `*(u16 *)(D_800C4C48 + 8)` or as an inline `SceneRec` view | 24 lines |
| that order, the scene tests through `((StgFx *)record)->` instead of the `sprite` local | 20 lines: the only real difference left is the scene address (below) |
| scene tests as `switch`es (first, second, both) | unchanged (24 / 20) |
| scene as `STG_GET_BYTE_PAIR_HALF(D_800C4C50, D_800C4C51)` (the two declared bytes) | unchanged (24 / 20) |
| scene read as a `u16` member of a one-field view at +8 (`SceneIdView`) | **18 lines, relocation spelling only** (see the next section) |

### Why it stops: the scene id's alias class

The original reads the scene halfword at a fixed address as a **structure member** of `u16` type. That is visible in
two places: the load is never scheduled above the sprite's stores (cc1 2.x lets a scalar at a fixed address pass
stores into a structure at a varying address, so a scalar spelling would move), and the two loads keep their own
`lui`/`%lo` pair (a constant-address scalar is forced into a register at expansion, and CSE then shares that register
between the two loads: our `lui a0`/`addiu a0` before the first load, `lhu 0(a0)` twice). Every allowed spelling is a
scalar: the `PS1-layout` cast, and `STG_GET_BYTE_PAIR_HALF`, whose PS1 arm is `*(u16 *)&(lo)`. A `u16` member at
+0x08 exists in no declared record: `SceneRec` has two byte fields there (main writes them separately, `D_800C4C50`
is a byte), and a `u16` view over the two byte fields is refused by [M34]. So the function cannot be MATCHING as the
rules stand. The way through is a user ruling, one of: (a) a registered ps1-split macro whose PS1 arm reads the pair
as a member (FAKEMATCH(ps1-split)), or (b) a `SceneRec` layout with a `u16` at +0x08 (struct work in
`include/scene.h`, every reader re-checked).

Second, smaller cause: with the `sprite` local declared first, cc1 copies the sprite pointer into `$s0` for the
second scene test (`move s0,s1`, then `lb 0xd(s0)` / `sh 0x26(s0)`), 4 lines. Declaring the scene pointer first
(its pseudo numbered before the sprite's) removes the copy; spelling the tail through the parameter
(`((StgFx *)record)->f26`) does too.

### The exact form (not committed: it needs the view [M34] refuses)

Linked `tools/diff.py Stg_place_owner_orbit_sprite` (normal build, guard removed): **MATCH**, both with the
`sprite` local throughout and the scene pointer declared first (form 80, MJS 261205-145403-d087d6) and with the
tail through the parameter (form 71, MJS 261205-143943-1ad7c7). Form 80, which would replace the guarded body
in one commit after a "yes" to OF8-Q1 (a `#ifdef NON_MATCHING` ... `#endif` pair removed, `INCLUDE_ASM` dropped):

```c
PS1_LAYOUT(StgFx, 0x48);
typedef struct {
    s16 size;   /* 0x00 */
    s16 radius; /* 0x02 */
    u16 height; /* 0x04 */
    s16 pad;    /* 0x06 */
} OrbitPlace;
typedef struct {
    u8 u, v;
} OrbitUV;
extern OrbitPlace D_80138DE8[];
extern OrbitUV D_80138D6C[];
extern u32 Scene_slot_actors[];
extern u32 D_80138DC8[], D_80138DD8[];
typedef struct {
    u8 pad0[8];
    u16 id; /* 0x08 */
} SceneIdView;
void Stg_place_owner_orbit_sprite(u8 *record) {
    SceneIdView *scene = (SceneIdView *)D_800C4C48;
    StgFx *sprite = (StgFx *)record;
    StgRec *owner = (StgRec *)func_80036294((s8)sprite->f0C);
    StgRec *player = PS1_P(StgRec, Scene_slot_actors[0]);
    s32 angle;
    u32 shade;

    sprite->f1C = owner->f38.x;
    sprite->f1E = owner->f38.y;
    sprite->f20 = owner->f38.z;
    angle = ratan2(player->pos.x - sprite->f1C, player->pos.z - sprite->f20) & 0xFFF;
    sprite->f1C += (rsin(angle) * D_80138DE8[(s8)sprite->f0E].radius) >> 12;
    sprite->f1E -= D_80138DE8[(s8)sprite->f0E].height;
    sprite->f20 += (rcos(angle) * D_80138DE8[(s8)sprite->f0E].radius) >> 12;
    sprite->f22 = D_80138D6C[sprite->f0F].u;
    sprite->f23 = D_80138D6C[sprite->f0F].v;
    sprite->f24 = D_80138DE8[(s8)sprite->f0E].size;
    sprite->f26 = D_80138DC8[(s8)sprite->f0D];
    shade = sprite->f0B * 6;
    sprite->f18 = 0x2E000000 | (shade << 16) | (shade << 8) | shade;
    sprite->f14 = 0x3DC0002E;
    if (scene->id == 0x1B00) {
        sprite->f26 = D_80138DD8[(s8)sprite->f0D];
    }
    if (scene->id == 0x1C00) {
        sprite->f26 = D_80138DD8[(s8)sprite->f0D];
    }
}
```

The one deciding device is `SceneIdView` (a `u16` view over `SceneRec`'s two byte fields f08/f09, one field used:
[M34] refused). With `STG_GET_BYTE_PAIR_HALF(scene->f08, scene->f09)` on a `SceneRec *` in its place, the same body
is 25 lines.

**Question OF8-Q1 (for the user):** may F234 read the scene id at `D_800C4C48 + 8` as a `u16` structure member?
(a) yes, as a new registered ps1-split macro (PS1 arm a member read of the pair, PC arm `lo | hi << 8`), the
function FAKEMATCH(ps1-split) with its functest kept; (b) yes, by retyping `SceneRec` +0x08 (struct work: main's byte
writes and `D_800C4C50` / `D_800C4C51` would need a check of every reader); (c) no: F234 stays FUNCTIONAL
(recommended unless more functions read the scene id this way: other overlays' 16 cast sites compile as scalars and
match, so this one function is the only known case).

## F133 st00 `St00_palette_anim_step` (540 B)

Brief: only a lever that keeps the table indexed (no byte-offset read in any spelling, [M39]); stop after 25 min if
no form beats 548 B. Stopped at the time box: no indexed form is byte-identical.

What the target does in the unrolled pair: the first word is read through a pointer stepped by 8 that already holds
the set's row (`base + k * 0x40`, itself stepped by 0x40 per set); the second word is read at `(base + 4 + 8m) + t1`,
a pointer stepped by 8 from `base + 4` **without** the row, plus the row offset `t1 = k << 6` recomputed in the outer
loop. That second address is the grouping `(table + (i + 1) * 4) + row_bytes`, which only the refused byte form spells.

| Form (inner pair; `src` / `row` set once per set) | Result |
| --- | --- |
| BASE FUNCTIONAL body (`[k][j]`, `[k][j + 1]`, separate counters) | 32 lines, 520 B (both reads from one pointer, `lw 4(a2)`) |
| BASE with the palette index, `j` and `i` as one local | 36 lines, 520 B |
| table retyped flat `u32[48]` (sibling `St00_init_palette_anim` re-indexed `[0]`, `[8]`, ... `[40]`), `T[k * 16 + j]` / `T[k * 16 + j + 1]` in five operand orders | 31-32 lines, 532 B (no strength reduction at all) |
| fablepass3 loop shape (one counter, `src` per set), 2D `src[i]` / `T[k][i + 1]` | 34 lines, 524 B |
| same shape, 2D `T[k][i]` / `T[k][i + 1]` | 36 lines, 520 B |
| same shape, flat table, word row `row = k * 16`, second read `*(T + (i + 1) + row)` in eight spellings (`(T + 1 + i)[row]`, `(&T[i + 1])[row]`, `s32 row`, `k << 4`, ...) | 24 lines, 544 B (score 445) |
| flat, both reads `*(T + i + row)` / `*(T + (i + 1) + row)` (five spellings) | 21 lines, 536 B |

Scope deviation (disclosed in m7-opusform8fix1 after the r1 review): besides the indexed forms above, one run measured
fablepass3's byte-offset form as a control (`f133b_00_e19`, MJS 261205-130521-8e6439 at 85ada4fac6): MATCH. The brief
allowed indexed forms only ("no byte-offset read in any spelling") and gave no control-run exception, so this run was
outside the task's scope. It is kept only as disclosed evidence that the target is still the byte form; it is not one of
the permitted indexed measurements, the source was restored, nothing of it is committed, and it was not rerun. Both
bodies stay FUNCTIONAL.

Cause: with the row as a word index, the address needs `row * 4`, which cc1 sees as a second induction value of the
outer loop and reduces (544 B), or folds into the first pointer (520-536 B). Only a byte offset added after the
scaled index keeps `k << 6` as a plain addend. Unchanged next lever: none inside [M39]; the user's FP3-Q2 answer (a)
stands.
