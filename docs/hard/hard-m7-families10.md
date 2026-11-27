# hard.md continued: m7-families10

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## m7-families10 (lane 3): the PC abort in the walks, then the open families

Range base: the merge of `master` into `lane3` (`c0dc361d`; `make check` byte-identical).

### 1. The `ps1_to_host: address 0x001d8190 is not in PS1 RAM` abort (`a63f1189`)

The random walks s24x22, s28x18 and s30x18 (`tools/pc/swalk.sh`) aborted in `main:func_8001AEF0`. The function reads a record address from the
reverb slot (`s->reverb`) and follows it. The word can hold a masked primitive link: a primitive written through an ordering-table slot past the
table leaves such links in the slot (the abort address was `0x001d8190`). The PS1 reads such an address through KUSEG (`0x00000000`-`0x001FFFFF`), which aliases RAM;
`ps1_to_host` accepts only KSEG0, KSEG1 and the scratchpad, so `PS1_P` aborted.

Fix: `PS1_KUSEG_P(u8, s->reverb)` (`include/memmap.h`), the PC-only reading of a KUSEG alias. The PS1 side does not change. The functest
`func_8001AEF0` got 40 frames whose record address is masked, KSEG0 and KSEG1; it aborts before the fix and passes after it. The three walks
now reach 60,000 frames.

### 2. Converted MATCHING

| Family | Source | Copies | Commit |
|---|---|---|---|
| 388 B | `st09:func_80114D5C` | `st00:func_80110BA0` | `b8fd6e01`, `fc4b307d` (extentlint cast) |
| 408 B | `st05:func_8012A5E0` | `st06:func_8011AA10`, `st08:func_8010FB38` | `cfc8630c` |
| 548 B | `st05:func_8011986C` | `st0b:func_8010D6AC` | `78d6e707` |

What decided each form:

- **388 B**: the three-state step that drops a spawn record. The 0xBC block is a typed view (`StgTail114D5C`), the parent's word is read right after
  `f54 = 0` (before the stores), the countdown is an `s32` local, and `f20 = (u32)(s32)pos.y << 16`.
- **408 B**: a four-halfword side test returning `s16`. The callers test the result with `<< 16`, which shows the result type; with the `s16`
  result and `s16` locals the constants CSE the way the target does. `s32` locals: 43 differing lines, 408 -> 384 B (comment at each local).
- **548 B**: two spawns either side of the record. The offset vector is a `StgPos32` copied as a struct (`lw` x4, `sw` x4), and the new object's
  fields are stored in the order the asm stores them (`f44`, `f46`, `f48`, then `n = 1`, `f4A`, `f50`, `f4E`, `f4C`); the order was found by trying
  the 7 plausible permutations of the statements of the block, one of which matches. The st0b copy takes a `StgRec *` second parameter (its caller
  passes one).

### 3. Not matched

Each draft below was built with `tools/diff.py` and sent to the farm permuter (`tools/permute_farm.py`, 15-20 min, 120,000-170,000 iterations). No
source that matched was found; the best permuter sources reach their scores only with scheduling devices (a throwaway temporary), which the
MATCHING rulings exclude, and they still do not match. Nothing from these attempts is committed.

- **568 B x3 (`st05:func_8012A3A8`, copies `st06`, `st08`)**: the neighbour test of a cell: a four-halfword box from the two records' positions
  (`StgBox`, the type of the MATCHING `func_8012A5E0`), the direction `dir = padD8[1]` as `s16`, the cell byte read through the table at `fCC + fDA * 8`,
  and seven `&&` of `func_8012A5E0` tests plus a last one with the size 6. Draft: 20 differing lines, 556 vs 568 B (score 775). The target computes
  `fCC + 0xCC` into `t0` before the first load and keeps `dir` as a copy (`move v1,s1`); every form of the 0xCC pointer (initialised at the
  declaration, assigned just before use, spelled out at the use) gives 556 B. Farm permuter (20 min, 142,741 iterations): best score 210; the source
  needs `new_var = x + 0x40` (a temporary for a constant sum), and even with it the function has 12 differing lines, 560 vs 568 B. Left as ASM.
