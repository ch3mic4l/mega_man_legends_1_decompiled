"""Keep farm job placement with the scheduler."""

import re
import subprocess
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
NODE_OPTION = re.compile(rb"(?<![\w-])--node(?![\w-])")


def test_tools_have_no_farm_host_selection_option():
    files = subprocess.check_output(
        ["git", "ls-files", "-z", "--cached", "--others", "--exclude-standard", "--", "tools/"],
        cwd=ROOT,
    )
    offenders = []
    for name in sorted(set(files.split(b"\0")) - {b""}):
        path = ROOT / name.decode(errors="surrogateescape")
        if path.is_file() and not path.is_symlink() and NODE_OPTION.search(path.read_bytes()):
            offenders.append(str(path.relative_to(ROOT)))
    assert not offenders, "farm placement belongs to the scheduler: " + ", ".join(offenders)
