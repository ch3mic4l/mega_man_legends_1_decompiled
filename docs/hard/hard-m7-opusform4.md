# Near-row floor pass, m7-opusform4 r1

Six near rows or families. "Lines" are differing lines of one function's object code, measured with a scratch harness in MJS (each trial
compiled through the unit's own pipeline and compared with that function's target assembly). `make check` is the proof for the promoted ones.

| Row, function, unit | Before | Result | What did it |
|---|---:|---|---|
| F176/F188/F196/F198 `Stg_launch_from_third_point` (st0a, st0c, st10, st11) | 6 | **0 lines, held for a ruling** (OF4-Q1 below); FUNCTIONAL, PS1 build unchanged | `rot = rot` after the last call. |
| F149 `St05_step_dash_to_point_face_player` (st05) | 4 | FAKEMATCH(ps1-split) | The turn is masked with `& 0xFFF` in each arm and divided once after the join. The byte-offset casts became `St05RouteState` / `St05LandingRec` fields. |
| F095 `Start_bar_draw` (main) | 4 (f1 form) | MATCHING | The first quad's `uv0`, `uv1`, `uv2` stores come after the `clut` store. They share `$v0`, so sched2 floats them up. Earlier sweeps moved only `uv2`. |
| F108 `Model_draw_jointed_unflagged` (main) | 6 | Not done: lane6's claim m7-oldaspsx1 held it at the start; lane6 promoted it to FAKEMATCH(frame-pad) at aspsx 2.34 (`afc4945cf3`) | |
| F115 `func_80031D5C` (main) | 7 | **0 lines, held for a ruling** (OF4-Q2 below); FUNCTIONAL, PS1 build unchanged | `s16` locals for the delta and the step (`s32` parameters), and the last test written `(s16)limit > 0x1000 - delta`. About 170 + 150 forms with a full-width `step`: best 7 (the result takes `a2` and `limit` moves to `a3`). |
| F175/F187/F195 `Stg_track_player_pitch` (st0a, st0c, st10) | 17 | FUNCTIONAL again (m7-opusform4fix1: the promoted form used a one-field view of +0x348, refused by [M34]) | `s16` angles tested as `0 <= a && a < 0x800`, and `second` read before `first` in the first branch. The +0x308 pointer is held across the step calls, as in st11. |

## Launch family: forms tried (st0a copy, all at 260 B unless noted)

- Best 6 lines without the self-copy: byte-quad clears, early return, `goto`, empty `if`, seven control-flow shapes, `volatile` accesses,
  carry temps, store orders, F1 blocks at every position, a second pointer `n = rec` at four places. D12 duplicate arms around the call: 9 to 30.
- A scalar self-assignment after the call: 5 (adds code). A whole `rot` or `pos` self-copy in the arm: **0**. The same after the if/else join: 9, 288 B.
- Cause: the block copy is in the greg dump and gone in the sched2 dump. Until then the record pointer is live past the call, so the tail
  keeps addressing it through `s0`; without it the tail uses `a0`. That cc1 drops it as a no-op copy is an inference, not traced.

## OF4-Q2 (for the user)

May `func_80031D5C` (112 B) keep `s16 step = limit;`? The return value is a halfword in the original (`sll`/`sra` 16 on the result) and every
use of `limit` is sign-extended from 16 bits. Against it: [M14] and [P13] refuse narrow copies, and `limit` is a full-width parameter, so
narrow-latch's "provably fits" (P-Q1) does not hold. devicelint D20 does not look at parameters, so its silence is no clearance.
If yes: which class? The FUNCTIONAL body already holds the form.

## OF4-Q1 (for the user)

May `Stg_launch_from_third_point` (four copies, 260 B each) use `((StgMove *)rec)->rot = ((StgMove *)rec)->rot;` after its last call?
Its sibling `Stg_launch_from_second_point`, already MATCHING C, ends with that same statement, but there it emits eight instructions
(`lwl`/`lwr`/`swl`/`swr`, st0a disassembly). Here it leaves none, so the asm gives no direct evidence for it. Against it also: [M32] and
devicelint D2 refuse a bare `x = x;`. If yes: MATCHING or a FAKEMATCH class of its own?
The FUNCTIONAL bodies already hold the form, so a yes is a one-line change in each of the four files.
