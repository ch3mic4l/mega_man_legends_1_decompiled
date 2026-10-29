# m7-stageasm4: st19 `INCLUDE_ASM` give-ups, smallest first

None reached a device-free MATCH. Size is `ours / expected` in bytes (the function's symbol size in the `--nonmatching` scratch object and in the expected object); Lines is the differing-line count (`tools/diff.py FUNC --unit UNIT --nonmatching`).

| Function | Size (ours / expected) | Lines | Note |
|---|---|---|---|
| `func_80110630` | 148 / 148 | 1 line (score 200) | the target fills the `jalr v0` delay slot with `move a0,s0`; ours leaves a `nop`. Four device-free forms of the `||` chain give the same result; the only permuter gain needs a never-assigned local (UB). FUNCTIONAL, functest `st19_func_80110630`. |
| `func_80109A38` | 224 / 224 | 31 lines (score 1353) | 4-iteration packet loop: gcc biases the loop pointer (strength reduction) and allocates registers in another order than the target. Three device-free forms (`ent` pointer stepped by 2, indexed, per-field pointers) all give 31 lines; sweep91 recorded 23 lines at 228 B. FUNCTIONAL, functest `st19_func_80109A38`. |
| `func_80111B1C` | 236 / 236 | 20 lines (score 1100) | eight device-free forms (indexed, `s16 *e` into the local table copy, `*e++`, reordered stores) gave 17 to 25 lines; the best size-correct one is the `e` pointer into the local copy of `D_80100468`. The target computes `sll`/`addu` early, stores `D_800C356F`/`356D` before `3571`/`3570` and keeps each `lhu` right before its `sh`; gcc hoists all four `lhu`. `*e++` gives 17 lines but 244 B. FUNCTIONAL, functest `st19_func_80111B1C`. |
