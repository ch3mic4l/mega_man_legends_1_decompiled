# m7-fp6split2: F105 and F044 to FAKEMATCH(ps1-split)

FP6-Q1 (a) (user 2026-12-02) carried on from `hard-m7-fablepass6.md`. BASE `e80214931a`. Both functions link byte-identical.

| Row | Function | Result | What the split body needed |
|---|---|---|---|
| F105 | `main/game_8002D004:Effect_draw_queued_squares` (740 B) | FAKEMATCH(ps1-split) | `PS1_GET_SCRATCH_HALF`, the two fp6split1 word macros, `PS1_ADD_PRIM_LEN`; the fog table's declaration moved above the neighbour's guard |
| F044 | `main/game_800203A8:Player_draw_prepare` (932 B) | FAKEMATCH(ps1-split) | the same scratchpad macros; `PL_WORK` members `f3A8` and `f3AC` beside `f3AA`; `gte_mfc2_sz3q` without a cast on the PC |

New macros:

| Macro | PS1 arm | PC arm |
|---|---|---|
| `PS1_GET_SCRATCH_HALF(off)` (`include/ps1ops.h`) | one `lhu` at the scratchpad address | the two bytes, little-endian |
| `PS1_ADD_PRIM_LEN(ot, p, len)` (`include/psyq/libgpu.h`) | `addPrimLen`'s two word stores | the same stores through the `u32 *` slot and the packet's `tag` member |

- A hand cast of the record pointer is refused in a split body (D17), also as `((PL_WORK *)pl)->f3A8`. A `void *` parameter and a typed local
  match with no cast.
- `Player_draw_prepare` takes `void *` so that `Actor_draw_all`'s call lines stay as on master: lane4 renames the tables on those lines.
- Hand mutants (MJS 261204-001745-29798a): five of five fail a functest (the halfword's high byte, the packet link, the slot update, the SZ3 shift,
  the vertex z member).
- **Promote in one commit.** `tools/fakematch.py --check --range` allows no body edit after the promotion, and a later fix of marker and body
  is a finding for good. Run devicelint on the first committed form before counting it as the promotion (here: two open findings on
  `Player_draw_prepare`, from the fixes in `62647917e2` and `17bf2ad04e`).
- **Cleared finding.** "FAKEMATCH marker and body edited together after promotion in 62647917e2bd" (`Player_draw_prepare`) was cleared by the
  orchestrator's ruling FP6SPLIT2-Q1 (a) (m7-fp6split2 review, item 1). `config/lint_accepted.yaml` cannot hold it: `tools/fakematch.py` counts
  `marker_body_history()` findings outside `Accepted.history()`. It stays printed for every range that includes `62647917e2`.
