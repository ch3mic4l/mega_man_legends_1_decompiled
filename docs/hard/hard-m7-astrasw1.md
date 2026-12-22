# m7-astrasw1 r1: typed-field retries after the +0x15C demotions

Base: `d351f59d9c8a7d9237ee474ba31d3d4be02ed1c9`. Worktree: `MML1-astrasw1`.
All five pool functions remain unchanged FUNCTIONAL. No shared header changes,
compiler-setting changes, permuter runs, or fixture changes were made.

## Method and rulings

Measured the original FUNCTIONAL bodies with `tools/diff.py FUNC --nonmatching
--unit UNIT`, after `make expected`. Then measured these three source forms:

- **P (plain):** `f158 = 0x02000200`, `f15C = 0x200`, then `f15E = colour`.
  Also replaced cast stores elsewhere in the target body with existing typed
  fields: `f78 = 0` in `func_80101FD8`, `f158` in `func_80102D54` and
  `func_80103704`, and `pad115[0x147 - 0x115] = 0xFF` /
  `pad115[0x143 - 0x115] = 0xFF` in `func_80103704`.
- **R (reverse):** P with the independent `f15E` and `f15C` assignments reversed.
  This uses the 2026-11-01 independent-field-store ordering ruling.
- **S (scale):** P with its three scale/colour assignments replaced by a local
  `StgScale *scale = (StgScale *)((u8 *)record + 0x158)` (`PS1-layout`), followed
  by `scale->x = 0x200; scale->y = 0x200; scale->z = 0x200;`
  and `scale->colour = colour`. The pointer is introduced at the stores, after
  any preceding call, and accesses four distinct fields. This is the existing
  documented StgScale view named in the brief, not a new layout or union.

Each source variant was followed by `nice ninja -j16 build/us/ovl/st02.elf`
before the scratch comparisons. No comparison used `--by-name`. Further
probes started with the smallest plain-form score, `func_80103F08`.
Sizes below are built/expected bytes; scores are diff.py scores, not percentages.
P and R retain two halfword stores at +0x15C/+0x15E; S uses four halfword stores
at +0x158..+0x15E. None produces the original pair of word stores.

The 2026-11-04 cast-word and overlapping-union rulings prohibit restoring the
old word store as a promotion. No cast word store, overlapping union, fake
record, hoisted read, frame pad, or whole-record write through a pointer to a
local was introduced as a candidate. All probes were restored byte for byte.

Earlier evidence consulted: `docs/hard/hard-m7-swfix13.md` (the registration call and
the +0x158 scheduling issue) and row 51 in `docs/hard/hard-m7-stagesingle1.md`
(StgScale and the +0x158 field spelling). The direct-field baseline was measured
as this brief explicitly requires; the old cast-based fix was not retried as a
new candidate. `func_801028C8` also already described the separate-store miss
in its source comment.

`tools/families.py --json` found no exact family containing any of the five
st02 pool members. This version has no positional FUNC option. There are no
out-of-pool family ports to list. Logs and probe driver are local scratch files
under `/tmp/m7-astrasw1/`; no generated assembly or game data is committed.

## func_80103F08 — unchanged FUNCTIONAL

Unit: `st02/flight_motion`; colour `0x4210`.

| Form | Differing lines | Score | Bytes built/expected |
|---|---:|---:|---:|
| Original, refused cast | 0 | 0 | 84/84 |
| P | 8 | 915 | 88/84 |
| R | 8 | 915 | 88/84 |
| S | 7 | 1200 | 84/84 |

Best typed score: **915**, P/R. The lower S line count is not a byte match and
has a worse score. The existing registration call and PC hook were unchanged.
Approximately one minute of function-specific inspection and probes, with
shared setup and validation excluded. No naming change: the object's identity
is not established, and no function was promoted.

## func_801028C8 — unchanged FUNCTIONAL

Unit: `st02/opening_flight_scene`; colour `0x4210`.

| Form | Differing lines | Score | Bytes built/expected |
|---|---:|---:|---:|
| Original, refused cast | 1 | 5 | 76/76 |
| P | 10 | 935 | 80/76 |
| R | 10 | 935 | 80/76 |
| S | 9 | 1265 | 76/76 |

Best typed score: **935**, P/R. The typed baseline reproduces the earlier source comment's ten-line, four-byte miss. Rotation stores remain z, x, y.
Approximately one minute of function-specific inspection and probes, excluding
shared setup and validation. No naming change or promotion.

## func_80102D54 — unchanged FUNCTIONAL

Unit: `st02/opening_flight_scene`; colour `0x4210`.

| Form | Differing lines | Score | Bytes built/expected |
|---|---:|---:|---:|
| Original, refused cast | 3 | 15 | 136/136 |
| P | 13 | 940 | 140/136 |
| R | 13 | 940 | 140/136 |
| S | 9 | 1210 | 136/136 |

Best typed score: **940**, P/R. The two calls, two table-address assignments, and f56 store remain in their original source order. The typed f158 spelling also removes the earlier documented cast-based scheduling form.
Approximately one minute of function-specific inspection and probes, excluding
shared setup and validation. No naming change or promotion.

## func_80101FD8 — unchanged FUNCTIONAL

Unit: `st02/opening_flight_scene`; colour `0x2108`.

| Form | Differing lines | Score | Bytes built/expected |
|---|---:|---:|---:|
| Original, refused cast | 0 | 0 | 104/104 |
| P | 10 | 1035 | 108/104 |
| R | 10 | 1035 | 108/104 |
| S | 9 | 1320 | 104/104 |

Best typed score: **1035**, P/R. The other cast store becomes the existing typed f78 assignment; both calls and the following state increment are retained.
Approximately one minute of function-specific inspection and probes, excluding
shared setup and validation. No naming change or promotion.

## func_80103704 — unchanged FUNCTIONAL

Unit: `st02/opening_flight_scene`; colour `0x4210`.

| Form | Differing lines | Score | Bytes built/expected |
|---|---:|---:|---:|
| Original, refused cast | 2 | 10 | 132/132 |
| P | 12 | 1035 | 132/132 |
| R | 12 | 1035 | 132/132 |
| S | 10 | 1310 | 128/132 |

Best typed score: **1035**, P/R. The two byte stores use the existing pad115 array within its bounds. The unsigned 0xFF spelling also changes the immediate materialization compared with the original signed-byte cast. The registration call, hook, cursor assignments, and state increment remain. P/R already have the correct total size, but their stores do not match.
Approximately one minute of function-specific inspection and probes, excluding
shared setup and validation. No naming change or promotion.
