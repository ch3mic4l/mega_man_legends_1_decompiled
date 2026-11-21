/* DATAOK: synthetic bitmap, records, GTE inputs and hook results.
 * The original walkers are byte-identical; share the independent bitmap/GTE model.
 * The expected path never calls either production walker. */
#define MODEL_WALK_TARGET Map_walk_models_mode01
#define MODEL_WALK_TEST functest_Map_walk_models_mode01
#include "Map_walk_models_mode23.c"
