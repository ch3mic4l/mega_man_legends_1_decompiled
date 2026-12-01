# hard.md continued: m7-families14

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## m7-families14 (lane 3): the families13 review P2, then the 1,328 B and 804 B families left

Range base: the merge of `master` into `lane3` (`38c9aeb77`; `make check` byte-identical).

### Done

| Item | Result | Commit |
|---|---|---|
| Addendum 1 (families13 review P2): `st0b:func_80112004` and `st0d:func_80104444` typed like their tables | second parameter `s32 *`, cast to a local `StgAimRec *aim` on the first line; `tools/tablecheck.py --unit st0b` / `--unit st0d` no longer list either handler; `make check` byte-identical | `fe0915215` |

No family above 1,600 B has ASM copies left. Of the 800-1,600 B families, the 956 B and 836 B ones were done or logged by families13; the three below were the ones left (most copies first). None reached MATCHING; no draft is committed (`INCLUDE_ASM` stays everywhere).

### Left: the 1,328 B family (`st0c:func_8010695C`, 3 more copies), 6 differing lines

A three-mode step of a stage object (mode = `f03 & 0xF`; modes 0, 1, 2 are an `if` chain). Each mode turns the object with `func_80031BEC(&pos, D_800B51C4, angle & 0xFFF, rate)` twice (the body and a second joint at `s->f44`, `s = arg0 + 0x2E8`), steps two byte countdowns (`+0x330`/`s->f48` and `s->f49`) that play a sound (`func_8001A050(0xDB / 0xDC)`) when they run out, and ends with `func_80107640(arg0)`. 204 differing lines at the first draft, 6 at the best hand draft.

Found by hand, kept as the form to start from (the draft is not committed; these are the steps):

- `StgBlk2E8.f44` is an `s16` (not `u16`/`s32`) and `+0x46` is a separate `s16` countdown field (the structure had padding there); `D_800B5276` / `D_800B5278` are `s16`.
- the angle sums are `sum = arg0->f56; sum += <s16 field>;` with `s32 sum` (a single expression `arg0->f56 + f44` turns the `lh` into `lhu` and moves the sum to the wrong register);
- a shared `s16 turnA` that is assigned the result of the first `func_80031BEC` (plus a plain copy into `s32 turnB`/`turnC`) gets the extra callee-saved register the target has;
- each countdown is `c = <byte>; k = c; if (c == 0) { call; store 24 } else { store k - 1 }` with `s16 k`: that gives the single `lb` and the `move v1,v0` in the delay slot;
- an unused `s32 pad[14]` brings the frame to `0x68`. The missing 8 bytes of frame were first the missing `s5` register (the `s16` sharing above), but 0x38 bytes of frame remain that no sibling function shares: this is a frame filler, so even a 0-line result would need a ruling whether it is a device (`docs/lane-rules.md` allows a frame slot shared with sibling functions, not a lone one).

What is left (6 lines): in mode 1, gcc folds `s->field` (`s = arg0 + 0x2E8`) into `arg0`-based addresses (`0x32C(s3)`) on the first uses, where the target keeps the `s2`-based form (5 lines: the same obstacle as in the earlier rounds), and one `sll` in mode 2 reads the other register. The ordering of the declarations, the form of `s` (a `u8 *` plus casts, a typed pointer, a local copy) and the `(s16)` casts were tried by hand.

Farm permuter: one run, 16 cores, 4,500 s, 690k iterations, base = the 6-line draft: best score 5. The best result is a **device**: `if (turnB) { s = ...; mode = ...; } else { s = ...; mode = ...; }` with `turnB` unset (an uninitialised read, UB), the two arms identical. Not usable as MATCHING (it would be FUNCTIONAL at best, and for no gain: the function already is `INCLUDE_ASM`).

Next ideas: let `s` be assigned at its first use inside each mode block (so the address is first computed from `arg0` and `s` is a later copy), or make `s` a union / second parameter-like local assigned from an expression with a side effect-free cast chain; a permuter run on the mode-1 block alone (smaller, faster per iteration), keeping `pad[14]` out of it.

### Left: the 804 B family (`st0c:func_80106FAC`, 3 more copies), 40 differing lines

An object spawner: `pl = (PL_WORK *)D_800B51B0`, a byte counter at `+0xAC` selects the object spawned through `Pool_take_class60_actor` (copied from `s = arg0 + 0x2E8`) and the effect spawned through `Pool_take_class80_object`; a `func_80030EE8(u8 *, StgPos *, s32)` prototype was needed. 40 lines at the first fresh draft, mostly scheduling and a few register swaps. Farm permuter: one run, 12 cores, 4,200 s, 635k iterations: best score 830 from a base of 2,165 (about a 60% reduction, still far from 0; the output is in the lane's scratchpad only). Nothing was committed.

### Not reached

The 948 B pair and the 836 B family (5 lines, logged by families13) were not worked again: the time went to the two families above and to the P2 fix. The 836 B family's next ideas are in `docs/hard/hard-m7-families13.md`.
