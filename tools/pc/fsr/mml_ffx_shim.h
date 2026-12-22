/* Our shim for building AMD's FidelityFX upscaler kit (MIT) with GCC: g++ on Linux and MinGW-w64 for Windows
 * (tools/pc/fsr_sdk.py force-includes it into every C++ file of the kit; docs/design-2.0/upscalers-plan.md).
 * The kit is written for Microsoft's compiler; this header supplies the few names of that compiler and its C
 * library the kit uses. Written by this project from the public documentation of those functions; nothing here
 * is AMD's or Microsoft's text. C++ only. */
#ifndef MML_FFX_SHIM_H
#define MML_FFX_SHIM_H
#ifdef __cplusplus

#include <math.h> /* the kit calls floor() and log2() unqualified without including it (g++ 13 does not pull it in) */
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <codecvt> /* the Vulkan backend uses std::wstring_convert and std::codecvt_utf8 without including their */
#include <locale>  /* headers (libstdc++ on Linux does not pull them in; MinGW's headers happen to) */

/* The `ui64` integer suffix (`0x1ui64`): a literal operator. The standard reserves suffixes without `_`;
 * GCC accepts the declaration (-Wno-literal-suffix in the build). */
constexpr unsigned long long operator""ui64(unsigned long long v) { return v; }

/* The kit's own macro (api/internal/ffx_util.h, the same tokens), used by one file that does not include that header
 * when it is built for neither Windows nor a console. */
#ifndef FFX_UNUSED
#define FFX_UNUSED(x) ((void)(x))
#endif

#ifndef _WIN32
/* Everything below exists in MinGW's own headers; only a system without Microsoft's C library needs it. */
#include <alloca.h>

#ifndef _TRUNCATE
#define _TRUNCATE ((size_t)-1)
#endif
#ifndef _countof
#define _countof(a) (sizeof(a) / sizeof((a)[0]))
#endif
#ifndef UNREFERENCED_PARAMETER
#define UNREFERENCED_PARAMETER(x) ((void)(x))
#endif

/* Bounded copies: always terminated, cut when the source is longer (the kit only copies names and labels). */
inline int mml_ffx_wcscpy(wchar_t *dst, size_t n, const wchar_t *src) {
    if (!dst || !n) return 22;
    size_t i = 0;
    for (; src && src[i] && i + 1 < n; i++) dst[i] = src[i];
    dst[i] = 0;
    return 0;
}
inline int mml_ffx_strcpy(char *dst, size_t n, const char *src) {
    if (!dst || !n) return 22;
    size_t i = 0;
    for (; src && src[i] && i + 1 < n; i++) dst[i] = src[i];
    dst[i] = 0;
    return 0;
}
inline int wcscpy_s(wchar_t *dst, size_t n, const wchar_t *src) { return mml_ffx_wcscpy(dst, n, src); }
template <size_t N> inline int wcscpy_s(wchar_t (&dst)[N], const wchar_t *src) { return mml_ffx_wcscpy(dst, N, src); }
inline int strcpy_s(char *dst, size_t n, const char *src) { return mml_ffx_strcpy(dst, n, src); }
template <size_t N> inline int strcpy_s(char (&dst)[N], const char *src) { return mml_ffx_strcpy(dst, N, src); }
inline int strncpy_s(char *dst, size_t n, const char *src, size_t count) {
    if (!dst || !n) return 22;
    size_t i = 0;
    for (; src && src[i] && i + 1 < n && i < count; i++) dst[i] = src[i];
    dst[i] = 0;
    return 0;
}
template <size_t N> inline int strncpy_s(char (&dst)[N], const char *src, size_t count) { return strncpy_s(dst, N, src, count); }
inline int wcstombs_s(size_t *converted, char *dst, size_t n, const wchar_t *src, size_t count) {
    if (converted) *converted = 0;
    if (!dst || !n) return 22;
    size_t limit = (count == _TRUNCATE || count > n - 1) ? n - 1 : count;
    size_t got = src ? wcstombs(dst, src, limit) : 0;
    if (got == (size_t)-1) got = 0;
    dst[got < n ? got : n - 1] = 0;
    if (converted) *converted = got + 1;
    return 0;
}
inline int swprintf_s(wchar_t *dst, size_t n, const wchar_t *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int r = vswprintf(dst, n, fmt, ap);
    va_end(ap);
    if (r < 0 && n) dst[n - 1] = 0;
    return r;
}
inline int sprintf_s(char *dst, size_t n, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int r = vsnprintf(dst, n, fmt, ap);
    va_end(ap);
    return r;
}
template <size_t N> inline int sprintf_s(char (&dst)[N], const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int r = vsnprintf(dst, N, fmt, ap);
    va_end(ap);
    return r;
}
#endif /* !_WIN32 */

#endif /* __cplusplus */
#endif
