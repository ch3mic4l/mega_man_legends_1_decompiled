# m7-retry15b r1: family retries

Base: master merge `403154673d312d08fb116f521a707606c0ad0046` (master
`0cd0f24bfff09d7a26ccb3dd84c49e5391653146`). One promotion:
st05 `func_8011CF8C`, 184 B, now plain C without its D12 allocation branch
or the carry temp removed in r2 (measurements below).
The other eleven entries retain their existing FUNCTIONAL bodies and ASM sides.

## Scope and method

The brief's "original FUNCTIONAL, never demoted" description predates master:
family 113 and the two +0x15C singles have D14 demotions; family 303 and
`func_8011CF8C` have D12 demotions. Read their hard-log rows before probing:
`hard-m7-cast15c`, `hard-m7-swfix13`, `hard-m7-devsweep1`,
`hard-m7-devsweep2`, `hard-m7-sweep76`, plus the retry/solsw log search.
An existing refused body reporting MATCH is only a baseline.

Measured all twelve using `tools/diff.py --nonmatching` after `make expected`.
Forty-two scratch compilations used each unit's normal compiler/G settings and
its linked ELF/expected object. Figures below are differing lines / score /
built bytes; target size is explicit. The +0x15C halfword control for st14
`func_8010E800` confirms the already documented one-line miss, not a new form.
Other FUNCTIONAL bodies in a whole NON_MATCHING compilation can move section
addresses: the st05 family303 baseline has three symbol-spelling lines, and
`func_8011F720` has nineteen relocation/address-spelling lines. These are not
claimed as semantic or opcode improvements.

`tools/families.py` confirmed both listed families and found no exact family
containing any of the three singles. All pool files were free at the start and
before each commit. The changing branch census was rechecked against farmhits,
decomp, lane3, lane6 and swfix; explicit running-task reservations were excluded.
No busy source, shared layout header, protected function or foreign lane changed.

## Per-function results

| unit / function | NON_MATCHING baseline lines / score | target B | result and ruling |
|---|---|---|---|
| st03 `func_8010E5C8` | 0 / 0 | 256 | unchanged FUNCTIONAL; D14 |
| st05 `func_80116668` | 0 / 0 | 256 | unchanged FUNCTIONAL; D14 |
| st12 `func_80105308` | 0 / 0 | 256 | unchanged FUNCTIONAL; D14 |
| st1b `func_80107334` | 0 / 0 | 256 | unchanged FUNCTIONAL; D14 |
| st03 `func_80112348` | 0 / 0 | 256 | unchanged FUNCTIONAL; D12 |
| st05 `func_801244DC` | 3 / 15 | 256 | unchanged FUNCTIONAL; D12 |
| st0e `func_80106E9C` | 0 / 0 | 256 | unchanged FUNCTIONAL; D12 |
| st14 `func_80111330` | 0 / 0 | 256 | unchanged FUNCTIONAL; D12 |
| st1a `func_801206A0` | 0 / 0 | 256 | unchanged FUNCTIONAL; D12 |
| st05 `func_8011CF8C` | 0 / 0 | 184 | MATCHING after r2 carry-temp removal; independent-store order allowed 11-01 |
| st05 `func_8011F720` | 19 / 95 | 616 | unchanged FUNCTIONAL; D14 |
| st14 `func_8010E800` | 0 / 0 | 160 | unchanged FUNCTIONAL; D14 |

## Family 113: typed halfwords still need a word store

In each of the four free copies, replacing the refused cast word at +0x15C
with the actual `f15C` halfword gives **1 / 200 / 256**: `sh` instead of the
original `sw`. Clearing `f15E` independently before its final colour assignment
has exactly the same result; the compiler removes that transient clear.
Neither changes the existing shared type or introduces an overlapping view.
The 11-04 cast-word/union refusal still applies; no promotion.

Busy copies left untouched: st06 `leashed_scene_actors.c` / `func_80115BAC`,
st0a `woods_boss.c` / `func_8010B938`, st0c `turning_and_leashed_actors.c` /
`func_801088B8`, st10 `npcs_and_shooters.c` / `func_801085DC`.
The excluded st08 `walkers_and_painter.c` / `func_80107C70` remains a refused
+0x15C demotion. No matching honest donor exists in this family.

## Family 303: remove identical arms, then reject a farm device

The branch below the height comparison has identical arms. Removing it gives
**4 / 170 / 252** in st03/st0e/st14/st1a, against 256 B. The st05 copy gives
**6 / 180 / 252**, including its symbol-spelling noise. All five were measured;
no incomplete family port was retained.

