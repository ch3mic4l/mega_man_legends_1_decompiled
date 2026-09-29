# `.rodata` in the matching build (LOGO and main)

How the two EXEs' `.rodata` is split, migrated into functions and ordered by cc1, and which functions can therefore
become C in `src/main/game.c` today. Evidence is from the pinned `bin/gcc-2.7.2-psx/cc1` with the pipeline of
`CLAUDE.md` ("Compiler") and from the original `ROCK_NEO.EXE`; nothing here quotes game bytes.

## Mechanism

- `migrate_rodata_to_functions: True` in `config/splat.us.{logo,main}.yaml`. Each function's `.s`
  (`asm/us/<unit>/nonmatchings/<file>/func_X.s`) starts with `.section .rodata` and carries the jump tables (and
  strings) only that function references, then `.section .text`. `INCLUDE_ASM` splices both, so rodata follows its
  function's position in the C file, and once the function is C its tables leave with it: cc1 emits its own.
- Rodata splat cannot give to one function (a table read from several functions or only from `.data`) becomes an
  `INCLUDE_RODATA("<folder>", D_xxxxxxxx)` line in the C file, at the position splat picked. main has two
  (`D_80010000`, a table of pointers into `.sdata`, and `D_800102B0`, a 0x610-byte table `.data` points at); LOGO has none.
- The `.rodata` subsegments name the object each range belongs to. A dotted `.rodata` entry belongs to the C
  file of the same name; an undotted `rodata` entry is an asm object of its own. The linker script then has
  `game.c.o`, `game_envelope.c.o`, `psyq_rodata.rodata.s.o` in the original link order:

  | Unit | Range (vram) | Object |
  |---|---|---|
  | main | `0x80010000`..`0x800114a0` | `game.c` (game jump tables, the two blobs) |
  | main | `0x800114a0`..`0x800114b8` | `game_envelope.c` (one jump table, `func_80068DAC`) |
  | main | `0x800114b8`..`0x80011c90` | `psyq_rodata` (library strings and tables) |
  | LOGO | `0x80010000`..`0x80010018` | `main.c` (one game jump table) |
  | LOGO | `0x80010018`..`0x800107e8` | `psyq_rodata` |

  The boundaries come from which function each symbol is referenced from (`game.c` functions, `func_80068DAC`,
  everything else in `psyq_text.s`).
- LOGO's `logo_main` (`0x800107e8`, 0x104 bytes) used to sit inside the `rodata` segment as data words; the C
  segment now starts there (`func_800107e8` is one more `INCLUDE_ASM`, 34 LOGO functions).
- `INCLUDE_RODATA` in a `-G` unit (main) is a `__maspsx_include_asm_hack_<NAME>` wrapper function, like `INCLUDE_ASM`
  (`include/include_asm.h`). A top-level `__asm__` is emitted before every function body at `-G32`, i.e. ahead of the
  rodata of the functions that precede it in the source, which broke the order (first attempt: the build linked but
  the tables sat in the wrong place). `tools/progress.py` recognises the wrapper by `# mml-include-rodata` and counts
  it as no function.
- Overlays (44) are not migrated: their jump tables sit in `data` segments (`head`, `data`) and stay there.
  `migrate_rodata_to_functions: False` in their generated yamls is right; `tools/decompile.py` warns when a function
  uses a table from a data `.s`.

## How cc1 orders `.rodata` (2.7.2-psx, `-O2`, `-msoft-float`, unsigned char)

Measured on a scratch translation unit with strings, `const` arrays and `switch`es interleaved with functions:

- **`-G0` (LOGO, overlays): strict source order.** A function's string literals come just before its text, a
  `const` variable at its definition, a jump table right after the function's body. So a partly decompiled TU works
  at any position.
- **`-G32` (main): data first, functions after.** cc1 emits every variable definition and every string literal
  (those over 32 bytes; up to 32 bytes go to `.sdata`, and a `const` array of at most 32 bytes too) in source
  order **before the first function**, and the jump tables inside the function stream, in function order. So a TU's
  `.rodata` is `[all its strings and const data][its jump tables in function order]`. The original binary shows the
  same shape: the two data blobs first, jump tables after (a blob mid-tables, `D_800102B0`, marks a new TU).
- No float or double constant pool: with `-msoft-float` constants are immediates. Nothing to place for floats.
- Alignment: a jump table gets `.align 3`, a string `.align 2`. The original objects were placed at 4-byte
  alignment (`SUBALIGN(4)` in the linker script), so a TU whose rodata starts at 4 mod 8 has every table at 4 mod 8
  (`.align 3` is relative to the object's own section start).

## What this means for `src/main/game.c` (one file for 1147 functions)

The mechanism works and `make check` is byte-identical with `func_8001FCE4` (a `switch`, table at 0x80010920) as C. It
cannot take every function:

1. **Jump tables at 4 mod 8 do not match in `game.c`.** `game.c.o`'s `.rodata` starts at 0x80010000, so cc1's
   `.align 3` puts each of its tables at 0 mod 8. 36 of the 64 game tables (33 of 58 functions with a table) sit at
   4 mod 8 in the original: they belong to TUs whose rodata starts at 4 mod 8. Measured: decompiling `func_80040E9C`
   moves its table from 0x80010C54 to 0x80010C58. These functions need their real TU as a file, which is task T8.
   The 25 functions whose tables are all at 0 mod 8 (e.g. `func_8001FCE4`, `func_800136B8`, `func_8001F8DC`) can
   match in the single file.
2. **A C function's strings and `const` data go to the top of `game.c`'s `.rodata`,** ahead of every `INCLUDE_RODATA`
   and every function's tables, while the original has them in front of their own TU's tables. The first TU
   (`0x80010000`..`0x800102b0`: the pointer table `D_80010000` and the string `D_80010040` used by
   `func_80012A5C`) is fine as long as the order of the two is kept (define both in C, or leave both spliced). Later
   TUs cannot hold C strings or `const` arrays in `game.c` until they are split out. Workaround for a single
   function: leave its string as an `INCLUDE_RODATA` blob and refer to it by an `extern`.
3. `D_800102B0` sits between two groups of tables, so it most likely starts a TU (its data precedes that TU's
   tables); defining it in C needs the split as well.

The minimal split follows from the places where the tables' parity flips (splat's "jumptables not aligned properly
file-wise" warning names 12 candidate offsets when it splits `game`) and from the two blobs; T8 decides the file list
and shows it to the user before it is committed.

`game_envelope.c` (`func_80068DAC`, table at 0x800114a0, 0 mod 8) has no such limit; nor has LOGO (`-G0`, source
order, one table at 0x80010000).

## Per-function loop with migration

`tools/decompile.py func_X --write` feeds m2c the function's own `.s` (tables and strings inside) plus the
`INCLUDE_RODATA` files and `*.rodata.s` that define a symbol it uses. After the C compiles, `ninja && tools/diff.py`.
`tools/diff.py` cannot see `.rodata` layout: it compares one function at a time in the unlinked objects, and relocations by
symbol, so padding or a size change in `.rodata` moves nothing it looks at. A table that lands 4 bytes off is a `.rodata`
size/address drift in `game.c.o`; every later function can still report `MATCH` while the linked EXE has wrong addresses or
bytes. `make check` (or objdiff's section view) is the check for that. **After any function that carries rodata (jump
table, string, const data) becomes C, `make check` must pass before the commit.** Check the function's table address
against the rules above before spending time on it.
