# m7-frc2 r1: frame-sibling study batch C2, frame-right retries + farm permuter (farmhits)

Batch C2 of `.team/orch/frstudy1-report.md`: 12 FUNCTIONAL functions whose original frame an allowed form builds. Each got
the honest frame form in its body, then one farm permuter run per family (`tools/permute_farm.py --cores 8 --time 25m
--deadline 1800`, one job at a time). Figures are `tools/diff.py --nonmatching --by-name` (differing lines / score); a
by-name diff shows a FUNCTIONAL body's local `j` targets shifted (`i` lines), so each MATCH was confirmed by promoting the
function alone (`ninja`, `tools/diff.py`: MATCH, then `make check`).

## Result per function

| function | file | frame form | before | now | permuter | result |
|---|---|---|---|---|---|---|
| st00 `func_80119580` | `st00/sprite_palette_anim.c` | `s32 unused[2]`, re-cited to same-file `func_80118EF4` (0x20 frame, ra at 0x18, sp+0x10..0x17 untouched) | FUNCTIONAL (cross-overlay sibling) | MATCH | none needed | **MATCHING**, functest dropped |
| st1a `func_80122A24` | `st1a/boss_and_shots.c` | `s32 unused[4]`, same-file `func_80122268` (0x40 frame, sp+0x10..0x37 untouched) covers sp+0x10..0x27 | 24 / 374 | MATCH | none needed | **MATCHING**: the fB4 word written `0x02000000 \| (state << 3) \| (state << 11) \| (state << 19)`; functest dropped |
| st13 `func_8010FD0C` | `st13/objects_and_actors.c` | `StgSub *sub = &r->sub` at the top (live across rsin/rcos: s1, 0x20 frame), two fields through it (10-26) | D12 identical arms | MATCH | none needed | **MATCHING**, D12 arms gone, functest dropped |
| st0d `Stg_rowtab_create` | `st0d/near_actors_and_awards.c` | already right; the D15 carry temp removed | 2 (with the device), 15 / 605 (plain, store last) | MATCH | none needed | **MATCHING**: `rec[0x8A] = owner->f01;` stands after the +6 store, where the asm loads it (another base: no compiler moves that load above the +0x8B..+0x98 stores); st0d entry of the shared functest dropped |
| F129 st03 `func_8011137C`, st12 `func_80106F28`, st19 `func_8010B64C`, st1b `func_8010A380` | st03/st12/st19/st1b | `s16 facing`, `s16 heading` (lh/sh) gives the original 0x48 frame | 44 / 1952, 436 B (st12/st19/st1b) | 23 / 1203, 428/424 B (st03 25 / 1213) | `bntemwk9` (st1b) | FUNCTIONAL: best 575 from base 1175 only with `new_var` copy temps (refused) |
| main `func_8001E4C4` | `main/scene_script.c` | already right (no change) | 6 / 38 | 6 / 38 | `botubxzz` | FUNCTIONAL: best 20 from base 30 with `do { i++; tab_a++; } while (0)` or `tab_b++` after the loop (refused / wrong) |
| main `func_8003EEC0` | `main/actor_actions.c` | already right (no change) | 1 real line (call delay slot) | same | `bpqxtt5x` | FUNCTIONAL: best 175 from base 200 only by overwriting `tgt`, which is read later (wrong code) |
| F670 st05 `func_80115430`, `func_801157E4` | `st05/leashed_route_actors.c` | `s32 unused[2]`, same-file `func_801143D8` / `func_801144D4` (0x30, s0 at 0x20) | 46 / 958, 0x28 frame | 32 / 870, 0x30 frame, 944/948 B | `bqpn136w` (80115430) | FUNCTIONAL: best 380 from base 660 only with `new_var` copy temps (refused) |

## Farm permuter jobs

| job | function | machine | queue wait | search | iterations | base -> best |
|---|---|---|---|---|---|---|
| `bntemwk9` | st1b `func_8010A380` | white-box | 167 s | 1500 s (timeout) | 187,691 | 1175 -> 575 |
| `botubxzz` | main `func_8001E4C4` | big-box | 0 s | 1500 s | 218,011 | 30 -> 20 |
| `bpqxtt5x` | main `func_8003EEC0` | aramis-farm | 87 s | 1500 s | 56,233 | 200 -> 175 |
| `bqpn136w` | st05 `func_80115430` | big-box | 0 s | 1500 s | 140,738 | 660 -> 380 |

4 runs (of 12 allowed). The four matches needed none. No row went without its planned run.

## C forms tried (no permuter)

- st1a `func_80122A24` fB4: `(state * 8) | ((state << 11) | 0x02000000) | (state << 19)` 8 / 105 (gcc reassociates the constant);
  `(state << 11) | 0x02000000 | (state * 8) | ...` 3 / 15; `+` for the constant 8 / 255; every order with the `<< 3` term
  first and the constant beside it: MATCH.
- st13 `func_8010FD0C`: plain single return with `sub` set after the drift 10 / 239 (no s1, 0x18 frame); `sub` at the top: MATCH.
- st0d `Stg_rowtab_create`: the `+0x8A` store last 15 / 605; after the `+6` store: MATCH.
- main `func_8001E4C4`: `i++` before `tab_b++` 8 / 58; `for` loop 6 / 38; `for` with all three increments 9 / 68; indexed
  `tab_a[i]` 13 / 639. The counter stays in s2 (the original has it in s1).
- main `func_8003EEC0`: `!tgt || ... || func(...)`, `(D & 2) == 0`, `Nearobj_target[0]` in place of `tgt`, an assignment in the
  call test: all 1 real line (the original fills the `func_8003F224` delay slot with `move a0,s0`).
- F670: `s16`/`s8` locals for the timer, `f44` and the direction (frstudy1): no change.

## Found on the way (not done here: other lanes' files)

- st09 `func_8010F1B8` and st1a `func_8010F3E0` (`st1a/ground_actors.c`), twins of st13 `func_8010FD0C`, are still MATCHING
  with the D12 identical `if (sub)` arms; the st13 form (sub at the top, `sub->flags`) should match there too.
- st0a, st0b and st17 `Stg_rowtab_create` (same 81 instructions as st0d's) keep the D15 carry temp; the st0d form should match.
- The `func_800176DC` hook in `src/pc/functest/wraps.c` / `configure_pc.py` served only st00 `func_80119580`'s dropped test;
  a NULL hook just calls the real function, so it is harmless and left for a cleanup.
