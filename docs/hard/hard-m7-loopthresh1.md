# m7-loopthresh1: the F097/F098 loop threshold, and the frame lever on Start_weapon_charge_draw

Task m7-loopthresh1 r1 (decomp lane, 2026-12-06, BASE `55aaa0e124`, claim `20efdb71e3`). All tries ran in MJS scratch trees at
`20efdb71e3` (home-only). No game C was committed. Per variant: `tools/diff.py --nonmatching --by-name FUNC`, plus cc1 2.7.2 `-da`
on the preprocessed unit (`-DNON_MATCHING`). From the `.loop` dump: the loop's "real insns" and each movable's "moved" /
"not desirable" line. MJS jobs: 261206-003804-5f014c (round 1 + `make check` at `20efdb71e3`: PASS), 261206-004327-b14710,
261206-004702-9bf360, 261206-005008-087985, 261206-005350-ed48c4.

## Result

**F098 `Start_pair_digits_draw` and F097 `Start_strip_digits_draw` both MATCH** (linked-symbol diff, `--nonmatching --by-name`)
with the form below. The form needs the digit count `(flags & 0xFF) - 1` written again in the loop condition, and that runs
into ruling [M16] ("Refused: recomputing a loop-invariant value inside the loop body ... to steer the allocation, even when the
asm recomputes it"). So neither was promoted ([C22]). Both stay FUNCTIONAL, bodies unchanged, until the user rules on the
question below.

```c
u32 Start_pair_digits_draw(u32 prim, u32 xy, s32 value, s32 flags) {
    s32 i;
    for (i = ((flags & 0xFF) - 1); i >= 0; i--) {
        s32 digit = value % 10;
        if (!((i != ((flags & 0xFF) - 1) || (flags & 0x200)) && value == 0 && (flags & 0x100))) {
            u32 *p = PS1_P(u32, prim);
            p[0] = ((u32)4 << PSX_TAG_LEN_SHIFT) | PSX_LINK(p + 5);
            p[1] = 0x64808080;
            p[2] = xy + i * 7;
            p[4] = 0x80006;
            p[3] = 0x3E82C000u | ((u32)digit * 8);
            prim += 20;
        }
        value /= 10;
    }
    return prim;
}
```

F097 is the same body with `p[4] = 0x80008;` and `p[3] = (digit * 8 + 0x60) | 0x3E75B000;` (MATCH, variant S14).

**Question (LOOP-Q1):** is `(flags & 0xFF) - 1` in both the `for` initialiser and the condition (no temp, the asm hoists it and
cse2 turns it into the copy `move t8,t3`) plain MATCHING, or is it [M16]'s refused recompute? Options: (a) MATCHING: a repeated
condition expression is not [M16]'s in-body temp reassigned on each pass; (b) a new FAKEMATCH class for it; (c) refused: both stay
FUNCTIONAL. Recommendation: (c) by the letter of [M16] (its purpose is the same, to steer loop.c), unless the user reads [M16] as
covering only a temp reassigned in the body. If the ruling is (a), the promotion is a two-body edit plus the naming pass.

LOOP-Q1 ruled (c) 12-06: F097/F098 stay FUNCTIONAL under [M16].

## Why: loop.c's movable threshold (measured)

The target moves exactly 5 invariants out of the loop: 0x66666667, `flags & 0xFF` and its `- 1` (cse2 turns those into
`move t8,t3`), `flags & 0x200` and `flags & 0x100`. Every store constant stays inside the loop. cc1 decides each movable in
loop order, and with each one moved the next is less likely to count as desirable. So what you get depends on the loop's
insn count and on the order of its movables:

| form (F098 / F097) | n | position | cursor | tag | loop insns | moved | diff lines (F098 / F097) |
|---|---|---|---|---|---|---|---|
| P00 / S00 BASE bodies | var | var / giv | prim / ptr | bitfields | 44 / 47 | 5 (2 constants) / 4 (1 constant) | 53 / 60 |
| P02 | var | giv | ptr | bitfields | 46 | 5 (2 constants) | 55 |
| P03 / S03 | var | giv | ptr | word | 42 / 43 | 6, frame 8 | 64 / 64 |
| PN1 / SN1 | var | giv | prim | word | 42 / 43 | 6, frame 8 | 64 / 64 |
| PN2 / SN2 | var | var | prim | word | 40 / 41 | 7 / 6, frame 8 | 66 / 63 |
| P04 / S04 | re | var | prim | bitfields | 46 / 47 | 5 (target set) / 4 | 53 / 54 (256 B: bitfield tag) |
| P05, P06, P08, P09 (D2-D4, Q1) | re | giv | prim/ptr | bitfields | 48 | 4 (0x100 not moved) | 36 (P05) |
| P07 / S07 | re | giv | ptr | word | 44 / 45 | 5 (target set) | 2 / 2 (entry copies a0/a2 swapped) |
| **P14 / S14** | **re** | **giv** | **prim** | **word** | **44 / 45** | **5 (target set)** | **MATCH / MATCH** |
| PA-PD, SA-SD (P07 with the cursor declared or set elsewhere) | re | giv | ptr | word | | | 2 each |
| PE / SE (value copied to a local) | re | giv | ptr | word | | | 14 each |

n `var` = a local `n`; `re` = `(flags & 0xFF) - 1` written in the initialiser and the condition. Position `giv` = `xy + i * 7`
(strength-reduced by loop.c), `var` = a `position -= 7` local. Tag `bitfields` = `catPrim` + `setlen`, `word` = one
`(4 << 24) | PSX_LINK(p + 5)` store. Two levers are both needed: the one-word tag (the bitfield pair adds the masks 0xFFFFFF and
0xFF000000 as two more movables and makes the function 12-20 B longer), and the recompute (two early movables with savings 2,
which bring the threshold to the right place). No form without the recompute reaches the target's movable set: each moves store constants out too (4 to 7 movables in
all, against the target's 5 with no constant).
F098: about 35 min, 22 forms; F097: the same shapes, 21 forms.

**Not run: the permuter.** The brief asks for one only "if no form matches". The submit (`tools/permute.sh Start_pair_digits_draw
--time 30m --cores 8 --detach`) was blocked by the session's permission classifier and was not retried another way.

## Start_weapon_charge_draw: W7's frame lever (no match)

Target frame 0x38 (56 B): sp+0x10..0x17 untouched, s0-s5 and ra saved. Without `pad[8]` cc1 gives 48 B.

| form | change in place of `pad[8]` | frame | diff lines |
|---|---|---|---|
| W0 | pad removed | 48 | 18 (frame offsets only) |
| W1 | `s16 charge` (its sign extension folds into the `lh`) | 48 | 21, 360 vs 356 B |
| W2 | `s16 raw` declared first, `charge = raw` | 48 | 18 |
| W3 | `s32 index = (s16)(slot_index * 4)` | 48 | 20, 360 vs 356 B |
| W4 | `s32 tail = (s32)(p - 5)` before the link | 48 | 18 |

About 10 min, 4 forms. The blocker is the one m7-frameslot2 describes for low pressure: only s0-s5 are used, so s6, s7 and fp are
free. A value live across the calls gets another saved register, never a stack slot that combine could leave unused. The body
stays FAKEMATCH(frame-pad), unchanged. (frameslot2's "spills at sp+0x18/0x1C" are the saved s0 and s1, not spill slots.)

## Carried

- LOOP-Q1 above. On (a): put the P14/S14 bodies in, drop the `#ifdef NON_MATCHING` wrappers, keep both functests, then the naming
  pass.
- On master, `docs/claims.md` still has the opusswarm2 row `live 2026-12-05`, although m7-osw2wrap1 archived its released copy.
  Only the orchestrator's sweep can drop it.
