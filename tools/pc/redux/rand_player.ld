/* link script of rand_player.S: one image at 0x80010000, mailbox first, entry _start */
ENTRY(_start)
SECTIONS
{
    . = 0x80010000;
    .text : { *(.text) }
    /DISCARD/ : { *(.MIPS.abiflags) *(.reginfo) *(.gnu.attributes) *(.pdr) *(.mdebug*) *(.comment) }
}
