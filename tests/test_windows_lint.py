"""Synthetic-only controls for the Windows source audit; no game data."""
import importlib.util
from pathlib import Path

spec = importlib.util.spec_from_file_location('windows_lint', Path(__file__).resolve().parents[1] / 'tools/pc/windows_lint.py')
w = importlib.util.module_from_spec(spec)
spec.loader.exec_module(w)


def put(root, name, text):
    p = root / name
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(text)


def test_header_boundary(tmp_path):
    put(tmp_path, 'src/pc/win/native.c', '#include <windows.h>\n')
    put(tmp_path, 'src/pc/runtime/bad.c', '/* #include <windows.h> */\n# include "Windows.h"\n')
    issues = w.findings(tmp_path)
    assert len(issues) == 1 and 'windows-header' in issues[0]


def test_pointer_casts_and_alias(tmp_path):
    put(tmp_path, 'src/pc/runtime/bad.c', '''
long a = (long)p;
unsigned long b = (unsigned long)(&x);
typedef unsigned long Address;
Address c = (Address)p;
long d = (long \\
)p;
''')
    issues = w.findings(tmp_path)
    assert len(issues) == 4 and all('llp64-long' in i for i in issues)


def test_long_long_and_noncode(tmp_path):
    put(tmp_path, 'include/good.h', '''
/* (long)p */
const char *message = "(unsigned long)p";
unsigned long long a = (unsigned long long)p;
long long b = (long long)off;
long long address = 0;
void *p = (void *)address;
''')
    assert not w.findings(tmp_path)


def test_review_is_exact_and_counted(tmp_path, monkeypatch):
    name = 'src/pc/runtime/a.c'
    line = 'long n = (long)sizeof(int);'
    monkeypatch.setattr(w, 'REVIEWED', {(name, line): (1, 'bounded scalar')})
    put(tmp_path, name, line)
    assert not w.findings(tmp_path)
    put(tmp_path, name, line + '\n' + line)
    assert len(w.findings(tmp_path)) == 1
    put(tmp_path, name, 'long n = (long)ptr;')
    assert len(w.findings(tmp_path)) == 1


def test_long_back_to_pointer(tmp_path):
    put(tmp_path, 'src/pc/runtime/bad.c', 'unsigned long address = 0;\nvoid *p = (void *)address;\n')
    issues = w.findings(tmp_path)
    assert len(issues) == 1 and 'converted to pointer' in issues[0]
