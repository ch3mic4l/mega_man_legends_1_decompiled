"""Links pc_game once more with a probe in it: the one linker behind skip_compare.py, skip_prompt_shots.py and scene_compare.py."""
import os
from pathlib import Path
import subprocess
import tempfile

from pc import release_check as release


def link(source, program, wraps, flags):
    """Build pc_game, then `program`: pc_game's own link command with `source` and the wraps added. Two of these at once in one tree are
    fine: each links in a folder of its own and puts the finished program in place in one step, so another run that starts it meanwhile
    gets the old one or the new one, never half of one."""
    release.build()
    lines = subprocess.check_output(['ninja', '-f', 'build/pc/build.ninja', '-t', 'commands', 'build/pc/pc_game'], cwd=release.ROOT, text=True)
    command = lines.splitlines()[-1]
    if command.count('-o build/pc/pc_game ') != 1:
        raise ValueError('unexpected pc_game link rule')
    with tempfile.TemporaryDirectory(prefix='link-', dir=release.ROOT / 'build/pc') as folder:
        out = Path(folder).relative_to(release.ROOT)
        subprocess.run(['gcc', *flags, '-c', source, '-o', str(out / 'probe.o')], cwd=release.ROOT, check=True)
        extra = ' '.join('-Wl,--wrap=' + w for w in wraps)
        subprocess.run(command.replace('-o build/pc/pc_game ', f'-o {out}/probe {out}/probe.o {extra} '), shell=True, cwd=release.ROOT, check=True)
        os.replace(release.ROOT / out / 'probe', program)
