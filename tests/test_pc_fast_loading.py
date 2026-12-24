"""Exercise the load boundary and presentation policy with synthetic drive and audio events."""
import subprocess
from pathlib import Path

import pytest

from tools.pc import fast_loading as tool


def test_load_boundary(tmp_path):
    root = Path(__file__).resolve().parents[1]
    source = tmp_path / "load.c"
    source.write_text(r"""
#include <assert.h>
#include "fast_loading.h"
#include "options/option_table.h"
static int requested;
int pc_option(PcOptionId id) { assert(id == PC_OPT_FAST_LOADING); return requested; }
#include "cd_drive.h"
#include "cdqueue.h"
#include "cpu_time.h"
#include "snd.h"

u8 D_80098788;
s16 Fade_timer[1];
static int busy = 1, music, cpu = 1, seek, writes;
static PcCdStats stats;

int pc_cpu_time_enabled(void) { return cpu; }
void pc_cpu_time_enable(int on) { cpu = on; ++writes; }
int pc_cd_set_seek_bit(int on) { int old = seek; seek = on; ++writes; return old; }
s32 Cd_is_busy(void) { return busy; }
int pc_snd_seq_playing(s32 a, s32 b) { assert(!a && !b); return music; }
void pc_cd_get_stats(PcCdStats *out) { *out = stats; }

int main(void) {
    pc_fast_loading_pass(1, 0);
    requested = 1;
    pc_fast_loading_pass(2, 0);
    assert(!pc_fast_loading_skip() && !writes);
    pc_fast_loading_pass(3, 0);
    pc_fast_loading_pass(1, 1);
    pc_fast_loading_pass(2, 1);
    assert(!pc_fast_loading_skip() && !writes);
    pc_fast_loading_pass(3, 1);
    pc_fast_loading_pass(1, 3);
    assert(!cpu && seek && pc_fast_loading_skip());
    requested = 0;
    pc_fast_loading_pass(2, 3);
    assert(writes == 2 && pc_fast_loading_skip());
    busy = 0;
    assert(!pc_fast_loading_skip());
    busy = 1;
    D_80098788 = 1;
    assert(!pc_fast_loading_skip());
    D_80098788 = 0;
    Fade_timer[0] = 1;
    assert(!pc_fast_loading_skip());
    Fade_timer[0] = 0;
    music = 1;
    assert(!pc_fast_loading_skip());
    music = 0;
    assert(pc_fast_loading_skip());
    ++stats.xa_to_sink;
    assert(!pc_fast_loading_skip());
    pc_fast_loading_pass(2, 3);
    pc_fast_loading_pass(2, 3);
    assert(!pc_fast_loading_skip());
    pc_fast_loading_pass(3, 3);
    assert(cpu && !seek && writes == 4 && !pc_fast_loading_skip());
    pc_fast_loading_pass(2, 3);
    assert(!pc_fast_loading_skip() && writes == 4);
    pc_fast_loading_pass(3, 3);
    cpu = 0;
    seek = 1;
    requested = 1;
    pc_fast_loading_pass(2, 3);
    assert(pc_fast_loading_skip());
    pc_fast_loading_pass(0, 0);
    assert(!cpu && seek && !pc_fast_loading_skip());
}
""")
    exe = tmp_path / "load"
    subprocess.run(["gcc", "-std=gnu17", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC",
                    "-Iinclude", "-Isrc/pc/cd", "-Isrc/pc/runtime", "-Isrc/pc/features",
                    source, "src/pc/features/fast_loading.c", "-o", exe], cwd=root, check=True)
    subprocess.run([exe], check=True)


WAIT = "pc_game: fast wait begin at pass=700 cd=9\n"
IMAGE = bytes(i * 7 % 251 for i in range(0x1D00))


def judged(tmp_path, monkeypatch, a=IMAGE, b=IMAGE, logs=("pc_game: play\n", WAIT), hows=("game.fast_loading=off", "game.fast_loading=on"), write=True):
    """compare() on two made-up saves; the program is any file."""
    (tmp_path / "game").write_text("the program")
    monkeypatch.setattr(tool, "PROGRAM", tmp_path / "game")
    monkeypatch.setattr(tool, "card_image", lambda path: Path(path).read_bytes())
    sides = []
    for name, image, log, how in zip(("off", "on"), (a, b), logs, hows):
        card = tmp_path / name
        if not write:
            card.write_bytes(image)
        began = tool.Started(card)
        if write:
            card.write_bytes(image)
        sides.append(tool.side(name, [how], log, card, began))
    guard = tool.Guard("fast_loading", "saved bytes")
    tool.compare(*sides, guard, "stage4")
    return guard.done(["stage4"])


def test_equal_saves_are_counted_and_each_part_is_looked_at(tmp_path, monkeypatch):
    size = 12 + 4 + 10 + 3 + 5 + 2 + 0x124 + 0x80 + 0x100
    assert judged(tmp_path, monkeypatch) == f"fast_loading: compared {size} saved bytes in 1 pairs"
    for name, start, end in tool.SAVED:
        for at in (start, end - 1):
            with pytest.raises(RuntimeError, match=f"different saved {name}$"):
                judged(tmp_path, monkeypatch, b=IMAGE[:at] + bytes([IMAGE[at] ^ 1]) + IMAGE[at + 1:])


