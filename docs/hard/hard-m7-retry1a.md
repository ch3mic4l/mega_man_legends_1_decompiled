# m7-retry1a: st1a/st1d FUNCTIONAL retries under the 11-01/11-02 rulings

Lane 3, task m7-retry1a r1, base `621a2ee45`. The pool was the st1a and st1d
FUNCTIONAL functions in files no other lane was changing, taken closest first.
Forms already logged in `hard-m7-stageasm42.md`, `hard-m7-stageasm52.md`,
`hard-m7-swfixst1a.md` and `hard-m7-swfixst1b.md` were not repeated. Scores are
`tools/diff.py` scores against the expected symbol (0 = byte-identical).

## Now MATCHING

| Function | Copies | Ruling | Note |
| --- | --- | --- | --- |
| st1a `func_8010E9E4` | st09 `func_8010E7BC` (ported) | 11-01 independent store order | Read-timing temp dropped. st13 copy `func_8010F310` listed, not ported (lane 6's file). |
| st1a `func_801254E8` | none | 11-01 independent store order | Stores in order 2,4,7,9,3,5,6,8; functest dropped. |
| st1a `func_80125628` | none | 11-02 duplicated if/else arms | Substates 1 and 2 as separate identical arms (one `\|\|` arm folds into a range test: 160) plus a plain `MATRIX` struct copy for the owner matrix; functest dropped. |

## Retried, still FUNCTIONAL

| Function | Size | Best honest form | Score | Why it stays |
| --- | ---: | --- | ---: | --- |
| st1a `func_8010CBD4` | 1080 B | Case 3 stores as `f00 \|= 1; f06 \|= 1; f08++` | 375 | The target loads f08, f00, f06 first, then stores f00, f06, f08. The only byte-identical form is the st1d sibling's `u8 next = f08 + 1; ...; f08 = next;`, a carry temp across stores (refused 11-02). Other plain store orders: 520, 685, 695, 875, 885. |
| st1a `func_8010FB10` | 384 B | No early `ext` pointer; `ret = 1` as its own statement | 298 / 474 | The NON_MATCHING C matches only through a table read (`PS1_P(u8, ...)[9]`) held across the call to `func_80031F84`, an early `rec + 0x348` pointer whose field +0xC is used three times (D7), and a comma in the condition. Moving the table read to its use: 1839; inline: 2029; other forms 689 to 2326. |
| st1d `func_8010D27C` | | (none new) | | The only match is the D7 one-use `sub = rec + 0x348` pointer that survives calls, already logged in `hard-m7-stagefam8.md` and `hard-m7-stagesingle4.md`. |

## Surveyed, not retried (no new ruling covers the logged device)

| Function | Logged device | Where logged |
| --- | --- | --- |
| `func_8010DDAC`, `func_8010EB74`, `func_8010D124`, `func_80101DFC` (st1a); `func_8010E278` (st1d) | D7 pointer surviving a call | stageasm42, stageasm52, devsweep2, stagesingle4 |
| `func_8010E470` | only `do {} while (0)` matches | stageasm42, stageasm52 |
| `Stg_anim_palette_step` | intermediate store | stageasm42, stageasm52, devsweep3 |
| `func_8010CF78` | frame 0x18 vs 0x20, no sibling-shared slot | stagefam8 |
| `func_8012C1C0` | permuter best 150; lane 4 sweeps it | stagesingle4 |
| `func_80102864`, `func_80102B54` | statement-order `next` temp (a carry temp) | stageasm42, stagesingle4 |
| `func_8010441C`, `func_801066A0` | parked mask constant (no loop, so the 11-01 named-const ruling does not apply), empty do/while | sw29, swfixst1b, stagesingle4 |

## Skipped (file claimed by another lane)

- `func_801226E4` (st1a/boss_and_shots): the sw29 device (position tail in both
  arms) might now fall under 11-02, but farmhits (m7-farmhits12) has the file
  claimed. Worth a retry once that lane merges.

## Family copies not ported

- `func_8010E9E4`: st13 `func_8010F310` (lane 6's file).
- `func_8010CBD4`: st00 `func_80106B10`, st09 `func_8010A13C`, st14
  `func_80108290` stay FUNCTIONAL; st1d `func_80113238` is FUNCTIONAL too
  (see Q1).
- `func_8010FB10`: st09 `func_8010F8E8`, st13 `func_8011043C` (lane 6's file).

## Questions

1. Answered (m7-retry1a review, fixed in m7-stagebig2-r1fix): st1d
   `func_80113238` was committed MATCHING with
   `u8 next = arg0->f08 + 1; f00 |= 1; f06 |= 1; f08 = next;`, the carry temp
   across stores refused on 11-02. It is now FUNCTIONAL with that C kept as the
   PC body (no new functest, per the devicelint-sweep practice); the st1a,
   st00, st09 and st14 copies stay FUNCTIONAL.
2. `func_8010FB10`: may a value read from a global table be held in a local
   across a call (no loop)? The named-const-local ruling (11-01) covers only a
   value held before a loop. Even if allowed, the D7 `rec + 0x348` pointer and
   the comma condition remain.
