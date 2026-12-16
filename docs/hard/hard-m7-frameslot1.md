# m7-frameslot1: W7's frame-slot lever on F094, F091, F152

Task m7-frameslot1 r1 (2026-12-05), branch `farmhits`. The lever comes from opusswarm2 W7 (`a120348b66`, main `Fx_grid_draw`).
A used local whose value combine folds away still keeps the stack slot that reload gave its pseudo. That slot is the
original's untouched 8 bytes. F083 `Contact_test_object` was taken out of this task by the orchestrator (fableswarm1 W6 has it).

Method: every form compiled in MJS at a committed revision, through a scratch harness (never committed). The harness swaps one
function's definition, runs `tools/diff.py FUNC --nonmatching --by-name` and, for marked forms, runs cc1 with `-da` and keeps
the function's `.lreg`/`.greg`/`.flow` sections. Line counts below are `tools/diff.py --nonmatching --by-name` figures. They are
not the address-resolved counts of older logs. Jobs: `261205-211542-4e5bd5` (baselines and dumps), `261205-221911-8cf6a1`,
`261205-223946-49ef45`, `261205-224251-2cc501`.

None of the three rows landed. Each body is unchanged and stays FUNCTIONAL with its functest.

## Mechanism found

cc1 2.7.2 gives a pseudo a stack slot when global allocation leaves it with no hard register, and it keeps the slot after combine
or cse has removed every use. `.lreg` lists such a pseudo with only stale references, `dies in 0 places`, class `ST_REGS or
none`, and `.greg` gives it no disposition. Each such pseudo costs **8 bytes** of frame (`vars=` in the `.frame` line). This is
W7's slot. F091 below has six of them, `vars= 48`.

## F094 Hud_draw_weapon_gauge (main `game_800485E4.c`, 520 B)

Target frame 0x38: 0x00-0x0F outgoing argument area; **0x10-0x17 never touched**; 0x18-0x34 s0-s6 and ra (8 saved registers). No
spills. Register map: s6 = x, s3 = a second copy of x (every call except the last), s4 = y, s5 = h, s2 = the table entry v,
s0 = the player block (across the first call), later `top`, s1 = the fill sprite.

