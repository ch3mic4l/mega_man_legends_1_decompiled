#!/usr/bin/env python3
"""Windows portability audit: direct windows.h includes and single-long casts.

Audits src/**/*.[ch] and include/**/*.h, including inactive PS1 branches. Every
single-long cast needs an exact reviewed source line, count and reason below;
new/changed casts fail even when their operand is a scalar. This deliberately
conservative source audit also catches casts to a typedef of single long. It is
not a C type checker: implicit conversions and cross-header typedef chains still
need compiler/reviewer checks. long long is 64 bits on both targets.
"""
import argparse
from collections import Counter
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from pc_check import strip_text

ROOT = Path(__file__).resolve().parents[2]
LONG_TYPE = r"(?:(?:unsigned|signed)\s+long(?:\s+int)?|long\s+(?:unsigned|signed)(?:\s+int)?|long(?:\s+int)?|int\s+long)"
CAST = re.compile(r"\(\s*" + LONG_TYPE + r"\s*(?:\*\s*)?\)")
INCLUDE = re.compile(r'^\s*#\s*include\s*[<"]windows\.h[>"]', re.I | re.M)
# (path, normalized code line) -> (number of casts, audit reason).
# Null-record offsets are bounded constant offsets, never live host pointers.
# The PS1 STG_OFF arm is inactive on PC; the PC arm uses __builtin_offsetof.
REVIEWED = {
    ('include/ovl/stgrec.h', '#define STG_OFF(T, f) ((long)&((T *)0)->f)'): (1, 'bounded constant STG_OFF; PC builtin_offsetof, PS1 null-record spelling'),
    ('include/ovl/stgrec.h', '#define STG_OFF(T, f) ((long)__builtin_offsetof(T, f))'): (1, 'bounded constant STG_OFF; PC builtin_offsetof, PS1 null-record spelling'),
    ('include/plwork.h', '#define STG_OFF(T, f) ((long)&((T *)0)->f)'): (1, 'bounded constant STG_OFF; PC builtin_offsetof, PS1 null-record spelling'),
    ('include/plwork.h', '#define STG_OFF(T, f) ((long)__builtin_offsetof(T, f))'): (1, 'bounded constant STG_OFF; PC builtin_offsetof, PS1 null-record spelling'),
    ('include/stgpos.h', 'STATIC_ASSERT((long)&((StgPos32Arr *)0)->values == 0, stgpos32arr_values);'): (1, 'constant zero record offsets, no live pointer'),
    ('include/stgpos.h', 'STATIC_ASSERT((long)&((StgPosArr *)0)->values == 0, stgposarr_values);'): (1, 'constant zero record offsets, no live pointer'),
    ('include/support.h', '#define STG_OFF(T, f) ((long)&((T *)0)->f)'): (1, 'bounded constant STG_OFF; PC builtin_offsetof, PS1 null-record spelling'),
    ('include/support.h', '#define STG_OFF(T, f) ((long)__builtin_offsetof(T, f))'): (1, 'bounded constant STG_OFF; PC builtin_offsetof, PS1 null-record spelling'),
    ('src/main/game_80064060.c', 'STATIC_ASSERT((long)&((SaveSlotRecord *)0)->location_label == 0x100, save_slot_location_label);'): (1, 'constant SaveSlotRecord offset 0x100; inherited compiler warning, no live pointer'),
    ('src/pc/cardtest/host_test.c', 'CHECK(!pc_cardhost_is_open(0) && file_size(p) == (long)sizes[i] && pc_card_model()->slot[0].img == NULL);'): (1, 'synthetic file sizes and image-size constants, bounded near 128 KiB'),
    ('src/pc/cardtest/host_test.c', 'CHECK(file_size(g_card) == (long)MCD_SIZE);'): (1, 'synthetic file sizes and image-size constants, bounded near 128 KiB'),
    ('src/pc/cardtest/host_test.c', 'CHECK_EQ(file_size(p), (long)foreign[i].size);'): (1, 'synthetic file sizes and image-size constants, bounded near 128 KiB'),
    ('src/pc/cardtest/host_test.c', 'return file_size(path) == (long)MCD_SIZE && read_file(path, buf, MCD_SIZE) == 0 && memcmp(buf, img, MCD_SIZE) == 0;'): (1, 'synthetic file sizes and image-size constants, bounded near 128 KiB'),
    ('src/pc/cardtest/host_test.c', 'return stat(path, &st) == 0 ? (long)st.st_size : -1;'): (1, 'synthetic file sizes and image-size constants, bounded near 128 KiB'),
    ('src/pc/datacheck/datacheck.c', 'if ((unsigned long)n > UINT32_MAX) {'): (1, 'strtoul result already unsigned long; scalar range check'),
    ('src/pc/functest/Game_restore_saved_work.c', 'fprintf(stderr, , (unsigned long)i, ps1ram[i], want[i]);'): (1, 'PS1 RAM byte index, below 2 MiB'),
    ('src/pc/functest/Moji_draw_D6_text_request.c', 'idx = (long)c.c2 + (long)(s8)c.b71;'): (2, 's16 and s8 scalar model values'),
    ('src/pc/functest/Moji_draw_E5_short_list_text_request.c', 'idx = (long)c.c2 + (long)c.lst;'): (2, 's16 scalar model values'),
    ('src/pc/functest/Stage_idx_apply_choices.c', 'FT_CHECK(first_diff(ps1ram, want) == (long)(OBJS + 0x7));'): (1, 'synthetic PS1 RAM byte offsets, below 2 MiB'),
    ('src/pc/functest/Stage_idx_apply_choices.c', 'return (long)i;'): (1, 'synthetic PS1 RAM byte offsets, below 2 MiB'),
    ('src/pc/functest/st1e_Stg_spawn_radial_effect_38.c', 'FT_CHECK((got == NULL ? -1L : (long)((u8 *)got - ps1ram)) == mret);'): (1, 'synthetic PS1 RAM offsets and pointer difference, below 2 MiB'),
    ('src/pc/functest/st1e_Stg_spawn_radial_effect_38.c', 'return (long)REC;'): (1, 'synthetic PS1 RAM offsets and pointer difference, below 2 MiB'),
    ('src/pc/functest/st1e_Stg_spawn_radial_effect_38.c', 'return flaw == 9 ? (long)REC : -1;'): (1, 'synthetic PS1 RAM offsets and pointer difference, below 2 MiB'),
    ('src/pc/functest/support_Support_draw_weapon_gauge.c', 'return (long)j;'): (1, 'synthetic small loop index'),
    ('src/pc/functest/support_Support_draw_weapon_list.c', 'return (long)j;'): (1, 'synthetic small loop index'),
    ('src/pc/game/jev_link.c', 'if (sp == NULL || sp == p || sp - p >= (long)buttons_size) {'): (1, 'pipe message size, small bounded scalar'),
    ('src/pc/game/pc_main.c', 'ms = ms * 10u + (unsigned long)(*t - );'): (1, 'single digit character arithmetic'),
    ('src/pc/game/spu_snap.c', 'if (hi - lo >= (unsigned long)(PC_SPU_SNAP_MAX - nwanted) || hi > 0xFFFFFFFFul) {'): (1, 'snapshot count capped by PC_SPU_SNAP_MAX'),
    ('src/pc/gputest/gputest.c', 'long far = (k << 32) + (long)off_of(ot);'): (1, 'PS1 arena-relative byte offset or arena span; no host address (wide far variable is separate Linux test debt)'),
    ('src/pc/gputest/gputest.c', 'printf( , n_checks, (long)(g_arena_end - g_arena));'): (1, 'PS1 arena-relative byte offset or arena span; no host address (wide far variable is separate Linux test debt)'),
    ('src/pc/runtime/r4.c', 'const char *above = k + 1 < (long)table->count ? table->names[k + 1] : ;'): (1, 'table indices and counts bounded by game function census'),
    ('src/pc/runtime/r4.c', 'long lo = 0, hi = (long)t->count - 1, found = -1;'): (1, 'table indices and counts bounded by game function census'),
    ('src/pc/runtime/r4.c', 'return (long)i;'): (1, 'table indices and counts bounded by game function census'),
    ('src/pc/selftest/audio_out_test.c', 'CHECK((long)le32(h, 40) <= size - (long)PC_WAV_HEADER_BYTES);'): (2, 'synthetic WAV sizes and little-endian scalar header fields'),
    ('src/pc/selftest/audio_out_test.c', 'CHECK(size >= (long)PC_WAV_HEADER_BYTES);'): (1, 'synthetic WAV sizes and little-endian scalar header fields'),
    ('src/pc/selftest/audio_out_test.c', 'return n == PC_WAV_HEADER_BYTES ? (long)st.st_size : -1;'): (1, 'synthetic WAV sizes and little-endian scalar header fields'),
    ('src/pc/selftest/audio_out_test.c', 'return size == (long)PC_WAV_HEADER_BYTES + (long)data && le32(h, 4) == 36u + data && le32(h, 40) == data &&'): (2, 'synthetic WAV sizes and little-endian scalar header fields'),
    ('src/pc/selftest/selftest.c', 'CHECK(g_arena_end - g_arena >= PS1_RAM_SIZE + (long)sizeof(selftest_prim));'): (1, 'small arena span and sizeof primitive'),
    ('src/pc/selftest/selftest.c', 'SDL_VERSIONNUM_MINOR(SDL_GetVersion()), SDL_VERSIONNUM_MICRO(SDL_GetVersion()), (long)(g_arena_end - g_arena));'): (1, 'small arena span and sizeof primitive'),
    ('src/pc/sndtest/seqtest.c', 'long step=(long)(4096*pow(2,i/192.0));'): (1, 'bounded scalar pitch-step computation'),
    ('src/pc/sndtest/sndtest.c', 'ok = fseek(f, (long)off, SEEK_SET) == 0 && fread(ps1ram + at, 1, size, f) == size;'): (1, 'PS1 resource offset bounded by input loader'),
    ('src/pc/videotest/videotest.c', 'return (long)n;'): (1, 'small synthetic file lengths'),
    ('src/pc/videotest/videotest.c', 'return slurp(name, buf, sizeof(buf)) == (long)strlen(text) && strcmp(buf, text) == 0;'): (1, 'small synthetic file lengths'),
}


