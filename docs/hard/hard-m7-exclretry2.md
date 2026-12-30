# m7-exclretry2 r1

## Retry setup

The source rows come from lane1's `functriage4.tsv`. The merge of master
`7d8f6a48a` produced BASE `72b8230c7`. A file counted as branch-changed
when it both differed from master and had a non-merge commit in
`master..<branch>` on that path. The checked-out lane1 ref is `farmhits`.
The [retry ledger](hard-m7-framesib4.md#m7-exclretry2-r1) records the outcome
for every row.

## Measured forms

| Function | Census source | Form | Result |
|---|---|---|---|
| st05 `func_8010BBFC` | [union1, named stores](hard-m7-union1.md#s1-and-s2-declared-type-union-linked) | Flat kind-0/sub-5 motion fields and a `StgPosArr` at +0x374, existing pair macros, and an aggregate copy of the actual `StgPos32Arr` at +0x1C | Linked MATCH, 272 B. Rebuilding the fix from four separate generic fields in an intermediate trial cost 15 differing lines, score 1108, 276/272 B. |
| st05 `func_8011DE74` | [heldmatch1](hard-m7-heldmatch1.md#held-body-results) | Direct kind-9 fields at +0x520 and +0x524 | The earlier linked trial missed by three lines. The retry by-name comparison was 6 lines, score 180, 348/352 B. |
| st05 `func_8011DE74` | [heldmatch1](hard-m7-heldmatch1.md#held-body-results) | Same fields with an F1 boundary around the draw-enable clear | Linked MATCH, 352 B. The boundary keeps the clear in the original schedule. The FAKEMATCH marker records the 2026-11-18 ruling. |
| st05 `func_8011ADB4` | [matchsweep2](hard-m7-matchsweep2.md#pair-macro-rewrites-that-stay-functional) | Real 14-vector brightness array, retaining the held raw work block | By-name MATCH, 492 B. A partial replacement that also types the hit array, chase extent and +0x448/+0x44A clear differs by 7 lines, score 55, 492/492 B. |
| st05 `func_8011CE1C` | [heldmatch1](hard-m7-heldmatch1.md#held-body-results) | Kind-0/sub-0 parent fields at +0x442 and +0xC4, retaining the held child stores | By-name 12 lines, score 60, 368/368 B. |
| st05 `func_8011CE1C` | [heldmatch1](hard-m7-heldmatch1.md#held-body-results) | Same parent, true child arrays and direct shifted assignments, tested as named fields and as indexed elements. Also tried unsigned multiplication by 65536. | Each 31 lines, score 1275, 340/368 B by name. |

## Record extent and fixture paths

- `St05_init_offset_actor` (was `func_8010BBFC`). Scratchpad +0x58
  leads to `D_8012D9C4[0][5]`, then `func_8010BBC0` selects
  `D_80130AFC[0]`. The pool slots are 0x3C0 B. The update
  `func_8010BD0C` saves the current motion at +0x2C. The initializer
  ends its typed prefix at +0x37C and passes two real arrays to
  `func_8002FFC4`, which indexes positions and fixed coordinates 0..2.
  The initializer has no conditional or empty-input path. The retained
  `st05_St05_init_offset_actor` fixture covers zero and signed boundary
  headings, both initial states of flag mask 2, copying all four fix
  words and both position words, and the calls with zero arguments
  among the ordered snapshots.
- `func_8011DE74`. Scratchpad +0x5C leads to `D_8012DB04[9][5]`,
  then `func_8011DDF8` selects `D_80131A5C[0]`. The pool slots
  are 0x5A4 B and the typed prefix ends at +0x528. `func_8011DFD4`
  reads the link and the dispatcher and `func_8011E334` read and
  enable the draw flag respectively. The fixed 16-slot scan includes
  two skip paths. The `st05_func_8011DE74` fixture uses inactive slots
  of the right kind and active slots of the wrong kind. Its zero-match
  case preserves the incoming link. Other cases select the last of
  multiple matches and a match created by the animation call in slot
  15. The fixture also exercises zero height, state 0 and state wrap
  to 0, and checks the draw clear and owner store.

## Question 5

- st05 `func_8011ADB4` remains FUNCTIONAL. Scratchpad +0x5C selects
  `D_8012DB04[0][0]`, then `func_8011A9EC` selects
  `D_80131988[0]`. The frame step independently confirms 14 brightness
  vectors at +0x180. `func_8011D830` passes nine 16-byte rows starting
  at +0x450 to the near-object routine, which updates each second word.
  `func_80036478` and the chase step use a 16-byte block at +0x4E0.
  The initial word clear at +0x444 still covers the halfword countdown
  and the upper half at +0x446, where the observed sites establish no
  independent field. The later halfword write follows the animation
  call. The observed layout leaves the width of the countdown storage
  and the meaning of the adjacent bytes unresolved. A declared shared
  representation or a ruling on the mixed-width access is needed.
- st05 `func_8011CE1C` remains FUNCTIONAL. The parent target at +0xC4
  is corroborated by the query setup before `func_80030418`, and
  `func_8011A9EC` writes the halfword at +0x442. The allocated child
  comes from the 0x10C-byte pool and selects kind 1. Its three original
  unscaled word stores and shifted readbacks supply the held schedule.
  The genuine position and fixed-coordinate arrays fit the slot, but
  using direct fixed-coordinate stores is 28 B short. Keeping both
  unscaled and shifted stores for scheduling needs a ruling and a
  shared layout for the two interpretations of the storage. The
  retained fixture covers allocation failure, 512 stepped headings and
  eight additional boundary inputs.
