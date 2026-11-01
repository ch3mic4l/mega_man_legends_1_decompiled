/* DATAOK: synthetic bitmap, records, GTE inputs and hook results.
 * The original walkers are byte-identical; share the independent bitmap/GTE model.
 * The expected path never calls either production walker. */
#define MODEL_WALK_TARGET func_80024BAC
#define MODEL_WALK_TEST functest_func_80024BAC
#include "func_800267AC.c"
