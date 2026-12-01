# m7-stagefam8 r1: the 200/236/340 B stage families (st09/st0e/st13/st14/st1d)

Range base: `05d2299b0` (merge of master `b0326eba2`). No compiler flags or cuts changed.

## Census and history (step 0)

Members from `tools/families.py --json` at the base. Lines off are from
`tools/diff.py FUNC --nonmatching --unit <unit>` on the current `#ifdef NON_MATCHING` body
(score in brackets). "Best earlier form" pools the `docs/hard*.md` records. All three
families had a permuter search in an earlier round, so this round runs no permuter.

| family | member | state at base | lines off | best earlier form | permuter run |
|---|---|---|---|---|---|
| 200 B (calls `func_800322A8`) | st09 `func_8010C7F4` | ASM | – | – | y (earlier) |
| | st0e `func_8010402C` | ASM | – | – | y (earlier) |
| | st13 `func_8010E244` | FUNCTIONAL | 15 (715) | families2: 32 lines, permuter best 700; families10: typed `StgRgb` view 18 lines (1040), temp for the incremented byte 16 | y (families2, hard.md:797: permuter 800, manual 1810) |
| | st14 `func_8010A948` | FUNCTIONAL | 16 (1145), 196 vs 200 B | stageasm5/7/18 | y (earlier) |
| | st1d `func_80109F78` | FUNCTIONAL | **15 (415)**: closest | stageasm18; smallasm1 26 lines; stagefam1: "duplicate blue load, increment scheduling and signed -0x8000 OR; prior permuter results worse or non-equivalent" | y (earlier) |
| | st1d `func_8010EB88` | FUNCTIONAL | 15 (415) | same body as `func_80109F78` | y (earlier) |
| 236 B | st09 `func_8010C8BC` | ASM | – | – | y (earlier) |
| | st0e `func_801040F4` | ASM | – | – | y (earlier) |
| | st13 `func_8010E30C` | FUNCTIONAL | 15 (225) | families2:46: 30 lines, 240 vs 236 B (1407), permuter 8 min best 595; stageasm18: 232 vs 236 B, 15 lines | y (families2) |
| | st14 `func_8010AA10` | FUNCTIONAL | 13 (215) | stagefam1: "same blue reload/register issue plus heading reload after the call; prior permuter found no honest match" | y (earlier) |
| | st1d `func_8010A040` | FUNCTIONAL | **12 (435)**: closest | as above | y (earlier) |
| | st1d `func_8010EC50` | FUNCTIONAL | 12 (435) | same body as `func_8010A040` | y (earlier) |
| 340 B (local callee renamed per overlay) | st09 `func_8010C4A4` (callee `func_8010BED8`) | ASM | – | – | y (earlier) |
| | st0e `func_80103CDC` (callee `func_80103710`) | ASM | – | – | y (earlier) |
| | st13 `func_8010DEF4` (callee `func_8010D928`) | FUNCTIONAL | **15 (225)**: closest | families3:46: 25 lines, 336 vs 340 B (524); permuter score 310 only with `do{}while(0)` + statement expression (device, rejected); stagefam1: "prior near match uses empty do/statement expression; no new permuter" | y (families3) |
| | st14 `func_8010A5F8` (callee `func_8010A02C`) | FUNCTIONAL | 21 (750) | as above | y (earlier) |
| | st1d `func_80109C28` (callee `func_8010965C`) | FUNCTIONAL | 16 (190) | as above | y (earlier) |

The 340 B family's MATCHING caller is the 368 B family (st09 `func_8010C20C`, st0e
`func_80103A44`, ...); in st09 and st0e it passes `(u8 *)arg0`, so the 340 B prototype there
stays `(u8 *)` (prototypes follow the callers).

## Results (steps 1 and 2)

All 17 copies (6 + 6 + 5) are MATCHING (`tools/diff.py` MATCH on each; `make check` green). No compiler flag,
cut or permuter run was used.

| family | name | members | form that matches | commits |
|---|---|---|---|---|
| 200 B | `Stg_actor_fade_step` (second st1d copy `_alt`) | st09 `8010C7F4`, st0e `8010402C`, st13 `8010E244`, st14 `8010A948`, st1d `80109F78`, `8010EB88` | the bytes at +0x64 through the existing `StgBytes64` view (a typed sub-record pointer with 2+ uses, the D7 ruling), signed channels with no casts, and the `0x8000` tint in a `u32` local; `fade->f0` is reread rather than cached (a local costs 33 lines, 200 to 208 B; commented for formlint) | FUNCTIONAL `5f113e80d`, MATCHING `0f271f18d` + `a5a5eb670`, `[sym]` `61e35e7eb` |
| 236 B | `Stg_actor_face_player_fade` (second st1d copy `_alt`) | st09 `8010C8BC`, st0e `801040F4`, st13 `8010E30C`, st14 `8010AA10`, st1d `8010A040`, `8010EC50` | the heading turn (`func_80031BEC`), the `fA7 == -1` reset, then the 200 B fade form | FUNCTIONAL `824f364ca`, MATCHING `becb0cd55`, `[sym]` `4fe842e87` |
| 340 B | `Stg_actor_update_fade` | st09 `8010C4A4`, st0e `80103CDC`, st13 `8010DEF4`, st14 `8010A5F8`, st1d `80109C28` | the 200 B fade form, plus the `fA7` exit with the `f03 != 2` arm first; two formlint rereads (`f03`, `f0`) commented | FUNCTIONAL `23d0face2`, MATCHING `74a4ec670`, `[sym]` `263a9f1be` |

Before this round the closest were: 200 B 15 lines (415), 236 B 12 lines (435), 340 B 15 lines
(225). The functests stay as the copies' equivalence tests: `stagefam8_200`, `stagefam8_236`,
`stagefam8_340` and the per-copy st13/st14/st1d tests (PASS).

In st09 and st0e the 340 B copy keeps a `u8 *actor` parameter (the MATCHING 368 B callers pass
`u8 *`). The st0e prototype now sits in `src/ovl/st0e/text_8010148C.c`, not in
`st0e_decls.h`, because st14 includes that header and its own copy takes `StgRec *`.

## Step 3: single-copy FUNCTIONALs

Only today's rulings (user 2026-11-01) count as a new angle. No permuter reruns.

| function | earlier state | new ruling angle? | result |
|---|---|---|---|
| st1d `func_8010CF78` | 9 lines, 260 vs 268 B (frame 0x18 vs 0x20); `StgRec *objs[2]` refused as a frame device (sw29 r1b) | frame gap via a sibling-shared slot: checked | stays FUNCTIONAL. The 0x20 frame comes from `sw $v0, 0x10($sp)` / `0x14($sp)` after each `Pool_record_of_id` call, never read back. No other function in the overlays stores a `Pool_record_of_id` result to the stack (asm search of all 32 callers), so no sibling shares the slot; the gap is this function's own |
| st1a `func_80122268` | frame 0x18 vs 0x40 | none: named in the ruling as an unused frame local with no known source | not attempted |
| st14 `func_8010CDB0` | 4 lines, `mflo` register choice at two sites | none (register allocation; no ruling covers it) | not attempted |
| st1a `func_801022DC` | 7 lines; table-base scheduling, literal relocation; `[][7]` form is UB | none: the `[][7]` overrun is refused by name | not attempted |
| st1d `func_8010D27C` | 9 lines; sub-record pointer with one use | none: D7 needs 2+ uses, one use only to survive a call is a device | not attempted |
