"""The overlay-unit validators of the farm and swarm tools accept a descriptive stem, lower_snake, at most 64 characters
(m7-filenames1fix1, review finding 2 of m7-filenames1 r1; the 64-character cap is a path-safety bound the orchestrator accepted on
review finding 2 of m7-filenames1fix1, 2026-12-21): `shl_02/aimed_shot` as well as the address stems `st05/text`,
`st0b/text_80101270`, and still refuse a path separator, `..`, a dot, an empty stem, a stem over 64 characters and upper-case or
other characters. One pattern in seven places: each is read from its file
and checked against the same table (the shell ones by bash's own `[[ =~ ]]`)."""
import re
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "swarm"))
import autodecomp_farm  # noqa: E402
import pkgcheck  # noqa: E402

SHELL = ["tools/swarm/famverify.sh", "tools/swarm/permfarm.sh", "tools/swarm/privelf.sh", "tools/swarm/payloadcheck.sh",
         "tools/swarm/swarm.sh"]
GOOD = ["shl_02/aimed_shot", "shl_04/follow_effect", "support/support_screen", "st00/scene_cues", "st01/title_screen",
        "st05/text", "st0b/text_80101270", "st00/text_8010A9C8", "st03/a", "st04/gate_tour_actors", "st05/x2_y", "st05/" + "a" * 64]
BAD = ["", "st05/", "st05", "st05/../text", "st05/..", "st05/a/b", "st05/a.c", "st05/.hidden", "st05/Aimed_shot", "st05/aimedShot",
       "st05/9lives", "st05/_x", "st05/aimed-shot", "st05/aimed shot", "st05/text\n", "st05/text_8010A9C8x", "main/camera",
       "logo/text", "st5/text", "ST05/text", "/st05/text", "st05//text", "st05/" + "a" * 65]


def shell_pattern(path):
    """The ERE of the script's item check (`... =~ ERE ]]` on the line naming shl_)."""
    text = (ROOT / path).read_text()
    found = re.findall(r"=~ (\^\(st\[0-9a-f\]\{2\}[^ ]*\$) \]\]", text)
    assert len(found) == 1, f"{path}: {len(found)} item patterns"
    return found[0]


def test_one_pattern_everywhere():
    pats = {p: shell_pattern(p) for p in SHELL}
    assert len(set(pats.values())) == 1, pats
    ere = next(iter(pats.values()))
    assert ere == "^" + pkgcheck.ITEM.pattern + "$" == "^" + autodecomp_farm.ITEM_RE.pattern + "$"


@pytest.mark.parametrize("item", GOOD)
def test_python_validators_accept_lower_snake_at_most_64_characters(item):
    assert pkgcheck.ITEM.fullmatch(item) and autodecomp_farm.ITEM_RE.fullmatch(item)


@pytest.mark.parametrize("item", BAD)
def test_python_validators_refuse_all_else_and_over_64_characters(item):
    assert not pkgcheck.ITEM.fullmatch(item) and not autodecomp_farm.ITEM_RE.fullmatch(item)


def bash_match(ere, items):
    """[bool] of bash `[[ item =~ ere ]]` for each item (one bash child; its own exit status checked)."""
    script = 're=$1; shift; for i in "$@"; do if [[ $i =~ $re ]]; then echo 1; else echo 0; fi; done'
    r = subprocess.run(["bash", "-c", script, "_", ere, *items], capture_output=True, text=True)
    assert r.returncode == 0, r.stderr
    out = r.stdout.split()
    assert len(out) == len(items), r.stdout
    return [x == "1" for x in out]


@pytest.mark.parametrize("path", SHELL)
def test_shell_validators(path):
    ere = shell_pattern(path)
    assert bash_match(ere, GOOD) == [True] * len(GOOD)
    assert bash_match(ere, BAD) == [False] * len(BAD)


def test_pkgcheck_refuses_an_unsafe_item_before_reading_the_package(tmp_path):
    for item in BAD:
        with pytest.raises(pkgcheck.Refused, match="not an overlay file"):
            pkgcheck.check_package(str(tmp_path), str(ROOT), "func_80100000", item)
