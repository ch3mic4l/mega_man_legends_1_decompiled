/* The build's version and commit (version.h). */
#include "version.h"

#if __has_include("pc_build_version.h")
#include "pc_build_version.h"
#else
#define PC_BUILD_VERSION "2.0 (unknown commit)" /* compiled outside the configured build */
#endif

const char *pc_version(void) {
    return PC_BUILD_VERSION;
}
