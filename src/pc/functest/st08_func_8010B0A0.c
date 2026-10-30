/* DATA-OK: test fixtures, not game data. */
/* Equivalence test of the FUNCTIONAL `func_8010B0A0` of the st08 overlay (the C symbol of the PC build is st08__func_8010B0A0): a walker's heading step of the 424 B family.
 * The body of the test is walker424.h; this file names the overlay's route table (D_80114034) and its snap and step callees (func_8010B248, func_8010B774). */
#define WK_SYM st08__func_8010B0A0
#define WK_NAME "st08 func_8010B0A0"
#define WK_TAB 0x00114034u
#define WK_SNAP FTG_ST08_B248
#define WK_STEP FTG_ST08_B774
#define WK_ENTRY functest_st08_func_8010B0A0
#include "walker424.h"
