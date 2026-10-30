/* DATA-OK: test fixtures, not game data. */
/* Equivalence test of the FUNCTIONAL `func_80123878` of the st05 overlay (the C symbol of the PC build is st05__func_80123878): a walker's heading step of the 424 B family.
 * The body of the test is walker424.h; this file names the overlay's route table (D_801321F0) and its snap and step callees (func_80123A20, func_80123F4C). */
#define WK_SYM st05__func_80123878
#define WK_NAME "st05 func_80123878"
#define WK_TAB 0x001321F0u
#define WK_SNAP FTG_ST05_3A20
#define WK_STEP FTG_ST05_3F4C
#define WK_ENTRY functest_st05_func_80123878
#include "walker424.h"
