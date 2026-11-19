# m7-matchsweep2: matchsweep1's rulings and found work (lane6)

Range base 5b698100c (after m7-matchsweep1fix). Rulings applied: orchestrator 2026-11-18 Q1 (st0c `Stg_entry_setup`'s `rect_off` reuse is
the allowed dead-variable reuse) and Q2 option (b) (apply formlint's plain forms to the FUNCTIONAL body first, then promote). Every
promotion's body builds byte-identical in the linked build (`tools/diff.py` MATCH, `make check` green) and keeps its registered functest.

## Tier changes

| Function | Bytes | Old -> new | Commits | Functest |
|---|---|---|---|---|
| st0c `Stg_entry_setup` | 464 | FUNCTIONAL -> FAKEMATCH(frame-pad, D7) | 30248bed0 (+ comment-only follow-ups) | st0c_Stg_entry_setup |
| st0e `func_8010645C` | 268 | FUNCTIONAL -> FAKEMATCH(D7) | 526ca6c91 (plain forms), 6994a8e4a | st0e_func_8010645C |
| st17 `func_8010B458` | 200 | FUNCTIONAL -> FAKEMATCH(D7) | 378f786bf (plain form), 64ce3872c | st17_func_8010B458 |
| st0e `func_80106380` | 220 | FUNCTIONAL -> FAKEMATCH(D7) | ef797f34e (macro), 77a99fdfe | st0e_func_80106380 |
| st17 `func_80109D18` | 324 | FUNCTIONAL -> FAKEMATCH(D7) | 6bd3f0ef0 (macro), 913d3a71c | st17_func_80109D18 |
| st17 `func_80109A58` | 588 | FUNCTIONAL -> FAKEMATCH(D7, addr-across-call) | 4f32d5a7d (macro), 181b1fb78 | st17_func_80109A58 |

Measured for Q1: st0c `Stg_entry_setup` with a separate `word` local for the entry word instead of reusing `rect_off` also builds
MATCH (`tools/diff.py --nonmatching`), so the reuse is the original's form, not a codegen device; the NEEDED comment says so.

## Pair-macro rewrites that stay FUNCTIONAL

| Function | Bytes | Macro sites (commit) | What still keeps it FUNCTIONAL |
|---|---|---|---|
| st05 `func_80117380` | 272 | +0x15C, +0x36C, +0x44, +0x48, +0xA (eaa4bdbe7) | pos copied whole to +0x374 through a `StgPos` view (the form of the 11-10 refusal at +0x364; question 1 below) |
| st05 `func_8011ADB4` | 492 | +0x64, +0xA x3 (ad4f00ec1) | the raw `(u8 *)obj + 0x440` sub-record view across calls (needs a typed sub-record; +4 is written as a word and later as a halfword) |
| st0d `func_80109944` | 244 | +0x64 x2, +0x54, +0x58, +0x44, +0x48, +0x350, +0x74, +0x15C (c6f493060) | `*(u8 *)&rec->f360 = 0`, a byte cast store over the `s16` f360 (11-11 Small Q4; question 2 below) |
| st19 `func_801039B8` | 388 | +0x64, +0x2C8/+0x2CC (over `f2C8.pos`), +0x74 (6f0acce7c) | the raw +0x2C8 view across func_800322A8 (needs a typed st19 sub-record) and a narrow store to `sub.f4`'s high byte |
| st14 `Stg_actor_variant_init` | 408 | +0x15C, +0x64, +0x70, +0x74 (88871376f) | the +0x348 block pointer across calls (D7), raw byte stores at +0x67 (inside f66) and the pad bytes +0x384/+0x386 |

## st13 `func_80107640` (628 B)

The functest `st13_func_80107640` (34aa97fca, lint fix 8492df604) models the asm: every state, stage, flag and timer branch, each
callee's reload pokes, five hand rows; three hand mutants (0x1E -> 0x27, the +0x48 object store moved after func_80017C30, the low-byte
test dropped) fail it. The FAKEMATCH(D7, addr-across-call) promotion (9a7f9f696) was reverted (00ca66a2b): `fakematch --check` finds
the cast word read `*(u32 *)((u8 *)rec + 0x48)` over `f48`/`f4A` (cast-read, a UB class), which the matchsweep1 note missed. It stays
FUNCTIONAL, now with the functest (69db904d1 names both in its comment).

## Questions

1. st05 `func_80117380` (and its st05 sibling `func_8010BBFC`): is the `StgPos` view copy to +0x374 the 11-10 "+0x364 view copy"
   refusal (so it waits for the post-1.0 per-kind record types), or may it go MATCHING as it is now?
2. st0d `func_80109944`: st0d uses f360 as a byte (the MATCHING `func_80109A38` reads it through a raw `(u8 *)rec + 0x360` view). Can a
   byte-field view for st0d's +0x360 (struct work) make the clear plain, or does it stay FUNCTIONAL?