Using a signed-halfword height gives **6 / 185 / 252** (st05 **8 / 195**).
Using only one y local gives **9 / 340 / 252** (st05 **11 / 350**).
On the st03 representative, inverting the outer conditional gives
**12 / 925 / 252**; a signed-halfword y gives **9 / 340 / 252**;
using the existing real `StgSubCC` type for its several fields gives
**5 / 180 / 252**. None matches. These isolate the D12 obstacle; the raw
subrecord pointer and inherited frame-pad comments of the other forms are not
endorsed as promotion evidence. No new ABI, padding hypothesis or fake view.

A 15-minute, eight-core private NFS farm search from the single-branch st03
candidate was submitted as **3l259l0l**. It stopped on zero after **4 s**,
**452 iterations, 0 errors**, peak **597212 KiB**. The zero candidate inserted
`if (sub || t)` with the same assignments in both arms: exactly the refused
D12 device. Rejected and not ported or committed. The temporary source used
for import was restored immediately; all results remain scratch only.
No ruling question: identical branch arms remain refused however well they match.

The first import attempt failed because the scratch path was outside the project;
no job was submitted then. Automatic approval initially rejected farm egress;
a retry citing the brief's explicit private-NFS authorization was approved.
The successful run used the repository farm tool, never permuter@home.

## st05 func_8011CF8C: r1 promotion, corrected in r2

Deleting its duplicate allocation-call arms alone gives **15 / 681 / 192**
against 184 B: the compiler also saves a register for the header constant.
A wide signed counter gives **36 / 2824 / 164**, do-loop **17 / 786 / 188**,
and goto-loop **17 / 958 / 172**. A named kind constant inside the actual loop
remains **15 / 681 / 192**; unsigned-halfword and unsigned-word counters give
**24 / 1691 / 176** and **36 / 2824 / 164**, respectively. These misses were
not retained.

Ordering its four independent header stores as kind / byte +3 / clear +4 /
byte +2 gives **2 / 20 / 184**. Three nearby independent-store orders match;
the retained one is kind / byte +2 / clear +4 / byte +3. Other measured orders
give 2 / 20, 3 / 25 and 2 / 10, all 184 B. The 11-01 ruling explicitly allows
any order of independent stores to distinct fields with no read or call between.
The r1 review found an inherited carry temp across the unrelated y store;
that refused 11-02 form is removed by r2 below. There are no duplicate branches,
parked constants, unused frame locals or pointers held across calls.
The signed counter is original-width evidence:
`formlint` widening it gives 36 differing lines and 184 -> 164 B.

The source reads enclosing-record halfwords at +0x198/+0x19C through
+0x1E0/+0x1E4, all within `StgRec`; it does not index `f180[12]`.
The separate naming pass corrects that old comment and retains the address name
because the visual meaning of kind 3 is not identified. Its r1 `source_x` local
was removed in r2 in favor of reading each source halfword at its own store.
No standalone fixture for this function existed to retire. Existing caller
fixtures and their wrapper remain intact. Final linked `tools/diff.py`: MATCH;
`make check`: all 251 files byte-identical.

## Remaining singles

- st05 `func_8011F720`: actual `f15C = 0x200` halfword gives
  **20 / 295 / 616**, versus its **19 / 95 / 616** baseline. The added miss
  is the same `sh` / `sw` obstacle. No refused cast or overlapping union added.
- st14 `func_8010E800`: ordinary halfword gives **1 / 200 / 160**,
  confirming its existing documented miss. It remains FUNCTIONAL under D14.

No open ruling questions. Exact final check and farmtest results are recorded in
`.team/m7-retry15b-report.md`; the permuter verdict is not a function-test verdict.

## m7-retry15b r2: remove the carry temp

Review base: `d30e9655509ce6331b943bd1ca5f38b227a46dc6`. The r1 form loaded
`source_x` before the unrelated `f1E` store and used it afterward, a refused
carry temp under the 11-02 rule. Remove the local and directly read each source
halfword in its own assignment. All six orders below use the unchanged header
stores and loop, the normal compiler settings, and `tools/diff.py func_8011CF8C
--unit st05/stage_objects` after rebuilding the linked st05 ELF. Target: 184 B.

| direct-read store order | built B | differing lines | score |
|---|---:|---:|---:|
| f1C / f1E / f20 | 184 | 0 (MATCH) | 0 |
| f1C / f20 / f1E | 184 | 21 | 850 |
| f1E / f1C / f20 | 188 | 21 | 490 |
| f1E / f20 / f1C | 188 | 21 | 510 |
| f20 / f1C / f1E | 184 | 21 | 860 |
| f20 / f1E / f1C | 184 | 4 | 20 |

Retained the ascending f1C / f1E / f20 form: MATCHING, 184 B, no carry temp.
The short human comment remains accurate; no symbol, ABI, layout or compiler
setting changed. Its s32 counter probe now gives 39 differing lines and 172 B;
the NEEDED comment records these r2 figures. No ruling question remains.
Final checks and exact-SHA normal
and sanitizer farm results belong to `.team/m7-retry15b-r2-report.md`.
