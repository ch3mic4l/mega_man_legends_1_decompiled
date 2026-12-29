# Included by tools/pc/build_libchdr.py --sanitize at the end of libchdr's project() (CMAKE_PROJECT_chdr_INCLUDE), so the pinned
# submodule stays unedited. One known third-party finding is exempted, in one file only (docs/pc-port/sanitizers.md, "Sanitizers"):
# libchdr_bitstream.c:55 shifts a uint8_t, promoted to int, left by 24, so a byte >= 0x80 overflows int (UBSan shift-base).
# Every other UBSan check stays on there, and the whole library is built with -fno-sanitize-recover=undefined.
set_source_files_properties(src/libchdr_bitstream.c PROPERTIES COMPILE_OPTIONS "-fno-sanitize=shift-base")
