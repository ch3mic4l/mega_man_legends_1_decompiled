"""tools/pc/win/win_check.sh: the folder on the PC (WIN_DIR) becomes the programs' root with its drive (m7-win20a); the programs' imports and
the DLLs beside them (m7-winvk20a); every listing, table and folder it cannot read is a FAIL (m7-winvk20afix1). Stub toolchain, no build."""
import os
import shutil
import subprocess
import sys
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


def check(tmp_path, tables, dlls=(), change=None, build=False):
    """win_check.sh on stub programs: `tables` gives each program's imports (None: objdump cannot read them; 'elf': not a PE image);
    `change` gives other contents for the files of the stub toolchain (None: no such file)."""
    script = tmp_path / 'tools/pc/win/win_check.sh'
    script.parent.mkdir(parents=True)
    shutil.copy(ROOT / 'tools/pc/win/win_check.sh', script)
    for name, text in ({
        'build/us/main.elf': 'x', 'objdiff.json': 'x', 'bin/.sdl3-src.sha256': 'x', 'py': '#!/bin/sh\nexit 0\n',
        'mingw/usr/bin/x86_64-w64-mingw32-gcc': '#!/bin/sh\nexit 0\n',
        # `objdump -f|-p FILE`: the stub program is its own answer
        'mingw/usr/bin/x86_64-w64-mingw32-objdump': '#!/bin/sh\ncase "$1" in -f) grep "file format" "$2";; -p) grep "DLL Name" "$2"; grep -q unreadable "$2" && exit 1; exit 0;; esac\n',
        'path/ninja': '#!/bin/sh\ncase "$*" in *"-t query"*) cat queries;; esac\nexit 0\n',
        'queries': 'all:\n  input: phony\n' + ''.join(f'    {p}\n' for p in tables) + '  outputs:\n'} | (change or {})).items():
        if text is None:
            continue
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
    run = subprocess.run(['bash', str(script), *(['--build'] if build else [])], env=env, capture_output=True, text=True, stdin=subprocess.DEVNULL)
    return run.returncode, run.stdout.strip().splitlines()[-1]


ONE, TWO = 'build/win/a.exe', 'build/win/release/pc_game.exe'


def test_system_imports_pass(tmp_path):
    # a DLL in a folder without a program (the tests' stand-in for the Vulkan loader) is not beside one
    assert check(tmp_path, {ONE: GOOD, TWO: GOOD}, ['build/win/vktest/vulkan-1.dll']) == (0, 'win-check: PASS (2 programs: a.exe pc_game.exe)')


@pytest.mark.parametrize('dll', ['vulkan-1.dll', 'VULKAN-1.DLL', 'libstdc++-6.dll', 'libwinpthread-1.dll', 'SDL3.dll'])
@pytest.mark.parametrize('where', [ONE, TWO])
def test_another_import_fails(tmp_path, dll, where):
    rc, line = check(tmp_path, {ONE: GOOD, TWO: GOOD} | {where: (*GOOD, dll)})
    assert rc == 1 and line == f'win-check: FAIL (imports outside the DLLs every Windows has: {Path(where).name}: {dll.lower()})'


@pytest.mark.parametrize('table', [None, (), ('USER32.dll',)], ids=['objdump fails', 'empty list', 'no kernel32: a cut list'])
def test_an_unread_import_table_fails(tmp_path, table):
    rc, line = check(tmp_path, {ONE: GOOD, TWO: table})
    assert rc == 1 and 'pc_game.exe: no import table read' in line


def test_a_dll_beside_a_program_fails(tmp_path):
    rc, line = check(tmp_path, {ONE: GOOD, TWO: GOOD}, ['build/win/release/Vulkan-1.DLL'])
    assert rc == 1 and line == 'win-check: FAIL (a DLL beside the programs: build/win/release/Vulkan-1.DLL)'