@pytest.mark.parametrize("says, changes", [
    ("missing or empty", dict(a=b"", b=b"")),
    ("the off side has .* saved bytes of", dict(a=IMAGE[:0x400], b=IMAGE[:0x400])),
    ("the on side has .* saved bytes of", dict(b=IMAGE[:-1])),
    ("one value throughout", dict(a=bytes(0x1D00), b=bytes(0x1D00))),
    ("in the log of the on side", dict(logs=("pc_game: play\n", "pc_game: play\n"))),
    ("not of the off side", dict(logs=(WAIT, WAIT))),
    ("the same run as the off side", dict(hows=("game.fast_loading=on",) * 2)),
    ("older than the run", dict(write=False)),
    ("fell back: .*has no effect", dict(logs=("pc_game: play\n", WAIT + "pc_game: --option game.fast_loading has no effect: x\n"))),
])
def test_saves_that_prove_nothing_are_refused(tmp_path, monkeypatch, says, changes):
    with pytest.raises(tool.Refused, match=says):
        judged(tmp_path, monkeypatch, **changes)


@pytest.mark.parametrize("argv, legs, missing", [
    ([], ["first door"], None), (["--later"], ["first door", "stage4", "later"], None),
    ([], [], "first door"), (["--later"], ["first door"], "stage4, later"), (["--later"], ["first door", "stage4"], "later"),
])
def test_the_last_line_needs_every_leg(tmp_path, monkeypatch, capsys, argv, legs, missing):
    """The review's finding (m7-fastload20a r1, 3): equal at the first door says nothing of stage 4 and of a later save."""
    monkeypatch.setattr(tool, "first_door", lambda guard: guard.count.update({k: 5 for k in legs if k == "first door"}))
    monkeypatch.setattr(tool, "later", lambda folder, guard: guard.count.update({k: 5 for k in legs if k != "first door"}))
    monkeypatch.chdir(tmp_path)
    (tmp_path / "build/pc").mkdir(parents=True)
    if missing:
        with pytest.raises(tool.Refused, match=f"nothing was compared: {missing}$"):
            tool.main(argv)
        assert "compared" not in capsys.readouterr().out
    else:
        tool.main(argv)
        assert capsys.readouterr().out == f"fast_loading: compared {5 * len(legs)} saved bytes in {len(legs)} pairs\n"


def program(path, body):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(body)
    path.chmod(0o755)
    return path


# It also writes the Jev log the tool hashes.
SAYS = 'while [ $# -gt 0 ]; do [ "$1" = --jev-log ] && echo x > "$2"; shift; done\necho "pc_game: saved x result 0"\necho "seq 0/0 playing 1"\necho "stage=0 win=19 area=1 "\n'


@pytest.mark.parametrize("child", ["first game", "first statecmp", "timed game", "later statecmp", "later look", "none"])
def test_each_child_that_fails_ends_the_tool(tmp_path, monkeypatch, child):
    """One child at a time ends with 3, after it said everything a good one says."""
    def code(name):
        return 3 if name == child else 0

    monkeypatch.chdir(tmp_path)
    (tmp_path / "build/pc/cards").mkdir(parents=True)
    monkeypatch.setattr(tool, "PROGRAM", program(tmp_path / "first", f"#!/bin/sh\n{SAYS}exit {code('first game')}\n"))
    program(tmp_path / "build/pc/pc_game", f'#!/bin/sh\nall="$*"\necho "pc_game: main state 3 step 0 at pass=7 x stage=4 "\n{SAYS}'
            f"case \"$all\" in *--save-at*) exit {code('timed game')};; *) exit {code('later look')};; esac\n")
    monkeypatch.setattr(tool, "side", lambda *a: None)
    monkeypatch.setattr(tool, "compare", lambda *a: None)

    def first():
        program(tmp_path / "tools/statecmp.py", f"import sys; sys.exit({code('first statecmp')})\n")
        tool.first_door(None)

    def timed():
        tool.run(Path("build/pc/loads"), "off", False, [], 5, False)

    def later():
        program(tmp_path / "tools/statecmp.py", f"import sys; sys.exit({code('later statecmp')})\n")
        spawned = {p: (3, 0, 0.0) for p in (7, 32811, 32812)}
        monkeypatch.setattr(tool, "walk", lambda *a: [])
        monkeypatch.setattr(tool, "run", lambda *a: (spawned, "log", type("Card", (), {"output": "card"})()))
        tool.later(Path("build/pc/loads"), None)

    step = {"first": first, "timed": timed, "later": later}
    if child == "none":
        for go in step.values():
            go()
        return
    with pytest.raises((subprocess.CalledProcessError, RuntimeError), match="exit status 3|exit 3"):
        step[child.split()[0]]()
