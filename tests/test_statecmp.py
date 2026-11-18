"""tools/statecmp.py: state, checkpoint and line summaries of two synthetic captures (no game data)."""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import statecmp as sc  # noqa: E402


def line(kind, p, **kv):
    extra = kv.pop("extra", "")
    base = {"pass": p, "stage": 5, "area": 1, "hp": 80, "zenny_raw": 100, "flag521": 1, "rand_calls": 1000 + p}
    base.update(kv)
    return f"{kind} " + " ".join(f"{k}={v}" for k, v in base.items()) + (" " + extra if extra else "") + "\n"


def capture(path, passes, step=1, end=None, f=None, **kv):
    """A jev-like capture: two non-state lines, `S` lines over passes A..B every `step`, then an optional `end` line."""
    text = "jev 1 mode=replay backend=pc\npc_game: noise\n"
    for p in range(passes[0], passes[1] + 1, step):
        text += line("S", p, **{**kv, **(f(p) if f else {})})
    if end is not None:
        text += line("end", end, extra="errors=0 reason=run_ended")
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text)
    return path


def test_state_counts_tokens_keys_and_repeats_and_names_the_replay(tmp_path, capsys):
    # segroute113fix review: 73 tokens with flag521 twice are 72 keys; the `S` marker is not a field
    a = capture(tmp_path / "run-abc/card-attack.jev", (10, 20), extra="flag521=1")
    b = capture(tmp_path / "rp62/probe.log", (10, 20), hp=62, extra="flag521=1")
    assert sc.main(["state", f"{a}@15", f"{b}@15"]) == 0
    out = capsys.readouterr().out
    assert "replay `run-abc/card-attack`" in out and "replay `rp62/probe`" in out
    assert "pass 15 (exact sample)" in out
    assert "A: 8 key=value tokens, 7 distinct keys (repeated: flag521 x2, same value)" in out
    assert "Shared keys compared: 7" in out and "Equal: 6 of 7; differ (1): hp 80 -> 62" in out
    assert "State identity: holds" in out


def test_state_identity_fails_outside_the_allowed_set_and_allow_widens_it(tmp_path, capsys):
    a = capture(tmp_path / "a.jev", (1, 5))
    b = capture(tmp_path / "b.jev", (1, 5), zenny_raw=90, rand_calls=7)
    assert sc.main(["state", f"{a}@3", f"{b}@3"]) == 1
    out = capsys.readouterr().out
    assert "differ (2): zenny_raw 100 -> 90, rand_calls 1003 -> 7" in out and "fails: zenny_raw differs" in out
    assert sc.main(["state", f"{a}@3", f"{b}@3", "--allow", "zenny_raw,rand_calls"]) == 0
    assert sc.main(["state", f"{a}@3", f"{b}@3", "--drop", "zenny_raw"]) == 0
    assert "dropped: zenny_raw" in capsys.readouterr().out


def test_state_defaults_to_the_end_lines_and_lists_one_sided_keys(tmp_path, capsys):
    a = capture(tmp_path / "a.jev", (1, 5), end=6, extra="wrcut=0")
    b = capture(tmp_path / "b.jev", (1, 5), end=6)
    assert sc.main(["state", str(a), str(b)]) == 0
    out = capsys.readouterr().out
    assert "end line (pass 6)" in out and "only in A (not compared): none" in out
    assert sc.main(["state", f"{a}@5", f"{b}@5"]) == 0
    assert "only in A (not compared): wrcut" in capsys.readouterr().out


def test_a_pass_the_capture_does_not_hold_is_refused_with_its_neighbours(tmp_path, capsys):
    # segroute111 review: a trace sampled every two passes cited for an odd pass
    a = capture(tmp_path / "final1/probe.log", (100, 120), step=2, end=121)
    b = capture(tmp_path / "run-x/card-attack.jev", (100, 120))
    assert sc.main(["state", f"{a}@111", f"{b}@111"]) == 1
    err = capsys.readouterr().err
    assert "pass 111 is not sampled (nearest samples 110, 112; samples 100..120, end line at 121)" in err
    assert sc.main(["checkpoints", str(a), str(b), "--pass", "110", "--pass", "111"]) == 1
    out = capsys.readouterr().out
    assert "| 110 | exact | exact | 7 | rand_calls 1110 -> 1110" not in out and "| 110 | exact | exact | 7 | none | holds |" in out
    assert "| 111 | not sampled | exact | - | - | - |" in out and "final1/probe.log: pass 111 is not sampled" in out
    assert sc.main(["checkpoints", str(a), str(b), "--pass", "110"]) == 0


def test_checkpoints_flag_an_identity_failure_per_pass(tmp_path, capsys):
    a = capture(tmp_path / "a.jev", (1, 9))
    b = capture(tmp_path / "b.jev", (1, 9), f=lambda p: {"area": 2} if p > 5 else {"hp": 60})
    assert sc.main(["checkpoints", str(a), str(b), "--pass", "4", "--pass", "8"]) == 1
    out = capsys.readouterr().out
    assert "| 4 | exact | exact | 7 | hp 80 -> 60 | holds |" in out and "| 8 | exact | exact | 7 | area 1 -> 2 | fails: area |" in out


def test_lines_pair_folders_by_replay_and_drop_one_sided_keys(tmp_path, capsys):
    # segroute113fix review: raw lines never match after a schema change; the counts come from the shared keys
    for side, extra in (("k80", "units5=0 wrcut=0"), ("knew", "")):
        capture(tmp_path / side / "same.jev", (1, 50), extra=extra)
        capture(tmp_path / side / "turns.jev", (1, 50), f=(lambda p: {"area": 9} if p >= 30 else {}) if side == "k80" else (lambda p: {}), extra=extra)
        (tmp_path / side / "same.log").write_text("pc_game: stdout only\n")          # beside the .jev: the .jev is the capture
    (tmp_path / "k80/stdout.log").write_text("no state lines\n")                          # skipped, not an error
    capture(tmp_path / "k80/only-a.jev", (1, 3))
    assert sc.main(["lines", str(tmp_path / "k80"), str(tmp_path / "knew")]) == 0
    out = capsys.readouterr().out
    assert "| same | 50 | 50 | 50 | 0 | 50 | 0 | none | units5 (A only), wrcut (A only) |" in out
    assert "| turns | 50 | 50 | 50 | 0 | 29 | 21 | 30: area | units5 (A only), wrcut (A only) |" in out
    assert "statecmp: note: only-a only in A" in out and "stdout" not in out
    assert sc.main(["lines", str(tmp_path / "k80/same.jev"), str(tmp_path / "knew/same.jev"), "--drop", "units5,wrcut"]) == 0
    assert "| same | 50 | 50 | 50 | 0 | 50 | 0 | none | none |" in capsys.readouterr().out


def test_usage_errors_exit_2(tmp_path, capsys):
    empty = tmp_path / "e.log"
    empty.write_text("nothing\n")
    a = capture(tmp_path / "a.jev", (1, 2))
    assert sc.main(["state", str(empty), str(a)]) == 2
    assert sc.main(["state", str(tmp_path / "gone.jev"), str(a)]) == 2
    assert sc.main(["lines", str(tmp_path), str(a)]) == 2
    assert sc.main(["state", f"{a}@end", f"{a}@1"]) == 1                                   # no end line: refused like a missing pass
    assert "no `end` line" in capsys.readouterr().err
