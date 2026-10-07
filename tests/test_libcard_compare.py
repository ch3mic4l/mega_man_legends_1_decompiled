"""tools/pc/libcard_compare.py: the return values of two sets of retained captures, compared step by step and classed by function
(finding 6 of the T1 review: "343 of 343 returns equal" was wrong; the real comparison is 302 of 343, the rest classified). No game data:
the logs are the synthetic ones of tests/test_redux_libcard.py."""
import re
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tests"))
import libcard_compare as lc  # noqa: E402
import redux_libcard as rl  # noqa: E402
import test_redux_libcard as t  # noqa: E402


def capture(tmp_path, name, variants, edits=None):
    """A directory of synthetic logs; `edits` {(variant, tag): new return} rewrites the `ret` line of that step."""
    d = tmp_path / name
    d.mkdir()
    for v in variants:
        pl = t.plan(v)
        text = t.good_log(pl)
        for (ev, tag), val in (edits or {}).items():
            if ev != v:
                continue
            lines = text.splitlines()
            k = t.step_number(pl, next(p["case"] for p in pl if p["tag"] == tag), tag)
            lo, hi = t.step_ranges(lines)[k]
            i = next(j for j in range(lo, hi) if lines[j].startswith("ret "))
            lines[i] = re.sub(r"ret 1 [0-9a-f]{8}", f"ret 1 {val:08x}", lines[i])
            text = "\n".join(lines) + "\n"
        (d / f"{v}.log").write_text(text)
    return d


@pytest.fixture(autouse=True)
def plan_symbols(monkeypatch):
    t.ADDR.clear()
    names = {s["fn"] for v in lc.DEFAULT_VARIANTS for s in rl.make_steps(v)}
    t.ADDR.update({n: 0x80070000 + 4 * i for i, n in enumerate(sorted(names))})
    # the plan resolved on the built ELF and the stub is, here, the synthetic one the logs were made from
    monkeypatch.setattr(rl, "capture_plan", lambda variant, only=None: t.plan(variant, only))


def test_identical_sets_have_no_difference(tmp_path, capsys):
    a, b = capture(tmp_path, "a", ["present"]), capture(tmp_path, "b", ["present"])
    assert lc.main([str(a), str(b), "--variant", "present"]) == 0
    out = capsys.readouterr().out
    n = len(rl.make_steps("present"))
    assert f"libcard-compare: {n} steps, {n} equal, 0 undefined, 0 timing, 0 mask, 0 other" in out


def test_differences_are_classed_by_the_function_that_returned_them(tmp_path, capsys):
    a = capture(tmp_path, "a", ["present", "loadq"])
    b = capture(tmp_path, "b", ["present", "loadq"], {("present", "StartPAD"): 0x10000, ("present", "VSync-1"): 0x1234,
                                                      ("loadq", "wait-load-1a"): 0x11, ("present", "_new_card"): 0x10})
    code = lc.main([str(a), str(b), "--variant", "present", "--variant", "loadq"])
    out = capsys.readouterr().out
    assert code == 0
    assert "present init/StartPAD StartPAD: A 0x1 B 0x10000 [undefined]" in out
    assert re.search(r"present idle/VSync-1 VSync: A 0x[0-9a-f]+ B 0x1234 \[timing\]", out)
    assert re.search(r"loadq loadq/wait-load-1a r_wait_all: A 0x[0-9a-f]+ B 0x11 \[mask\]", out)
    assert "_new_card" in out
    last = out.strip().splitlines()[-1]
    assert re.fullmatch(r"libcard-compare: \d+ steps, \d+ equal, (\d+) undefined, 1 timing, 1 mask, 0 other", last) and "0 undefined" not in last


def test_a_difference_in_any_other_function_is_a_failure(tmp_path, capsys):
    a, b = capture(tmp_path, "a", ["present"]), capture(tmp_path, "b", ["present"], {("present", "InitCARD"): 7})
    assert lc.main([str(a), str(b), "--variant", "present"]) == 1
    out = capsys.readouterr().out
    assert "InitCARD" in out and "[other]" in out and out.strip().splitlines()[-1].endswith("1 other")


