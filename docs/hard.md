# Hard functions

Functions that did not match inside the time box (45 min manual + 30 min permuter, `CLAUDE.md`). Each entry says
where it stands and what is still off, so a later attempt does not start from zero. They stay `INCLUDE_ASM`.

## LOGO

### func_800110EC (`src/logo/main.c`, 0x70 bytes)

Best: **1 differing line** (`tools/diff.py` score 10), permuter base score 10; 45k iterations (about 20 min, `-j3`)
found nothing better. Everything matches except the operand order of one addition that forms the address of the
header halfword: in the original the register holding the shifted index is the first source operand and the base
address the second, and cc1 emits them the other way round.
The C that gets there:

```c
if (D_80059BD0[D_80059C04] == 0) return 0;
off = D_80059C04 << 15;
*arg1 = off + 0x80100000;
*arg0 = (D_80059C04 << 15) + 0x80100000 + (*(u16 *)((u8 *)&D_80100006 + off) << 5);
return 1;
```

with `extern u8 D_80100006;` (the symbol splat named at the header halfword, so the object carries the same
relocation). Tried without effect on that one line: `off + &sym`, `&sym + off`, `(u32)` and `(s32)` casts, array
indexing, a `u16 *` temporary, the sum in the other association orders (they change the register allocation and
score 300 or more worse). What made the rest match: the early `return 0` (branch shape), the shared
`0x80100000` constant and `(idx << 15)` computed twice, once before and once after the store through `arg1`.
