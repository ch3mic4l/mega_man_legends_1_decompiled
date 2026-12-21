# m7-retry18b: st0b +0x4E0 state handlers (D7 early address)

Lane 5, task m7-retry18b r1, base `99cb52f97`. The pool was 17 FUNCTIONAL
functions in `src/ovl/st0b/scene_and_near_actors.c`, demoted in `e9236882b`,
`adabe8d91` and `469b9c360` for "D7 early address held across calls
refused". Scores are
`tools/diff.py` scores against the expected symbol (0 = byte-identical).
None of the 17 has a family copy (`tools/families.py`).

## Pattern

Every function computes `rec + 0x4E0` into `s1` before its first test (often
in the delay slot of the first branch). It then passes `s1` as the second
argument to one handler (`func_80102D90`, `func_801033C8`, `func_80103BC8`,
`func_80104404` or `func_8010444C`), both before and after
`func_800322A8` or the stage handler call. Where a function passes `s1`
only once, that pass still comes after a call. **No function uses the
address to read or write a field.** So the typed sub-record pointer
(10-26: 2+ field uses), the read-and-pass pointer (11-02) and the early
LOAD (11-03: this is address arithmetic, not a load) do not apply.

## Retried, still FUNCTIONAL

The honest form tried for every function: no pointer local, the address
written at each use (`(u8 *)rec + 0x4E0`, the same code as `rec->f4E0`).
GCC recomputes it at each call (`addiu a1,s0,0x4E0`) and never keeps it in a
saved register. The built function lacks the `s1` save and restore and has
a smaller frame, so it is always 12 B short (8 B for `func_80103D5C`, which
has a 0x18 frame). This is a structural miss, not a near miss: the only C
that brings `s1` back is the refused pointer local. So no farm permuter run
was spent on it.

| Function | Size | Use-site form | Score | Later (m7-ptrpass1 r1) |
| --- | ---: | ---: | ---: | --- |
| `func_80102B30` | 172 B | 160 B | 959 | MATCHING |
| `func_80102CB4` | 220 B | 208 B | 959 | MATCHING |
| `func_80103020` | 156 B | 144 B | 744 | MATCHING |
| `func_80103144` | 244 B | 232 B | 954 | MATCHING |
| `func_80103240` | 392 B | 380 B | 2189 | MATCHING |
| `func_80103724` | 136 B | 124 B | 744 | MATCHING |
| `func_801037AC` | 172 B | 160 B | 959 | MATCHING |
| `func_801038C0` | 156 B | 144 B | 754 | MATCHING |
| `func_8010395C` | 192 B | 180 B | 954 | MATCHING |
| `func_80103A1C` | 420 B | 408 B | 1819 | MATCHING |
| `func_80103D5C` | 132 B | 124 B | 649 | FUNCTIONAL (1 pass) |
| `func_80103E68` | 212 B | 200 B | 954 | MATCHING |
| `func_80103F3C` | 136 B | 124 B | 744 | MATCHING |
| `func_8010403C` | 172 B | 160 B | 939 | MATCHING |
| `func_801040E8` | 192 B | 180 B | 954 | MATCHING |
| `func_80104254` | 136 B | 124 B | 744 | MATCHING |
| `func_801042DC` | 136 B | 124 B | 744 | MATCHING |

The same result is in the earlier logs: `hard-m7-families18.md` (st06/st17
copies, 108 vs 116 B), `hard-m7-retry13a.md` (D7 stays refused for address
arithmetic), `hard-m7-farmhits25.md` (`func_80104364`, `func_8010787C`: score
0 only with the pointer) and `hard-m7-earlyload1.md` (`func_8010295C`).
Under the current rulings this pattern has no honest MATCHING form. Retrying
it again only helps after a new ruling.

## Later: m7-ptrpass1 r1 (ruling 2026-11-08)

The 2026-11-08 ruling allows a typed sub-record pointer computed once and
passed unchanged to at least two calls. The handlers `func_80102D90`,
`func_801033C8`, `func_80103BC8` and `func_80104404` now take `StgTabRec *`,
and 16 of the 17 functions above are MATCHING with one `StgTabRec *tab`, the
only cast at its initialisation. Copies of `a1 = s1` in the asm per function:
2 to 9 (`func_80103020` has 2 copies into one shared `jal`).
`func_80103D5C` passes the pointer once (one `jal`, one copy), so the ruling
does not cover it and it stays FUNCTIONAL.
