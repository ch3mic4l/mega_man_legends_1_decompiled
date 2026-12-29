## Address translation

`include/ps1ptr.h` declares, `src/pc/runtime/ps1ram.c` defines, `ps1_to_host(u32)` and `ps1_from_host(const void *)`;
`PS1_P(T, v)`, `PS1_A(p)` and `MEMMAP_PTR(addr)` call them on `VERSION_PC`. The constants are in `include/memmap.h`
(`PS1_RAM_SIZE`, `PS1_KSEG0_BASE`, `PS1_KSEG1_BASE`, `PS1_KUSEG_BASE`, `PS1_SCRATCH_BASE`, `PS1_SCRATCH_SIZE`).

| PS1 address | `ps1_to_host` gives |
|---|---|
| 0 | `NULL` (and `NULL` gives 0) |
| KSEG0 0x80000000-0x807FFFFF | `ps1ram + (addr & 0x1FFFFF)`: the 2 MB and its three mirrors up to 8 MB (`PS1_RAM_MIRROR_SIZE`) |
| KSEG1 0xA0000000-0xA07FFFFF | the same byte of `ps1ram` (the uncached view of the same RAM, mirrors included) |
| 0x1F800000-0x1F801FFF | `g_scratch + (addr - 0x1F800000)` |
| anything else, including KUSEG 0x00000000-0x001FFFFF and 0x80800000 / 0xA0800000 on | **fatal**: a message naming the value, then `abort()` |

`ps1_from_host` accepts a pointer inside `ps1ram` (gives the KSEG0 address) or inside `g_scratch`; `NULL` gives 0; any other
pointer (including a `PRIM_BUF` buffer, which lives in the arena but is not PS1 RAM, and one-past-the-end of either image)
is fatal. The fatal path is on in every build type (no `assert`, no `NDEBUG`).

`PS1_FN(T, v)` (`include/ps1ptr.h`) is for a PS1 *function* address read from data (a dispatch-table entry, a callback slot),
called as `T`, a typedef of a function type (`typedef void ObjCall(ObjHdr *);`): `PS1_FN(ObjCall, tbl[k])(obj)`. On the PS1 it is `((T *)(v))`, the same expansion as
`PS1_P` (identity cases in `tests/test_ps1_macro_identity.py`). On the PC `PS1_P` would map a code address to a pointer into
`ps1ram` *data*, and the call would crash without a word; `PS1_FN` goes through `pc_ps1_fn(u32)` (`ps1ram.c`) instead, which
today always aborts with "R4: no native function registered for PS1 address 0x%08X". It is the one place a native function
table goes later (R4, M7); none exists yet. Tables of code addresses are `u32[]`, never arrays of function pointers.

Decisions:
- **KSEG1 is accepted**, as a mirror of RAM: code that wants an uncached view of a buffer (DMA, GPU) addresses it at
  0xA0000000 on the real machine, and it is the same bytes. The way back is always KSEG0.
- **KUSEG is not accepted.** The PS1 mirrors RAM at 0x00000000 too, but nothing in the game is known to use it, and a
  small integer that reaches `ps1_to_host` (a flag or an index read as a pointer) is far more likely to be a bug than a
  KUSEG address: failing loudly is worth more than the mirror. If a use appears, adding it is one line (a third range
  test) and a row here.
- **`PS1_P_LOW` accepts KUSEG RAM** (0x00000000-0x001FFFFF, m7-stagefam6 r2): it is the accessor for an address the original follows
  without a null test, and such a 0 is stepped like any other (the sequence cursors of st00 `func_8010C6B8`/`func_8010D9A8`/`func_8010E6E0`
  and st02 `func_80102ADC` go from 0 to 4 on a match), so the whole low mirror is the bottom of the image there. `PS1_P` still aborts on it.
  The st18 steppers `Stg_step_slot5_vertex_scripts` / `Stg_step_slot6_vertex_scripts` read their 0 cursors the same way (m7-stagefix2: on Redux the halfword at address 2
  is 0 for the first 245 frames of area 0; eight more MATCHING copies in st07, st15, st1b and st1e still use `PS1_P`, `docs/pc-stagecards.md`).
- **The RAM mirrors through the first 8 MB are accepted** (m7-gpures2, sanplay1's R14). psx-spx, "Memory Map": "2MB RAM can be
  mirrored to the first 8MB (strangely, enabled by default)" (the size "can be configured by software", psx-spx "Memory Control"). So 0x80200000-0x807FFFFF and
  0xA0200000-0xA07FFFFF are the same bytes as 0x80000000 + (addr & 0x1FFFFF); the way back is the first KSEG0 copy. Only an address
  that reaches `ps1_to_host` is mirrored: a host pointer stepped past the image (`PS1_P(u8, p)[1]` at `p` = 0x801FFFFF) is still
  past the image, which ASan reports. 8 MB on is fatal (`pc_selftest`, `tests/test_pc_runtime.py`).
- **End addresses are fatal** (0x80800000, 0x1F802000, one past the last mirror or the scratchpad): an end bound is compared as an
  integer, not translated. `ps1_from_host` of one-past-the-end of the image (`ps1ram + 0x200000`) is fatal too: it would be ambiguous
  with the start of the next object.
- **The scratchpad is 0x2000 bytes**, not 1 KiB: literals up to 0x1D80 occur in the game (docs/PLAN.md §2.7). The
  hardware registers at 0x1F801000 are not modelled; an access is a scratchpad access here.
- A test hook (`ps1_set_fatal_hook`, `src/pc/runtime/runtime.h`) lets a test catch the error instead of aborting; game code
  never includes that header.

C5 applies to the runtime too: it names no literal PS1 address, only the `memmap.h` constants.

