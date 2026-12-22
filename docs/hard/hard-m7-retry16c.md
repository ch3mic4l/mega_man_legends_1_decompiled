# m7-retry16c: functions that stay FUNCTIONAL

Lane 4 (mml-coder4), base `91f6362e1`, no master merge. Figures come from `tools/diff.py FUNC --unit UNIT --nonmatching --by-name` on
the lane's tree, measured 2026-11-07. Pool: the FUNCTIONAL functions of st00, st03, st1a, st09, st08 and st0d in files no other lane's
branch changes (161 functions). The only new forms tried were those opened by the 2026-11-03..07 rulings. Forms already logged in
`docs/hard*.md` were not repeated.

## Tried this round (closest first)

| Function | Unit | Before | After | What was tried here | Why it stays |
|---|---|---|---|---|---|
| `func_80109DF4` (456 B family with st05 `func_8012114C`, st06 `func_8011C890`) | st08/walkers_and_painter | 100 | 100 (C unchanged) | Ruling 2026-11-03 (st05 `func_8012114C` per-function setting, measure first), applied to the family copy: 17 single `-fno-*` flags through a `files:` `{opt: ...}` entry. Best score was 100 (no change) with `gcse`, `strength-reduce`, `thread-jumps`, `caller-saves`, `function-cse`, `defer-pop`, `peephole` and `force-addr`. The other flags were worse: 120 with `cse-skip-blocks` and `rerun-cse-after-loop`, 230 with `expensive-optimizations`, 425 with `cse-follow-jumps`, 573 with `omit-frame-pointer`, 1240 with `force-mem`, 1679 with `schedule-insns2`, 1805 with `schedule-insns`, 2540 with `delayed-branch`. Four f18 read forms scored 760, 760, 200 and 280. | Register allocation: cc1 reloads `sub->dir` into a0 where the original uses v1, and it forms `z - 0x41` late. No single flag moves that, so no setting is kept and `config/compilers.yaml` is unchanged. |
| `func_80117B0C` (76 B) | st1a/actor_chaser | 10 | 10 (C unchanged) | `func_80118138(rec, (rec->f08++, owner))` scored 10. Using the `void *` parameter directly (no typed local) also scored 10. | The original loads the byte through a0 (`move a0,s0; lbu v0,8(a0)`), cc1 through s0. Earlier logs (retry rounds, farm permuter `v3xo9j79` with 443k iterations) found no form. The extra-argument / cast workaround is refused. |
| `func_80116C10` (248 B) | st1a/actor_chaser | 5 | 5 | asm read against the 11-03..07 rulings | D7 single-use pointer at +0x4E0 kept across a call (devsweep2, stageasm52). The 11-03 early-LOAD allowance does not cover an address kept across a call (ruling 2026-11-07). |
| `func_80105DD8` (152 B) | st1a/main_gate_scenes | 10 | 10 | asm read | Needs the `Stg_flags_clear` cast read, still an open question (earlier report Q3). |
| `func_8010386C` (364 B) | st08 | 25 | 25 | asm read | D7 one-use tail pointer at +0x348. |
| `func_8010885C` (364 B) | st03 | 80 | 80 | asm read | Same D7 tail pointer at +0x348 as `func_8010386C`. |
| `func_80119580` (460 B) | st00 | 25 | 25 | asm read | Pad frame gap. The same-file siblings have a 48 B frame without this slot, so the 11-01 sibling-shared slot does not apply. Other-file siblings were refused 2026-11-07. |
| `func_80114170` / `func_80118DC0` (512 B family) | st00 / st09 | 30 / 30 | 30 / 30 | asm read | Family logged across many retry rounds. No 11-03..07 ruling covers its remaining scheduling difference. |
| `func_80122DEC` / `func_80122FA0` (436 B family) | st1a | 40 / 40 | 40 / 40 | asm read | Logged in families10 and retry7. No new ruling applies. |
| `func_80118270` (108 B) | st1a | 53 | 53 | asm read | Logged earlier. No new ruling applies. |
| `func_80101604` (404 B) | st08 | 65 | 65 | asm read | f12E store schedule, logged earlier. |
| `func_801129D4` (224 B) | st00 | 80 | 80 | asm read | Logged earlier. No new ruling applies. |
| `func_8010D3E4` (28 B) | st03/forest_dialog_lead | 100 (32 vs 28 B) | 100 | asm read | The original shares its `jr` delay-slot `nop` with `func_8010D400` (`docs/hard-ptrorder.md`). This needs a split or linker change, not a C form. |

