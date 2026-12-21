# Hand retries in st02 (m7-hardhand6 r1)

Base `ee5fd204db813911aa981316dec71c1d04b11943` includes the lane7 A/B promotion.
Sizes below are compiled/expected bytes. Scores and line counts use the linked
symbols for the overlay. The candidate jobs start from `77fac8bfb210`, the same
source with the live claim.

## Stg_step_sequences_cd

**FAKEMATCH (F1), 360/360 B.** MJS `261215-004452-de4092` measured the old
FUNCTIONAL form at 30 lines, score 803, 356/360 B. Of the eight st00 units,
only `Stg_step_sequences_ab` had a function of this size. Even ignoring
relocations, six words differ. There is no identical st00 twin.

All six perm-hard1 seeds reached 240. Seed 2 removed the C backstep pointer
and added through the cursor's address directly. Seed 4 did that for D.
Recompiling either change gave 4 lines, 240, 360/360 B. The two shifts had
moved from the branch delays to the cursor load delays. The earlier zero
that dropped the volatile qualifier remains unusable (m7-fablepass10fix1).

As in m7-hardhand3, give each cursor a separate pointer to volatile storage.
Put the pointer assignment and counter clear in separate one-statement loops,
in that order. The signed duration scales by four, and the counter comparison
uses the signed low half of the increment, including wrap. This matches.

| Change from the match | Differing lines | Score |
|---|---:|---:|
| Unwrap C address / C clear separately | 16 / 2 | 358 / 120 |
| Unwrap D address / D clear separately | 16 / 2 | 363 / 120 |
| Unwrap all four | 4 | 240 |
| Use one backstep pointer | 21 | 413 |
| Compare without the signed halfword cast on either track | 9 | 440 |

## Stg_scene_phase_step

MJS `261215-010605-fa1719` reproduced 10 lines, 650, 360/360 B on BASE.
Perm-hard1's 341 leaders (seeds 3 and 6) both put the effect pointer assignment
**after** the halfword write through that pointer. Seed 6 also shares a zero
between the clears at +0x20 and +0x24. Compiling that shape without running
it gave 19 lines, 505, 352/360 B in the linked comparison. The pointer load
disappears. Both seeds read an uninitialized pointer and fail P5.

I used the declared scene link and the `StgFx` fields used by the effect
initializer. The trials used unsigned 32-bit display additions and a wrapped
product converted back to signed before division by 180. I kept the frame
reload after the halfword write. No invented display array or record view.

- Direct `scene->link30` and `StgFx.f1E` together gave 43 lines, 2050,
  360/360 B. The link loaded before the display setup and the second display
  update moved down into the colour calculation. Varying scene views,
  display pointers, phase evaluation, effect lifetime and F1 boundaries
  screened 1,312 forms. Best of 12 linked finalists gave 25 lines, 1220.
- MJS `261215-012343-b5a19d` screened 84 initialization forms. Of these,
  33 matched the first 168 bytes after masking relocations. Use
  `link = &scene->link30` and `rec = PS1_P(StgRec, *link)`, then
  `angle = &PS1_P(StgFx, St02_start_scene_effect)->f1E` and
  `*angle = phase >> 16`. This removes both offset casts and gets back
  to 10 lines, 650, 360/360 B. Volatile pointers at both sites tied.
  Out of 4,224 update forms and 10 linked finalists, staging the first
  display sum, adding the phase, wrapping the first store in F1 and
  taking the angle address before the second update scored 505 in 17
  lines. It uses subtraction for the second display and changes registers.
- MJS `261215-014108-58f1ca` tested whether sharing the negative step
  across the two additions, binding the step or address in F1, or separating
  reads and writes through phase and second-display pointers would keep
  both constants in the right registers. Of 4,784 forms and 12 linked
  finalists the same 17-line form still scored lowest (505). Counts are
  per screen and include controls shared across screens.

**Retain FUNCTIONAL unchanged.** The closest by line count remains the
10-line form. The accumulator load and add belong between the first display
load and store. Instead they land after the second display load and shift
the division constant and effect pointer loads. Moving the phase calculation
forward in C changes the constant reuse or register allocation. No allowed
form tested solved both constraints. The typed version is a starting point
for any future attempt, including its explicit wrap before signed division.
