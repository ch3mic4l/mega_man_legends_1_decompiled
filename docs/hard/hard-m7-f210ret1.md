# m7-f210ret1: does func_8002FEA4 honestly return a value? (W4 ruling, F210)

Task: m7-f210ret1 r1 (2026-12-06, lane4). User ruling 2026-12-05 20:4x on the opusswarm2 W4 finding: F210
`St14_step_walk_and_turn` (`src/ovl/st14/boss_and_lake_group.c`, FUNCTIONAL, 4 lines off) gets no exception; if
`func_8002FEA4` honestly returns a value, retype it and retry F210, else F210 stays FUNCTIONAL.

## Result

**No.** `func_8002FEA4` does not return a meaningful value, and no caller reads `$v0` after calling it. It was not
retyped and no private prototype was added ([M11], [P5]). F210 stays FUNCTIONAL.

## Evidence (disassembly of the matching build, MJS 261206-093426-29a79c and 261206-093638-652565 at `b39383da64`)

- `func_80030150` (0x80030150-0x800301A4): it uses `$v0` only as a scratch register. The last write is
  `0x80030198 andi v0,v0,0x1` (after `0x80030188 lw v0,8(a0)` and `0x80030194 sra v0,v0,0xf`), so at
  `0x800301A0 jr ra` `$v0` holds `(fix[2] >> 15) & 1`, the z word's rounding bit, and not a result.
- `func_8002FEA4` (0x8002FEA4-0x8002FF30): it ends with `0x8002FF18 jal func_80030150` and then the epilogue
  `lw ra / lw s0 / addiu sp / jr ra / nop`, which leaves `$v0` as it is. `Player_move_saved_position` (entry
  0x8002FF34, `jr ra` at 0x8002FFBC) and `Position_add_rotated_offset` (entry 0x8002FFC4, `jr ra` at 0x80030050) have the
  same tail.
  The only value left in `$v0` is that leftover rounding bit.
- Callers, all 46 built ELFs (main and every overlay; one scan of every `jal` to `func_8002FEA4`, `func_80030150`,
  `Position_add_rotated_offset` and `Player_move_saved_position`, followed linearly to the first use of `$v0`):
  1,221 sites in all: 627 write `$v0` before any read, 471 make another call first (which clobbers `$v0`), and 116
  return with `$v0` untouched (their own callers were not traced further; the value they could pass up is only the
  leftover rounding bit).
  7 sites look like reads in the linear scan, but none of them reads the value:
  - In st0a, st0c, st10 and st11 `Stg_launch_from_third_point`, the call is followed by `j +0xC`, which skips
    `sb v0,8(s0)`. That store is the target of an earlier `bnez v0` (for example st0a 0x8010B4AC → 0x8010B530).
  - The same holds for st0b `Stg_step_lake_child_spawn` (`Position_add_rotated_offset`, then `j LM1883`; the
    `sb v0,1085(s0)` at 0x801064E0 is the target of `beqz` at 0x80106404).
  - It also holds for st13 and st1a `Stg_actor_chase_player`
    (`j LM453` after the call; `sh v0,52(s0)` at st13 0x80101454 is the target of `bnez` at 0x80101428, with `li v0,60`
    in its delay slot).
  - In F210 itself (st14), all seven calls are followed by a write to `$v0` (`slti v0,...`, `li v0,-1`, `lh v0,22(s0)`)
    before any read.

## Reading of the swarm's diagnostic

The W4 diagnostic found that an `int`-returning alias of `func_8002FEA4` changes only the register choice. The
original st14 source most likely called it through an implicit (K&R implicit-`int`) declaration. GCC then sees a
`call_value` whose result is unused, and that changes register allocation slightly. This is a property of how the
original source declared the callee. It is not a real result. The project's rules forbid that kind of declaration
([M11], [P5] incompatible call), and the user's ruling gives no exception for it. The honest prototype stays `void`
(`include/stgmove.h:10`).

## Lever (not taken)

A matching F210 would need an `int` declaration of `func_8002FEA4`. That needs a user exception to [M11]/[P5]. The
user's 2026-12-05 ruling did not grant one.