- **556 B x6 (`st03:Stg_walker_slide_on_player_heading`, with `st08:func_80108F00`, `st10:func_8010925C`, `st12`, `st13`, `st1b`)**: a state-0/1 step that restores the saved position (`pos = pos2; fix = fix2`, the typed
  copies that st00's `func_801053B8` uses), damps the speed by the halfword at 0x364 and calls `func_8010F7EC`. Draft: 25 differing lines,
  564 vs 556 B (score 934), with the abs temporaries as `s32`. The target's frame is 0x30 against 0x28 and the speed lives in `a2` with a copy in `a1`.
  Farm permuter (20 min, 121,764 iterations): best score 255; the best source copies `arg0` into two throwaway `StgRec *` temporaries. Left as ASM.
- **536 B x2 (`st1a:func_80120208`)**: a countdown step (copy the position, step the state by 2 mod 8, two table bytes, the effect object every other
  step). Draft: 23 differing lines (score 835), equal size 536 B once the state temporary is an `s32` and the signed counter an `s8` local. What remains is
  the order of the `lhu 0x9A` / table loads. Farm permuter (20 min, 128,110 iterations): best score 190; its source widens one table byte into an
  `unsigned long long` temporary (a device). Left as ASM.
- **520 B x2 (`st0b:func_80115068`, `st0e:func_8010D9F8`)**: a ring of sparks from two tables with a shared row prefix (rows of 0x14 B or 0x10 B, selected
  by `arg0`); the three row types are typed views. Draft: 61 differing lines, 520 B equal size (score 1220). The target hoists only `arg1 * 0x14` out
  of the loop and forms the table address in the arm; cc1 hoists the whole address in every form tried (typed array, `s32` extern, one `u8 *` row
  pointer, two typed pointers). Farm permuter (20 min, 168,125 iterations): best score 160, with `(row = a)->f8` as an embedded assignment. Left as ASM.
- **424 B x8 (`st03:func_8011137C`, the largest family left: eight members)**: the heading turn toward a target with the shorter-arc test
  (`|d| >= 0x800` flips the direction) and a snap to the target when it is passed. The branch structure is writable (the four arms with a shared
  `snap` label), but the target's frame is 0x48 bytes where the code needs 0x28: 0x20 bytes of locals that nothing in the C explains (the same
  excess of 0x10 B shows in `func_8010F248`'s target, 0x30 against the 0x20 the code needs). Draft: 60 differing lines, 436 vs 424 B. A local only to
  shape the frame is a device, so this is FUNCTIONAL material (not needed for the PC build). Left as ASM.
- **436 B x2 (`st1a:func_80122DEC`, with `func_80122FA0`)**: the colour fade between two four-value records. Only a register permutation is left
  (draft score 180); the farm permuter (15 min, 126,143 iterations) found score 40 with the factor `n - i` inline and the local `rest = n - i` left
  unused, which is a dead local (a device), and it still has 8 differing lines. Left as ASM.
- **508 B x3 (`st05:func_80120F50`)**: an `if`-chain of a switch on the direction, with the cell flags read through the table at `fCC + fDA * 8`.
  Draft with the typed view of the head of the record (`StgBlk120F50`): 38 differing lines, 496 vs 508 B (score 975); the first `switch` form is 520 B.
  The reload of `pos.x` / `pos.z` in the target against forwarding in the draft is not explained by a `u16` view or a macro. Farm permuter (20 min, 151,891 iterations): best score 400 (the draft: 975), no match. Left as ASM.
- **200 B x6 (`st09:func_8010C7F4`)**: the colour step again (families2 left it at 30 lines). A typed `StgRgb` view of the bytes at 0x64 and an
  `s32`-style `-0x8000` get 18 lines, 196 vs 200 B (score 1040): the target keeps `-0x8000` in a register (`li a0,-0x8000; or`) where a `u16`
  `|= ~0x7FFF` folds to `ori 0x8000`, and loads byte 0x66 twice before the `f15E` store. A temporary for the incremented byte gives 16 lines.
  Left as ASM.
- **948 B pair (`st05:func_80115430`, `func_801157E4`)**: a state switch whose `case` labels sit inside `if` bodies (`case 0` falls into the arm of
  `case 3`, which falls into `case 4`); m2c gives seven `goto`s. No honest MATCHING form; FUNCTIONAL material. Not attempted again.
- **572 B x3 (`st05:func_8012A16C`)**: the sibling of `func_8012A3A8` (a bit mask of two records' direction bytes, 17 locals, a sign-conditional arm
  duplicated through `goto` blocks). m2c output only; not attempted.
- **The other open families** (188 B to 692 B: `st07:Title_disable_scene_actors`, `st09:func_8010C8BC`, `st0e:func_80100BAC`, `st0a:func_8010B444`, `st09:Stg_actor_init`,
  `st00:func_80108C18`, `st05:func_80121770`, `st00:func_8010D9A8`, `st0a:func_8010AC9C`, `st09:func_8010C4A4`, `st1a:func_80110090`, `st0b:func_80111E90`,
  `st05:func_80121314`, `st0e:func_8010A5D8`, `st05:func_8012114C`, `st0a:func_8010B548`, `st03:Stg_actor_chase_player`...) already have rows in
  `docs/hard.md`, `docs/hard/hard-m7-families2.md`, `docs/hard/hard-m7-families3.md` or `docs/hard/hard-m7-families9.md`; none was retried.
