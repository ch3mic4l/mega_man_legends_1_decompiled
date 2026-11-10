# m7-cgen1a r1: codegen-class FUNCTIONAL retries (farmhits, mml-coder)

Thirteen main FUNCTIONALs whose residue had been logged as codegen (register allocation, scheduling, CSE), retried smallest first: at
most 30 minutes of new C forms within the rulings, then one farm permuter run (`tools/permute_farm.py --where nfs --time 40m`) on the
best form. Figures are `tools/diff.py FUNC --nonmatching` (lines, score; the size only when it differs) on the branch from `95554ad3b`;
"single" figures are the function alone in the unit (the trial harness), which is what the permuter scores. None matched; five forms
moved much closer and are committed as the FUNCTIONAL C (each with its functest passing).

| function | unit | before | now | result | permuter |
|---|---|---|---|---|---|
| `func_80045FE4` | `game_80043F34` | 2 / 260 | 2 / 260 | FUNCTIONAL | `ayzilsz6`: 160 → 5, refused (a `long long` return and `do {} while (0)` padding) |
| `func_80046008` | `game_80043F34` | 2 / 260 | 2 / 260 | FUNCTIONAL (twin of `func_80045FE4`, not run) | |
| `func_800441CC` | `game_80043F34` | 65 / 2925, 572 / 592 B | 43 / 1335, 576 / 592 B | FUNCTIONAL, new form | `azjqbpt6`: 1295 → 1130, refused (a second copy of `fx`, `dy` reused as a carry temp) |
| `StgFx_spray` | `game_80043F34` | 25 / 151 | 24 / 146 | FUNCTIONAL | `ayzilenq`: nothing below the start |
| `func_8005BFC0` | `game_800485E4` | 48 / 1530, 296 / 292 B | 35 / 215 (single 28 / 175), 292 = 292 B | FUNCTIONAL, new form | `ayzjj6a7`: 1490 → 175; its index temp taken (below) |
| `func_8005BCE4` | `game_800485E4` | 51 / 2970, 552 / 556 B | same | FUNCTIONAL | `azo41y2e`: 2820 → 2150, refused (alias pointers to `slot->prim` and S+0x70, a constant parked in a local) |
| `func_8005B5D8` | `game_800485E4` | 7 / 325, 648 / 644 B | same | FUNCTIONAL | `ayzju69a`: 305 → 300, refused (an `inline` accessor for `D_80098934`, alias pointers to `r->prim`) |
| `func_8004AF28` | `game_800485E4` | 69 / 1701, 720 / 696 B | 20 / 115 (single 12 / 75), 696 = 696 B | FUNCTIONAL, new form | `b5np8ce7`: 75 → **0** (MATCH), refused: the body after the first scratchpad store wrapped in `do { } while (0)` (11-03 ruling) |
| `func_8004E750` | `game_800485E4` | 71 / 2195 | same | FUNCTIONAL | `az9wj627`: 2175 → 415, refused (early 0xC0 pointer, a carry temp across the stores, and a changed condition) |
| `func_8004EA10` | `game_800485E4` | 134 / 6250, 660 / 704 B | 62 / 2125, 704 = 704 B | FUNCTIONAL, new form | `b00cxlry` cancelled while queued (farm quota note); not run |
| `func_8004ECD0` | `game_800485E4` | 77 / 2360 | same | FUNCTIONAL | `az9whlpy`: 2340 → 270, refused (early 0xC0 pointer, a carry temp across the stores) |
| `func_8004FF14` | `game_800485E4` | 114 / 5161, 744 / 724 B | 14 / 70 (single 4 / 20), 724 = 724 B | FUNCTIONAL, new form | `azzhbj9j`: 35 → **0**, refused (a dead read of the unset `e[2]` and an `if (1)` block; the `dx` copy alone stays 35); its 20 lead taken (below) |
| `func_80061A2C` | `game_8005ECE0` | 111 / 7778, 528 / 548 B | same | FUNCTIONAL (ptrorder) | `b01fvjk9` cancelled while queued (farm quota note); not run |

## The forms that moved

