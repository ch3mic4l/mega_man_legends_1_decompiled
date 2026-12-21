# m7-rec384f1: StgRec fields at +0x384..+0x38F, st09 func_80105870

Task m7-rec384f1 r1 (lane6), on top of `22b6c2349` (m7-retry26f r1 and earlier parked work on this branch), no master merge.
Figures are `tools/diff.py FUNC --nonmatching` against the built overlays.

## The bytes (census of the stage overlays and shells)

Widths read from `objdump` of every built overlay ELF (base register + 0x384..0x38F) and the C casts:

| Offset | Users | Shape given |
|---|---|---|
| 0x384 | bytes (lbu/sb, most kinds); halfword in st04 (u16 index) and st09/st14/st1a (s16 goal); one word in st09 `func_80105870`, st00 `func_8010648C` (constant stores), st09/st1d (word read passed to `func_80031988`) | `u8 pad384[1]` (name kept, see below) |
| 0x385 | signed byte (lb, sb) | `s8 f385` (unchanged) |
| 0x386 | signed byte countdown (lb, sb); halfword in st04 and st09/st14/st1a | `s8 pad386[1]` (was `u8`; name kept) |
| 0x387 | byte (lb/sb) | `u8 f387` (unchanged) |
| 0x388..0x38F | a 0x10-byte chase record in some kinds (`func_800364B0`: s16 position at +0/+2/+4, kind +6, state +7); st09 s16 height offset at 0x38C; st0b countdown at 0x38C and turret index at 0x38E, toggle byte at 0x38F; st19 two words at 0x388/0x38C (its own view) | `s16 f388, f38A, f38C; u8 f38E, f38F`; the chase record (0x388..0x397) has no type: it overlaps pad390/f395, which other kinds use, so callers pass `(u8 *)r + 0x388` (PS1-layout) |

## Results

| Function | Unit | Size | Result | Why |
|---|---|---|---|---|
| `func_80105870` | st09/ground_attacker | 356 | PS1 MATCH under NON_MATCHING, FUNCTIONAL | Every cast maps onto a macro or field: `STG_SET_HALF_PAIR` at +0x64, `sub.f4`/`f6` (+0x34C), +0x350, +0x37C, +0x380; `STG_SET_SCALEZ_COLOUR`; `STG_SET_BYTE_PAIR(state, f0B)`; `f38C`; `STG_SET_BYTE_QUAD` at +0x384. The `StgWords35C` view stays (two words used, 11-10 view rule): two `STG_SET_HALF_PAIR` calls at +0x35C/+0x360 give 6 lines, score 130. Blocker: devicelint D16 refuses the quad's stores into `pad384[0]`/`pad386[0]` (padding). MATCHING after the rename (a one-line change). |
| `func_8010648C` | st00/leaping_actors | 248 | PS1 MATCH under NON_MATCHING, FUNCTIONAL | `STG_SET_BYTE_QUAD(pad384[0], f385, pad386[0], f387, 0, 0, 0, 0)` for the `sw zero, 0x384`. Same D16 blocker. Functest green (1,792 checks). |
| `func_801058E4` | st0b/scene_and_near_actors | - | not retried | Its halfword stores at +0x384/+0x386 go through its own `StgWalkerActor` view, not StgRec. |
| st0e `Stg_actor_variant_init`, `func_80109944` | st0e | - | not retried | Also need fields at +0x67/+0x73/+0x74 and a D7 pointer (`hard-m7-retry22c.md`). |

## Why the names stay

The swfix branch (`d1ad48334`, m7-retry25d) writes `STG_SET_BYTE_PAIR(obj->pad384[0], obj->f385, 0, 0)` and the same for `pad386[0]` in st04
`func_801067A8` (FUNCTIONAL there). Renaming them now would break that line after the merge, so the brief's rule keeps the names. Once swfix
is merged (or its line uses `f384`/`f386`), rename `pad384` to `f384` and `pad386` to `f386`. Then `func_80105870` and `func_8010648C` go
MATCHING, and the byte casts at +0x384/+0x386 become fields: 28 `*(u8 *)` and 13 `*(s8 *)` casts, plus `pad386` in st1d. Most of those casts
are in files other branches change (st09 `ground_objects.c`, st1d `gunner_and_patrol.c`, st04).

## r2: the two func_8003648C calls (review P2)

r1 passed `&obj->f388` (st1a `func_8010E6A8`) and `&rec->f388` (st13 `func_8010EFD4`) to `func_8003648C`, which forwards the pointer to
`func_800364B0`; that function reads and writes the whole 0x10-byte chase record (+2..+0xC halfwords, bytes +6/+7/+0xE/+0xF), so a pointer
to the one `s16` did not cover it. r2 derives both arguments from the enclosing record: `(u8 *)obj + 0x388 /* PS1-layout */`, the form the
sibling `func_80036478` calls in both files already use. A chase sub-record type at +0x388 was not used: the 0x10 bytes run into pad390 and
`f395`, which other kinds use for their own fields. st1a `func_8010E6A8` still MATCHES (PS1 codegen unchanged, `make check` green); st13
`func_8010EFD4` stays FUNCTIONAL. The other r1 field conversions (`f38C`, `f38E`, the byte quad, the pair macro) are unchanged.
