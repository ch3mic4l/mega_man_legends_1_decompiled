/* DATA-OK: test fixtures, not game data. */
/* Equivalence test of the FUNCTIONAL `func_8010A380` of the st1b overlay (the C symbol of the PC build is st1b__func_8010A380): a walker's heading step of the 424 B family.
 * The body of the test is walker424.h; this file names the overlay's route table (D_8010EA98) and its snap and step callees (func_8010A528, func_8010AA54). */
#define WK_SYM st1b__func_8010A380
#define WK_NAME "st1b func_8010A380"
#define WK_TAB 0x0010EA98u
#define WK_SNAP FTG_ST1B_A528
#define WK_STEP FTG_ST1B_AA54
#define WK_ENTRY functest_st1b_func_8010A380
#include "walker424.h"
