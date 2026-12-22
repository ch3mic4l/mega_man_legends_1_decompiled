"""tools/pc/win/win_check.sh: the folder on the PC (WIN_DIR) becomes the programs' root with its drive (m7-win20a). Stub toolchain, no build."""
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
