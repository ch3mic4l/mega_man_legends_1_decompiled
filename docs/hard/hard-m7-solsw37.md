# m7-solsw37 r1: FUNCTIONAL to MATCHING retries

Base: `dd2602acd7127e8f5c5a43c43ede1c70d640f485`, branch `solsw37`.
Result: **0 promoted, 9 misses, 7 untried after measurement/history screening**.
All production source, guards, fixtures, names, compiler settings and claims remain unchanged.
Conversion work stopped at 22:54 PST on 2026-11-03, before the 00:30 cutoff;
no remaining new, clearly allowed exact form was established. No permuter or test suite ran.

## Measurement conventions

The 16-entry census used `tools/diff.py FUNC --nonmatching`, with explicit units
for st03 `func_801125F8` and st0a `func_8010B444`. Main's two pool files use
-G32, overlays use -G0; no setting changed. `make expected` generated the missing
expected objects locally. Sandbox compiler failures supplied no scores; the
approved execution outside the sandbox supplied all measurements below.

Fresh trials compiled scratch copies of the pool file, enabling only the selected
function's existing NON_MATCHING guard and declarations. Other guarded bodies
remained assembly. Each function had a plain control measured in the same context.
No production source was edited. These figures differ from whole-unit NON_MATCHING
scores because local callees and relocation renderings change; that difference
is not a source-form gain. All sizes below are generated / original bytes.

## Census, in priority order

| Function | Initial differing lines / score | Generated / original B | Disposition |
| --- | ---: | ---: | --- |
| `Stage_choice_increment` | 6 / 35 | 132 / 132 | miss |
| `Stage_choice_set` | 10 / 60 | 116 / 116 | miss |
| `func_80113DB8` | 19 / 550 | 240 / 236 | miss |
| `func_8010AC9C` | 38 / 3595 | 368 / 316 | screened, untried |
| `func_8003AD14` | 50 / 277 | 1068 / 1068 | miss |
| `func_801125F8` | 75 / 4176 | 728 / 772 | screened, untried |
| `Effect_draw_radial_lines` | 79 / 3785 | 924 / 928 | miss |
| `func_800477A0` | 88 / 3270 | 1064 / 1064 | miss |
| `func_8010B548` | 101 / 4669 | 492 / 456 | miss |
| `func_8010B0A8` | 141 / 9750 | 832 / 716 | miss |
| `func_80047354` | 153 / 9548 | 768 / 848 | miss |
| `Camera_move_start_scene_hold` | 6 / 30 | 80 / 80 | screened, untried |
| `func_8010B444` | 7 / 35 | 260 / 260 | screened, untried |
| `func_800D8928` | 15 / 270 | 608 / 616 | screened, untried |
| `func_80107060` | 21 / 693 | 344 / 352 | screened, untried |
| `func_800D935C` | 38 / 1605 | 220 / 244 | screened, untried |

The brief's first-priority designation was followed before the remaining five
entries. Its "never tried by Sol" wording is stale for several entries: prior
solsw2/12/15/19 logs already describe them. Their refused paths were screened out.
The aggregate-row probes below also overlap earlier 2-D row studies; they are
controls on a real row aggregate, not claimed as a new technique.

## Fresh misses

- **`Stage_choice_increment`:** plain control 1 / 10, 132 / 132. A real 128-word row
  aggregate, an explicit saved record/word index and a packed-word snapshot each
  remain 1 / 10, 132 / 132. The address-add operand order is still reversed.
  No PS1_A/PS1_P round trip or cancelling negation was used.
  Prior: `hard-m7-mainretry3.md`, `hard-m7-lastasm2.md`,
  `.team/prior/hard-m7-solsw2.md` and `hard-m7-solsw15.md`.
- **`Stage_choice_set`:** plain control 5 / 35, 116 / 116. Real row aggregate:
  7 / 235, 116 / 116; two compound masked updates: 5 / 35, 116 / 116;
  packed-word snapshot/update: 20 / 245, 120 / 116. No match.
  Prior: `hard-m7-maineighteenth1.md`, `hard-m7-lastasm2.md`,
  `hard-m7-retry10a.md`, `.team/prior/hard-m7-solsw2.md`.