def test_another_format_and_no_programs_fail(tmp_path):
    rc, line = check(tmp_path / 'elf', {ONE: GOOD, TWO: 'elf'})
    assert rc == 1 and line == 'win-check: FAIL (not a PE x86-64 image: build/win/release/pc_game.exe)'
    rc, line = check(tmp_path / 'none', {})
    assert rc == 1 and line == "win-check: FAIL (the build's all target lists no programs)"


# --- one tool fails, the others work (m7-winvk20afix1) ------------------------------------------------------------------

def failing(name, when, before=''):
    """A stand-in for a system tool: `before` and exit 1 when its arguments match `when`, else the real tool."""
    return {f'path/{name}': f'#!/bin/bash\n[[ "$*" == {when} ]] && {{ printf "{before}"; exit 1; }}\nexec {shutil.which(name)} "$@"\n'}


@pytest.mark.parametrize('when, where', [('*build/win/release/*', 'build/win/release'), ('*build/win/\\ *', 'build/win'), ('*', 'build/win')],
                         ids=['the last folder', 'the first folder', 'every folder'])
@pytest.mark.parametrize('before', ['', 'a.exe\\npc_game.exe\\n'], ids=['no output', 'some output'])
def test_a_folder_find_cannot_list_fails(tmp_path, when, where, before):
    rc, line = check(tmp_path, {ONE: GOOD, TWO: GOOD}, change=failing('find', when, before))
    assert rc == 1 and line == f'win-check: FAIL (cannot list the folder {where})'


def test_an_empty_listing_fails(tmp_path):
    """`find` says 0 and lists nothing, or not the program that must be there."""
    for i, text in enumerate(('', 'echo other.exe\n')):
        rc, line = check(tmp_path / str(i), {ONE: GOOD, TWO: GOOD}, change={'path/find': '#!/bin/sh\n' + text})
        assert rc == 1 and line == 'win-check: FAIL (cannot list the folder build/win)'


@pytest.mark.skipif(os.geteuid() == 0, reason='root reads every folder')
def test_a_folder_without_read_permission_fails(tmp_path):
    """The review's case: the program is read by its name, its folder cannot be listed."""
    folder = tmp_path / 'build/win/release'
    stub = f'#!/bin/sh\ncase "$*" in *"-t query"*) cat queries; chmod 311 {folder};; esac\nexit 0\n'
    try:
        rc, line = check(tmp_path, {ONE: GOOD, TWO: GOOD}, change={'path/ninja': stub})
    finally:
        folder.chmod(0o755)
    assert rc == 1 and line == 'win-check: FAIL (cannot list the folder build/win/release)'


def test_a_list_of_programs_ninja_cannot_give_fails(tmp_path):
    """ninja fails after it has named a program; ninja's list has no end."""
    stub = '#!/bin/sh\ncase "$*" in *"-t query"*) cat queries; exit 1;; esac\nexit 0\n'
    rc, line = check(tmp_path / 'fails', {ONE: GOOD}, change={'path/ninja': stub})
    assert rc == 1 and line == "win-check: FAIL (ninja cannot list the build's all target)"
    for i, text in enumerate(('', f'all:\n  input: phony\n    {ONE}\n')):
        rc, line = check(tmp_path / str(i), {ONE: GOOD}, change={'queries': text})
        assert rc == 1 and line == "win-check: FAIL (the list of the build's all target is not whole)"


def test_a_failing_awk_fails(tmp_path):
    rc, line = check(tmp_path / 'list', {ONE: GOOD}, change=failing('awk', '*outputs:*', f'{ONE}\\n'))
    assert rc == 1 and line == "win-check: FAIL (the list of the build's all target is not whole)"
    rc, line = check(tmp_path / 'table', {ONE: GOOD}, change=failing('awk', '*DLL\\ Name:*', 'kernel32.dll\\n'))
    assert rc == 1 and 'a.exe: no import table read' in line


