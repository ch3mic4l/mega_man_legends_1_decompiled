# m7-solsw14 r1: second swarm FUNCTIONAL retries

Base: `b056cb15b667d0ba5f2f517f49cdfecf55a4fe3e`. All nine pool entries were
measured with their configured `-G0` compiler; no compiler settings changed.
There were no promotions. Four functions received fresh source probes; five
were triaged without repeating their already logged, explicitly refused forms.
All production sources and existing functests are unchanged.

## Baseline, in increasing score order

Figures are differing lines / score / compiled bytes versus expected bytes from
`tools/diff.py FUNC --unit UNIT --nonmatching`, with fresh linked ELFs.

| Unit | Function | Baseline | Disposition |
| --- | --- | --- | --- |
| shl_05/landing_shot | `func_800D8928` | 15 / 270 / 608:616 | Untried after triage: original flags self-store, D2 |
| shl_0d/segmented_beam | `func_800D8D08` | 45 / 443 / 768:776 | Retried; unchanged |
| shl_0d/segmented_beam | `func_800D8988` | 19 / 684 / 212:228 | Untried after triage: explicitly refused one-field D7 pointer |
| shl_04/follow_effect | `func_800D8AE4` | 37 / 793 / 352:352 | Untried after triage: no qualifying original sibling for the complete gap |
| shl_05/landing_shot | `func_800D935C` | 38 / 1605 / 220:244 | Untried after triage: original position self-stores, D2 |
| st1a/text_80127AE4 | `func_80128F2C` | 92 / 2726 / 828:864 | Retried; unchanged |
| shl_06/spread_shot | `func_800D8854` | 50 / 2836 / 544:536 | Untried after triage: scalar aim versus original stack/frame area |
| st1a/text_80127AE4 | `func_80129714` | 44 / 3180 / 204:252 | Retried; unchanged |
| st1a/text_80127AE4 | `func_80129EC4` | 60 / 3968 / 500:536 | Retried; unchanged |

## Fresh probes

Each scratch probe restored the original file afterward. Editing a file makes
its ELF stale, so scratch measurements used `--nonmatching --by-name`; none
reported MATCH. No permuter, farm test or local PC function test ran.

### shl_0d `func_800D8D08`

The 11-01 goto-loop and typed-array rulings and the 10-26 typed-sub-record ruling
were the fresh angles. Original assembly was inspected for the loop, its narrow
factors, two call sites, half-stride marker argument and full-stride clear pair.

| Form | Lines / score / bytes:expected |
| --- | --- |
| Explicit goto pretest/back edge | 78 / 2893 / 736:776 |
| While loop with explicit increment | 45 / 443 / 768:776 |
| Unsigned byte offset | 45 / 443 / 768:776 |
| Reverse the independent two-word clears | 45 / 463 / 768:776 |
| Typed two-field segment, address formed after the call | 47 / 663 / 776:776 |
| Same segment pointer formed before the call, two distinct field stores | 74 / 2933 / 792:776 |

The segment view had 32 real entries, sufficient for all 256 level-byte values;
the marker argument retained its different four-byte stride. No frame pad,
early single-use pointer or artificial shift-count local was tried. Best stays
the baseline: 45 / 443 / 768:776. Earlier forms: `hard-m7-leftover1.md`,
`hard-m7-stageasm26.md`, `hard-m7-sweep97.md`.

### st1a `func_80128F2C`

Fresh forms kept all endpoint halfwords used by the call defined and did not
restore the historical uninitialized word reads. A real four-entry `Ent8` array
view with an incrementing typed cursor gave 118 / 4149 / 812:864. An explicit
goto loop gave 104 / 3146 / 832:864. Both are misses; baseline remains
92 / 2726 / 828:864. Rulings: 11-01 typed array cursor and goto loop.
Earlier forms: `hard-m7-stageasm36.md`, `hard-m7-stageasm42.md`,
`hard-m7-stageasm52.md`, `hard-m7-stagefam1.md`, `hard-m7-farmhits24.md`.

