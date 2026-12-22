# m7-sweep69 (decomp lane, r1): the next overlay stops, smallest first

Six functions MATCHING (no FUNCTIONAL, no new functest), the first five on the first or second draft from the family recipes:

| function | size | notes |
|---|---|---|
| `st08:Stg_tile_anim_step` (was `func_80111E3C`) | 512 B | the two-slot frame animation of a tile object. The frame table is a pair-struct 2-D array (`StgFramePair D_80118484[][29]`): with plain byte arrays, `const`, a scalar `(&D_80118484)[i]` or a `u8 [][58]` row the compiler hoists the table address into a register out of the loop (the original does not). The u/v offsets need `frame16 = frame << 16; col = frame16 >> 10; row = (frame16 >> 18) * 3 << 4` (a plain shift or a `u16` local does not give the original's `sll 16; srl`). Formlint NEEDED: `i` s16 (s32: 49 lines, 512 -> 472 B), `next` u8 (22 lines, 508 B) |
| `st1a:Stg_entry_setup` (was `func_80100768`) | 532 B | the family skeleton; cases 2, 0xB, 0xF of the entry `switch`; `f44E = -1` needs a `*(s8 *)` store (a `u8` field folds the constant to `li 0xff`) |
| `st09:Stg_entry_setup` (was `func_80100398`) | 604 B | the family skeleton except that it does not call `func_80022FD4` first; the entry arms set one scene byte each |
| `st14:func_801044F8` | 756 B | a per-frame step with handwritten GTE (three projections). The matrix and translation loads are the fixed-register `lw/lw/ctc2` sequences of the libgte set-up code: new `gte_ctc2_rt` / `gte_ctc2_tr` in `include/gte.h` (PS1 asm through `$12..$14`, PC `pc_gte_ctc2`, M2CTX declared form) with an identity test (`tests/test_gte_identity.py`). It is a handler of `D_8011485C`, called with an `ObjHdr`, so it is defined as `void (ObjHdr *h)` with `StgRec *obj = (StgRec *)h` (tablecheck; byte-identical). The early return on the dark colour needs the goto-free form (`return` in the innermost `if`, the lit colour stored after); formlint: `m3x`, `m2x`, `s1x`, `s2x` cached, `m2.vz` (2 lines) and `sx3.vx` (12 lines, 756 -> 748 B) NEEDED-uncached with comments |
| `st13:func_80105F14` | 820 B | the use step of an openable object. Found by the permuter after the draft stood at 12 register-only lines: one local for the heading and the sound number (12 -> 6), then the x word of the saved fixed position computed before the heading copy (`fix_x`, 6 -> 0). The signed byte `f0E` is negated through a local (`t8`): a direct negate of the `s8` view loads it unsigned |
| `st10:Stg_entry_setup` (was `func_80100354`) | 860 B | the family skeleton with two scene-flag rules and a 24-byte copy (`StgBlob24`, alignment 1, gives the `lwl/lwr/swl/swr` pairs); `D_8010F8F4` is a word table; the player pointer is taken before the 0x4C store |

Item 3: `st04:Stg_near_actor_init`'s formlint finding applied (`f02` cached in a `u32` local, the `f0D` NEEDED form commented with 16 lines / 448 -> 444 B);
`st05:func_801008F4` renamed `Stg_entry_setup`, the family's 26th copy. The brief's condition (identical masked asm) holds for no copy of the family:
the 25 copies differ in their entry-specific parts, and the family is the skeleton (`docs/naming.md`, row of the family), so the rename follows that rule.
Its two PC tests moved with the name (`src/pc/functest/st05_Stg_entry_setup.c`, `_dbl.c`).

Left alone on purpose: mentions of the old name in `src/ovl/st03/area_spawns_and_forest_scenes.c:77` (a comment), `src/pc/functest/st03_func_80100524.c:3` (a comment) and
`tools/pc/configure_pc.py:508` (a comment) name `st05's func_801008F4`; those files are not this lane's, `rename.py` had rewritten them and the changes
were reverted. The next session on those files should update the three comments.

Not converted (the 6-function cap): `st1d:func_801113A4` (936 B), `st0e:Stg_interactive_object_state` (1,080 B, FUNCTIONAL-first). None of the functions is on the swarm
list (`.team/wave27/funcs-on-swarm.txt`).