def test_a_program_objdump_cannot_open_fails(tmp_path):
    """objdump fails on its header after printing the right format; and a program of the list that is not there."""
    stub = '#!/bin/sh\necho "file format pei-x86-64"\nexit 1\n'
    rc, line = check(tmp_path / 'fails', {ONE: GOOD}, change={'mingw/usr/bin/x86_64-w64-mingw32-objdump': stub})
    assert rc == 1 and line == f'win-check: FAIL (not a PE x86-64 image: {ONE})'
    rc, line = check(tmp_path / 'gone', {ONE: GOOD}, change={'queries': f'all:\n  input: phony\n    {ONE}\n    {TWO}\n  outputs:\n'})
    assert rc == 1 and line == f'win-check: FAIL (not a PE x86-64 image: {TWO})'


INPUTS = ('build/us/main.elf', 'objdiff.json', 'bin/.sdl3-src.sha256')


@pytest.mark.parametrize('name, text', [*((name, text) for name in INPUTS for text in (None, '')), ('mingw/usr/bin/x86_64-w64-mingw32-gcc', None)])
def test_a_missing_or_empty_input_fails(tmp_path, name, text):
    rc, line = check(tmp_path, {ONE: GOOD}, change={name: text})
    assert rc == 2 and line.startswith('win-check: FAIL (')


@pytest.mark.parametrize('build', [False, True])
def test_a_failing_configure_or_build_fails(tmp_path, build):
    tag = 'win' if build else 'win-check'
    rc, line = check(tmp_path / 'configure', {ONE: GOOD}, change={'py': '#!/bin/sh\nexit 1\n'}, build=build)
    assert (rc, line) == (1, f'{tag}: FAIL (configure_win.py)')
    rc, line = check(tmp_path / 'ninja', {ONE: GOOD}, change={'path/ninja': '#!/bin/sh\nexit 1\n'}, build=build)
    assert (rc, line) == (1, f'{tag}: FAIL (ninja -f build/win/build.ninja)')


def test_two_programs_of_one_folder_name_its_dll_once(tmp_path):
    rc, line = check(tmp_path, {ONE: GOOD, 'build/win/c.exe': GOOD}, ['build/win/x y.dll'])
    assert rc == 1 and line == 'win-check: FAIL (a DLL beside the programs: build/win/x y.dll)'


def test_a_list_without_the_release_program_fails(tmp_path):
    rc, line = check(tmp_path, {ONE: GOOD})
    assert rc == 1 and line == f"win-check: FAIL ({TWO} is not in the build's all target)"


def test_a_warning_of_objdump_is_an_unread_table(tmp_path):
    """objdump says 0 and gives a good list, but warns that it stopped early."""
    stub = '#!/bin/sh\ncase "$1" in -f) echo "file format pei-x86-64";; -p) echo "DLL Name: KERNEL32.dll"; echo "warning: section cut" >&2;; esac\n'
    rc, line = check(tmp_path, {ONE: GOOD, TWO: GOOD}, change={'mingw/usr/bin/x86_64-w64-mingw32-objdump': stub})
    assert rc == 1 and 'pc_game.exe: no import table read' in line


def test_a_program_that_is_not_whole_fails(tmp_path):
    """The real reader on every program of the list: the stubs are no whole programs; and one that ends without a word."""
    py = f'#!/bin/sh\ncase "$1" in */dist.py) shift; exec {sys.executable} {ROOT}/tools/pc/dist.py "$@";; esac\nexit 0\n'
    rc, line = check(tmp_path / 'real', {ONE: GOOD, TWO: GOOD}, change={'py': py})
    assert rc == 1 and line == f'win-check: FAIL (a program is not whole: dist: REFUSED: {ONE}: not an x86-64 ELF or PE executable)'
    rc, line = check(tmp_path / 'dies', {ONE: GOOD, TWO: GOOD}, change={'py': '#!/bin/sh\ncase "$1" in */dist.py) exit 1;; esac\nexit 0\n'})
    assert rc == 1 and line.startswith('win-check: FAIL (a program is not whole')