- **`func_8004FF14`** (5161 → 70): the shape `docs/hard-m7-lane6gap1.md` noted for the box-test family and never committed. Each switch
  arm computes the moved coordinate into a local before the subtraction (`px = point->x - 4; dx = S+0xF8 - px;`): written inline, cc1
  folds `S - (x - 4)` into `(S + 4) - x`. The x/z move is the `if` and comes first (`if (S+0xD2 == 0 || |e0| < |e1| || |e2| < |e1|)`,
  each abs an inline `e < 0 ? -e : e`), the y move follows it (85). The permuter's lead: the denominator in two steps
  (`den = dx * dx; den += dz * dz;`, 70). What is left is lane6gap1's residue: cc1 computes `dx * dx` before `dx * dz` whatever the
  source order (five orders tried, product temps in their own local or not). The permuter's 0 needs a dead comparison that reads `e[2]`
  before it is set and an `if (1)` block around the body: undefined behaviour plus a device, refused. That a dead expression moves the
  scheduling suggests the original had some other statement there; none was found.
- **`func_8004AF28`** (1701 → 115): three changes. The point goes to the scratchpad as one struct assignment (`*(Bytes8 *)S+0xC0 =
  *(Bytes8 *)pos`): the stack copy through a local cost a frame slot and eight instructions, with or without `PS1_ORDER()`
  (1112 with the local and no barrier). The cell count is the loop counter itself (`while (n-- != 0)`, no separate `n == 0` test: the
  asm's first `beqz` is the loop's entry test). The part pointer is read after the four box stores, and `box` is declared before `org`
  (the asm's stack order). Left: `s1`/`s2` swapped between the box cursor and the part pointer; no declaration placement moves it.
  The permuter matched it by wrapping everything after the `S+0x124` store in `do { ... } while (0)` (checked: `tools/diff.py` MATCH
  with that wrapper alone; a plain `{ }` block stays at 75). The 11-03 ruling (`func_80121314`) refuses that wrapper as a device, so
  the function stays FUNCTIONAL; the wrapper is recorded here in case the original had a real loop or macro there.
- **`func_8004EA10`** (6250 → 2125, size fixed): written like its mirrors `func_8004E750`/`func_8004ECD0` (32-bit locals, the box
  updated in place through the scratchpad base `sp`). Left: register numbering, and the asm builds the 0xC0 address with `lui`/`ori` in
  a delay slot where ours uses `lui` + offset. The load order of the second point (`qy`, `qx` together or apart) makes no difference.
- **`func_800441CC`** (2925 → 1335): a `switch` on the kind with one `func_800341BC` call per arm. Left: the case tree tests `== 1`
  first (ours `== 0`; case order, an if-chain, an enum index, extra empty cases did not move it), the first `D_800B5338 |=` is a direct
  `lui`/`lw`/`sw` in the asm (ours CSEs the address), and the distance block's registers.

- **`func_8005BFC0`** (1530 → 215): the permuter's lead, kept in plain form: one `u32 idx` takes the index of `out[5]`
  (`(frames % 30) / 3`, right after the `out[6]` store) and then the index of `out[3]` (`(frames / 30) % 10`). The first temp alone does
  nothing (1490); the reuse of the one variable for the second index is what moves the allocation. Left: register numbering only. By
  hand before that: seconds/minutes locals in several widths and orders, 1490 to 3045.

## The ones that did not move

- **`func_80045FE4` / `func_80046008`**: a dead `move v1,v0` after the `jal`. Every hand form so far (earlier rounds and this one) that
  produces it is a refused redundant-branch device.
- **`StgFx_spray`**: the only difference is the prologue order of the parameter copies (asm: odds `a2→s5`, row `a3→s0`, count
  `a1→s7`; ours count first). Fifteen orderings of the copy locals give 46 or 101 single; a ternary clamp 325, `n = count; if (n > 16)`
  101. The current form's `u32 odds_v = odds;` copy reads as a device. A promotion would also need the body's `*(u32 *)(rec + 0x44)` and
  `*(u16 *)(rec + K)` stores typed (D14/D16): `StgFx` (`include/ovl/stgrec.h`, lane6's) has no field at 0x44 and no halfword view of
  those offsets, and the brief keeps `stgrec.h` closed. Found work: an `f44` field and the halfwords in `StgFx`.
- **`func_8005B5D8`**: the asm loads `D_80098934` once into `a0` for the third link; every local for that link (db reassigned, a block
  local, a separate pointer, a `u32` word) makes cc1 CSE the symbol's address into `s5` (689 to 1444 single against 305). The same
  effect as `func_8005ACA8` and `Title_draw_backdrop` (`docs/hard-m7-lane6gap1.md`, part 1: a `-G0` cut or a maspsx rule). Found
  work: the file-local `MojiDB` typedef sits inside a `NON_MATCHING` block (about line 4836), so any promotion first moves it out.
- **`func_8005BCE4`**: the asm strength-reduces the gradient table into four byte cursors (`D_80097F79`, `D_80097F7A`, `D_80097F7B`
  and `D_80097F7B - 3`) and the slot into a word cursor. Per-column symbol indexes (3225), one table indexed `12 + i * 4 + k` (4315),
  per-column cursors from `D_80097F6C + 12` (4550) or from `D_80097F7B - 3` (4430) are all worse than the typed `Gradient` form (2965).
- **`func_8004E750` / `func_8004ECD0`**: already in the form EA10 now has; register numbering and the second division's stores.
  lane6gap1 reported 340 / 430 by hand for them but did not keep the C; its listed shapes (ternary abs, inverted sign tests) have nothing
  to act on in these two (no abs, no sign tests).
- **`func_80061A2C`**: `docs/hard-ptrorder.md` (the asm advances a packet pointer by 0x28 and keeps a copy for the link; cc1 folds the
  chain into offsets of one base). mainretry4 tried 16 forms; no new idea here, permuter only.

## Permuter

All runs `tools/permute_farm.py FUNC --where nfs --cores 8`, from the FUNCTIONAL C at the time (scores are the permuter's own, the
function alone in its unit). After the orchestrator's farm-quota note (one permuter job at a time, deadline at most 1800 s) the three
jobs still queued were cancelled (`farm cancel --wait`, confirmed stopped); the two already running were left to finish, and one more
job (`func_8004AF28`) ran after them alone.

| job | function | time | start → best | taken |
|---|---|---|---|---|
| `ayzilsz6` | `func_80045FE4` | 40m | 160 → 5 | no (`long long` return, `do {} while (0)` padding) |
| `ayzilenq` | `StgFx_spray` | 40m | none better | |
| `ayzju69a` | `func_8005B5D8` | 40m | 305 → 300 | no (`inline` accessor, alias pointers) |
| `ayzjj6a7` | `func_8005BFC0` | 40m | 1490 → 175 | the index temp, in plain form |
| `az9wj627` | `func_8004E750` | 40m | 2175 → 415 | no (early pointer, carry temp, changed condition) |
| `az9whlpy` | `func_8004ECD0` | 40m | 2340 → 270 | no (early pointer, carry temp) |
| `az9whnbq` | `func_8004AF28` (first form) | | cancelled while queued (superseded by the new form) | |
| `azjqbpt6` | `func_800441CC` | 40m | 1295 → 1130 | no (pointer copy, carry temp) |
| `azo41y2e` | `func_8005BCE4` | 40m | 2820 → 2150 | no (alias pointers, parked constant) |
| `azzhbj9j` | `func_8004FF14` | 31m | 35 → 0 | the two-step denominator (20); the 0 refused (UB read, `if (1)`) |
| `b00cxlry` | `func_8004EA10` | | cancelled while queued (quota note) | tried without permuter |
| `b01fvjk9` | `func_80061A2C` | | cancelled while queued (quota note) | tried without permuter |
| `b0a3i3yg` | `func_8004AF28` | | cancelled while queued (quota note), rerun as `b5np8ce7` | |
| `b5np8ce7` | `func_8004AF28` | 3 s | 75 → 0 | no (`do { } while (0)`, 11-03) |

## Found work

- `func_800501E8` (not in this list; its comment calls it "the shape of `func_8004FF14` without the division", 88 lines): the FF14
  shape (moved coordinate in a local per arm, the normal path first, inline abs) should carry over.
- `StgFx` in `include/ovl/stgrec.h` (lane6's): a field at 0x44 and halfword views of `StgFx_spray`'s cast-store offsets, before that
  function can be a candidate (D14/D16).
- The `MojiDB` typedef in `game_800485E4.c` sits inside a `NON_MATCHING` block; moving it out is the first step for any promotion that
  needs it (`func_8005B5D8`).
- No four-field or computed-pair macro (m7-d16macros1) was needed by any of the thirteen.

