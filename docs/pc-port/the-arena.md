## The arena

`src/pc/runtime/arena.ld` (a fragment: `-T arena.ld` with `INSERT AFTER .bss` keeps the host default script) defines one
output section `.ps1arena`, 4096-aligned, holding `.ps1ram` (the `ps1ram` array) and then `.psxprim` (buffers natively
defined C owns for the GPU, `PRIM_BUF(name, size)` in `include/ps1ptr.h`), contiguously; `g_arena` is its base and
`g_arena_end` its end. It asserts at link time that the arena is at most 16 MiB (an ordering-table link is a 24-bit byte
offset from `g_arena`) and that `ps1ram` is at its start. A 4096-byte guard page precedes `g_arena`: no `.bss` object may
end right at `ps1ram`, or a pointer one past it would be `ps1ram[0]` and `ps1_from_host` could not tell the two apart
(GNU ld 2.46 placed `g_scratch` there, 2026-11-01). Both sections are NOBITS (`@nobits` from the compiler on), so
the 2 MiB take no file space. `PS1_ARENA_OFF(p)` (`ps1_arena_off`) is a pointer's offset, fatal outside the arena.
`PRIM_BUF` is defined on the PC side only.

