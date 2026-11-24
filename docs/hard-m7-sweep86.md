# m7-sweep86 (decomp lane, r1): hard log

Range base: the merge of master at the start of the task (`cd9f8af40`, `make check` green).

## The walk

`tools/pc/walk_farm.py` is **not on master** (it exists on `lane3` only), so the stop list was not used; the candidates came from the `INCLUDE_ASM`
census (overlay functions of 100 B or more, no identical copy in another overlay, not in `docs/hard*.md`, not in another lane's claim), smallest first.

## Converted

About 55 overlay functions to MATCHING plain C (the list is the `git log cd9f8af40..HEAD` subjects), each `make check` byte-identical at its commit; the
tablecheck baselines moved only for st00 (20 to 21: `func_80117904` is an `StgFx` definition that its table calls as `ObjHdr`, like its siblings).
Table handlers were written with the table's parameter type (`ObjHdr *h` / `u8 *h`) and inline `((StgRec *)h)->` casts where a local copy of the
pointer grew the frame.

## Not converted (best plain figure, `tools/diff.py`; the target is the `.s`)

| Function | Unit | Best plain form | What differs |
|---|---|---|---|
| `func_8010ECB0` | st0e | score 210 | the target begins with `move a2,a0`; our build keeps a0 |
| `func_80104E7C` | st07 | 124 vs 120 B (score 1420) | extra instruction pair, register order |
| `func_80110630` | st19 | score 200, one line | `move a0,s0` in the `jalr` delay slot; the permuter's only hit used an uninitialised `new_var` (UB) |
| `func_80114DAC` | st0b | 475 (device-free 590) | the permuter hit used `a = 6; x << a` and temps |
| `func_80125F34` | st05 | 465 (from 1295) | farm permuter 10 min, no hit |
| `func_801067CC` | st06 | 220 (3 lines, 180 vs 176 B) | the score-0 hit only with `do { e = func_8001EAE8(p); } while (0);` |
| `func_80100AE8` | st18 | 250 (140 B target) | |
| `func_80110AF0` | st06 | n/a | reads an unset `a0` (M2C_ERROR): FUNCTIONAL only |
| `func_8010C3CC` | st1a | 20 lines (1045) plain; hit at 0 | the farm hit hoists the `D_80131DF0[f03]` read into a `new_var` before the `0xFF` store, a scheduling device: not taken |
| `func_8010FB3C` | st19 | 520 plain; hit at 0 | the hit adds `new_var`/`new_var2` temps (`arg0` copied, the table load hoisted): not taken |
| `func_80117248` | st09 | 791 plain (22 lines, 192 vs 184 B); permuter best 350 | `-0x180` and `0x80` are hoisted into registers in our build, the target loads them fresh; the 350 form needs `((u8 *)p)[5 + i] = 6; ... = i << ((u8 *)p)[5 + i]` (a UB device) |
| `func_80100E5C` | st17 | 526 (14 lines) | register order s3/s1/s2/s4; the target hoists `0x02000000` into s4 |
| `func_801231A0` | st1a | 3950 | the target does `move a0,s0` after the call and stores through a0; a local `p = arg0` is copy-propagated |
| `func_801071D0` | st0b | 491-610 | the callee `Stg_rowtab_create` is called with a 5th stack argument while a3 is untouched; 4th/5th parameters gave 15-21 lines |
| `func_801072C0` | st1d | 565 (15 lines, 200 vs 204 B) | goto-loop form; the sibling `func_80109078` (st1a) takes the same fix |
| `func_8010C9CC` | st14 | 123 | only the s0/s1 swap between `arg0` and the `p` pointer |
| `Stg_texture_sequence_pair6` (was `func_80103AA4`) | st1e | 125 (6 lines, 220 vs 224 B) | the target has `move v1,v0; addiu v0,v0,0x2f` and the stored temps in another order |
| `func_80114610` | st1a | 30 (4 lines) | the second script cursor's `lb` / `lw` register pair (v1/v0) is swapped; the first half matches (`StgScriptCur`); the farm permuter (5 min) hit 0 only with `int new_var = 0; ... [idx + new_var]`, a no-op index device: not taken |

Skipped without trying: `func_8010EA34` (the name is in two units, a probable family), `func_8012B948` (st05: its declaration conflicts with `func_8005C224`, 4 arguments
against 1 in `gamehelpers.h`), `func_80102104` (st0e) and `func_80118708` (st06): unset registers, FUNCTIONAL only.
Not tried: st14 `func_801006DC`, st1a `func_8011E9E8`, `func_8011EA54`.

Farm permuter jobs for `func_80100E5C`, `func_801231A0`, `func_801072C0` and `func_80103AA4` were still queued (32-core quota) when the task ended; their figures above are the plain ones.

## Review addendum (m7-sweep87 r1: the sweep86 review's five P2s)

Back to `INCLUDE_ASM` (never on master; plain figures from `tools/diff.py` on the form the review asked for):

| Function | Unit | Plain form | What differs |
|---|---|---|---|
| `func_80107230` | st00 | 216 vs 220 B (score 175, 15 lines) | the target hoists `addiu a0,s0,0x308` into the `beqz` delay slot of the switch range check; `obj->f308 & 1` read in case 0 gives `lhu v0,0x308(s0)` and no hoist (the `&obj->f308` local was a device) |
| `func_80113958` | st1d | same asm as `func_80107230` | same; not retried |
| `func_801003A0` | st1e | score 630, 9 lines | the target holds `li v1,-3` in a register across both flag stores (`and v0,v0,v1`); a plain `*p &= ~2` (or `*p = *p & ~2`) narrows to `andi v0,v0,0xfd` and the pointer registers swap |
| `func_80100D84` | st1e | not tried | the target stores a `StgPos` (three halfwords) to the stack and never reads it; no plain C has those stores |
| `func_80100A7C` | st16 | score 640, 11 lines | same `li -3` / `and` against `andi 0xfd`, and `a0`/`a1` for the object pointers |
| `func_80101CE8` | st18 | `s32 out[4]`: ST18.BIN differs | the target frame is 8 bytes bigger than the four words `func_8002DC84` writes; the sibling callers (st13, st08) carry `sp18[4]` next to a `sp10` array, no 24-byte slot |

`func_80117904` (st00) is plain C again: defined `void (ObjHdr *)` with `(StgFx *)h` at each use (a local `StgFx *fx = h` costs a different frame/regs and breaks
the match); tablecheck no longer lists it. The same five patterns were grepped over the rest of the sweep86 range (comments with "codegen"/"kept for"/"dead",
locals assigned a constant, `&rec->field` pointer locals, pad arrays, `unused` parameters): no other site.

## Farm permuter results of the four jobs left queued

- `func_801231A0` (st1a): hit at 0, plain (the `p->f88 = owner->f88` copy moves up behind the owner lookup): MATCHING in m7-sweep87 r1.
- `Stg_texture_sequence_pair6` (st1e, was `func_80103AA4`): hit at 0 only with `new_var` plus a `;`-statement and an alias `hi = arg0->f0D` temp: a scheduling device, not taken (plain 125).
- `func_80100E5C` (st17): best 15 needs `new_var`/`new_var2`/`new_var3` temps for `0x24`, `0`, `0x02000000`: a device, not taken (plain 526).
- `func_801072C0` (st1d): best 45 needs `if (arg0 || sum) { next = i + 1; } else { next = i + 1; }`: a device, not taken (plain 565).