- **`func_8003AD14`:** plain control 16 / 107, 1068 / 1068. Named const tag
  mask and prefix, initialized once and used in both loop branches, tie it.
  Non-const named values: 38 / 1122, 1068 / 1068. Signed packed-choice word:
  31 / 807, 1084 / 1068. The 11-01/11-02 named-constant ruling and 11-02
  dead-value-reuse permission do not resolve its register allocation. No fresh
  loop-counter/declaration permutation or out-of-bounds key cursor was tried.
  Prior: `hard-m7-lane6.md`, `hard-m7-mainfifth1.md`, `hard-m7-mainbig5.md`,
  `.team/prior/hard-m7-solsw2.md`.
- **`func_80113DB8`:** plain control 14 / 520, 240 / 236. A real five-counter,
  five-countdown record with true arrays and two key words ties it; using the
  existing typed state byte also ties it, as does a structured success arm.
  The 11-02 final-table-load carry across the state increment stays refused;
  the 11-03 load-before-opaque-call ruling does not cover that case.
  Prior: `hard-m7-stagerule1.md`, `hard-m7-retry7c.md`,
  `.team/prior/hard-m7-solsw19.md`.
- **`func_80047354`:** plain control 153 / 9548, 768 / 848. One mode-byte
  snapshot reused by the switch, spawn predicate and entry choice gives
  151 / 11313, 764 / 848. Keeping the complete mode in the existing local and
  masking at each use gives 152 / 10843, 768 / 848. No opaque call was crossed
  by the snapshot; neither variant matches. Existing alias-safe child copies
  were retained; no raw record-pair copy or tail-shaping device was tried.
  Prior: `hard-m7-mainretry5.md`, `hard-m7-maintwentieth1.md`,
  `.team/prior/hard-m7-solsw19.md`.
- **`func_8010B548`:** plain control 101 / 4669, 492 / 456. Direct arguments
  through real four-halfword array unions at the attachment/player offsets give
  92 / 3154, 452 / 456, eliminating local input copies without scalar indexing.
  Combining those arrays with the genuine +0x308 control record, a watched-word
  union and its distinct pitch/target/speed fields gives 70 / 2821, 456 / 456
  with s16 masked locals; u16 locals give 43 / 893, 456 / 456; u32 locals give
  87 / 2637, 444 / 456. Swapping the independent mask reads gives 43 / 933,
  456 / 456. Declaring the control pointer first gives 50 / 490, 452 / 456.
  The 10-26 typed-subrecord rule and 11-02 independent-field-read ruling allow
  investigation, but no exact form results. No one-use carried pointer was used.
  Prior: `hard-m7-families3.md`, `hard-m7-stageasm34.md`,
  `hard-m7-stagefam3.md`, `.team/prior/hard-m7-solsw12.md`.
- **`func_8010B0A8`:** plain control 141 / 9735, 832 / 716. True position/SVECTOR
  unions used at the original positions give 123 / 7825, 776 / 716. Direct
  SVECTOR/VECTOR aim fields give 104 / 5420, 696 / 716. Combining genuine control
  fields, a complete position-union copy and direct unsigned fixed-point stores
  gives 62 / 3503, 724 / 716, with the original 0x30 frame. Register allocation,
  load order and product scheduling still differ. This extends the prior control
  probes with direct position unions; no scalar player extern, saved single-use
  address, pad local or changed callee prototype was used.
  Prior: `hard-m7-stagefam3.md`, `hard-m7-families5.md`,
  `.team/prior/hard-m7-solsw12.md`.
- **`Effect_draw_radial_lines`:** plain control 72 / 3750, 924 / 928. An additive phase
  accumulator gives 88 / 4580, 916 / 928; full-width arm/segment indices give
  112 / 5012, 872 / 928. Neither matches. The assembly-supported narrow indices
  remain in the unchanged FUNCTIONAL body; no primitive or ABI change was made.
  Prior: `hard-m7-mainretry4.md`, `hard-m7-mainretry5.md`,
  `hard-m7-maintwentieth1.md`, `hard-m7-lane4h.md`.
