# hard.md continued: m7-families7

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## m7-families7 (lane 3): stages 14 and 26 again, the st09/st13 arguments, the open families

Base `7e0b4ce9` (lane3 `7c862a94`, families6, with master merged; `make check` byte-identical).

### 1. Stages 14 and 26 at 60,000 frames

Both stages reach **60,000 frames** on this tip (forged card saved at pass 8000, then Continue, the `ssweep.sh` copy of families6). There is no new stop to convert: nothing MATCHING and nothing FUNCTIONAL was added for this item.

### 2. The st09 / st13 copies of `func_80116104`

Correction to families6, section 1: the st09 copy (`src/ovl/st09/leapers.c`, `func_80116104`) and the st13 copy (`src/ovl/st13/stage_entry_and_ruins_foes.c`) already take one argument on this tree, and `tools/tablecheck.py` agrees. Nothing to change; byte-identical by construction.

### 3. The 804 B family (st0a `func_8010A02C`, st0c, st10, st11)

The farm permuter ran this time: 6 cores, 40 min (job muso8e6s, big-box, 172,799 iterations, 4,621 errors). The base is the families6 draft rebuilt (800 B against 804 B, 37 differing lines); **best permuter score 850, never 0**, so no honest form was found and the draft stays out of the tree (a non-matching body changes the payload size; ST0A.BIN would not pack). The best result only introduced a temporary (`new_var`) shared by the `s[0x53]` byte, the `pl->fC4.x` read and the countdown store: a scheduling device (an extra local with a changed type), not a form the family could keep. The draft follows m2c with the `s = (u8 *)arg0 + 0x2E8` view of `func_8010A6C0`; it is not kept in the tree.

### 4. The 1328 B family (st0a `func_801099DC`)

One draft (45 min): **about 190 differing lines, 1208 B against 1328 B**, too far for the permuter. What the draft established, for the next attempt:

- an unused `u8[0x38]` local reproduces the 0x68 frame (the target reserves it; flag it as a frame filler with a comment);
- `D_800B51C4` is addressed by symbol (`lui` + offset), not through `playerpos.h`'s array view: an `s16 D_800B51C6[]` extern gives `lui` absolute addressing, the target wants scalars;
- the timers are signed `lb` reads followed by a `move`;
- mode 0 holds a second register copy of `a`;
- the sign-conditional arms duplicate their argument set-up, i.e. two call sites each.

Not committed.

### 5. The 716 B family (st0a `func_8010B0A8`)

The farm permuter ran: 4 cores, 40 min (job muss5dl2, big-box, 115,627 iterations, 3,202 errors). Base: 720 B against 716 B, 41 differing lines (the draft includes `playerpos.h`, declares `D_800B5274` and `func_80030968`); **best score 1045, never 0**. The best result only swaps two statements (`D_800B5278 = ...` after its neighbour), adds a `u8 *new_var` copy of `arg0` and wraps a block in `do { } while (0)`: all scheduling devices, none kept. The earlier families5 result (score 565) needs a duplicated `if (obj) {...} else {...}` tail plus unused temporaries, which the family rules exclude. Not committed.

### 6. Status of the families

The three families above (716, 804, 1328 B: st0a, st0c, st10, st11) stay ASM; every attempt so far ends 30-40 differing lines from the target on the scheduling of the loads and stores of the spawn point, and the permuter only offers device forms. The next step is a human pass on that scheduling rather than more permuter time.
