/* DATA-OK: test fixtures, not game data. */
/* Equivalence test of the FUNCTIONAL `func_8010B64C` of the st19 overlay (the C symbol of the PC build is st19__func_8010B64C): a walker's heading step of the 424 B family.
 * The body of the test is walker424.h; this file names the overlay's route table (D_801181A0) and its snap and step callees (func_8010B7F4, func_8010BD20). */
#define WK_SYM st19__func_8010B64C
#define WK_NAME "st19 func_8010B64C"
#define WK_TAB 0x001181A0u
#define WK_SNAP FTG_ST19_B7F4
#define WK_STEP FTG_ST19_BD20
#define WK_ENTRY functest_st19_func_8010B64C
#include "walker424.h"
