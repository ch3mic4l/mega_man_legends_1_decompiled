# m7-solsw49 r1: bounded FUNCTIONAL-to-MATCHING retries

Base: `6b31b34032b59a3e7bab76ccc7247f6f6418111e`. Result: 0 promoted, 6 misses,
10 untried beyond fresh measurement and prior-attempt screening. All sixteen
production bodies and their FUNCTIONAL guards remain exactly at the base.
No fixtures, declarations, symbols, compiler settings or claims changed.

## Measurement conventions

Every pool entry was measured with `tools/diff.py FUNC --nonmatching` using its
configured pipeline: `main/game_80037534` at -G32, all overlays at -G0.
`make expected` supplied the initially absent expected objects. Initial sandbox
MASPSX `FileNotFoundError: '-G0'/'-G32'` failures supplied no scores; compiler
measurements succeeded through the authorized outside-sandbox execution path.

The fresh trials additionally compile only the selected guarded body as plain C,
with neighboring FUNCTIONAL bodies left as assembly, using the same configured
compiler stages and `diff.diff_function` with the current linked ELF. Compare a
trial with its isolated plain control, not the whole-file NON_MATCHING inventory:
section-relative calls and relocation renderings explain some count differences.
Sources, objects and listings for unsuccessful probes were confined to `/tmp`.
No permuter, farm test or local pc-test was run.

## Fresh inventory

Lines and scores are the whole-file NON_MATCHING measurements; sizes are C/original.
An exact FUNCTIONAL body containing a refused device is still not a promotion.

| Unit / function | Lines / score | Bytes | Disposition |
| --- | ---: | ---: | --- |
| st06 `func_80114988` | MATCH | 352/352 | untried; unsupported private frame gap |
| main `Stage_choice_increment` | 6 / 35 | 132/132 | miss; plain control 1 / 10 |
| st0a `Stg_actor_shadow_step` | 7 / 285 | 640/644 | untried; dependent shadow copy/update |
| st1a `func_80122DEC` | 8 / 40 | 436/436 | miss |
| st1a `func_80122FA0` | 8 / 40 | 436/436 | untried; unchanged twin, no matching form to port |
| main `Stage_choice_set` | 10 / 60 | 116/116 | miss; plain control 5 / 35 |
| st06 `func_80115F34` | 11 / 634 | 108/116 | untried; early single-use sub-record address |
| st1a `func_80122268` | 13 / 205 | 480/480 | untried; union-of-siblings frame proof refused |
| shl_05 `func_800D8928` | 15 / 270 | 608/616 | untried; flags self-store device |
| shl_05 `func_800D935C` | 38 / 1605 | 220/244 | untried; position self-store devices |
| main `func_8003AD14` | 50 / 277 | 1068/1068 | miss; plain control 16 / 107 |
| st1a `func_80121968` | 52 / 2370 | 680/684 | miss; plain control 45 / 2325 |
| st1a `func_80121C14` | 56 / 2356 | 704/704 | miss; plain control 47 / 2306 |
| st1a `func_80120950` | 75 / 4176 | 728/772 | untried; prior motion/frame attempts exhausted |
| st1a `func_80124158` | 105 / 3746 | 1216/1216 | untried; prior typed-controller retry exhausted |
| st1a `func_80125E80` | 145 / 6532 | 892/932 | untried; prior typed map/row/loop retries exhausted |

## Fresh misses

### st1a: func_80122DEC

Prior: `hard-m7-stageasm42.md` r1/r2, `hard-m7-stageasm52.md`,
`hard-m7-swfixst1b.md`, and prior solsw5/solsw18 report rows. Prior product,
counter and endpoint forms and the rejected callee-return-type/empty-loop
matches were screened before these control-flow trials.

The isolated control is 8 lines / score 40, 436/436 B. Returning the actual void
release call from both cleanup arms is identical. A zero-length guard followed
by void-return cleanup is 13 / 270, 432/436 B. A shared release label is
19 / 785, 444/436 B. All retain the real void callee declarations and the strict
completion test. Four product-result register choices remain in the control;
no candidate matches, and no form was ported to the twin.

### main: Stage_choice_increment and Stage_choice_set

Prior: `hard-m7-lane4b.md`, `hard-m7-lane4g.md`, `hard-m7-lane4h.md`,
`hard-m7-mainrule1.md`, and the solsw2 review rejecting the PS1_A/PS1_P address
rewrite. Neither the negated-index form nor the integer address round trip was
repeated.

The B4BC isolated control is 1 / 10, 132/132 B. Enclosing the unchanged update
in positive record/group validation gives 10 / 590, 136/132 B; a single
short-circuit positive guard gives the same result. The B540 control is
5 / 35, 116/116 B; both positive-validation spellings remain 5 / 35 at that
size. Ordinary validation structure does not fix the address-add operand order.
Both remain FUNCTIONAL with their existing assembly-derived fixtures.

### main: func_8003AD14

Prior: `hard-m7-lane6.md` (lane6big10 and lane6big16),
`hard-m7-mainfifth1.md`, `hard-m7-mainbig5.md`, and the prior solsw15 report.
Earlier counter pair/declaration-order sweeps, load-order variants and identical
conditional-arm devices were not rerun.

The isolated control is 16 / 107, 1068/1068 B. An immutable stage snapshot,
initialized at the original load after the optional setup call, is
12 / 75, 1068/1068 B: it fixes the stage/group spill slots but leaves the
table pointer/counter registers and later outer-walk register different.
An immutable group snapshot, or both immutable snapshots, is 16 / 107.
C90 declaration scopes are required by GCC 2.7.2; the initial mixed-declaration
syntax trial did not compile and supplies no score.

