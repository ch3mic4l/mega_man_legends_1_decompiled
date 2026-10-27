# m7-sweep92 (decomp lane, r1): hard log

Range base: `affc1c60e` (the `git merge --no-ff master`; `make check` green). Candidates came from `tools/next.py --segment ovl-stage` (overlay `INCLUDE_ASM`
functions up to 400 B, no exact twin), then a relocation-masked family check over every `asm/us/ovl/*/nonmatchings/*/*.s` (a function whose instruction text
matches another overlay's copy with the symbol names masked is lane3's), then `git grep INCLUDE_ASM` on master, lane3, lane4, lane6, swfix and farmhits.
Same-named functions at the same address in other overlays (`func_8010148C`, `func_8010D9F8`) are different code and were judged one by one.

Addendum 1 (the sweep91 review) first: st00 `func_80118AE0` / `func_80118FB8` are `ObjHdr *` entry points now, `func_80118EF4` takes the `StgRec *` its table
`D_8011CE60` calls through (the `StgFx` view is cast at each use: a local view costs 4 bytes, 80 B against 84 B); `tablecheck` clean, `make check` byte-identical.

## Farm permuter runs (10 min, 8 cores each)
Only score-0 hits are listed; a hit that needs a scheduling device (a local holding a constant or a hoisted load, an `if (1)`, a `do {} while (0)`) is not a conversion
(`docs/lane-rules.md`, "MATCHING means plain C").

| Function | Start | Best | What the best does |
|---|---|---|---|
| `func_80117B0C` st1a | 5 | 5 (121,000 iterations) | nothing better than the start |
| `func_80118884` st06 | 310 | 220 | a dead `if (D_801258C2)` that returns the same value on both arms |
| `func_8010ECB0` st0e | 1,950 | 210 | an `unsigned short` temp reused as both the compare operand and the next difference: not the original, wrong shape |
| `func_80118270` st1a | 53 | 0 | `new_var` copies `rec`, `new_var2 = 0x16` parks the constant, `do { } while (0)` around a call: three devices |
| `func_80104E7C` st07 | 775 | 0 | `s16 new_var = arg0[2]` read early into a local so that the load is scheduled before the `f3` / `f06` stores: a scheduling local |
| `func_80100AE8` st18 | 20 | 0 | `int new_var = 0x4210` parks the constant in a local: a device |
| `func_80114DAC` st0b | 665 | 170 | no score-0 hit in about 60,000 iterations; the best is a reshuffle that still differs in the register allocation |
| `func_8011E9E8` st1a | 625 | 465 | no score-0 hit in about 86,000 iterations |
| `func_80108CAC` st19 | 527 | 250 | no score-0 hit in about 90,000 iterations |

## Left as `INCLUDE_ASM`

### func_8010D9F8 (`src/ovl/st14/text_8010CB98.c`, 56 B)
Not a function of its own (the st13 copy below is the same kind of tail): it begins by using `s0` / `s2` / `$v0` that nothing in them sets ("Read from unset register"), so they are the tails of a larger
function that the splat split cut at a label. It needs the preceding function to be understood (and probably merged) first.

### func_8010D9F8 (`src/ovl/st13/text_80104F90.c`, 60 B)
The same kind of tail (`saved_reg_s0` and `$v0` read before they are set): the front half belongs to the function before it.

### func_80117B0C (`src/ovl/st1a/text_80113460.c`, 76 B)
`func_80117AB4(arg0); arg0->f08++; func_80118138(arg0, arg1);` (the handler of the `StgFnSub` table `D_80132C18`: `void (void *, void *)`). 1 differing line (score 5):
the target reads the increment through `a0` (`move a0,s0` first, then `lbu v0,8(a0)`), cc1 reads it through `s0`. Every spelling tried (local view,
`+= 1`, `void *` with casts at the uses) gives the same line; the farm permuter found nothing better in 121,000 iterations.

### func_80118884 (`src/ovl/st06/text_80117290.c`, 96 B)
Is the position inside a window of D_801258C0..C6? Best plain form (`dx`, `dz` locals, `outside` first): 100 B against 96 B, 20 differing lines (score 310). The target
returns through `$v0` directly (`li v0,1` in the first delay slot); cc1 keeps the result in `a2` and ends with a `move v0,a2`. Return expressions
(`&&` chain, `?:`, two returns) are worse (score 405 to 600). Farm: best 220 with a dead `if`.

