# m7-actorport1 r1

## promotriage1 Batch A update

The 24-line differences for st14 (0x8010B714) and st09 (0x8010D5C0)
concern the old FUNCTIONAL bodies. Both 300-byte initializers now use
st1a's aligned aggregate form. Each keeps its own +0x78 address, respectively
`St14_actor_ground_probe_vector` and `St09_chase_actor_collision_bounds`.
The older computed-word workaround is unnecessary.

The two ports share `ovl/stgactorinit.h`. It follows st1a's local types
and checks the four store offsets. Each hit or heading record contains a
halfword and two bytes, with no padding. Both +0x368 and +0x36C preserve
word alignment. The actor pool starts at D_8009F108 and advances by
0x3C0 (see `src/main/game_80031618.c`). Native ps1ram has 4096-byte
alignment in `src/pc/runtime/ps1ram.c`. Both fixtures use offset 0x1F0000.

The two `src/pc/functest/st*_Stg_actor_init.c` fixtures for these units
vary the descriptor location across 800 cases each. In the +0x34D case
the flag byte aliases the chase result at +0x358. Reading it before the
clears would change the flags. The +0x66 case places the life byte at
+0x6E, so both destinations need the original life value.
