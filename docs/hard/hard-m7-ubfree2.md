# m7-ubfree2 r1: ubfree1's two ruled rows (lane6)

Base `bcb046564` (master merged into lane6). Rulings: user 2026-11-19 (D1 amendment: `D_800987B0` absolute in
`game_80063BA8.c`, a sized `ReqRec`); the 2026-11-10 Q26/Q28 ruling (the logo state record of `func_80011DA8` with named
fields). Figures are `tools/diff.py FUNC` (linked) or `--nonmatching` (differing lines, score, our size vs the target's).

| unit | function | B | class | result | evidence / reason |
| --- | --- | ---: | --- | --- | --- |
| main | `Player_post_request` | 104 | bound-overrun | MATCHING (`0df8e0dc3` and the two commits after it) | `extern ReqRec D_800987B0[1]` (include/reqrec.h) + `absolute_externs: [D_800987B0]`: the active, flags and phase stores by their own lui/%lo, the rest through `ReqRec *req` (the asm's $t0). The phase halfword is `PS1_SET_BYTE_PAIR(phase, f03, ...)`: +2 is a byte for `func_80063C30` (lb/sb), +3 is written only with it. Linked MATCH; functest kept (975 checks). |
| main | `func_80063BA8` | 32 | (neighbour) | MATCHING (unchanged tier) | Now `PS1_SET_BYTE_QUAD`, `PS1_SET_BYTE_BYTE_HALF` and `value = 0` on the record; linked MATCH. |
| main | `func_80063C30` | 704 | bound-overrun | FUNCTIONAL (m7-ubfree2fix r1; the MATCHING of `f3fe8ede6` went back behind the guard) | Its body, read through the typed `ReqRec *req`, builds byte-identical once `D_800987B0` is absolute (was 31 lines, score 823; still `--nonmatching` MATCH, 704 B). Not MATCHING: it indexes `Player_request_hold_bits` (a 16-byte symbol; `D_8008DD64` after it is the effect dispatch table of `game_80064060.c`) with the unchecked u8 `arg_a`, and no caller invariant is proven (`Player_post_request` has 292 C call sites; the functest's 256-word span is not evidence). The PC body reads the word through the RAM image at the table address + 4 * `arg_a`. Lever: a proof that `arg_a` < 4 for every poster of the request (the `Player_post_request` callers; `Moji_cmd_A5_aim_camera` writes only `flags`), then MATCHING with `u32 Player_request_hold_bits[4]`. Functest kept (27,697 checks). |
| logo | `func_80011DA8` | 480 | wide-store | FUNCTIONAL (not changed; rule conflict) | Measured: `LogoState Logo_state` (0x80059C50, 8 B: scene, scene_step, f02, f03, fade_level, fade_hold, f06, f07) in place of the four byte symbols, every user through the record. The record costs four MATCHING neighbours: cc1 keeps the address `Logo_state+K` (K > 0) in a saved register across calls where the original rebuilds it by lui per access (as it does for a plain symbol): `Logo_scene_fade` 15 lines (score 525, 316 vs 324 B), `Logo_scene_launch` 24 (1530, 736 vs 744 B), `Logo_scene_wait` 20 (1180), `Logo_scene_movie` 20 (1180); `Logo_scene_run` and `Logo_fade_draw` match. An unsized `LogoState Logo_state[]` gives the same four figures. `-O2 -fno-expensive-optimizations` on the file (measured only, no approval) is worse: 16 / 73 / 21 / 22 lines and `Logo_fade_draw` 1 line. All reverted; `make check` green. Question in the report. |

## Names (moved from docs/naming-log.md, m7-ubfree2fix r1)
- `ReqRec` (`include/reqrec.h`), the 12-byte request record `D_800987B0` that `Player_post_request` posts and `func_80063C30` steps:
  `active` (+0), `flags` (+1), `phase` (+2), `f03` (+3, written only with +2), `arg_a`/`arg_b` (+4/+5, the arguments of
  `func_80053A08`), `f06` (+6), `value` (+8). Behaviour names; the symbol keeps its default name.
- Proposals only (callers in other lanes' overlays): `Player_post_request` → `Req_post`, `func_80063C30` → `Req_step`, `func_80063BA8` → `Req_clear`.