def norm(line):
    return " ".join(line.split())


def findings(root):
    issues = []
    for folder in ("src", "include"):
        for path in sorted((root / folder).rglob("*")):
            if path.suffix not in (".c", ".h"):
                continue
            rel = path.relative_to(root).as_posix()
            raw = path.read_text()
            # Preserve include strings for the include check, blank comments only.
            directives = re.sub(r'/\*.*?\*/|//[^\n]*', lambda m: re.sub(r'[^\n]', ' ', m[0]), raw, flags=re.S)
            for m in INCLUDE.finditer(directives):
                if not rel.startswith("src/pc/win/"):
                    issues.append(f"{rel}:{directives.count(chr(10), 0, m.start()) + 1}: windows-header: windows.h belongs in src/pc/win")
            # Splice logical lines before looking for casts (C translation phase 2).
            code = strip_text(re.sub(r'\\\r?\n', '', raw))
            aliases = re.findall(r'\btypedef\s+' + LONG_TYPE + r'\s+(\w+)\s*;', code)
            cast = re.compile(CAST.pattern + (r'|\(\s*(?:' + '|'.join(map(re.escape, aliases)) + r')\s*\)' if aliases else ''))
            # An explicit conversion of a single-long variable back to a pointer
            # also loses a Windows host address. Conservative lexical names: no
            # scope inference, so an ambiguous shadow is sent for review too.
            declarations = re.finditer(r'\b' + LONG_TYPE + r'\s+(?!long\b)(\w+)\s*(?=[=;,)]|$)', code, re.M)
            long_vars = [m[1] for m in declarations if not re.search(r'\blong\s*$', code[:m.start()])]
            if long_vars:
                inverse = re.compile(r'\(\s*(?:const\s+)?\w+(?:\s+\w+)*\s*\*\s*\)\s*\(*\s*(?:' +
                                     '|'.join(map(re.escape, long_vars)) + r')\b')
                for m in inverse.finditer(code):
                    issues.append(f"{rel}:{code.count(chr(10), 0, m.start()) + 1}: llp64-long: single-long variable converted to pointer")
            counts = Counter()
            first = {}
            for line_no, line in enumerate(code.splitlines(), 1):
                n = len(cast.findall(line))
                if n:
                    key = (rel, norm(line))
                    counts[key] += n
                    first.setdefault(key, line_no)
            for key, count in counts.items():
                reviewed, reason = REVIEWED.get(key, (0, ""))
                if count != reviewed or not reason:
                    issues.append(f"{rel}:{first[key]}: llp64-long: audit {count} single-long cast(s); use intptr_t/uintptr_t for host addresses: {key[1]}")
    return issues


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--root', type=Path, default=ROOT)
    args = ap.parse_args(argv)
    issues = findings(args.root)
    for issue in issues:
        print(issue)
    print(f"windows-lint: {len(issues)} findings (windows-header, llp64-long)")
    return bool(issues)


if __name__ == '__main__':
    sys.exit(main())
