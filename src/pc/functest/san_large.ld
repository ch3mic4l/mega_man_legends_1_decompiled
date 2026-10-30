/* Large fixture snapshots exceed ASan's low-memory range.  The medium-model
 * fixture objects can address them in ASan's high-memory range instead. */
SECTIONS
{
    .lbss 0x100080000000 (NOLOAD) : { *(.lbss .lbss.*) }
}
INSERT AFTER .ps1arena;