### func_8010ECB0 (`src/ovl/st0e/text_80109094.c`, 100 B)
A box test on two byte pairs: `(s8)pos.x - (s8)box[0]` and `(s8)pos.z - (s8)box[1]`, masked to 16 bits and compared with `box[2]` / `box[3]`. The target loads the
halfword with `lhu` and the byte with `lbu` and sign-extends both with `sll 24; sra 24`; cc1 folds the cast into `lb` (72 B against 100 B, score 1,950).
Locals of type `s8`, explicit shifts and a `u16` view do not stop the fold. Farm: best 210, wrong shape.

### func_80118270 (`src/ovl/st1a/text_80117BCC.c`, 108 B)
`StgFnSub` handler (`void (void *rec, void *owner)`): `func_80117AB4(rec); func_80117910(owner, 4); func_80117930(owner, 7); func_800322A8(rec, 0x16, 0); rec->f08++`.
9 differing lines (score 53): the target keeps `owner` in `s0` and `rec` in `s1`, cc1 the other way round. Local views and the typed signature do not change it.
The farm's score-0 form needs three devices (see the table).

### func_80104E7C (`src/ovl/st07/text.c`, 120 B)
Spawns an effect from three halfwords and returns it or 0 (now declared `StgFx *`, it returned `void` before; the caller ignores the value). Best plain form
(`if (fx != 0) { ...; return fx; } return 0;`): 124 B against 120 B, 19 differing lines (score 775): the target does the stores `f3`, `f06`, `f20` through `$v0` after a
`move v0,a1`, cc1 keeps `a0`. Farm: the score-0 form hoists the third halfword read into a local (a scheduling device).

### func_80100AE8 (`src/ovl/st18/text.c`, 140 B)
State step: reset the animation, point `D_801078C4` / `D_801078C8` at two tables, 24 halfwords (stride 8 from +0x186) set to 0x4210, `f0E` (a halfword) cleared,
`f08++`. The `for (i = 0x17; i >= 0; i--) *(u16 *)((u8 *)arg0 + 0x186 + i * 8) = 0x4210;` form is 2 differing lines (score 20): the target loads `0x4210` before
`0x17`, cc1 the other way round. Farm: the score-0 form parks the constant in a local. (The unprototyped `void func_80100AE8();` declaration and its caller
`func_801012D8`, which passed no argument, need the typed prototype when this is converted: `func_80100AE8((StgRec *)h)`; the caller still matches.)

### func_80114DAC (`src/ovl/st0b/text_8010A110.c`, 144 B)
Effect handler: ages `f0A`, frees the effect at 0, a kind-4 effect grows with `f09`, the colour word `f40` fades with the counter. Best plain form: 4 bytes longer
(148 B against 144 B), score 665: the target copies `a0` to `a1` at the entry and keeps the counter in `a0`, cc1 allocates the other way round.

### func_8011E9E8 (`src/ovl/st1a/text_8011C870.c`, 108 B)
Octagon tests of a point (x, z - 0x400) with the limits 0x538 / 0x8E5 and 0x59C / 0x973 (the same code, different constants). Best plain form: 124 B against 108 B,
27 differing lines (score 625): the target returns through `$v0` (a `move v0,zero` fills the first delay slot), cc1 keeps the result in `a1` and unfilled delay slots.
`negx` as an `s16` adds a sign extension the target does not have (140 B).

### func_8011EA54 (`src/ovl/st1a/text_8011C870.c`, 108 B)
The twin of `func_8011E9E8` above (the limits 0x59C and 0x973, the point read as `s16 *` at offsets 0 and 4): same result, same figures.

### func_80108CAC (`src/ovl/st19/text_80107898.c`, 108 B)
Two `StgPos` by value and two `s32`: `((w + (a.x - b.x)) & 0xFFFF) < ((s32)(w << 16) >> 15)`, then the same for z. 17 differing lines (score 527): the argument spills are
stored in another order and the result again goes through `a1` instead of `v0`.

### func_80100A7C (`src/ovl/st16/text.c`, 168 B)
The title-controller step like `func_80100A08`, but the target computes `&D_800B51B0` into `s1` before the first test (a saved register for an address used only after the
call): a local `pl = (PL_WORK *)D_800B51B0` at the top gets 9 differing lines (score 60), the plain form 22 lines (164 B against 168 B, score 794). The early address is a
scheduling device, so it stays assembly.

## Not done, found on the way
- `func_8010148C` exists in st00, st0c and st0e with three different bodies (not a family); the st00 one is converted.
- `tools/next.py`'s `dupes` count is by exact masked hash; a relocation-masked text hash over the splat `.s` files (as used here) found 42 more twins among the 187 candidates.
