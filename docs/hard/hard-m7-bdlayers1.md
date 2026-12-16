# m7-bdlayers1 r1: `Backdrop_draw_layers` (F032), hand forms seeded from the cc1 2.6.3 Da/32u shape

Task m7-bdlayers1 r1 (lane decomp, 2026-12-16). Seed: tailtool1's compiler matrix (`docs/hard/hard-m7-tailtool1.md:55,252`),
cell Da/32u (cc1 2.6.3-psx, -G32, unsigned char), reported 293 -> 260 (-33) at full size. Earlier work:
`docs/hard/hard-m7-fablepass9.md` ("F032, where it stopped"), `docs/hard/hard-m7-fableswarm2.md` (F032 section and lever).
F032-Q1 (b) (user 2026-12-07) keeps the absolute_externs form refused; the project compiler is unchanged (gate D1). No asm, no bytes.

Figures are `tools/diff.py Backdrop_draw_layers --nonmatching --by-name` in MJS (differing lines, built / expected bytes 1,320,
score). Every form was built on an off-branch scratch commit (scratch worktree, never merged), selected by `-D` switches
around the one statement group it changes.

## Result

No match; **F032 stays FUNCTIONAL, body unchanged.** Best plain-C form of this task: 163 lines at 1,316 B (the BASE body: 165);
best with the permuter's device: 158. Neither is committed: two lines are not worth a FUNCTIONAL body change and its tests,
and fablepass9's far better (35-38 line) bodies were never kept, so they could not be the start point the brief names.

## Step 1: the Da/32u cell is not a closer shape at today's body

MJS `261216-081435-0000eb` (scratch rev `b855116b57`) built the BASE body both ways:

| Build | Lines | Size (B) | Score |
|---|---|---|---|
| project compiler (the real setting) | 165 | 1,316 | 4,225 |
| cc1 2.6.3-psx Da/32u (tailtool1's cell) | 190 | larger (about 72 B more) | 6,120 |

tailtool1's 293 -> 260 was measured on an older body; at the current one 2.6.3 is 25 lines further away. Side by side, the
places where 2.6.3's allocation or order matches the original and the project compiler's does not:

1. **Row counter in s1, set by a copy in a delay slot.** 2.6.3 computes `hv7 / 32` into v0 and copies it to the row
   counter's saved register in the delay slot of the column division's branch, as the original does; the project compiler
   merges the quotient into the saved register (fablepass9's 35/38-line residue, same place).
2. **The 0x6400 SPRT command constant is loaded per layer** (one `lui` inside the layer loop), not hoisted to a saved register.
3. **The display buffer pointer (`D_80098934`) is loaded once into an argument register** and used for both linking stores.

Point 3 is the absolute-address effect fableswarm2 traced to the refused `absolute_externs` lever; points 1 and 2 are
allocation choices of the newer compiler's cse/loop passes.

## Step 2: hand forms for the project compiler

Row-start forms (the statements that set `row`, `col0` and the first `y`) and the SPRT word order:

| Job (MJS) | Form | Lines | Size (B) | Score |
|---|---|---|---|---|
| `261216-081435-0000eb` | BASE body (`row = hv7 / 32; ...; y = -(s16)(hv7 - row * 32)` in the loop head) | 165 | 1,316 | 4,225 |
| `261216-091627-d1508a` | R2: `row = hv7 / 32; col0 = REC_S16(0xC) / 32; y = -(s16)(hv7 % 32);` | 165 | 1,316 | 4,225 |
| | R4: `row = (s16)(hv7 / 32); col0 = (s16)(REC_S16(0xC) / 32); y = -(s16)(hv7 % 32);` (fableswarm2's lever) | 164 | 1,316 | 3,970 |
| | R5: quotient through `col0`, copied to `row`, y from `col0`, then `col0` set | 171 | 1,312 | 4,400 |
| | R4 + C1 (the SPRT colour word stored before the size word; plain C) | **163** | 1,316 | 3,780 |
| | R4 + PM1 (permuter device, below) | 159 | 1,316 | 3,490 |
| | R4 + PM1 + C1 | 158 | 1,316 | 3,300 |

R1 (quotient in a block-scoped local), R3 (`y` first) and R6 (quotient through `y`) were in the first grid, whose three runs
(`261216-081637-f65225`, `261216-083010-d610e9`, `261216-084433-5b3e49`) all failed in the same infrastructure fault (below)
and were not repeated: R5 and R6 are the same reuse idea, and R5 is the worst row.

## Permuter

Two searches on R4 (1,620 s each, prepared by `261216-083206-ac6151` / `261216-083212-299593`): `261216-084445-461c2c` (plain)
and `261216-084452-361bfa` (`--type-passes`). Both 5,178 -> 3,958 (the permuter's own score). The best candidate of both is
the same device: the constant 0x1000 of the camera height wrap held in a reused local (`sq = 0x1000; ... cam_h20 - sq`);
the type-passes run adds `dz = 0x1000` and `- -0xC` variants of it. That is a [M14]-style reused local for a constant, not
plain C; measured as PM1 above (-5 lines), not proposed.

## Where it stands

- Floor known so far without the refused lever: 35 lines at 1,324 B / 38 at 1,320 B (fablepass9), on forms with locals
  reused in five places; the last 38 lines are the `[]` address sharing that only `absolute_externs` removes (fableswarm2).
  Those bodies were not kept anywhere; this task could not rebuild them from the description in the time box.
- Lever for a next pass, if any: keep fablepass9's body text when it is produced (a scratch branch or the hard log), then try
  2.6.3's point 1 (the copy in the delay slot) on that body; points 2 and 3 have no plain-C form known.

## MJS notes

- `261216-081016-373f17` failed: my script ran no `make configure` before `ninja` (script fault, not MJS).
- `261216-081637-f65225`, `261216-083010-d610e9`, `261216-084433-5b3e49` (all on big-box) failed in `make configure`:
  Python's multiprocessing temp-dir cleanup raised `OSError: [Errno 39] Directory not empty` on `.../pymp-*` under the job's
  TMPDIR, also with a fresh `mktemp -d` TMPDIR and one retry. The same script ran clean on newfarm (`261216-091627-d1508a`).
