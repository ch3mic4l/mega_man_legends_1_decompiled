/* Linker-script fragment for the native port (docs/pc-port.md, "The arena"). Used together with the host linker's
 * default script (`gcc -T arena.ld ...`: INSERT keeps the default script and adds this to it).
 *
 * One output section holds the PS1 RAM image and the buffers natively defined C owns for the GPU (PRIM_BUF in
 * include/ps1ptr.h, section .psxprim), contiguously and in this order: an ordering-table link is a 24-bit byte
 * offset from g_arena, so every primitive/OT buffer must lie within 16 MiB of ps1ram, which must come first. Both
 * input sections are NOBITS (no initializer), so the section takes no space in the executable.
 *
 * g_arena = base of the arena = the address of ps1ram, g_arena_end = its end. A guard page (NOBITS too) comes before
 * it: without it the last .bss object can end exactly at ps1ram (g_scratch did, 2026-11-01), and then a pointer
 * just below ps1ram is a valid pointer into that object, which ps1_from_host maps instead of reporting. */
SECTIONS
{
    .ps1arena :
    {
        . = ALIGN(4096);
        . += 4096;
        g_arena = .;
        *(.ps1ram)
        *(.psxprim)
        g_arena_end = .;
    }
}
INSERT AFTER .bss;

ASSERT(g_arena_end - g_arena <= 0x1000000, "the PS1 arena (ps1ram + .psxprim) is larger than 16 MiB: an ordering-table link cannot address it")
ASSERT(ps1ram == g_arena, "ps1ram is not at the start of the arena: .ps1ram must be the first input of .ps1arena")