Building on the stage snapshot, a typed input cursor confined to each real
four-element key row is 60 / 1060, 1072/1068 B; input and output row cursors
together are 43 / 920, 1064/1068 B. These apply the 11-01 typed-array-walking
rule without walking across an inner array bound. No candidate matches. The
closer snapshot is recorded here only; the production FUNCTIONAL body stays at
the base rather than landing a score-only change.

### st1a: func_80121968 and func_80121C14

Prior: `hard-m7-swfixst1b.md`, `hard-m7-stageasm42.md`,
`hard-m7-stageasm52.md`, and prior solsw5/solsw18 report rows. Earlier copy,
product-width, whole-motion-view and raw single-use pointer attempts were not
repeated.

Use the already declared `St1aTransform` union for the real matrix at +0x8C:
initialize its five words, then pass its MATRIX member to the two correctly
typed library calls. This changes neither isolated control: 21968 remains
45 / 2325, 680/684 B; 21C14 remains 47 / 2306, 704/704 B. No new type, field,
prototype or early raw address is retained. Allocation and instruction order
remain different; both guards stay in place.

## Screened without a fresh form

- `func_80114988`: `hard-m7-devsweep2.md`, `hard-m7-stageasm39.md`, and prior
  solsw5/solsw18. Its current match includes an unused 16-byte frame pad. The
  prior original-sibling investigation did not establish one sibling covering
  the entire gap; a VECTOR-sized claim inferred from converted C is insufficient.
- `func_80122268`: `hard-m7-singlerule1.md`, `hard-m7-stagesingle4.md`, and
  `hard-m7-swfixst1a.md`. The 40-byte gap is covered only by combining siblings;
  the 11-02/11-03 ruling explicitly refuses that proof.
- `func_80115F34`: `hard-m7-families18.md`, `hard-m7-stageasm35.md`, and prior
  solsw5. The original early +0x4E0 arithmetic feeds one later argument, with
  no memory load or second honest field access to apply the newer rulings.
- `Stg_actor_shadow_step`: `hard-m7-stagerule1.md`, `hard-m7-retry2a.md`,
  `hard-m7-stagefam3.md`, and solsw2/solsw12/solsw30. The shadow copy must precede
  the overlapping y subtraction; independent-store ordering does not authorize
  reversing those operations. Prior cast/compound and shadow-pointer forms
  were not repeated.
- `func_800D8928` and `func_800D935C`: `hard-m7-devsweep1.md`,
  `hard-m7-leftover1.md`, `hard-m7-stagefam4.md`, and prior solsw14/solsw22.
  Cancelling flags/position self-stores remain refused. Prior independent
  initialization-store orders do not eliminate those missing instructions.
- `func_80120950`: `hard-m7-sweep100.md`, `hard-m7-stagefam5.md`,
  `hard-m7-stagebig1.md`, and solsw16. Dead-vector/frame devices and the prior
  typed-motion attempts supply no new clearly allowed route.
- `func_80124158`: `hard-m7-stagefam1.md`, `hard-m7-solsw13.md`,
  `hard-m7-solsw20.md`. The prior honest three-field controller view and full
  object-field access retry already tied their control; neither was repeated.
- `func_80125E80`: `hard-m7-stagefam2.md`, `hard-m7-solsw13.md`,
  `hard-m7-solsw20.md`. Earlier typed map/row, tile, loop and stack-copy forms
  are exhausted; no additional permitted mask or load-before-call opportunity
  was identified.
- `func_80122FA0`: same body and 436-byte original as DEC; its eight-line
  baseline remains. None of the new DEC trials supplies a match to port.

## Families and follow-up

Fresh `tools/families.py --json` identifies these exact-copy groups. Only the
listed pool members belong to this task; no other source was changed.

| Bytes | Pool | Other copies |
| ---: | --- | --- |
| 436 | st1a `func_80122DEC`, `func_80122FA0` | none |
| 116 | st06 `func_80115F34` | st0b `func_801028E8`, `func_80102F24`, `func_8010355C`; st17 `func_8010787C`, `func_80109CA4` |
| 244 | shl_05 `func_800D935C` | st00 `func_80110070`; st05 `func_80122764`; st06 `func_8011DEA8`; st09 `func_80113878`; st0a `func_80112638`; st0b `func_80111558`; st13 `func_80102C7C`; st14 `func_801107AC` |
| 644 | st0a `Stg_actor_shadow_step` | st05 `func_8010A9EC`; st06 `Stg_actor_shadow_step`; st0c `func_80101E90`; st10 `Stg_actor_shadow_step`; st11 `func_801007CC` |
| 772 | st1a `func_80120950` | st03 `func_801125F8`; st05 `func_8012478C`; st0e `func_8010714C`; st14 `func_801115E0` |
| 1216 | st1a `func_80124158` | st00 `func_80111810`; st09 `func_801179AC`; st0e `func_8010918C`; st13 `func_80105088`; st14 `func_801012CC`; st1d `func_801109A4` |
| 932 | st1a `func_80125E80` | st09 `func_8011A09C`; st0e `func_8010D448`; st13 `func_80108B70`; st14 `func_80104B38` |

Follow-up outside this pool: the family's st0b dispatchers are currently plain C
with the same refused one-use raw pointer. In `src/ovl/st0b/scene_and_near_actors.c`,
`func_801028E8` (line 937), `func_80102F24` (1148), and `func_8010355C` (1347)
set `u8 *p` to record +0x4E0 before the handler call, then pass it once after
opaque calls. Their MATCHING labels do not authorize the in-pool port. A future
owner should remove that D7 form or restore FUNCTIONAL status and its required
proof. Those functions and the rest of the family were left untouched.

No new ruling question or unruled MATCHING form is submitted. With no promotion,
there is no naming pass, fixture retirement, or per-promotion lint finding.
