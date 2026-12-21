# m7-pairstudy1: halfword-pair macro study

Lane 4 (mml-coder4), base `81dd0b1c3`, no master merge, measured 2026-11-08. This is a measurement only: the macros were tried on a local
throwaway branch and nothing in `src/` or `include/` is committed. It answers one question: would a generic named pair macro, allowed the
way `STG_SET_SCALEZ_COLOUR` was (ruling 2026-11-07), make FUNCTIONAL stage functions MATCHING? Each device pair store became a macro use
and every other line stayed. The figures come from `tools/diff.py FUNC --unit stXX/<file> --nonmatching`. A diff with only relocation
lines (`nonreloc=0`) counts as a codegen match. No permuter, no functests.

## Summary

30 functions measured, 124 generic macro uses, 3 distinct macros (`STG_SET_HALF_PAIR` 91, `STG_SET_BYTE_PAIR` 25, `STG_CLEAR_WORD` 8).
Round 2 also used the existing `STG_SET_SCALEZ_COLOUR` 4 times.

Codegen: **27 of 30 match** with the macro uses in place; 3 still miss. A codegen match is not a promotion. What each function still holds
after the macro decides that:

| Group | Count | State after the macro |
|---|---|---|
| A1 | 7 | MATCHING with the macro alone: no cast access left, at most a typed sub-record pointer (allowed 10-26) or the address of a sub-record |
| A2 | 5 | MATCHING with the macro alone, if the aggregate copies through `Bytes8` / `Quad4` / `StgPos` stay as they are (the idiom has about 447 lines outside `NON_MATCHING` in `src/ovl`, by an approximate scan; a reviewer applying the scalez3a cast grep must still accept them) |
| B | 5 | macro plus a typing pass: only single-field casts or a word store to a child object left |
| C | 7 | macro plus a typing pass: raw word stores on untyped sub-record locals left (typed sub-record pointer, allowed 10-26) |
| C' | 1 | a scheduling device remains (`func_801045F8`) |
| D | 2 | needs a union over the pointer words at +0x368/+0x36C/+0x370 (the unions refused so far were f38 and f15C) |
| E | 3 | still misses, 2 of them with no pair site at all |

- **MATCHING with the macro alone: 12** (A1 + A2), 7 of them with no aggregate-copy question.
- **With the macro plus one other named form: 12** (B + C). The form is a typing pass (typed fields or a typed sub-record pointer). The typing
  pass was **not done** here, so these 12 are codegen matches with the remaining casts counted, not proven typed forms.
