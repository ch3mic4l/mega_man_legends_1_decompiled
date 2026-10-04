/* link script of libcard_stub.S: one flat image at 0x801E0000 (mailbox first), entry _start */
ENTRY(_start)
SECTIONS
{
    . = 0x801E0000;
    .text : { *(.text) }
    /DISCARD/ : { *(.MIPS.abiflags) *(.reginfo) *(.gnu.attributes) *(.pdr) *(.mdebug*) *(.comment) }
}
