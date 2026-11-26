/* DATA-OK: invented RAM records. 0x80112264 tail-calls 0x80112284.
 * Exercise its real callee's state-2 branch: the asm tests bit 8 of +0x328,
 * bit 0 of +0xF and bit 0 of +0xE, then conditionally sets bit 0 of +0x328.
 * Verify every record byte, including ignored high flag bits. */
#include "functest.h"
#include "ovl/st05obj.h"
#include "runtime.h"
#include <string.h>

void st05__St05_turn_to_point_ahead_of_linked_object_2264(StgRec *);
void functest_st05_St05_turn_to_point_ahead_of_linked_object_2264(void) {
    unsigned c;
    u8 saved[sizeof(StgRec)], expected[sizeof(StgRec)];
    u8 *rec = ps1ram + 0x150000;
    memcpy(saved, rec, sizeof(saved));
    for (c = 0; c < 16; c++) {
        u16 flags = (u16)(0xA400 | ((c & 1) ? 0x100 : 0) | ((c & 8) ? 1 : 0));
        u16 want = (u16)(flags | ((c & 7) ? 1 : 0));
        memset(rec, 0x5A, sizeof(saved));
        rec[0xA] = 2; /* PS1-layout */
        rec[0xF] = (u8)(0x80 | ((c >> 1) & 1)); /* PS1-layout */
        rec[0xE] = (u8)(0x40 | ((c >> 2) & 1)); /* PS1-layout */
        memcpy(rec + 0x328, &flags, 2); /* PS1-layout */
        memcpy(expected, rec, sizeof(expected));
        memcpy(expected + 0x328, &want, 2);
        st05__St05_turn_to_point_ahead_of_linked_object_2264((StgRec *)rec);
        FT_CHECK(memcmp(rec, expected, sizeof(expected)) == 0);
    }
    memcpy(rec, saved, sizeof(saved));
}
