"""Field-list macros for the lexical struct readers (m7-rectype1).

A record header may build a struct from field-list macros (`include/ovl/stgrec.h`: StgRec and the per-kind record types share the
regions `STG_REC_HEAD`, ...). A field-list macro is an object-like `#define NAME \\` whose continued body holds a `;`; a use is the
macro's name alone on a line. `expand(text)` returns the text with each use replaced by the body and each definition blanked
(its newlines kept), for the tools that read struct bodies with regexes (extentlint, devicelint).
The C compilers expand the macros themselves; this only lets the lints see the same fields.
"""
import re

DEF = re.compile(r'^[ \t]*#[ \t]*define[ \t]+(\w+)[ \t]*\\\n((?:[^\n]*\\\n)*[^\n]*)$', re.M)


def expand(text):
    if '\\\n' not in text or '#' not in text:
        return text
    macros = {}
    for m in DEF.finditer(text):
        body = m.group(2).replace('\\\n', '\n')
        if ';' in body:
            macros[m.group(1)] = body
    if not macros:
        return text
    text = DEF.sub(lambda m: '\n' * m.group(0).count('\n') if m.group(1) in macros else m.group(0), text)
    use = re.compile(r'^[ \t]*(%s)[ \t]*$' % '|'.join(map(re.escape, sorted(macros, key=len, reverse=True))), re.M)
    # a region may name another region (none does today): expand until nothing changes
    for _ in range(8):
        new = use.sub(lambda m: macros[m.group(1)], text)
        if new == text:
            break
        text = new
    return text


def _selftest():
    src = ('#define REG_A \\\n    u8 f00; /* 0x00 */ \\\n    u8 f01;\n'
           '#define NOTFIELDS \\\n    0x10\n'
           'typedef struct T {\n    REG_A\n    s16 f02;\n} T;\nint x = NOTFIELDS;\n')
    out = expand(src)
    assert 'typedef struct T {\n    u8 f00; /* 0x00 */ \n    u8 f01;\n    s16 f02;\n} T;' in out, out
    assert out.count('\n') >= src.count('\n') - 0, (out.count('\n'), src.count('\n'))
    assert '#define NOTFIELDS' in out
    assert expand('int a;\n') == 'int a;\n'
    print('fieldmacros: selftest ok')


if __name__ == '__main__':
    _selftest()
