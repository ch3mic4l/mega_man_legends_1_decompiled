# m7-stagesingle3: single-copy stage FUNCTIONALs in st15-st19 and st1e (r1-r5)

Step 0 on merge `90729aa87` (master `dad0e431a` into lane3): every FUNCTIONAL single-copy function of st15, st16, st17, st18,
st19 and st1e (no copy in another overlay; the protected 248 B family and the st14 pair are out of scope) was compiled with
`tools/diff.py --nonmatching --unit stNN/text` after `make check`. A function is excluded only when its earlier record leaves no
new device-free angle. Distances are differing asm lines, not permuter scores. "Permuter" means a permuter search of some form
is on record.

| overlay | function | bytes | lines off | earlier rounds | permuter | in / excluded |
|---|---|---|---|---|---|---|
| st19 | `func_80110630` | 148 | 1 | [sweep86](hard-m7-sweep86.md), [smallasm1](hard-m7-smallasm1.md), [stageasm4](hard-m7-stageasm4.md), [stageasm22](hard-m7-stageasm22.md), [stageasm39](hard-m7-stageasm39.md), [stageasm41](hard-m7-stageasm41.md), [stageasm47](hard-m7-stageasm47.md) | y | excluded: every closer form is a device or UB; searched; r4 (2026-11-01 rulings): still 1 line (the jalr delay slot: target `move a0,s0`, C keeps a0 live and leaves `nop`); nested ifs, an early return, a callback local and a cast-record local all stay at 1 line (score 200), a hit flag gives 14; stays excluded; r5: farm permuter job yur2wcel on the committed form: device-free farm job yur2wcel on the committed form (6 cores, 30 min, 313,192 iterations): best 5, but only with an uninitialised or identically branched temp (devices); not applied |
| st19 | `func_80113930` | 180 | 1 | [stageasm37](hard-m7-stageasm37.md) | n | excluded: the 1-line body holds a single-use +0x4E0 pointer across calls (D7); device-free form 10 lines / 168 B |
| st15 | `func_80101DF8` | 136 | 2 | [devsweep1](hard-m7-devsweep1.md), [stageasm26](hard-m7-stageasm26.md), [stageasm46](hard-m7-stageasm46.md), [stageasm51](hard-m7-stageasm51.md) | y | excluded: last 2 lines need a parked 0x4210 (D4); this round retried do-while, cursor pointer (8 lines) and halfword index (2 lines) |
| st18 | `func_80100AE8` | 140 | 2 | [sw29](hard-m7-sw29.md), [sweep86](hard-m7-sweep86.md), [sweep92](hard-m7-sweep92.md), [stageasm20](hard-m7-stageasm20.md), [stageasm29](hard-m7-stageasm29.md), [stageasm46](hard-m7-stageasm46.md), [stageasm51](hard-m7-stageasm51.md) | y | excluded: sweep92 score 0 only with `new_var = 0x4210` (D4) |
| st17 | `func_8010A7E4` | 160 | 2 | [sweep87](hard-m7-sweep87.md), [stageasm9](hard-m7-stageasm9.md), [stageasm38](hard-m7-stageasm38.md), [stageasm47](hard-m7-stageasm47.md) | y | r1: no MATCH; the parked 0xFFFFFF mask (D4) is still the only closing form, every device-free variant 2-40 lines; r2: farm run skipped, the same form's farm search is on record ([stageasm38](hard-m7-stageasm38.md): score 0 only with the parked mask); r5 (30 min): the RTL puts the loop init before the hoisted invariant; for/while, index and cursor forms all 2 lines or more; farm job yus1pou2 on the committed form: score 0 only with the parked mask (D4), not applied. singlerule1 r1: **MATCHING**, 2 (60) to MATCH, 160 B: the named mask is initialized once before the loop, as the original a0 register is; const is 2 lines, so the permitted non-const form has that comparison commented. |
| st17 | `func_8010B7A4` | 452 | 5 | [stageasm38](hard-m7-stageasm38.md), [stageasm47](hard-m7-stageasm47.md) | y | r1: no MATCH; the typed form without cancelling ops is 2 lines (giv-init order swapped); local permuter best 20; r2: farm permuter on the typed 2-line form (real callee prototypes, no cancelling ops), 30 min on chris-box, 197,757 iterations: best 20, the starting form itself; r5: honest typed loop committed (eb0356c16) in place of the D2 form, 2 lines (j and fx-cursor inits swapped); 11 hand variants none closer; farm job yut0iojt void (it ran on the D2 form), yv8cu2v2 on the honest form: farm job yv8cu2v2 on the honest form (6 cores, 30 min, 199,627 iterations): best 20, the starting score. singlerule1 r1: fresh 2 (20), 452 B; index-first and while variants stay 2, second-index-first is 5 (285). Initialization swap remains; no source change or repeated farm search. |
| st17 | `func_80113894` | 476 | 5 | [devsweep2](hard-m7-devsweep2.md), [stageasm38](hard-m7-stageasm38.md), [stageasm47](hard-m7-stageasm47.md) | y | r1: **MATCHED** (98baddf20, typed `{x, z}` offset table) |
| st17 | `func_80113234` | 344 | 7 | [farmhits24](hard-m7-farmhits24.md), [stageasm38](hard-m7-stageasm38.md) | y | r1: **MATCHED** (032246360, s16 offsets like the StgPos coordinates) |
| st19 | `func_80111458` | 268 | 10 | [sw29](hard-m7-sw29.md), [smallasm1](hard-m7-smallasm1.md), [stageasm4](hard-m7-stageasm4.md), [stageasm39](hard-m7-stageasm39.md), [stageasm41](hard-m7-stageasm41.md), [stageasm47](hard-m7-stageasm47.md) | n | excluded: 10 rests on a raw-offset word view (device); signed/unsigned and real-field forms stay at 10 |
| st17 | `func_8010B68C` | 280 | 10 | [stageasm38](hard-m7-stageasm38.md), [stageasm47](hard-m7-stageasm47.md) | y | excluded: dead end, the 6th callee argument is unset in the asm (UB); permuter j401 best 225 |
| st19 | `func_80113460` | 132 | 12 | [devsweep2](hard-m7-devsweep2.md), [farmhits25](hard-m7-farmhits25.md), [stageasm35](hard-m7-stageasm35.md), [stageasm39](hard-m7-stageasm39.md), [stageasm41](hard-m7-stageasm41.md), [stageasm47](hard-m7-stageasm47.md) | y | excluded: needs a single-use pointer held across a call (D7) |
| st19 | `func_80106238` | 616 | 14 → 12 | [farmhits16](hard-m7-farmhits16.md), [farmhits17](hard-m7-farmhits17.md), [stageasm27](hard-m7-stageasm27.md), [stageasm39](hard-m7-stageasm39.md), [stageasm41](hard-m7-stageasm41.md), [stageasm47](hard-m7-stageasm47.md), [stageasm48](hard-m7-stageasm48.md), [stageasm50](hard-m7-stageasm50.md) | y (older form) | r1: no MATCH; 14 lines; `s16 choice` gives 4 but nothing in the logic makes the value 16-bit (not committed); r3: closer body committed (6a0528839), 14 → 12 lines: the first lookup in its own `u8 first`; type matrix first/choice: u8/u8 12, u8/u16 11, u8/s16 **MATCH**, s16/u8 13, s32 or u32 `first` 35 lines / 612 B, s32 or u32 `choice` 45 / 608 B; the s16 MATCH is not committed (nothing in the logic makes the choice 16-bit): ruling asked; r4: orchestrator ruling 2026-11-01: `s16 choice` is a device (`lbu` + `andi 0xFF` show an 8-bit value), so the function stays FUNCTIONAL at 12 lines |
| st19 | `func_801046A0` | 692 | 16 → 0 | [devsweep1](hard-m7-devsweep1.md), [stageasm39](hard-m7-stageasm39.md), [stageasm41](hard-m7-stageasm41.md), [stageasm47](hard-m7-stageasm47.md) | n | r1: typed f34F read committed (942ed5ef0, devicelint D8 gone), still 16 lines; the body keeps two store orders (pos x, z, y; f46 after f48), the natural orders cost 8 and 10 lines; r3: **MATCHED** (8120ce7a1, store-order ruling 2026-11-01; [sym] 4d02e48b7) |
| st16 | `func_80100A7C` | 168 | 17 | [sw29](hard-m7-sw29.md), [sweep86](hard-m7-sweep86.md), [sweep92](hard-m7-sweep92.md), [stageasm20](hard-m7-stageasm20.md), [stageasm29](hard-m7-stageasm29.md), [stageasm46](hard-m7-stageasm46.md), [stageasm51](hard-m7-stageasm51.md) | y | excluded: closer forms need D4 plus an early player-address pointer |
| st17 | `func_801136C4` | 344 | 19 | [stageasm38](hard-m7-stageasm38.md), [stageasm47](hard-m7-stageasm47.md) | n | r1: **MATCHED** with its twin (032246360) |
| st15 | `func_801003A0` | 256 | 20 | [devsweep2](hard-m7-devsweep2.md), [stageasm26](hard-m7-stageasm26.md), [stageasm46](hard-m7-stageasm46.md) | n | excluded: the `~2` literal form (17) is D4 |
| st17 | `func_8010A884` | 328 | 20 → 0 | [farmhits24](hard-m7-farmhits24.md), [smallasm2](hard-m7-smallasm2.md), [stageasm11](hard-m7-stageasm11.md), [stageasm40](hard-m7-stageasm40.md), [stageasm47](hard-m7-stageasm47.md) | n (current form) | r1: no MATCH; 20 lines (prologue order, `off >> 2` vs `i << 2`, increment order); best 18 with entry += 8 before slot += 8; natural typed indexing 47 lines / 308 vs 328 B; r3: closer body committed (7f55e490f), 20 → 17 lines: plain `D_8011BCF8[i]` in both calls, `off` stepped in the for header beside `i`, bases used directly; left: `off` and the entry pointer trade s2/s3 (plus the prologue order that follows). Tried: the r2 pointer form with `[i]` 47-48 lines / 336 B; `off += 8` in the body 25; header orders `off, i` 24-25; `&D_80122AC8[off]` 17; slot pointer in the header 33 / 320 B; `off`-indexed call arguments 38 / 316 B; `s32` `i` or `off` 25; r4: **MATCHED** (622a6bcb1, [sym] 45a97b312): the clear address written `D_80122AC8 + (i << 3)` gets its own giv, which gives the target's s2/s3; `off`, `i * 8` or `&D_80122AC8[off]` keep the swap |
| st1e | `func_80100D84` | 220 | 23 | [sw29](hard-m7-sw29.md), [sweep86](hard-m7-sweep86.md), [smallasm1](hard-m7-smallasm1.md), [stageasm21](hard-m7-stageasm21.md), [stageasm33](hard-m7-stageasm33.md), [stageasm49](hard-m7-stageasm49.md), [stageasm53](hard-m7-stageasm53.md) | n | excluded: needs frame pad (D5) |
| st19 | `func_80111B1C` | 236 | 23 | [dwaudit](../hard-dwaudit.md), [sw29](hard-m7-sw29.md), [smallasm1](hard-m7-smallasm1.md), [stageasm4](hard-m7-stageasm4.md), [stageasm22](hard-m7-stageasm22.md), [stageasm39](hard-m7-stageasm39.md), [stageasm41](hard-m7-stageasm41.md), [stageasm47](hard-m7-stageasm47.md) | y | excluded: closer form is a do-while(0) device |
| st17 | `func_80111AB8` | 668 | 27 | [farmhits17](hard-m7-farmhits17.md), [stageasm14](hard-m7-stageasm14.md), [stageasm43](hard-m7-stageasm43.md), [stageasm47](hard-m7-stageasm47.md), [stageasm48](hard-m7-stageasm48.md), [stageasm50](hard-m7-stageasm50.md) | y | r1: no MATCH; register split (case 0/1 in a0, case 2 in a1); diff score by type of `r`: u32 190, u16 100, s16 720, s32 1710, u8 2330 (u16 not committed: nothing makes `r` 16-bit); local permuter (15 min) base 30, best 15 only by storing a field then rereading it (device); r4 (20 min): what is left is the rand value in a0 with a copy in a1 for case 2; a plain `u32` copy 27, a `(u16)r` cast 30, `s32 r` 42 / 672 B; a `u16` copy for case 2 gives 25 lines at the exact size, but nothing makes it 16-bit (device), not committed; r5: the `u16` copy is a width device under ruling (a) (a second variable, not the value's own); stays 27 |
| st17 | `func_80118578` | 212 | 28 → 18 | [farmhits3](hard-m7-farmhits3.md), [sw29](hard-m7-sw29.md), [stageasm9](hard-m7-stageasm9.md), [stageasm40](hard-m7-stageasm40.md), [stageasm47](hard-m7-stageasm47.md) | n | r1: no MATCH; split pointer/flags form 18 lines; permuter score 0 only with an unused assignment-chain local plus a one-off u8 temp (D5); the chain alone gives 4 lines; `obj[0] &= ~2` is 8 (andi where the target keeps -3 in a register); r3: closer body committed (a963376a0), 28 → 18 lines: one flag-byte pointer walks the three clears (`flags = *flag; *flag = flags & ~2`); left: a v1/a1 swap. Tried: u32/u16 flags 8 lines but `andi 0xfd`, stored later 12-14 at 208 B; typed `pl->f00` 23; three pointers 23; three flags locals 10 at 208 B; raw `p = D_800B51B0` 18; plain `&= ~2` 14 at 208 B; s16 flags 18; `-3` literal 18; all 48 declaration orders 23; r4: farm permuter job yo3s1i8x (8 cores, 262 s, 15,568 iterations) score 0 only with an empty `do {} while (0)` and an uninitialised local (device + UB), not applied; cause of the swap: `flag` dies three times, so it falls to global-alloc after the -3 constant has taken v1; hand work (30 min) found no device-free form; r5: device-free farm job yutz9htm (6 cores, 418 s, 39,540 iterations) score 0 only with a bool temp reused as a byte temp plus a dead store (devices), not applied; device-free subsets: dead store only 21 lines (220 B), bool var 18, both with the reuse 18 (score 95), all three 21. singlerule1 r1: fresh 18 (105), 212 B; fully consumed bool/byte reuse stays 18 (105), or 18 (95) at the third byte; state-byte reuse 21 (150). No line gain, existing readable cursor retained; no dead store, width device or repeat search. |
| st19 | `func_8010601C` | 540 | 28 → 25 | [stageasm4](hard-m7-stageasm4.md), [sweep96](hard-m7-sweep96.md), [sweep100](hard-m7-sweep100.md), [smallasm2](hard-m7-smallasm2.md), [stageasm39](hard-m7-stageasm39.md), [stageasm41](hard-m7-stageasm41.md), [stageasm47](hard-m7-stageasm47.md), [stageasm48](hard-m7-stageasm48.md), [stageasm50](hard-m7-stageasm50.md) | n | included: sweep96 plain form is exact size (36 lines, lower score); r2: closer body committed (fe8247a5a), 25 lines at the exact size (default `k = 4` with the 7 on a set side byte, `sub` declared before `pl`); only `pl` and `sub` swap s3/s4; r4: farm permuter job yo2fg4b2 (8 cores, 73 s, 2,947 iterations) score 0 only by duplicating the if/else body on `arg0->f180` (device), not applied; cause: `sub` (11 refs over 99 insns) outranks `pl` (9 over 136) in global-alloc; computing `sub` late fixes the swap but gives 21 lines at 473 score and the wrong size, so it is not committed; r5: device-free farm job yuuy2fx3 (6 cores, 1 h): device-free farm job yuuy2fx3 (6 cores, 1 h, 124,719 iterations): permuter base 120, best 40, but every output under 120 reaches it by writing some uses of `sub` as the recomputed address `(u8 *)arg0 + 0x2E8` and keeping the local for the rest (device); naming the bytes through `arg0->f364..f366` instead scores the same 25 lines or worse; not applied. **singlerule1 r1: MATCHING**: complete duplicated arms on `arg0->f180` under the 2026-11-02 ruling; real position/fixed arrays at +0x14/+0x1C for the mover; 540 B, full linked diff MATCH. |
| st19 | `func_80114E60` | 356 | 29 | [sw29](hard-m7-sw29.md), [smallasm2](hard-m7-smallasm2.md), [stageasm4](hard-m7-stageasm4.md), [stageasm39](hard-m7-stageasm39.md), [stageasm41](hard-m7-stageasm41.md), [stageasm47](hard-m7-stageasm47.md) | n | excluded: D7; r4: still D7 (sub-record address held in `s1` across `func_800322A8`, no field use); the 2026-11-01 rulings do not cover it; r5: **MATCHED** (3700c6787, [sym] 02701e8a1) under ruling (b): the five `func_80114FC4` calls take the typed `St19Ent *` sub-record |
| st19 | `func_8010720C` | 440 | 31 | [farmhits14](hard-m7-farmhits14.md), [sw29](hard-m7-sw29.md), [smallasm2](hard-m7-smallasm2.md), [sweep94](hard-m7-sweep94.md), [stageasm4](hard-m7-stageasm4.md), [stageasm22](hard-m7-stageasm22.md), [stageasm39](hard-m7-stageasm39.md), [stageasm41](hard-m7-stageasm41.md), [stageasm47](hard-m7-stageasm47.md) | y | excluded: closer forms need early addresses held (D7); current 412 vs 440 B; r4: still D7 (single-use early +0x2E8 address in a delay slot); not covered by the 2026-11-01 rulings |
| st17 | `func_80115C24` | 1096 | 32 → 30 | [sweep98](hard-m7-sweep98.md), [stageasm14](hard-m7-stageasm14.md), [stageasm43](hard-m7-stageasm43.md), [stageasm47](hard-m7-stageasm47.md), [stageasm48](hard-m7-stageasm48.md), [stageasm50](hard-m7-stageasm50.md) | y | included: eligible; permuter best 1070; r2: closer body committed (433ab20b0), 30 lines, score 905 → 845, size 1092 vs 1096 (`f03` stored before `pos.x`); left: the constant 1 for `fAC = 1` reused from the opening (the target loads a fresh `li v0,1` in the clamp branch's delay slot), and `lb` against the target's `lbu` for the s8 third argument of `func_8005D844` (a u8 prototype would gain a line but contradicts the real one); 12 other store, condition and cam orders all farther; r5: empty-paren `func_8005D844()` prototype 29 lines (score 645) but the callee reads the argument, so not used (question in the report); direct-global clamp 46, inverted `f03` test 53; store-order tries (the `f03` copy moved up, `f04` first, `fAC` before the clamp) score 865-1505, all worse than 845; device-free farm job yvb75si7 (6 cores, 1 h): 289,902 iterations, permuter base 820, best 595 only by moving the `pod->fB0` clear out of its branch (changes behaviour), 680 with unused temps (D5); not applied |
| st16 | `func_801006A8` | 712 | 59 → 0 | [sw29](hard-m7-sw29.md), [farmhits17](hard-m7-farmhits17.md), [stageasm20](hard-m7-stageasm20.md), [stageasm29](hard-m7-stageasm29.md), [stageasm46](hard-m7-stageasm46.md), [stageasm51](hard-m7-stageasm51.md) | y | excluded: early-address and store-order devices; r4: **MATCHED** (a8318dded, [sym] a9bf7ef5e) under the 2026-11-01 store-order ruling, with one `u8 *scene` local for the scene record |
| st1e | `func_80102FD8` | 512 | 62 | [sweep96](hard-m7-sweep96.md), [stageasm21](hard-m7-stageasm21.md), [stageasm33](hard-m7-stageasm33.md), [stageasm49](hard-m7-stageasm49.md), [stageasm53](hard-m7-stageasm53.md) | n | excluded: dead end, `[row - 1]` read (UB) |
| st17 | `func_80114060` | 496 | 67 | [stageasm38](hard-m7-stageasm38.md), [stageasm47](hard-m7-stageasm47.md) | n | excluded: dead end, needs a parked zero and an uninitialized read |
| st19 | `func_8010FCD4` | 436 | 72 | [farmhits14](hard-m7-farmhits14.md), [smallasm2](hard-m7-smallasm2.md), [sweep94](hard-m7-sweep94.md), [stageasm4](hard-m7-stageasm4.md), [stageasm22](hard-m7-stageasm22.md), [stageasm39](hard-m7-stageasm39.md), [stageasm41](hard-m7-stageasm41.md), [stageasm47](hard-m7-stageasm47.md) | y | excluded: parked constants plus an uninitialized output |
| st19 | `func_80104124` | 912 | 140 | [ovlbig1](hard-m7-ovlbig1.md), [ptrorder](../hard-ptrorder.md), [stageasm27](hard-m7-stageasm27.md), [stageasm39](hard-m7-stageasm39.md), [stageasm41](hard-m7-stageasm41.md), [stageasm47](hard-m7-stageasm47.md), [stageasm48](hard-m7-stageasm48.md), [stageasm50](hard-m7-stageasm50.md) | y | excluded: stageasm50 left no device-free idea; r4: 140 lines, no 2026-11-01 ruling applies; stays excluded |

## Results

- **MATCHED:** st17 `func_80113234` and its twin `func_801136C4` (032246360, [sym] c9d31d216); st17 `func_80113894`
  (98baddf20, [sym] 64b8c0f67).
- **MATCHED in r3:** st19 `func_801046A0` (8120ce7a1, [sym] 4d02e48b7), once the 2026-11-01 ruling allowed any order
  of independent stores.
- **No MATCH** (figures in the table, after r3): `func_8010A7E4` (2), `func_8010B7A4` (2), `func_80106238` (12),
  `func_8010A884` (17), `func_80118578` (18), `func_80111AB8` (27).
- **Not reached:** none (r2 took both).
- **Question (answered 2026-11-01):** any order of independent stores is allowed, which matched `func_801046A0`.

## r2 results

r2 (task m7-stagesingle3-r2) spent up to 45 min each on the two functions r1 did not reach, and ran farm permuter searches.
There is no new census: the figures are in the rows above.

- **st19 `func_8010601C`:** no MATCH. Closer body committed (fe8247a5a): 28 lines at 544 B → 25 lines at the exact size
  (540 B). What is left is a register swap: `pl` and `sub` trade s3 and s4.
- **st17 `func_80115C24`:** no MATCH. Closer body committed (433ab20b0): 32 → 30 lines, score 905 → 845, still 1092 B
  against 1096. Two causes remain:
  - The constant 1 from the opening is reused for `fAC = 1`. The target loads a fresh `li v0,1` in the clamp branch's delay
    slot, so it carries no constant into the else path (likely CSE's follow-jumps path); its source form is not found yet.
  - `lb` against the target's `lbu` for `func_8005D844`'s s8 third argument. A u8 prototype gains a line, but it
    contradicts the real prototype, so it is not used.
- **st17 `func_8010B7A4`:** farm permuter search of the typed form: best 20, which is no gain on the starting form.
- **st17 `func_8010A7E4`:** farm run skipped. A farm search of the same form is on record in stageasm38 (score 0 only with
  the parked mask, a D4 device).

## r3 results

r3 (task m7-stagesingle3-r3) worked down the brief's order: the st19 pair, then st17 `func_80118578` and `func_8010A884`.
There is no new census: the figures are in the rows above.

- **st19 `func_801046A0`:** MATCHED (8120ce7a1, [sym] 4d02e48b7). The 2026-11-01 store-order ruling allows the pos
  x, z, y order, and the body needs nothing else.
- **st19 `func_80106238`:** no MATCH. Closer body committed (6a0528839): 14 → 12 lines. A `u8 first` + `s16 choice` pair
  matches in full, but nothing in the logic makes the choice 16-bit, so it is not committed (ruling asked in the report).
- **st17 `func_80118578`:** no MATCH. Closer body committed (a963376a0): 28 → 18 lines, one flag-byte pointer for the three
  clears. What is left is a v1/a1 swap. The 8-line u32/u16 form emits `andi 0xfd`, a different instruction.
- **st17 `func_8010A884`:** no MATCH. Closer body committed (7f55e490f): 20 → 17 lines, plain table index, `off` stepped in
  the for header. What is left is `off` and the entry pointer trading s2/s3.
- **Not reached:** `func_8010601C` (25), `func_80111AB8` (27), `func_80115C24` (30), `func_8010A7E4` (2, D4 mask),
  `func_8010B7A4` (2).

## r4 results

r4 (task m7-stagesingle3-r4) re-checked the excluded rows against the 2026-11-01 rulings (any order of independent stores, an
array-walking pointer cursor, empty-paren calls, a scaled table, `PS1_SLLV`), then took the three register-swap functions and
the st17 pair. There is no new census: the figures are in the rows above.

- **st17 `func_8010A884`:** MATCHED (622a6bcb1, [sym] 45a97b312). The clear address `D_80122AC8 + (i << 3)` gets its own
  giv, which gives the target's s2/s3; the farm permuter job yo2f5omp became moot.
- **st16 `func_801006A8`:** MATCHED (a8318dded, [sym] a9bf7ef5e) under the store-order ruling, with a `u8 *scene` local.
- **st19 `func_8010601C`:** no MATCH, 25 lines. The farm permuter (yo2fg4b2) reaches 0 only with a duplicated if/else body (a
  device). `sub` outranks `pl` in global-alloc; computing `sub` late fixes the swap but is worse overall (21 lines, wrong size).
- **st17 `func_80118578`:** no MATCH, 18 lines. The farm permuter (yo3s1i8x) reaches 0 only with `do {} while (0)` and an
  uninitialised local. `flag` dies three times, so it goes to global-alloc after the -3 constant has taken v1.
- **st19 `func_80106238`:** stays FUNCTIONAL at 12 lines (orchestrator ruling 2026-11-01: `s16 choice` is a device).
- **st17 `func_80111AB8`:** no MATCH, 27 lines; a `u16` copy of the rand value gives 25 at the exact size, but it is a width
  device (not committed).
- **Not reached:** st17 `func_80115C24` (30).

Step 1, the excluded rows (the 2026-11-01 rulings do not reach the cause):

- st19 `func_80110630` (1): the jalr delay-slot `move a0,s0`; five new forms tried, none closer.
- st19 `func_80114E60` (29): D7, sub-record address held across a call.
- st19 `func_8010720C` (31): D7, single-use early address.
- st19 `func_80104124` (140): no new angle.
- st19 `func_80113930`: D7.
- st19 `func_80113460`: D7.
- st19 `func_80111458`: raw-offset record view (fake view).
- st19 `func_80111B1C`: `do {} while (0)`; the store order alone does not close it.
- st19 `func_8010FCD4`: parked constants (D4) and an uninitialised output (UB).
- st17 `func_8010B68C`: UB.
- st17 `func_80114060`: parked zero (D4) and an uninitialised read (UB).
- st16 `func_80100A7C`: D4 and an early pointer.
- st15 `func_80101DF8`: D4.
- st15 `func_801003A0`: D4.
- st18 `func_80100AE8`: D4.
- st1e `func_80100D84`: D5 frame pad.
- st1e `func_80102FD8`: `[row - 1]` indexing (UB).

## r5 results

r5 (task m7-stagesingle3-r5) applied the 2026-11-01 rulings (a) (a `u16` only when the value itself lives in it) and (b) (a
typed sub-record pointer the callees really take), then gave the 1- and 2-line rows 30 min each plus a farm permuter run on the
committed form, and the two register-swap rows a longer device-free farm run. There is no new census: the figures are in the
rows above.

- **st19 `func_80114E60`:** MATCHED (3700c6787, [sym] 02701e8a1) under ruling (b): the +0x4E0 sub-record is a typed
  `St19Ent *`, and `func_80114FC4` writes every field of it.
- **st17 `func_80111AB8`:** no MATCH, 27 lines. The 25-line form needs a second `u16` copy of the rand value, which ruling (a)
  calls a device.
- **st17 `func_8010B7A4`:** the D2 form (a cancelling increment/decrement pair) is replaced by an honest typed loop (eb0356c16),
  still 2 lines: the inits of `j` and of the fx cursor are swapped. The farm search on it (yv8cu2v2, 30 min) found nothing below the starting score 20.
- **st17 `func_8010A7E4`:** no MATCH, 2 lines. The farm search (yus1pou2) again reaches 0 only with the parked mask (D4).
- **st19 `func_80110630`:** no MATCH, 1 line (the jalr delay slot). The farm search (yur2wcel, 30 min) reaches score 5 only with an uninitialised or identically branched temp (devices).
- **st17 `func_80118578`:** no MATCH, 18 lines. The device-free farm run (yutz9htm) reaches 0 only with a bool temp that is
  reused as a byte temp and a dead store; every device-free subset of that result is 18 lines or more.
- **st19 `func_8010601C`:** farm job yuuy2fx3 (1 h, 124,719 iterations) took the permuter score from 120 to 40, always by mixing the `sub` local with the recomputed address at a few of its uses: a device, not applied. Writing the byte fields through the record (`arg0->f364..f366`, as the opening does) in all or part of the body gives 25 lines (score 153-163) or 18 lines at 548 B; the body stays as committed.
- **st17 `func_80115C24`:** no MATCH, 30 lines (score 845). An empty-paren `func_8005D844` prototype would give `lbu` (29
  lines, score 645), but the callee reads its third argument, so the empty-paren ruling does not cover it (question in the
  report). The differences sit in the opening (`f03` copied late) and the `else` path, where the target loads a fresh 1 for
  `fAC` and our build reuses the opening's 1; store-order tries were all worse. Farm job yvb75si7 (1 h, 289,902 iterations, permuter base 820) reached 595 only by moving the `pod->fB0 = 0` store out of its branch into the early pool block, which changes when it runs (not equivalent), and 680 only with unused temps (D5); nothing applied.
- **st19 `func_80106238`:** stays FUNCTIONAL (the `s16 choice` ruling).

## r6 results

r6 (task m7-stagesingle3-r6) gave each ranked row up to 30 min by hand, looking for the 2026-11-02 rulings (read+pass typed
pointer, unobservable field reorder) where they open a new angle. No MATCH, and no source change survives: the net source diff of
the round is empty. Figures in the census below are on a fresh ELF (`tools/diff.py --nonmatching` right after `ninja`).
Hand-variant figures are "try mode": the source is newer than the ELF, `diff.py` compares symbols by name and counts fewer
lines, so they are given beside a try-mode baseline and are not comparable with the census column.

**Measurement trap.** Two r6 commits (64d5c861e st17 `func_80111AB8` explicit `default: break;`, "27 -> 20"; 5496e0fab st19
`func_80106238` inverted if/else) compared a try-mode figure with a fresh-ELF baseline. On a fresh ELF both bodies give the same
figures as before (27 lines / 230; 12 / 450), so both are reverted (c799cd840, 4d26c536f).

| overlay | function | fresh lines (score) | r6 |
|---|---|---|---|
| st19 | `func_80110630` | 1 (200) | read+pass typed `StgHdlRec *` (11-02): still 1 line, score 200; no other 11-02 angle |
| st17 | `func_8010A7E4` | 2 (60) | not worked: no 11-02 ruling touches the parked 0xFFFFFF mask (D4), the only closing form on record |
| st17 | `func_8010B7A4` | 2 (20) | 11-02 angles, try mode (baseline 2): typed `StgFx *` destination 9, destination before `pos.y` (field reorder) 17, `j`/`i` init order 5, typed `StgPos *` source 8; stays |
| st19 | `func_80106238` | 12 (450) | non-s16 forms only. Left: the target zero-extends at `choice = first` (`andi a0,v1,0xff` in the `bne` delay slot) and not at the `choice == 0xFF` test (ours `move` then `andi`). Try mode (baseline 6 / 420): `s32` or `u32` `choice` 41 / 608 B, also with a `(u8)` store; `s32` or `u32` `first` 31 / 612 B; no `first`, the lookup straight into `choice` 9; `choice = first` before the `if` 9; inverted if/else 6; table read twice, no `first`, 6; `(u8)choice` in the test 6 (a no-op cast anyway) |
| st17 | `func_80118578` | 18 (105) | try mode (baseline 16 / 95): `s16` flags 16 / 85 (width device), a named `~2` mask local 16 / 85 (not held in its own register before a loop: outside the 11-01 named-const limits); `u32`/`u16` flags 6 lines but 810 with `andi` and a size change; separate flag pointers 21-22; two-step `&=` 16 / 145; left: the v1/a1 swap |
| st19 | `func_8010601C` | 25 (148) | try mode (baseline 25 / 138): all five byte stores through `arg0` 10, but that is the r5 mixed-path device (local and recomputed address for the same bytes), not applied; other orders and forms 25-61; left: `pl`/`sub` s3/s4 swap | |
| st17 | `func_80111AB8` | 27 (230) | try mode (baseline 20 / 195): `default:` at the start, after case 2 or in the inner switch 20 / 190-195 (no codegen change, see above); `rand` before the `f6` clear 22 / 400, before all clears 23 / 355; `s32 r` 34 / 1710, 672 B; left: the rand value in a0 with an a1 copy for case 2 |
| st17 | `func_80115C24` | 29 (645) | 14 store-order, condition and clamp variants, all equal or worse in try mode (baseline 27 / 635); no farm run (this body was searched by yvb75si7 in r5) |
