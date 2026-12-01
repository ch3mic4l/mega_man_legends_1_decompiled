/* Stand-in for glibc's execinfo.h in the Windows build (docs/pc-windows.md): no backtrace yet (M11: CaptureStackBackTrace). */
#ifndef PC_WIN_EXECINFO_H
#define PC_WIN_EXECINFO_H
static inline int backtrace(void **frames, int depth) {
    (void)frames;
    (void)depth;
    return 0;
}
#endif
