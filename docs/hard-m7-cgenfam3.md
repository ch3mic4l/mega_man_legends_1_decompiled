# m7-cgenfam3 r1: cgenfam2's levers on the other seven codegen families (lane6)

BASE `e7fbf9daaf93a33ce61a0a1512efd6bf677dc14e`, no master merge. The levers from m7-cgenfam2 (`docs/hard-m7-cgenfam2.md`): **arm
duplication** (user 2026-11-02: the shared code written again in each arm, cross-jumping merges the copies) and **declaration order**
following the asm's load order. Every row is **linked**: the edit put in the `#ifdef NON_MATCHING` arm of the function, `ninja` on the
overlay ELF, `tools/diff.py FUNC --unit U --nonmatching`, the file restored (`git status` clean after each run). Figures are differing
lines / score / bytes (ours:target where the sizes differ). All trials ran on BASE's tree; none was committed. No form came within 10
lines, so no permuter job was started (brief: permuter only for a form within 10 lines) and nothing was carried to a sibling.

## 424 B family (F129), st03 `func_8011137C`: stays FUNCTIONAL

Stock 24 / 1208 / 428:424. The target's four turn arms each reload the route heading once (`lh`) and copy it (`move a1,a0`) for the
snap store, and the frame is 0x48.

| Form | Linked |
|---|---|
| arm duplication: each arm complete (`next`, f56 store, snap/f09/call inside the arm, no `goto`), reload before the f56 store | 45 / 2034 / 392:424 (CSE drops the reload) |
| the same, f56 store before the reload (all `s16`) | 24 / 1208 / 428:424 (the stock code exactly) |
| that with a separate reload local `h`, the 16 `s16`/`s32` mixes of facing / heading / next / h | best 24 / 1208 (all `s16`); `s32 h` 41 / 1477 / 404:424 |
| that with `facing = h;` after each reload and the snap store `= facing` (16 mixes) | **all `s16`: 18 / 1365 / 428:424** (frame 0x48 right; five `lhu` reloads where the target copies); `s32 h`: **28 / 757 / 416:424** (no `lhu`; frame 0x28, an a0/v1 swap in arms 1/2, arm 3's store before its compare) |
| the `facing = h` form with the compares reading `rec->f56` back (cgenfam2's Ta idea; next `s16`, `u16`, `s32`) | the same figures (CSE); `s32` next with `s32` h 43 / 1045 |
| `s16 h` reload with an `s32 snap = h;` join value | 41 / 1477 / 404:424 |
| block-scoped `s16 h` per arm; join `facing`, `s32 snap`, `s16 snap`, `heading` | 18 / 1365; 41 / 1477; 24 / 1208; 24 / 1208 |
| the compares through `facing` instead of `h` (12 mixes over three placements) | the same as the `facing = h` rows (CSE) |

Cause, from cc1's RTL dumps (`-dc -df -dg`): each of the five frame slots is a combine leftover, `(use (reg:SI N))` of the
shift-pair pseudo of an `s16` local loaded from memory whose HI value stays live, and global alloc gives it no hard register. Combine
then keeps the HI load (`lhu`) and adds a sign-extending `lh` for the compare. When the local is set from an `s32` load instead, combine
writes the HI copy as `(subreg:HI ...)` of the `lh` (the target's `move`) and leaves no `use`, so the frame shrinks. The target has both
the five slots and the copies. No honest form gives both, so the frame and the copy look like one cause (cgenfam1 found the same).

## 720 B family, st08 `func_8010A148`: stays FUNCTIONAL

Stock 59 / 2175 / 716:720. Start form: cgenfam1's asm-order seed (`build/us/permute/func_8010A148/nonmatchings/func_8010A148-2/base.c`,
`(u8 *)obj->fCC` written as `PS1_P(u8, obj->fCC)`).

| Form | Linked |
|---|---|
| seed | 100 / 1675 / 712:720 |
| seed with `s16 distance_sum` | **103 / 1545 / 716:720**: the target's `move t3,v1` copy appears (the sum in t3 for the first arm's compare, in v1 for the second); after the prologue only register renames are left (obj in a0, the target's in a2) |
| that with an `StgRec *obj` parameter (prototype and the caller in the same file changed) | 103 / 1545 / 716:720 |
| that, the six initialised declarations in 360 orders (the first one `obj`'s cast, `sub` or `accel_limit`) | 180 orders 103 / 1545, 180 orders 103 / 1735; none better |
| that with the route fields read through `sub` (`f00`, `f0E`, `f0F`, `f10`, `f14`: the same bytes as `fCC`, `fDA`, `fDB`, `fDC`, `fE0`), or only the flags byte through `sub` | 103 / 1545 each (CSE folds them) |

The arms already show the target's merged tail (`sh zero,0x4C` shared), so arm duplication adds nothing. What is left is global
allocation: the target allocates the row pointer to a0 before obj, so obj moves to a2.

## 1216 B family (F157), st0e `func_8010918C`: stays FUNCTIONAL

Stock 82 / 3090 / 1216 (st0e, st14), 105 / 3746 (the other five). The control flow equals the target's: no merged tail and no branch
into another arm's copy. The differences are the a0/a1 byte temp in the first loop's four cases and v0/v1 at the second loop's join.
Our join starts with the `xor`, so delay-slot filling copies it into the three arms; the target's starts with an `lbu`. That is register
allocation and scheduling, so neither lever applies and no trial was made. The search history is in `docs/hard-m7-stagerule1.md` (97k + 23k
permuter iterations).

## 764 B family (F342), st17 `func_80111780`: stays FUNCTIONAL

Stock 86 / 2153 / 764. The arms already duplicate the `angle` load.

| Form | Linked |
|---|---|
| `packet[2] = ((u32)v.vy << 16) + v.vx;` (`lh`, a defined sign extension, where the stock `(u32)(u16)v.vy` gives `lhu`) | 86 / 1958 / 764 |
| that, with `packet[1]`'s OR association: blue \| (green \| K) \| red; (green \| K \| blue) \| red; red first; K first; blue \| (K \| green) \| red | 90 / 2638; 88 / 1898; 92 / 2658; 82 / 1868; 90 / 2638 |

The rest is obj in s3 against s4 and an s0/s1 swap through the whole loop (allocation). The lead is the `lh` form, a 195-point gain,
but it is not within 10 lines.

## 668 B family (F345), st17 `func_801114E4`: stays FUNCTIONAL

Stock 94 / 3249 / 676:668. There is no control-flow difference. The frame is 0x58 against ours 0x50, `t` is spilled to sp+0x18 (ours
to sp+0x20, plus an extra `sh v1,0x18(sp)`), and the packet word order differs. No site for either lever, so no trial.

## 932 B family (F270), st13 `func_80108B70`: stays FUNCTIONAL

Stock 145 / 6532 / 892:932. The branches equal the target's (three branch lines differ by register only). The 51 structural lines are
spills, the `found` constant, and an 8-byte `lwl`/`lwr` copy of the tile record (`STAGE_IDX + off`) to sp+0x10 that nothing reads.

| Form | Linked |
|---|---|
| Frame R2 (user 2026-11-11) aggregate local `SVECTOR tile_pos = *PS1_P(SVECTOR, STAGE_IDX + off);` after the f0D store (function scope or block scope) | 142 / 4749 / 968:932 (the copy appears; the tile address now spills twice, 36 B over) |

Lead: the dead copy is real and Frame R2 admits it (a typed, named aggregate holding a value nothing reads, with a comment citing the
store). The tile address has to stay in a register, as the target's s7 does. Not within 10 lines.

## 864 B family (F428), st14 `func_801059A8`: stays FUNCTIONAL

Stock 71 / 2561 / 828:864. The target reads stack halfwords at sp+0x1E, 0x22 and 0x26 that nothing writes. These are the recorded
unwritten arg-slot reads (UB, `docs/hard-m7-stagerule1.md` F428), so no honest form exists and no trial was made.

## Pool dispositions: linked stock at BASE `e7fbf9daa`

`tools/diff.py FUNC --unit U --nonmatching` on the committed C, no edit. Every row stays FUNCTIONAL and unchanged in this task.

| Function | Unit | Bytes | Linked stock | Disposition |
|---|---|---|---|---|
| `func_80111810` | st00/text_80111718 | 1216 | 105 lines / score 3746 | FUNCTIONAL (1216 section) |
| `func_801179AC` | st09/text_801178B4 | 1216 | 105 lines / score 3746 | FUNCTIONAL (1216 section) |
| `func_8010918C` | st0e/text_80109094 | 1216 | 82 lines / score 3090 | FUNCTIONAL (1216 section) |
| `func_80105088` | st13/text_80104F90 | 1216 | 105 lines / score 3746 | FUNCTIONAL (1216 section) |
| `func_801012CC` | st14/text_801011D4 | 1216 | 82 lines / score 3090 | FUNCTIONAL (1216 section) |
| `func_80124158` | st1a/text_80124060 | 1216 | 105 lines / score 3746 | FUNCTIONAL (1216 section) |
| `func_801109A4` | st1d/text_801108AC | 1216 | 105 lines / score 3746 | FUNCTIONAL (1216 section) |
| `func_8011A09C` | st09/text_801178B4 | 932 | 151 lines / score 6557 / 892:932 | FUNCTIONAL (932 section) |
| `func_8010D448` | st0e/text_80109094 | 932 | 145 lines / score 6532 / 892:932 | FUNCTIONAL (932 section) |
| `func_80108B70` | st13/text_80104F90 | 932 | 145 lines / score 6532 / 892:932 | FUNCTIONAL (932 section; R2 trial 142 / 4749) |
| `func_80104B38` | st14/text_801011D4 | 932 | 145 lines / score 6532 / 892:932 | FUNCTIONAL (932 section) |
| `func_80125E80` | st1a/text_80124060 | 932 | 145 lines / score 6532 / 892:932 | FUNCTIONAL (932 section) |
| `func_8011137C` | st03/text_8010EC54 | 424 | 24 lines / score 1208 / 428:424 | FUNCTIONAL (424 section; best 18 / 1365) |
| `func_80123878` | st05/text_8011A194 | 424 | 45 lines / score 1957 / 436:424 | FUNCTIONAL (424 section) |
| `func_8011FC94` | st06/text_80117290 | 424 | 30 lines / score 1493 / 420:424 | FUNCTIONAL (424 section) |
| `func_8010B0A0` | st08/text_801077AC | 424 | 41 lines / score 1937 / 436:424 | FUNCTIONAL (424 section) |
| `func_80109974` | st0c/text_80105868 | 424 | 24 lines / score 1208 / 428:424 | FUNCTIONAL (424 section) |
| `func_80106F28` | st12/text_80105994 | 424 | 24 lines / score 1208 / 428:424 | FUNCTIONAL (424 section) |
| `func_8010B64C` | st19/text_80107898 | 424 | 25 lines / score 1213 / 428:424 | FUNCTIONAL (424 section) |
| `func_8010A380` | st1b/text_80109988 | 424 | 24 lines / score 1208 / 428:424 | FUNCTIONAL (424 section) |
| `func_80110D60` | st0a/text_8010F1F0 | 764 | 110 lines / score 2340 | FUNCTIONAL (764 section) |
| `func_80110540` | st0b/text_8010A110 | 764 | 110 lines / score 2340 | FUNCTIONAL (764 section) |
| `func_80111780` | st17/text_8010C36C | 764 | 86 lines / score 2153 | FUNCTIONAL (764 section; best 82 / 1868) |
| `func_8010ABC0` | st19/text_80107898 | 764 | 106 lines / score 2315 | FUNCTIONAL (764 section) |
| `func_80110AC4` | st0a/text_8010F1F0 | 668 | 164 lines / score 11095 / 656:668 | FUNCTIONAL (668 section) |
| `func_801102A4` | st0b/text_8010A110 | 668 | 164 lines / score 11095 / 656:668 | FUNCTIONAL (668 section) |
| `func_801114E4` | st17/text_8010C36C | 668 | 94 lines / score 3249 / 676:668 | FUNCTIONAL (668 section) |
| `func_8010A924` | st19/text_80107898 | 668 | 94 lines / score 3249 / 676:668 | FUNCTIONAL (668 section) |
| `func_8010DF54` | st0e/text_80109094 | 864 | 92 lines / score 2726 / 828:864 | FUNCTIONAL (864 section) |
| `func_801059A8` | st14/text_801011D4 | 864 | 71 lines / score 2561 / 828:864 | FUNCTIONAL (864 section) |
| `func_80128F2C` | st1a/text_80127AE4 | 864 | 92 lines / score 2726 / 828:864 | FUNCTIONAL (864 section) |
| `func_801214A0` | st05/text_8011A194 | 720 | 59 lines / score 2175 / 716:720 | FUNCTIONAL (720 section) |
| `func_8011CBE4` | st06/text_80117290 | 720 | 59 lines / score 2175 / 716:720 | FUNCTIONAL (720 section) |
| `func_8010A148` | st08/text_801077AC | 720 | 59 lines / score 2175 / 716:720 | FUNCTIONAL (720 section; best 103 / 1545) |