def test_a_missing_log_a_step_list_that_is_not_the_plans_or_a_malformed_log_is_exit_2(tmp_path, capsys):
    a = capture(tmp_path, "a", ["present"])
    (tmp_path / "b").mkdir()
    assert lc.main([str(a), str(tmp_path / "b"), "--variant", "present"]) == 2
    b = capture(tmp_path, "c", ["present"])
    lines = (b / "present.log").read_text().splitlines()
    (b / "present.log").write_text("\n".join(lines[:60]) + "\n")
    assert lc.main([str(a), str(b), "--variant", "present"]) == 2
    (b / "present.log").write_text("nonsense line\n")
    assert lc.main([str(a), str(b), "--variant", "present"]) == 2
    assert "setup error" in capsys.readouterr().err


def edit_step_line(path, tag, fn=None, args=None, delay=None):
    """Rewrites the `step <tag> fn=.. args=.. delay=..` line of one step of a retained log."""
    lines = path.read_text().splitlines()
    k = next(i for i, ln in enumerate(lines) if ln.startswith(f"step {tag} "))
    m = re.fullmatch(r"step (\S+) fn=([0-9a-f]+) args=([0-9a-f,]+) delay=(\d+)", lines[k])
    assert m, lines[k]
    lines[k] = f"step {m.group(1)} fn={fn or m.group(2)} args={args or m.group(3)} delay={m.group(4) if delay is None else delay}"
    path.write_text("\n".join(lines) + "\n")


def test_a_different_function_under_the_planned_name_is_a_setup_error(tmp_path, capsys):
    # the review's case: StartPAD's call replaced by another address and an arbitrary return: it must not be exempted as `undefined`
    a, b = capture(tmp_path, "a", ["present"]), capture(tmp_path, "b", ["present"], {("present", "StartPAD"): 0x12345678})
    edit_step_line(b / "present.log", "StartPAD", fn="deadbeef")
    assert lc.main([str(a), str(b), "--variant", "present"]) == 2
    err = capsys.readouterr().err
    assert "setup error" in err and "StartPAD" in err and "identity" in err
    # the other side too
    assert lc.main([str(b), str(a), "--variant", "present"]) == 2


def test_changed_arguments_or_delay_are_a_setup_error(tmp_path, capsys):
    pl = t.plan("present")
    step = next(p for p in pl if p["fname"] == "_card_info")
    args = ",".join(t.hx(x) for x in ([a for a in step["args"]] + [0] * 4)[:4])
    other = ",".join(t.hx(x ^ 0x10) for x in ([a for a in step["args"]] + [0] * 4)[:4])
    assert other != args
    a = capture(tmp_path, "a", ["present"])
    b = capture(tmp_path, "b", ["present"])
    edit_step_line(b / "present.log", step["tag"], args=other)
    assert lc.main([str(a), str(b), "--variant", "present"]) == 2
    assert "setup error" in capsys.readouterr().err
    c = capture(tmp_path, "c", ["present"])
    edit_step_line(c / "present.log", step["tag"], delay=step.get("delay", 0) + 1)
    assert lc.main([str(a), str(c), "--variant", "present"]) == 2
    assert "setup error" in capsys.readouterr().err


def test_a_descriptor_argument_that_is_not_the_last_opens_return_is_a_setup_error(tmp_path, capsys):
    pl = t.plan("present")
    step = next(p for p in pl if p.get("fd") and p["fname"] in ("read", "write", "close"))
    pos, _key = rl.fd_spec(step["fd"])
    log = capture(tmp_path, "a", ["present"]) / "present.log"
    lines = log.read_text().splitlines()
    k = next(i for i, ln in enumerate(lines) if ln.startswith(f"step {step['tag']} "))
    m = re.fullmatch(r"(step \S+ fn=[0-9a-f]+ args=)([0-9a-f,]+)( delay=\d+)", lines[k])
    cells = m.group(2).split(",")
    cells[pos - 1] = "00000063"
    lines[k] = m.group(1) + ",".join(cells) + m.group(3)
    log.write_text("\n".join(lines) + "\n")
    assert lc.main([str(log.parent), str(capture(tmp_path, "b", ["present"])), "--variant", "present"]) == 2
    assert "descriptor" in capsys.readouterr().err


def test_a_plan_that_cannot_be_resolved_is_a_setup_error(tmp_path, capsys, monkeypatch):
    a, b = capture(tmp_path, "a", ["present"]), capture(tmp_path, "b", ["present"])

    def no_elf(variant, only=None):
        raise rl.SetupError("build/us/main.elf is missing: run `make` first")
    monkeypatch.setattr(rl, "capture_plan", no_elf)
    assert lc.main([str(a), str(b), "--variant", "present"]) == 2
    assert "run `make` first" in capsys.readouterr().err