### st1a `func_80129714`

The 11-01 named-constant ruling now permits a fresh measurement of the loop's
texture page and UV constants. Declaring them `const` gave the baseline
44 / 3180 / 204:252. The named non-const form gave 34 / 1853 / 236:252;
the original keeps separate right-U and top-V registers, whereas this C folds
them into a combined texture word. The point's fourth halfword stayed initialized
to zero; its original unassigned value was not restored. No source change kept.
Earlier forms: `hard-m7-stageasm1.md`, `hard-m7-stageasm24.md`,
`hard-m7-smallasm1.md`, `hard-m7-stagesingle4.md`, `hard-m7-swfixst1a.md`.

### st1a `func_80129EC4`

The typed-sub-record and named-constant rulings were measured without changing
opaque-call ordering or signed table selectors. Separating the wrapping low
product from its arithmetic shift gave 50 / 3918 / 500:536. Separate lexical
blocks for the two products gave 70 / 4523 / 500:536. An honest three-halfword
position sub-record gave 50 / 3918 / 500:536. A named `const` texture page at
the top of the function also gave 50 / 3918 / 500:536. An initial declaration
after a statement was rejected by the C89 compiler; the top-of-function form
is the measured correction. No exact match or source change kept.
Earlier forms: `hard-ptrorder.md` (headers7), `hard-m7-smallasm2.md`,
`hard-m7-stageasm42.md`, `hard-m7-stagesingle4.md`, `hard-m7-swfixst1b.md`.

## Ruled-out retries

- `func_800D8928`: the original reads and stores the flags byte unchanged around
  independent resets. Independent-store order is allowed, but the D2 self-store
  is still refused. The logged flag-store/reset permutations were not repeated
  (`hard-m7-devsweep1.md`, `hard-m7-leftover1.md`).
- `func_800D8988`: the +0xBC pointer still touches only the level field, even
  though the field is read twice. The explicit 11-02 ruling counts distinct
  fields; the 11-03 load-before-call ruling does not license address arithmetic
  held across the call. No fake second field access was added
  (`hard-m7-devsweep3.md`, `hard-m7-leftover1.md`).
- `func_800D8AE4`: original frame 0x90, current C frame 0x78. The missing area is
  sp+0x20..0x37. Inspection of the original weapon-overlay matrix/aim functions
  found no one sibling sharing that whole unused area at those offsets. The
  update siblings' sp+0x10..0x2F slot does not cover it; multiple siblings cannot
  be combined. No pad was added (`hard-m7-leftover1.md`,
  `hard-m7-devsweep2.md`, `hard-m7-farmhits22.md`).
- `func_800D935C`: its eight siblings' score-zero forms retain the position
  self-stores. D2 still refuses them; no new ruling opens that form
  (`hard-m7-devsweep1.md`, `hard-m7-stagefam4.md`).
- shl_06 `func_800D8854`: original frame 0x60 with the aim halfword at sp+0x18
  and saves from sp+0x50; the defined scalar form has frame 0x28. Original aim
  siblings have live vectors/matrices in that area, rather than the same unused
  slot. An unused aggregate solely to retain this frame remains a device.
  The logged RNG and aim-width forms were not repeated
  (`hard-m7-stageasm54.md`, `hard-m7-leftover1.md`).

## Families and handoff

`tools/families.py --json` found only two families among the pool entries:

- `func_800D935C`: foreign copies st00 `func_80110070`, st05 `func_80122764`,
  st06 `func_8011DEA8`, st09 `func_80113878`, st0a `func_80112638`,
  st0b `func_80111558`, st13 `func_80102C7C`, st14 `func_801107AC`.
- `func_80128F2C`: foreign copies st0e `func_8010DF54`, st14 `func_801059A8`.

All copies remain FUNCTIONAL. No foreign source file was edited. There is no
new ruling question, promotion, rename or fixture retirement. Five functions
were left untried after triage to avoid repeating explicitly rejected forms.
