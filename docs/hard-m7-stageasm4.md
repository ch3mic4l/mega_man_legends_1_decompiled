# m7-stageasm4: st19 `INCLUDE_ASM` give-ups, smallest first

None reached a device-free MATCH. Size is `ours / expected` in bytes (the function's symbol size in the `--nonmatching` scratch object and in the expected object); Lines is the differing-line count (`tools/diff.py FUNC --unit UNIT --nonmatching`).

| Function | Size (ours / expected) | Lines | Note |
|---|---|---|---|
| `func_80110630` | 148 / 148 | 1 line (score 200) | the target fills the `jalr v0` delay slot with `move a0,s0`; ours leaves a `nop`. Four device-free forms of the `||` chain give the same result; the only permuter gain needs a never-assigned local (UB). FUNCTIONAL, functest `st19_func_80110630`. |
| `func_80109A38` | 224 / 224 | 31 lines (score 1353) | 4-iteration packet loop: gcc biases the loop pointer (strength reduction) and allocates registers in another order than the target. Three device-free forms (`ent` pointer stepped by 2, indexed, per-field pointers) all give 31 lines; sweep91 recorded 23 lines at 228 B. FUNCTIONAL, functest `st19_func_80109A38`. |