## Matching under NON_MATCHING only through a refused device (72 functions, not retried)

These bodies already match, or nearly match, under `NON_MATCHING`, but only through a form that a ruling refuses:

- **Cast word store at +0x15C (devicelint D14, 45 functions).** These are left to m7-scalez1 (swfix): it defines the
  `STG_SET_SCALEZ_COLOUR` macro allowed 2026-11-07 and promotes the group. The 45 are:
  - st1a: `func_80117AB4`, `func_8010C1C8`, `func_80114A7C`, `func_8010C3CC`, `func_80114DD8`, `func_80115A90`, `func_80118560`,
    `func_80113E04`, `func_8011F3E0`, `Stg_near_actor_init`, `func_80119320`
  - st00: `func_8010F0B4`, `func_8010648C`, `func_80106974`, `func_80102410`
  - st03: `func_8010B63C`, `func_8010D020`, `func_8010E300`, `func_8010BA38`, `func_8010E5C8`, `func_8010B6D0`, `func_8010D130`,
    `func_8010C6A8`, `func_8010CB4C`, `func_8010A5D0`, `func_80105360`
  - st08: `func_80107620`, `func_80107AE4`, `func_80107C70`, `func_80105C2C`, `Stg_init_animated_object`, `Stg_near_actor_init`
  - st09: `func_80107D28`, `Stg_obj_init_links`, `func_80105870`, `func_80109FA0`, `func_801035F4`
  - st0d: `func_80102168`, `func_8010964C`, `func_80102B14`, `func_80109944`, `func_80107EF8`, `Stg_near_actor_init`,
    `func_80103474`, `func_8010390C`
- **Carry temp across a store (refused 2026-11-02, 10 functions):**
  - st00: `func_80113C30`, `func_801075D0`, `func_8010388C`
  - st1a: `func_80101AC0`, `func_80108958`
  - st08: `func_8010E6C4`
  - st0d: `func_8010A670`, `func_8010BB48`, `func_80104C9C`
  - st09: `func_80104A70`
- **Identical if/else arms (D12, refused 2026-11-02; retry15b logged them unchanged):** st03 `func_80112348`, st1a
  `func_801206A0`, st09 `func_801131FC`.
- **D7 early address held across calls:** st0d `func_801029D4`.
- **F354 early table pointer (refused 2026-11-03):** st0d `Stg_entry_setup`.
- **Counter sign-extended after every step:** st09 `func_80107334`. The `s16` counter form is logged in its family docs.
- **Logged as families or refused in earlier hard docs:**
  - st09: `func_8011661C`, `func_80116104`, `func_801161E0`, `func_80113878`, `func_80109C94`
  - st00: `func_80110070`, `func_801164A8`, `Stg_entry_setup`, `func_80105DEC`
  - st0d: `func_801060A4`
  - st08: `func_80108D18`

## Not retried this round

The remaining 58 functions of the not-matching group score more than 100 (from 110 for st08 `func_8010A418` to 12790 for st0d
`func_80108040`). No ruling from 2026-11-03..07 names any of them, and none uses one of the newly allowed forms. Their earlier logs
are in `docs/hard*.md`. st1a `func_801292AC` (248 B frame family) is on the never-touch list.

No farm permuter run was spent: no function in the pool was a near miss under an allowed form.