- **`func_800477A0`:** plain control 72 / 3220, 1064 / 1064. A genuine matrix/
  eight-word union with the current first diagonal access gives 68 / 3080,
  1060 / 1064. Typing all three diagonals through that union gives 135 / 3715,
  1056 / 1064. Independent initialization stores remain in their existing order;
  no exact form results. Prior: `hard-m7-mainbig5.md`, `hard-m7-stageasm48.md`.

## Screened without a fresh source form

- `func_8010AC9C`: `.team/prior/hard-m7-solsw12.md` already combines a true
  control array, scale pair and allowed independent stores: 2 / 60, 316 / 316.
  `hard-m7-smallasm2.md` identifies the remaining early table-load carry before
  the flag-word store. That is not the newly allowed load before an opaque call.
  No new source form selected; not counted as a fresh miss.
- `func_801125F8`: `hard-m7-stagefam5.md`, `hard-m7-families4.md` and
  `hard-m7-retry7c.md` record the frame-shaping blocker. The current frame is
  0x30 versus the original 0x58; no one original logical sibling covering the
  entire gap was established. No pad local or union of siblings was attempted.
- `Camera_move_start_scene_hold`: `.team/prior/hard-m7-solsw15.md` already
  tested named const/non-const scene markers after removing the zero-index device.
  A parked zero index is still refused. No new form selected.
- `func_8010B444`: prior solsw12/18 logs already test direct position/motion
  views, complete vector unions, early returns and store permutations. Its
  remaining a0/s0 issue has no new ruling path; those trials were not replayed.
- `func_800D8928`: prior solsw14/22 logs identify the cancelling flags self-store.
  Independent store order does not permit it; no new form selected.
- `func_800D935C`: prior solsw14/22 logs identify the position self-stores.
  The self-store-free form is short; no new form selected.
- `func_80107060`: `hard-m7-retry5a.md`, `hard-m7-retry11b.md` and prior solsw20
  identify the one-use +0x308 pointer across calls. No second honest distinct
  field use exists in this function; the D7 device was not restored.

## Families outside the pool

`tools/families.py` found the following copies. No family had two pool members,
and none was edited or ported because no pool function matched.

| Pool function | Original B | Other copies, all outside the pool |
| --- | ---: | --- |
| `func_8010AC9C` | 316 | st0c `func_80107C1C`, st10 `func_80107940`, st11 `func_80106558` |
| `func_8010B0A8` | 716 | st0c `func_80108028`, st10 `func_80107D4C`, st11 `func_80106964` |
| `func_8010B548` | 456 | st0c `func_801084C8`, st10 `func_801081EC`, st11 `func_80106E04` |
| `func_801125F8` | 772 | st05 `func_8012478C`, st0e `func_8010714C`, st14 `func_801115E0`, st1a `func_80120950` |
| `func_80113DB8` | 236 | st13 `func_8011465C`, st1b `func_8010BEBC` |
| `func_8010B444` | 260 | st0c `func_801083C4`, st10 `func_801080E8`, st11 `func_80106D00` |
| `func_800D935C` | 244 | st00 `func_80110070`, st05 `func_80122764`, st06 `func_8011DEA8`, st09 `func_80113878`, st0a `func_80112638`, st0b `func_80111558`, st13 `func_80102C7C`, st14 `func_801107AC` |
| `func_80107060` | 352 | st09 `func_8010A68C`, st0e `func_801019DC`, st13 `func_8010C0DC`, st14 `func_801087E0`, st1a `func_8010D124`, st1d `func_80113788` |

## Questions

None. No ambiguous form is proposed for MATCHING. All existing assembly-derived
fixtures and prior equivalence evidence remain unchanged; test execution belongs
to the orchestrator under this brief.