- **Blocked or missing: 6** (C' 1, D 2, E 3).

Not one site used a negative low half, so no site needed a `(u16)` mask.

## Macros

Placed after `STG_SET_SCALEZ_COLOUR` in `include/ovl/stgrec.h` on the throwaway branch:

```c
/* pairstudy1 (throwaway): generic pair stores. */
#ifdef VERSION_PC
#define STG_SET_HALF_PAIR(lo_field, hi_field, lo, hi) ((lo_field) = (lo), (hi_field) = (hi))
#define STG_SET_BYTE_PAIR(lo_field, hi_field, lo, hi) ((lo_field) = (lo), (hi_field) = (hi))
#define STG_CLEAR_WORD(first_field) __builtin_memset(&(first_field), 0, 4)
#else
#define STG_SET_HALF_PAIR(lo_field, hi_field, lo, hi) (*(u32 *)&(lo_field) = (u32)(lo) | ((u32)(hi) << 16))
#define STG_SET_BYTE_PAIR(lo_field, hi_field, lo, hi) (*(u16 *)&(lo_field) = (u16)((u32)(lo) | ((u32)(hi) << 8)))
#define STG_CLEAR_WORD(first_field) (*(u32 *)&(first_field) = 0)
#endif
```

`STG_SET_WORD2` (an 8-byte group) was not needed. `STG_SET_BYTE_PAIR` is a halfword store over two byte fields and `STG_CLEAR_WORD` is a word
store of zero over a field and what follows it; see "Sites that look dishonest".

## Functions

"Sites" counts the generic macro uses in that function. "Reloc" means the diff holds only that many relocation lines. Sizes are in bytes.

| Group | Overlay | Function | File | Size | Sites | Result | Still blocks MATCHING |
|---|---|---|---|---|---|---|---|
| A1 | st03 | `func_8010B6D0` | `forest_dialog_partner.c` | 268 | 5 | MATCH | nothing |
| A1 | st03 | `func_8010BA38` | `forest_dialog_partner.c` | 212 | 4 | MATCH | nothing |
| A1 | st03 | `func_80105360` | `near_actors.c` | 820 | 7 | MATCH | nothing (sub-record pointer, address at +0x36C passed) |
| A1 | st08 | `func_8010683C` | `near_actors.c` | 212 | 4 | 2 reloc | nothing |
| A1 | st17 | `func_801033E4` | `air_battle_parts.c` | 316 | 1 | MATCH | nothing |
| A1 | st1a | `func_801074DC` | `finale_scene.c` | 496 | 3 | 5 reloc | nothing (typed `StgGrp328` pointer, address passed) |
| A1 | st1d | `func_80105724` | `linked_obj.c` | 496 | 5 | MATCH | nothing (typed `StgGrp328` pointer); file changed on swfix |
| A2 | st03 | `func_8010D130` | `forest_dialog_lead.c` | 312 | 4 | MATCH | `Bytes8` / `Quad4` copies only |
| A2 | st03 | `func_8010D9A4` | `forest_dialog_lead.c` | 324 | 4 | 6 reloc | `Bytes8` / `Quad4` copies, typed `StgTail348` pointer |
| A2 | st03 | `func_8010C6A8` | `talk_npcs.c` | 320 | 4 | MATCH | `Bytes8` / `Quad4` copies, typed `StgTail348` pointer |
| A2 | st03 | `func_8010A5D0` | `forest_script_dialog.c` | 440 | 8 | MATCH | `Bytes8` / `Quad4` copies only |
| A2 | st00 | `func_80106974` | `leaping_actors.c` | 412 | 1 | MATCH | `StgPos` copies, two halfword-array pointers into the record |
| B | st08 | `Stg_init_animated_object` | `walkers_and_painter.c` | 320 | 8 | MATCH | u8 casts at +0x358/+0x359/+0x35A |
| B | st08 | `func_801055A4` | `near_actors.c` | 372 | 8 | 1 reloc | u16 casts at +0x34A/+0x34C, word store to child +0x44 |
| B | st08 | `func_80105C2C` | `near_actors.c` | 296 | 8 | MATCH | `Bytes8` copies, redundant cast on u32 field `f158` |
| B | st08 | `Stg_init_inward_slide` | `near_actors.c` | 468 | 7 | 1 reloc | `Bytes8` copies, word store to child +0x44 |
| B | st00 | `func_801078B8` | `interactive_objects.c` | 656 | 3 | 10 reloc | u16 casts at +0x6E/+0xB0/+0xB2, s8 at +0x107 |
| C | st09 | `func_80107334` | `kind_actors.c` | 968 | 4 | MATCH | 21 cast stores on untyped locals |
| C | st09 | `func_80107D28` | `kind_actors.c` | 300 | 1 | MATCH | 8 cast stores on untyped locals |
| C | st09 | `func_801035F4` | `text.c` | 496 | 5 | MATCH | 19 cast stores on untyped locals |
| C | st00 | `func_80102410` | `scene_cues.c` | 496 | 3 | MATCH | 21 cast stores on untyped locals |
| C | st00 | `func_8010648C` | `leaping_actors.c` | 248 | 1 | MATCH | 14 cast stores on untyped locals |
| C | st00 | `func_8010A844` | `interactive_objects.c` | 388 | 3 | 7 reloc | 15 cast stores on untyped locals |
| C | st1d | `func_8010B988` | `gunner_and_patrol.c` | 356 | 2 | 5 reloc | 5 casts (s8 +0x3B4 twice, untyped group +0x348 at +0x60/+0x64/+0x66), early `StgTmr` pointer; file changed on swfix |
| C' | st0b | `func_801045F8` | `scene_and_near_actors.c` | 772 | 5 | MATCH | 3 s32 casts on `StgSub380` at +0xA4/+0xAC/+0xB4 kept so the table load is not scheduled above them |
| D | st09 | `Stg_obj_init_links` | `text.c` | 328 | 6 | MATCH | pointer words over the u16 pairs at +0x368/+0x36C/+0x370 |
| D | st1d | `Stg_obj_init_links` | `text.c` | 328 | 5 | 5 reloc | same pointer words; file changed on swfix |
| E | st09 | `func_801088B0` | `kind_actors.c` | 476 | 5 | misses by 6 lines (nonreloc 2) | scheduling of the `sw zero` stores at +0x35C/+0x360 |
| E | st03 | `func_8010E5C8` | `leash_objects.c` | 256 | 0 | no pair site | single s16 store at 0x34C inside sub(8); the honest form misses by 18 lines |
| E | st08 | `func_80107C70` | `walkers_and_painter.c` | 256 | 0 | no pair site | single s16 store at 0x34C inside sub(8); the honest form misses by 18 lines |

## Sites that look dishonest

- `STG_CLEAR_WORD` over `f74`/`pad75` and over `sub.flags` plus the next field: a word store over a byte or halfword and what follows it. The
  value is zero, so no split is wrong, but the field named covers less than the store writes.
- Both `Stg_obj_init_links`: pointer words at +0x368/+0x36C/+0x370 over the u16 pairs `f368`/`f36A`, `f36C` and `f370`/`f372`. These are not pair
  stores, and no pair macro covers them.
- Group C: raw word stores on untyped locals; the macro did not change them.

No unaligned pair and no store across two different structs came up among the 124 uses.

## Not measured

- The farmhits scalez3c (st06) pool, outside the time box.
- The 20 functions of the D14 list in `docs/hard/hard-m7-retry16c.md` still FUNCTIONAL on this branch: st08 `Stg_near_actor_init`; st09 `func_80105870`,
  `func_80109FA0`; st0d `Stg_near_actor_init`, `func_80102B14`, `func_8010390C`, `func_80107EF8`, `func_8010964C`, `func_80109944`; st1a
  `Stg_near_actor_init`, `func_8010C1C8`, `func_8010C3CC`, `func_80113E04`, `func_80114A7C`, `func_80114DD8`, `func_80115A90`, `func_80117AB4`, `func_80118560`,
  `func_80119320`, `func_8011F3E0`. A text scan only (no diffs): almost all carry a word store at +0x15C, which is `STG_SET_SCALEZ_COLOUR`'s
  field rather than a generic pair.
- The scalez3b / scalez3c docs were scanned by a pattern that found 0 "device store" rows; their wording may differ, so they are not claimed as exhausted.

Dropped because MATCHING on this branch: st00 `func_8010F0B4`; st03 `func_8010B63C`, `func_8010CB4C`, `func_8010D020`, `func_8010E300`; st08
`func_80107620`, `func_80107AE4`; st0d `func_80102168`, `func_80103474`.

## Build checks

All 124 uses in place, both exit 0. `make check` builds the default form, where FUNCTIONAL functions are `INCLUDE_ASM`: it shows the header compiles
and the build stays byte-identical. The macro bodies are compiled for PS1 by the per-function diffs above, and for PC by `make pc-check`.

```
make check: all 251 files byte-identical (EXEs, payloads, archives)
make check: -G tripwire: 741 main C function(s) in 20 unit(s) compile the same at -G32 and -G64; ...
make check: shift census: 4,571 main-range reference site(s) in 162 object(s) all acknowledged (abs-sym 3,799, word 762, lui 9, jump 1)
pc-check: 226 files compile clean, lint: 69 sites acknowledged
```
