/* DATA-OK: test fixtures, not game data. */
/* Equivalence test of the FUNCTIONAL `func_80106F28` of the st12 overlay (the C symbol of the PC build is st12__func_80106F28): a walker's heading step of the 424 B family.
 * The body of the test is walker424.h; this file names the overlay's route table (D_80109430) and its snap and step callees (func_801070D0, func_801075FC). */
#define WK_SYM st12__func_80106F28
#define WK_NAME "st12 func_80106F28"
#define WK_TAB 0x00109430u
#define WK_SNAP FTG_ST12_70D0
#define WK_STEP FTG_ST12_75FC
#define WK_ENTRY functest_st12_func_80106F28
#include "walker424.h"
