/* Mach-O arena layout for the native port (docs/pc-port.md, "The arena"): arena.ld's equivalent on Apple ld.
 *
 * The linker has no script language and no section-order assertion; it lays out the custom segment __ARENA after the standard
 * __DATA segments, so the program's .bss/common symbols (g_scratch and the rest) stay before the arena. Within the segment the
 * sections follow the first input that defines them: this object (or the generated syms.s, which includes this text and is
 * linked instead of this object) is linked first. The order is __ps1guard (one 4096-byte guard page), __ps1ram (the 2 MiB
 * PS1 RAM image), __psxprim (PRIM_BUF buffers from include/ps1ptr.h, appended by the program's objects). Every section is
 * S_ZEROFILL: no bytes on disk and no 2 MiB in the executable.
 *
 * g_arena = base of the arena = ps1ram, g_arena_end = end of __psxprim. An ordering-table link is a 24-bit byte offset from
 * g_arena, so every PRIM_BUF has to be within 16 MiB of ps1ram; the selftest, gputest and tools/pc/macho_arena.py check that
 * bound (GNU ld's ASSERT has no Mach-O counterpart). The empty __psxprim section also makes the section$end symbol exist for
 * programs that define no PRIM_BUF. */
.section __ARENA,__ps1guard,zerofill
.zerofill __ARENA,__ps1guard,l_ps1_guard,0x1000,12

.section __ARENA,__ps1ram,zerofill
.globl _ps1ram
.zerofill __ARENA,__ps1ram,_ps1ram,0x200000,12

.section __ARENA,__psxprim,zerofill
/* A zero-size 4096-aligned anchor: Apple ld (x86_64) reorders a zero-size, low-alignment zerofill section before
 * __ps1guard/__ps1ram when the program defines no PRIM_BUF; giving the section the same 4096-byte alignment as the
 * two sections before it keeps it after __ps1ram on both architectures (g_arena_end = section$end$...). */
.zerofill __ARENA,__psxprim,l_ps1_prim_anchor,0,12

/* The scratchpad, natively in __DATA (standard segment, before __ARENA), 64-aligned as in ps1ram.c. */
.section __DATA,__ps1scratch,zerofill
.globl _g_scratch
.zerofill __DATA,__ps1scratch,_g_scratch,0x2000,6

.globl _g_arena
_g_arena = _ps1ram
.globl _g_arena_end
_g_arena_end = section$end$__ARENA$__psxprim
