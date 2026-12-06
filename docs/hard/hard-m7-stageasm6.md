# m7-stageasm6 (lane3, r1): st06 `INCLUDE_ASM` give-ups, smallest first

Range base: `c9bd7a158`. All six reached functions are in `src/ovl/st06/`; none reached a device-free MATCH, so each landed FUNCTIONAL (`#ifdef NON_MATCHING`, `INCLUDE_ASM` kept in the
`#else`) with a functest in `src/pc/functest/` (`st06_func_<name>.c`, a model of the asm, model-only controls that each differ on 3+ cases). Figures are `tools/diff.py FUNC --nonmatching`
(lines differing, bytes against the expected symbol size, score; lower is closer).

| function | best device-free form | lines off | bytes (built / expected) | score | what differs |
|---|---|---|---|---|---|
| `func_801067CC` | plain typed C | 5 | 180 / 176 | | delay-slot filling only; the permuter's 0-score form needs a `volatile long long Camera_init_scene_motion(s32,s32,s32);` prototype, a device, not applied |
| `func_8011C0CC` | plain typed C | 20 | 224 / 224 | 388 | cc1 strength-reduces the 0xD4/0xD8 loads onto a biased second pointer; the target keeps s4 = count, s3 = obj stepping by 8, s2 = idx and ORs `(u\|0x3D480000)\|(v<<8)`. Twin sites: st19 `func_80109A38`, st10 `func_8010A584`, st17 `func_801105F8` |
| `func_80119B78` | K&R `s16 arg1; u8 arg2;` | 3 | 276 / 276 | 65 | only the placement of `sw s0,0x328(a1)` differs (plus a harmless `%lo` relocation spelling) |
| `func_8011CEB4` | K&R `StgRec *arg0; s16 arg1;` | 20 | 300 / 308 | 680 | other variants 26 lines/312 B, 35 lines/300 B; the older hard-doc best was 19 lines/292 B |
| `func_8011CA58` | if/else chain | 13 | 404 / 396 | 1235 | the target's `sll a0,v0,0xd` sits in the first `bnez` delay slot; ours holds f24 in an extra early `sll a1,a0,0x10` where the target stores f24 before the branch and reloads it; `subu`/`addu` register assignment. Variants: `switch` 38 lines/412 B, `sinv` local 23 lines/388 B, older 20 lines/392 B |
| `func_8011FC94` | both locals `s16`, `u8 *r = (u8 *)arg0 + 0xCC` | 29 | 420 / 424 | 1488 | prologue order (the target saves s0, `move s0,a0`, saves s1, `addiu s1,s0,0xcc`, then ra); an extra `move a2,a0` in the `bgez` delay slot and an extra `lhu a1,0xe4(s0)` in each branch; `slt`/`j`/delay-slot order in the finish block. Variants: both `s32` 47 lines/388 B, f56 `s16`/target `s32` 38/396, f56 `s32`/target `s16` 41/412; `r` as a plain record view (`arg0` + 0xE4...) 44 lines. Older pointers: `hard-m7-families3.md:36-38`, `hard-m7-sweep100.md:42` |

Notes
- The 0x48 frame of `func_8011FC94` matches without a pad.
- `func_8011CEB4` functest: control 4 (the y offset 0x40) is waived, because the flat tile map the test uses hides y from `func_8004920C`; the other controls all differ on 3+ cases.
- `func_8011FC94` functest uses the real callees, a no-op double for the sound call (`ft_hook_func_8001A050`: the real one dereferences the random sound-queue pointer), and a flat tile map.
- `tools/permute.py` and `tools/permute_farm.py` cannot parse K&R definitions, nor a function inside `#ifdef NON_MATCHING`, so the K&R forms (`func_80119B78`, `func_8011CEB4`) and the
  FUNCTIONAL bodies could not be fed to the permuter as committed. Only `func_80119B78` (3 lines) was a near miss under the 8-line bar; the permuter run on it was not possible without a
  tool change (no tool edits in this task).

Not reached (3 h box used up; hard-log rows to start from)
- `func_8011C890` (456 B): `hard-m7-sweep95.md:6` (26 lines, score 930; farm permuter 10 min best 380). Reading of the asm: tests `(f_DB & 0xE0) == 0x40`, calls `func_8011CFE8`, then a tile-compare chain.
- `func_8011C694` (508 B): `hard-m7-farmhits24.md:26` (st08 twin `func_80109BF8` is ASM, best 38 lines at 496 B).
- `func_8011A59C` (572 B): `hard-m7-families12.md`; twins `func_8012A16C` / `func_8010F6C4`.
- `func_8011CBE4` (720 B): `hard-m7-families9.md`; twins `func_801214A0` / `func_8010A148`.
- `func_80103438` (728 B): `hard-m7-farmhits17.md`.
