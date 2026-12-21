# m7-d16main1 r1: misses and skipped items

Base `55af8acb7`. Steps 1 and 2 had no miss: the pair macros moved to `include/ps1ops.h` (`PS1_SET_HALF_PAIR` /
`PS1_SET_BYTE_PAIR`, the STG names are aliases), and all 25 A1 sites of `src/main/game_80064060.c` took
`PS1_SET_BYTE_PAIR(w->step, w->flag7, 0, 0)` byte-identically. Step 3 merged `StgInitA` / `StgInitB` into one
`StgInit` (the two views never overlap: A 0x00-0x07 and 0x0C-0x0E, B 0x08-0x0B and 0x0F-0x11), byte-identical.

## Retries after the merge (no MATCHING gain)

Candidates: FUNCTIONAL bodies that use the StgInit views, in files that no open branch (`decomp lane3 lane4 swfix
farmhits`) changes. All figures are `tools/diff.py FUNC --unit UNIT --nonmatching --by-name`; every edit was reverted.

| Function | Form tried | Result | Why it stays FUNCTIONAL |
|---|---|---|---|
| st0d `func_80102B14` | `StgInit *init = (StgInit *)h;` (the table passes `u8 *`, as sibling `func_80102F88` does), `init->f02 = 0; init->f00 = 0;`, both passes uncast | MATCH | the `StgEnt18` view (`u8 pad0[0x180]; SVECTOR e[20]`) overlaps StgRec past `f180[11]`; no ruling covers it (scalez2c) |
| st0d `func_8010390C` | not split-blocked: its one `StgInitA *` is already passed typed | not tried | halfword split into two byte-field tests (refused 2026-11-03; scalez2c) |
| st19 `func_801141F4` | `StgInit *sub = (StgInit *)((StgRec *)h)->f4E0;`, `sub->f02/f00 = 0`, `sub->f00 += 1`, every pass uncast | MATCH | `scene = D_800C4C48` holds a global's address in a saved register for reads of one word (+0x10) across calls (refused 2026-11-09, st19 `func_80113548`). Reading `D_800C4C48 + 0x10` directly: 89 lines, 1140 vs 1192 B |
| st19 `func_801158C4` | the same typed `sub`, every pass uncast | MATCH | the same `scene` address device |

The split is no longer a blocker for any of them: once the other devices have a form or a ruling, the typed
`StgInit *` passes need no cast.

## Skipped (not this lane's files)

- st17 (all of `src/ovl/st17/` is another lane's): `func_80106B70` (`group_06_scripts.c`); `func_8010702C`,
  `func_80107C38`, `func_80108040`, `func_80108B28` (`scene_text_groups.c`, also changed by an open branch);
  `func_80109334` (`orbit_actor.c`, also changed by an open branch).
- st1a `text_80113460.c` (changed by an open branch): `func_80113E04`, `func_80114A7C`, `func_80114DD8`,
  `func_80115A90` (also the D14 misses of `docs/hard/hard-m7-solsw125.md`).
- st1a `text_8010C530.c` (changed by an open branch): `func_801115A0`.

## Follow-up (not done here)

MATCHING code still casts between the two names at many passes (`(StgInitA *)` / `(StgInitB *)`: st1a
`text_80113460.c` 208, st19 `text_801141F4.c` 88, st0d `text.c` 65, st1a `text_80117BCC.c` 59, st17 files). Those casts
are now no-ops; dropping them is a cleanup for the lanes that own the files.
