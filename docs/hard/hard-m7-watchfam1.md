# Stg_watch_update family (m7-watchfam1): 101 -> 65 lines, not matched

BASE `d21d7827e1` (the Step 0 merge of master). Coder: Claude Opus 5.5, 2026-12-02 23:15 to 2026-12-03 01:30 (about 2 h 15 min of trials).
All trials on the st13 copy (`src/ovl/st13/text_80104F90.c`, F199), measured with
`tools/diff.py Stg_watch_update --unit st13/text_80104F90 --nonmatching --by-name` in MJS jobs at `5cf7a8c2d9` (one job per batch of
trial bodies, each spliced into the file's `NON_MATCHING` block in the job's clone; 14 batches, 116 forms). "Lines" is that diff's
"differing lines" count. Nothing is promoted and no body is changed: the seven FUNCTIONAL copies and their functest
(`src/pc/functest/st00_Stg_watch_update.c`) are as they were at BASE.

| Row | Function | Lines off before -> best | Minutes | What was tried | Result, and why it stops |
|---|---|---|---|---|---|
| F199 (st13), and through it F129, F172, F191, F206, F231, F240 | `Stg_watch_update` | 103 (the committed body, measured) -> 65 (experiment only, 1216 B, the target size) | about 135 | 116 forms in 14 batches, by lever below. Compiler dumps of two forms (`cc1 -dc -dL -dS -dl -dg -dR`). | **Stopped.** The last 65 lines are register choice in two places (below); no form moved either. |

## Seed (brief item 1)

fablepass6's 46-line st13 form could not be rebuilt: `docs/hard/hard-m7-fablepass6.md` describes the levers it tried but not
the form, and its trial files are gone (no scratch folder of that task is left). Rebuilt from the description: the committed body
measures 103 lines (the census says 101; the by-name count of this job), and the best form of this task is 65. So this task's
best is above fablepass6's reported 46; the difference cannot be checked. **Lesson for later passes: put the best trial form's
text, or its exact difference from the committed body, in the hard log** (this log does, below).

## The best form (65 lines, 1216 B)

Four changes to the FUNCTIONAL body at BASE, each measured on its own first:

1. **One entry pointer** (103 -> 80): `StgWatch *ent = PS1_P(StgWatch, watch_fields[0]);`, `ent++` at the end of the loop, and
   `watch_fields[1] = PS1_A(ent);`, instead of the `u32 entry_addr` beside the pointer. This gives the target's prologue, the
   strength-reduced copy `$s2 = ent + 8` that every field access goes through, and the single `$s4` biv.
2. **The pressed-edge test as an inline helper with the mask in a local** (80 -> 69):
   ```c
   static inline u32 Watch_edge(u32 cur, u32 prev, u32 code) {
       u32 mask = 0x80000000u;
       return ((cur ^ prev) & prev) & (mask >> (code & 0x1F));
   }
   ```
   used for all five tests (`Watch_edge(D_800987E8, D_80118C90, ...)` and so on, and `Watch_edge(cur, prev, code[0])` in the
   second loop). The helper's argument evaluation loads cur, prev and the code byte before the `xor`, as the target does; the
   local mask gives the mask register `$s3` (with the constant written in place, cur/prev/code as before but `$s3`/`$s4` swapped
   and the size 1212 B).
3. **The looked-up object as a block local of each class arm** (`case 0x20: { ObjHdr *object = (ObjHdr *)func_80036294(code[0]); ... }`).
4. **The code byte copied right after the lookup** into `u32 k`, declared at the top of the first loop's body: `k = code[0];` and
   `Watch_edge(D_..., D_..., k)`. (3) and (4) together: 69 -> 65; (4) alone: 81 lines but the lowest score (1260), the object then
   in `$a0` and the code byte in `$a1` as in the target.

## Levers and figures