| Form | Lines | Bytes | Frame | Note |
| --- | --- | --- | --- | --- |
| committed body (`s32 unused[2]` frame pad, `x2 = x`) | 48 | 504 | 0x38 | cse merges x2 into x: 7 saved registers, the pad supplies the slot |
| body without the pad | 59 | 504 | 0x30 | `.greg`: no unallocated pseudo, so no slot |
| `s16 x` (no copy) / `s16 x, y` | 48 / 62 | 524 / 532 | 0x30 | |
| `x2 = (s16)x` / `s16 x2` (narrow copy, refused [P13]) | 43 / 43 | 516 | 0x30 | the copy survives as its own pseudo: the target's 8 saved registers |
| **`(s16)x` at every call but the last, no x2** (the twin Hud_draw_life_gauge's style) | **43** | **516** | 0x30 | best honest form, same code as the copy |
| + `s16 *tbl` row local / entry index local / `half`, `cnt` locals / `s8` slot / `u8 sh` | 41-43 | 512-516 | 0x30 | |
| + `s16 v` / `s16 t` | 42 / 45 | 532 / 524 | 0x30 | |
| + `u32 *tbls = Weapon_slot_stat_tables` at the top | 35 | 520 | 0x30 | keeps the table address in s1 across the first call (refused: an address held across a call); the target loads it into a2 after the call |
| + the same local set after the call (block or statement) | 43 | 516 | 0x30 | cse folds it back to `%lo(Weapon_slot_stat_tables)(at)` |
| `x2 = x` declared first; x2 set in both arms; x2 set after the h test; `by = y + h` | 49-72 | 480-516 | 0x30 | |

20 forms, about 70 minutes. The forms with the target's register count reach 43 lines. The 8 lines left are the frame slot (0x10)
and the table address in a2 with 0x7FFF in a3. The target loads both into registers right after the first call; we use the
`at` form and load the constant late. Both look like one cause: the table read in the original goes through a pseudo that
combine cannot fold (one with two uses, or a helper's parameter copy), and it leaves the dead pseudo that gives the slot. No
honest form here produced it. **Blocker:** the frame slot. Next lever: the table read written as the original's helper or macro
would have it (the read `Weapon_get_slot_max_charge` makes, in `game_80037534.c`), starting from the 43-line form.

## F091 Moji_build_window_prims (main `game_800485E4.c`, 556 B)

Target frame: **none**. It is a leaf with sp untouched and only v0-v1, a0-a3 and t0-t5. The "frame-sibling" label in
`hard-m7-mainpromo6.md:95` does not fit this row. Our C has the opposite problem: `.frame $sp,48` with `vars= 48` and nothing
stored. The `.lreg`/`.greg` dumps show six dead pseudos (97, 105, 113, 129, 137, 145), the six colour-load addresses
`Moji_window_colours + colour * 6 + k`. cse rewrites the table symbol as `gradient - 12`, because the `gradient` pointer local is
`Moji_window_colours + 12`. combine then folds each address into its `lbu` and leaves the pseudos' slots behind.

| Form | Lines | Bytes | Frame |
| --- | --- | --- | --- |
| committed body (`Gradient *gradient`) | 50 | 552 | 0x30 |
| `Moji_window_colours[12 + i * 4 + k]` (no pointer local) | 111 | 568 | 0x30 |
| counter `j` stepping by 4 | 85 | 544 | 0x30 |
| `u8 (*gradient)[4]` row view | 50 | 552 | 0x30 |
| `gradient++` per record | 87 | 540 | 0x30 |
| `u32 *prim` cursor over `slot->prim[2..5]` | 68 | 552 | 0x30 |

6 forms, about 30 minutes. Even without the pointer local the frame stays (forms a and b, `vars= 48`), so the loop's own givs
also leave dead pseudos. **Blocker:** six unwanted 8-byte slots, the reverse of W7's lever. Next lever: forms that give
cc1 no foldable address pseudo for the colour and gradient reads. The colour bytes would need their address formed once
and used more than once.

## F152 Stg_hit_spin_step (st05 `text_8011A194.c`, 980 B)

Target frame 0x60: 0x10-0x23 the five stack arguments of `func_800341BC`; 0x28-0x2F `effectPos`; 0x30-0x3F `scale`; **0x40-0x47
never touched**; 0x48-0x5B s0-s3 and ra. **The committed body already has this frame** (cc1 `.frame $sp,96`, `vars= 32`, saves at
0x48). The note "the target frame is larger" (`hard-m7-fnlstage10.md:76`) is out of date. The committed body is 13 lines
(964/980 B). All 13 come from the original's reload and store of `effectPos.x` and `.z` around `rsin`/`rcos`, which no form
without a device gives (`hard-m7-opusform2.md:15`).

| Form | Lines | Bytes | Note |
| --- | --- | --- | --- |
| committed body | 13 | 964 | frame equal |
| `effectPos.x += (rsin(h) * 0) >> 12` and the z twin | 8 | 980 | cancelling update, refused [M1] (opusform2fix1) |
| the same with `s32 dist = 0` | 10 | 980 | parked constant, refused [P13] |
| `effectPos.x = effectPos.x;` after each call | 10 | 980 | self-store, refused (D2) |
| `s32 angle = (s16)heading` for both calls | 13 | 964 | no change |
| `effectPos` scoped to the final block | 24 | 964 | |

5 forms, about 25 minutes (the 8-line form also differs in scheduling from the MATCHING form of `6023ac789d`). **Blocker:** not
the frame. It is the halfword self-update, a device under [M1]. Stays FUNCTIONAL.
