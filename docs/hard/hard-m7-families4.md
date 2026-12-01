# hard.md continued: m7-families4

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## m7-families4 (lane 3): families that did not convert

Figures are the plain `tools/diff.py` on the built tree, measured in place (temporary edit, `nice ninja`, `tools/diff.py FUNC --nonmatching`),
then restored with `git checkout`. Nothing from these attempts is committed.

- **700 B x 3, st13 `func_80108090` (with st0e `func_8010C968`, st14 `func_80104058`).** The spawn-row walker (rows of 0x14 bytes, kinds 0x20, 0x60,
  0xE0 spawn an object through `func_80031418` / `Pool_take_class60_actor` / `func_80031734` and copy the row's fields into it; a `skip` flag from
  `Sce_flag`-style tests, `Sce_flag_test`, suppresses the 0x20 and 0x60 spawns). Best hand form (49 lines of 175): 708 vs 700 B; the remaining
  differences are the register split of `skip` / `tmp` (the target keeps `skip` in `s2` and the row pointer in `s1`; the copy `v0 = s2` before each test
  stays), and the 0xE0 arm sits after the 0x60 arm's tail in the target. The farm permuter (12 cores, 12 min, 94,532 iterations) reached score 1265
  only by dropping the `tmp == 0` guard of the 0x20 arm (a semantic change: the 0x20 spawn would ignore `skip`) and changing `tmp` to `short`; that
  form measures 45 lines, 668 vs 700 B (score 1303): rejected. Left as ASM.
- **772 B x 5, st0e `func_8010714C` (st05 `func_8012478C`, st14 `func_801115E0`, st1a `func_80120950`; st03 excluded).** The sibling of the converted
  432 B step `func_80106F9C` (same sub-record at +0xCC, same 0xA-step toward `func_80048E6C`'s height), with a speed `f46` clamped to +-0xA0 by a
  +-5 step toward `D_800B51D0` and a turn by `func_80031BEC`. Not converted: before the `func_80031BEC` call the target stores the halfwords +0x1E, +0x22,
  +0x26 of the record into three stack halfwords (sp+0x18..0x1C) that nothing in the function reads back; a plain C form has no such local, and a dead
  `SVECTOR` local is a scheduling device. Left as ASM.
- **556 B x 6, st08 `func_80108F00` (st10 `func_8010925C`, st12 `func_80105F88`, ...; st03 excluded).** A state `switch` (case 0 initialises, case 1 steps and
  returns) with a six-word `lwl/lwr` position copy twice; not attempted beyond reading (the lwl/lwr copy needs the `Bytes8`-style views and the switch
  falls through).
- **Not tried** (larger than the time box): 1216 B x 5 (st09 `func_801179AC`), 1328 B x 4 (st0a `func_801099DC`), 804 B x 4, 776 B x 4, 716 B x 4.