| Lever | Forms | Best | Note |
|---|---|---|---|
| Entry pointer (u32 address + pointer, one pointer, `for` loop) | 3 | 80 (one pointer) | The `for` form adds 16 B. |
| Typed view of the watch fields (C7): `typedef struct { u32 entry; u32 current; s8 key; } StgWatchView` at `rec + 0x14` | 2 | 80 / 78 at 1220 B | Codegen equal to the `u32 *` view (80); set after the end test, 4 B more. A typed view costs nothing here and fixes nothing. |
| Pressed-edge expression in place (operand orders, `% 32`, casts of the code byte, mask first) | 22 | 80 | Every reorder of the same operations is 80 or worse (92-103). |
| Pressed-edge test as an inline helper (parameter types u8/s32/u32/int, parameter orders, body forms, statement expression) | 32 | 69 (mask local, above) | Parameter types make no difference. The mask as a function-scope local or a helper parameter: 82-85. |
| Looked-up object (function local, per-arm block local, `register`, `u8 *`, an inline lookup wrapper, `if (!edge) { ... } goto notify;`, handler pointer in a temporary) | 16 | 65 (with the code-byte local) | The handler-pointer temporary adds 12 B. |
| Code byte in a local after the lookup (types u8/s32/u32/int, scope, declaration order, loaded before the call) | 16 | 65 | `u8` gives 69; the other three types 65. |
| Box test (`dx`/`dz` forms: in the condition, `w > dx`, s32, player cell locals, nested `if`, `w` in a local; with cur/prev in either order in the second loop) | 21 | 69 (no change) | The width byte is loaded early in every form. |
| Class arms as a table of small records (brief lever; the second loop's four arms: a static table of `{cur, prev}` pointer pairs indexed per arm, through a pointer, by index, `const`; pointer pairs set per arm) | 5 | 65 at 1224 B | Every table form changes the size (1176-1224 B): the target loads each pad word through its own `lui`/`lw` in each arm and reads no table. |
| Compiler dumps (`-dc -dL -dS -dl -dg -dR`, the one-pointer form and its per-arm variant) | 2 | - | Below. |

No permuter was run: the brief allows it within about 10 lines, and the best form is 65 off.

## What is left (65 lines)

- **The four first-loop arms (about 30 lines).** The target copies the lookup's result out of `$v0` late, just before the
  `srlv`, into `$a0` (the handler's argument register), after the previous-pad word in `$a0` is dead. Ours copies it right after
  the `jal`, so it can't share `$a0` with that word and lands in `$a1`/`$a2` with a second `move a0` before the handler call.
  The first scheduling dump (`.sched`) shows why: sched1 puts the copy (`(set (reg/v obj) (reg v0))`) right after the two pad-word
  loads in every form tried; the target's order needs it after the `andi`. It is the same insn in both, with the same
  dependencies (the call, and an anti-dependence of the branch); 16 object forms and 16 code-byte forms (above) did not move it.
- **The second loop's test (about 21 lines).** The target allocates cur `$v0`, prev `$v1`, the code byte `$a0`, the masked
  code `$a1`; ours cur `$v1`, prev `$a0`, the code byte and the masked code `$v0`. Ours ties the masked code to the byte (one
  register), the target doesn't. Also here and in the head: with the mask in the helper's local, cc1 hoists the `lui $s3` to each
  inner loop's preheader (two sites) instead of once in the outer preheader with `0xFF` and `2`.
- **The head (about 9 lines).** The box test loads the width byte `w` before the `dx` subtraction (target: after it). 21 forms,
  no change.

## Next

- A permuter search seeded with the best form (above), on one first-loop arm cut out as its own function, as fablepass6 also
  suggested: the arm copy is one placement decision in one basic block, which a search over statement and expression forms
  may find where hand forms did not. In MJS (`tools/permute_farm.py FUNC --seed FILE`, `docs/mjs.md`).
- If fablepass6's 46-line form can be recovered (its author's notes), compare it with this one: it may have reached the arms by a
  different route.
