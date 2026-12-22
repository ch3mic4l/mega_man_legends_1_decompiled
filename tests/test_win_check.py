"""tools/pc/win/win_check.sh: the folder on the PC (WIN_DIR) becomes the programs' root with its drive (m7-win20a); the programs' imports and
the DLLs beside them (m7-winvk20a). Stub toolchain, no build."""
import os
import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]


@pytest.mark.parametrize('win_dir,want', [(r'C:\MML1\mml-x', 'C:/MML1/mml-x'), ('', None)])
def test_win_dir_keeps_its_drive(tmp_path, win_dir, want):
    script = tmp_path / 'tools/pc/win/win_check.sh'
    script.parent.mkdir(parents=True)
    shutil.copy(ROOT / 'tools/pc/win/win_check.sh', script)
    for name in ('build/us/main.elf', 'objdiff.json', 'bin/.sdl3-src.sha256', 'mingw/usr/bin/x86_64-w64-mingw32-gcc', 'py'):
        path = tmp_path / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text('#!/bin/sh\necho "args: $*"\nexit 1\n')     # `py` stands for configure_win.py: it prints its arguments and stops the script
        path.chmod(0o755)
    env = {k: v for k, v in os.environ.items() if not k.startswith('MML_')}
    env |= {'MML_MINGW': str(tmp_path / 'mingw'), 'PYTHON': str(tmp_path / 'py'), 'MML_WIN_DIR': win_dir}
    run = subprocess.run(['bash', str(script), '--build'], env=env, capture_output=True, text=True, stdin=subprocess.DEVNULL)
    args = next(line for line in run.stdout.splitlines() if line.startswith('args: ')).split()
    assert run.returncode == 1 and (args[args.index('--repo-root') + 1] if '--repo-root' in args else None) == want


GOOD = ('KERNEL32.dll', 'msvcrt.dll', 'USER32.dll')


def check(tmp_path, tables, dlls=()):
    """win_check.sh on stub programs: `tables` gives each program's imports (None: objdump cannot read them; 'elf': not a PE image)."""
    script = tmp_path / 'tools/pc/win/win_check.sh'
    script.parent.mkdir(parents=True)
    shutil.copy(ROOT / 'tools/pc/win/win_check.sh', script)
    for name, text in {
        'build/us/main.elf': '', 'objdiff.json': '', 'bin/.sdl3-src.sha256': '', 'py': '#!/bin/sh\nexit 0\n',
        'mingw/usr/bin/x86_64-w64-mingw32-gcc': '#!/bin/sh\nexit 0\n',
        # `objdump -f|-p FILE`: the stub program is its own answer
        'mingw/usr/bin/x86_64-w64-mingw32-objdump': '#!/bin/sh\ncase "$1" in -f) grep "file format" "$2";; -p) grep -q unreadable "$2" && exit 1; grep "DLL Name" "$2"; exit 0;; esac\n',
        'path/ninja': '#!/bin/sh\ncase "$*" in *"-t query"*) cat queries;; esac\nexit 0\n',
        'queries': 'all:\n  input: phony\n' + ''.join(f'    {p}\n' for p in tables) + '  outputs:\n'}.items():
        path = tmp_path / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)
        path.chmod(0o755)
    for name, imports in tables.items():
        path = tmp_path / name
        path.parent.mkdir(parents=True, exist_ok=True)
        lines = ['file format ' + ('elf64-x86-64' if imports == 'elf' else 'pei-x86-64')]
        lines += ['unreadable'] if imports is None else [f'\tDLL Name: {d}' for d in imports] if imports != 'elf' else []
        path.write_text('\n'.join(lines) + '\n')
    for name in dlls:
        (tmp_path / name).parent.mkdir(parents=True, exist_ok=True)
        (tmp_path / name).write_bytes(b'MZ')
    env = {k: v for k, v in os.environ.items() if not k.startswith('MML_')}
    env |= {'MML_MINGW': str(tmp_path / 'mingw'), 'PYTHON': str(tmp_path / 'py'), 'PATH': f"{tmp_path / 'path'}:{env['PATH']}"}
    run = subprocess.run(['bash', str(script)], env=env, capture_output=True, text=True, stdin=subprocess.DEVNULL)
    return run.returncode, run.stdout.strip().splitlines()[-1]


ONE, TWO = 'build/win/a.exe', 'build/win/release/b.exe'


def test_system_imports_pass(tmp_path):
    # a DLL in a folder without a program (the tests' stand-in for the Vulkan loader) is not beside one
    assert check(tmp_path, {ONE: GOOD, TWO: GOOD}, ['build/win/vktest/vulkan-1.dll']) == (0, 'win-check: PASS (2 programs: a.exe b.exe)')


@pytest.mark.parametrize('dll', ['vulkan-1.dll', 'VULKAN-1.DLL', 'libstdc++-6.dll', 'libwinpthread-1.dll', 'SDL3.dll'])
@pytest.mark.parametrize('where', [ONE, TWO])
def test_another_import_fails(tmp_path, dll, where):
    rc, line = check(tmp_path, {ONE: GOOD, TWO: GOOD} | {where: (*GOOD, dll)})
    assert rc == 1 and line == f'win-check: FAIL (imports outside the DLLs every Windows has: {Path(where).name}: {dll.lower()})'


@pytest.mark.parametrize('table', [None, ()], ids=['objdump fails', 'empty list'])
def test_an_unread_import_table_fails(tmp_path, table):
    rc, line = check(tmp_path, {ONE: GOOD, TWO: table})
    assert rc == 1 and 'b.exe: no import table read' in line


def test_a_dll_beside_a_program_fails(tmp_path):
    rc, line = check(tmp_path, {ONE: GOOD, TWO: GOOD}, ['build/win/release/Vulkan-1.DLL'])
    assert rc == 1 and line == 'win-check: FAIL (a DLL beside the programs: build/win/release/Vulkan-1.DLL)'


def test_another_format_and_no_programs_fail(tmp_path):
    rc, line = check(tmp_path / 'elf', {ONE: GOOD, TWO: 'elf'})
    assert rc == 1 and line == 'win-check: FAIL (not a PE x86-64 image: build/win/release/b.exe)'
    rc, line = check(tmp_path / 'none', {})
    assert rc == 1 and line == "win-check: FAIL (the build's all target lists no programs)"
