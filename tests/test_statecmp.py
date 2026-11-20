"""tools/statecmp.py: state, checkpoint and line summaries of two synthetic captures (no game data)."""
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import statecmp as sc  # noqa: E402


KEYS7 = "shared (7): pass, stage, area, hp, zenny_raw, flag521, rand_calls; only in A: none; only in B: none"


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
    assert f"Keys: {KEYS7}" in out and "Equal: 6 of 7; differ (1): hp 80 -> 62" in out
    assert "State identity: holds" in out


def test_state_identity_fails_outside_the_allowed_set_and_allow_widens_it(tmp_path, capsys):
    a = capture(tmp_path / "a.jev", (1, 5))
    b = capture(tmp_path / "b.jev", (1, 5), zenny_raw=90, rand_calls=7)
    assert sc.main(["state", f"{a}@3", f"{b}@3"]) == 1
    out = capsys.readouterr().out
    assert "differ (2): zenny_raw 100 -> 90, rand_calls 1003 -> 7" in out and "fails: zenny_raw differs" in out
    assert sc.main(["state", f"{a}@3", f"{b}@3", "--allow", "zenny_raw,rand_calls"]) == 0
    assert sc.main(["state", f"{a}@3", f"{b}@3", "--drop", "zenny_raw"]) == 0
    assert "dropped (--drop): zenny_raw" in capsys.readouterr().out


def test_state_defaults_to_the_end_lines_and_a_one_sided_key_fails_unless_dropped(tmp_path, capsys):
    a = capture(tmp_path / "a.jev", (1, 5), end=6, extra="wrcut=0")
    b = capture(tmp_path / "b.jev", (1, 5), end=6)
    assert sc.main(["state", str(a), str(b)]) == 0
    out = capsys.readouterr().out
    assert "end line (pass 6)" in out and "only in A: none" in out
    assert sc.main(["state", f"{a}@5", f"{b}@5"]) == 1                                   # a field B lacks is missing evidence
    out = capsys.readouterr().out
    assert "only in A: wrcut" in out and "State identity: fails: wrcut on one side only" in out
    assert sc.main(["state", f"{a}@5", f"{b}@5", "--drop", "wrcut"]) == 0                 # an explicit exclusion, shown
    assert "dropped (--drop): wrcut" in capsys.readouterr().out


def test_a_pass_the_capture_does_not_hold_is_refused_with_its_neighbours(tmp_path, capsys):
    # segroute111 review: a trace sampled every two passes cited for an odd pass
    a = capture(tmp_path / "final1/probe.log", (100, 120), step=2, end=121)
    b = capture(tmp_path / "run-x/card-attack.jev", (100, 120))
    assert sc.main(["state", f"{a}@111", f"{b}@111"]) == 1
    err = capsys.readouterr().err
    assert "pass 111 is not sampled (nearest samples 110, 112; samples 100..120, end line at 121)" in err
    assert sc.main(["checkpoints", str(a), str(b), "--pass", "110", "--pass", "111"]) == 1
    out = capsys.readouterr().out
    assert f"| 110 | exact | exact | {KEYS7} | none | holds |" in out
    assert "| 111 | not sampled | exact | - | - | - |" in out and "final1/probe.log: pass 111 is not sampled" in out
    assert sc.main(["checkpoints", str(a), str(b), "--pass", "110"]) == 0


def test_checkpoints_flag_an_identity_failure_per_pass(tmp_path, capsys):
    a = capture(tmp_path / "a.jev", (1, 9))
    b = capture(tmp_path / "b.jev", (1, 9), f=lambda p: {"area": 2} if p > 5 else {"hp": 60})
    assert sc.main(["checkpoints", str(a), str(b), "--pass", "4", "--pass", "8"]) == 1
    out = capsys.readouterr().out
    assert f"| 4 | exact | exact | {KEYS7} | hp 80 -> 60 | holds |" in out
    assert f"| 8 | exact | exact | {KEYS7} | area 1 -> 2 | fails: area differs outside the allowed set (hp, pass, rand_calls) |" in out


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
    assert "| same | 50 | 50 | 50 | 0 | 0 | 50 | 0 | none | units5 (A only), wrcut (A only) |" in out
    assert "| turns | 50 | 50 | 50 | 0 | 0 | 29 | 21 | 30: area | units5 (A only), wrcut (A only) |" in out
    assert "statecmp: note: only-a only in A" in out and "stdout" not in out
    assert sc.main(["lines", str(tmp_path / "k80/same.jev"), str(tmp_path / "knew/same.jev"), "--drop", "units5,wrcut"]) == 0
    assert "| same | 50 | 50 | 50 | 0 | 0 | 50 | 0 | none | none |" in capsys.readouterr().out


def test_usage_errors_exit_2(tmp_path, capsys):
    empty = tmp_path / "e.log"
    empty.write_text("nothing\n")
    a = capture(tmp_path / "a.jev", (1, 2))
    assert sc.main(["state", str(empty), str(a)]) == 2
    assert sc.main(["state", str(tmp_path / "gone.jev"), str(a)]) == 2
    assert sc.main(["lines", str(tmp_path), str(a)]) == 2
    assert sc.main(["state", f"{a}@end", f"{a}@1"]) == 1                                   # no end line: refused like a missing pass
    assert "no `end` line" in capsys.readouterr().err


def test_a_field_missing_on_one_side_fails_the_identity_in_both_modes(tmp_path, capsys):
    # m7-retrolint4 review, finding 4: `S pass=3 stage=5 hp=80` against `S pass=3 hp=80` printed holds and exited 0
    a, b = tmp_path / "a.log", tmp_path / "b.log"
    a.write_text("S pass=3 stage=5 hp=80\n")
    b.write_text("S pass=3 hp=80\n")
    assert sc.main(["state", f"{a}@3", f"{b}@3"]) == 1
    out = capsys.readouterr().out
    assert "Keys: shared (2): pass, hp; only in A: stage; only in B: none" in out
    assert "State identity: fails: stage on one side only" in out and "holds" not in out
    assert sc.main(["checkpoints", str(a), str(b), "--pass", "3"]) == 1
    out = capsys.readouterr().out
    assert "| 3 | exact | exact | shared (2): pass, hp; only in A: stage; only in B: none | none | fails: stage on one side only" in out
    assert sc.main(["state", f"{b}@3", f"{a}@3"]) == 1 and "only in B: stage" in capsys.readouterr().out
    b.write_text("S pass=3 hp=80 stage=5 rand_calls=9\n")                                  # an allowed key may be one-sided
    assert sc.main(["state", f"{a}@3", f"{b}@3"]) == 0


def test_raw_equality_compares_the_text_and_tokens_are_counted_apart(tmp_path, capsys):
    # m7-retrolint4 review, finding 6: one extra space between two fields counted as a raw match
    for side, sep in (("a", " "), ("b", "  ")):
        (tmp_path / side).mkdir()
        (tmp_path / side / "r.jev").write_text(f"S pass=1 stage=5{sep}hp=80\nS pass=2 stage=5 hp=80\nS pass=3 stage=5 hp=80 note\n")
    (tmp_path / "b/r.jev").write_text((tmp_path / "b/r.jev").read_text().replace("hp=80 note", "hp=80"))
    assert sc.main(["lines", str(tmp_path / "a"), str(tmp_path / "b")]) == 0
    out = capsys.readouterr().out
    assert "| equal raw (text) | equal tokens |" in out
    assert "| r | 3 | 3 | 3 | 1 | 3 | 3 | 0 | none | none |" in out                        # raw: pass 2 only; tokens: all three


def test_missing_or_unreadable_inputs_never_pass(tmp_path, capsys):
    a = capture(tmp_path / "a.jev", (1, 3))
    locked = capture(tmp_path / "locked.jev", (1, 3))
    locked.chmod(0)
    try:
        for argv in (["state", str(locked), str(a)], ["state", str(a), str(tmp_path / "gone.jev")],
                     ["checkpoints", str(a), str(locked), "--pass", "1"], ["checkpoints", str(tmp_path / "gone.jev"), str(a), "--pass", "1"],
                     ["lines", str(a), str(locked)], ["lines", str(tmp_path / "gone.jev"), str(a)],
                     ["state", str(tmp_path), str(a)]):                                     # a folder where a capture belongs
            assert sc.main(argv) == 2, argv
    finally:
        locked.chmod(0o644)
    (tmp_path / "x").mkdir()
    (tmp_path / "y").mkdir()
    capture(tmp_path / "x/one.jev", (1, 3))
    capture(tmp_path / "y/other.jev", (1, 3))
    assert sc.main(["lines", str(tmp_path / "x"), str(tmp_path / "y")]) == 2                # no capture in common: nothing compared
    assert sc.main(["lines", str(tmp_path / "x"), str(tmp_path / "nope")]) == 2
    assert "holds" not in capsys.readouterr().out


def test_endpoints_without_fields_are_no_evidence(tmp_path, capsys):
    # m7-retrolint4fix review, finding 4: `end complete` on both sides printed "State identity: holds" and exited 0
    a, b = tmp_path / "a.log", tmp_path / "b.log"
    for f in (a, b):
        f.write_text("S pass=1 stage=5 hp=80\nend complete\n")
    assert sc.main(["state", str(a), str(b)]) == 2
    assert "A's state line has no field" in capsys.readouterr().err
    for f in (a, b):                                                    # only allowed keys shared: still nothing proven
        f.write_text("end pass=9 hp=80 rand_calls=3\n")
    assert sc.main(["state", str(a), str(b)]) == 2
    assert "no shared key outside the allowed set" in capsys.readouterr().err
    assert sc.main(["state", f"{a}@end", f"{b}@end", "--drop", "stage"]) == 2
    a.write_text("S pass=1 stage=5 hp=80\n")
    b.write_text("S pass=1 stage=5 hp=80\n")
    assert sc.main(["checkpoints", str(a), str(b), "--pass", "1", "--drop", "stage,hp,pass"]) == 2
    assert sc.main(["checkpoints", str(a), str(b), "--pass", "1"]) == 0                  # the baseline holds


def test_lines_with_disjoint_passes_compare_nothing_and_fail(tmp_path, capsys):
    # m7-retrolint4fix review, finding 4: same-name captures sampled at disjoint passes exited 0 after comparing zero rows
    capture(tmp_path / "a/r.jev", (1, 9), step=2)
    capture(tmp_path / "b/r.jev", (2, 10), step=2)
    assert sc.main(["lines", str(tmp_path / "a"), str(tmp_path / "b")]) == 2
    err = capsys.readouterr().err
    assert "r: no pass sampled by both (A 1..9, B 2..10)" in err and "nothing compared" in err
    assert sc.main(["lines", str(tmp_path / "a/r.jev"), str(tmp_path / "b/r.jev")]) == 2
    capture(tmp_path / "b/r.jev", (1, 9), step=2)
    assert sc.main(["lines", str(tmp_path / "a"), str(tmp_path / "b")]) == 0
    assert sc.main(["lines", str(tmp_path / "a"), str(tmp_path / "b"), "--drop", "pass,stage,area,hp,zenny_raw,flag521,rand_calls"]) == 2


def test_undecodable_state_lines_are_errors_and_raw_equality_is_bytes(tmp_path, capsys):
    # m7-retrolint4fix review, finding 5: lines with distinct invalid bytes 0xff and 0xfe were each one raw match after replacement
    for side, bad in (("a", b"\xff"), ("b", b"\xfe")):
        (tmp_path / side).mkdir()
        (tmp_path / side / "r.jev").write_bytes(b"S pass=1 stage=5 hp=80 tag=" + bad + b"\n")
    assert sc.main(["lines", str(tmp_path / "a"), str(tmp_path / "b")]) == 2
    assert "r.jev:1: a state line is not UTF-8" in capsys.readouterr().err
    (tmp_path / "a/r.jev").write_bytes(b"pc_game: \xff noise outside the state lines\nS pass=1 stage=5 hp=80\r\n")
    (tmp_path / "b/r.jev").write_bytes(b"S pass=1 stage=5 hp=80\n")
    assert sc.main(["lines", str(tmp_path / "a"), str(tmp_path / "b")]) == 0               # the line end is not part of the line
    assert "| r | 1 | 1 | 1 | 1 | 1 | 1 | 0 | none | none |" in capsys.readouterr().out


def _bad(path, kind):
    """Turn `path` into a missing, empty, unreadable or undecodable input."""
    if kind == "missing":
        path.unlink()
    elif kind == "empty":
        path.write_text("")
    elif kind == "unreadable":
        path.chmod(0)
    else:
        path.write_bytes(path.read_bytes().replace(b"stage=5", b"stage=\xff", 1))


SLOTS = [  # (command, which side is bad, folders?)
    ("state", 0, False), ("state", 1, False), ("checkpoints", 0, False), ("checkpoints", 1, False),
    ("lines", 0, False), ("lines", 1, False), ("lines", 0, True), ("lines", 1, True),
]


@pytest.mark.parametrize("kind", ["missing", "empty", "unreadable", "undecodable"])
@pytest.mark.parametrize("cmd,side,folders", SLOTS)
def test_every_input_slot_fails_on_a_bad_value(tmp_path, capsys, cmd, side, folders, kind):
    files = [capture(tmp_path / s / "r.jev", (1, 5), end=5) for s in ("a", "b")]
    args = [str(f.parent) if folders else str(f) for f in files]
    extra = ["--pass", "3"] if cmd == "checkpoints" else []
    assert sc.main([cmd, *args, *extra]) == 0                                               # the clean baseline
    _bad(files[side], kind)
    try:
        assert sc.main([cmd, *args, *extra]) != 0
    finally:
        if files[side].exists():
            files[side].chmod(0o644)
    if folders and kind != "undecodable":                                                   # the folder itself: missing or unreadable
        d = files[side].parent
        d.chmod(0)
        try:
            assert sc.main([cmd, *args, *extra]) != 0
        finally:
            d.chmod(0o755)


@pytest.mark.parametrize("cmd", ["state", "checkpoints", "lines"])
def test_an_empty_value_is_no_evidence(tmp_path, capsys, cmd):
    # m7-retrolint4fix2 review, finding 6: two `end pass=1 stage=` endpoints printed "State identity: holds" and exited 0
    a, b = tmp_path / "a.log", tmp_path / "b.log"
    a.write_text("S pass=1 stage=5 hp=80\nend pass=1 stage=\n")
    b.write_text("S pass=1 stage=9 hp=80\nend pass=1 stage=\n")
    argv = {"state": [str(a), str(b)], "checkpoints": [str(a), str(b), "--pass", "1"], "lines": [str(a), str(b)]}[cmd]
    assert sc.main([cmd, *argv]) == 2
    assert f"{a}:2: a state field with an empty key or value (stage=)" in capsys.readouterr().err
    a.write_text("S pass=1 =5 hp=80\n")                                  # an empty key too
    assert sc.main([cmd, *argv]) == 2 and f"{a}:1: a state field with an empty key" in capsys.readouterr().err
    a.write_text("S pass=x stage=5\n")                                   # and a sample without a numeric pass
    assert sc.main([cmd, *argv]) == 2 and f"{a}:1: an `S` sample with no numeric pass" in capsys.readouterr().err


def test_the_first_output_line_is_the_advisory(tmp_path, capsys):
    a, b = capture(tmp_path / "a.log", (1, 3), end=3), capture(tmp_path / "b.log", (1, 3), end=3)
    assert sc.main(["state", str(a), str(b)]) == 0
    assert capsys.readouterr().out.splitlines()[0] == "statecmp: advisory: no finding is not proof; the reviewer and the gate decide"


# The live `pieces` wear (user 2026-11-19, m7-e7retire1): allowed only with equal saved piece bytes and every child passing.
PIECES_A = "p29:-512:512:236,p79:-1024:5632:75"
PIECES_B = "p29:-512:512:256,p79:-1024:5632:35"


def mcd(path, poke=None, seal=True):
    """A synthetic one-save card (no game data): a directory frame, a patterned image, sealed; `poke` {offset: byte} first."""
    sys.path.insert(0, str(ROOT / "tools/pc"))
    import savesum_check as sums
    c = bytearray(131072)
    c[128] = 0x51
    c[138:138 + 19] = b"BASLUS-00603-DASH01"
    image = bytearray((i * 13 + 7) & 255 for i in range(sums.IMAGE))
    for off, val in (poke or {}).items():
        image[off] = val
    c[8192:8192 + len(image)] = sums.seal(image) if seal else image
    path.write_bytes(bytes(c))
    return path


def ruling_inputs(tmp_path, kids=("child-a", "child-b"), passed=None, dirty=(), poke_b=None, seal_b=True, start=None):
    """`start` {child: "old" | "none"}: that child's row records the old card's sha256, or no start-card identity."""
    import hashlib
    import json
    import yaml
    old = mcd(tmp_path / "old.mcd")
    new = mcd(tmp_path / "new.mcd", {0x1CC: 0x50, **(poke_b or {})}, seal=seal_b)     # life differs; outside the piece block
    digest = {c: hashlib.sha256(p.read_bytes()).hexdigest() for c, p in (("new", new), ("old", old))}
    man = tmp_path / "m.yaml"
    man.write_text(yaml.safe_dump({"milestones": [{"id": "the-card", "start": "card-x"}] +
                                   [{"id": k, "start": "the-card"} for k in kids] + [{"id": "other", "start": "card-x"}]}))
    passed = {k: True for k in kids} if passed is None else passed
    res = tmp_path / "results.json"
    res.write_text(json.dumps({"revision": "abc123", "dirty": list(dirty),
                               "results": [{"id": k, "pass": v, **({} if (start or {}).get(k) == "none" else
                                                                         {"start_card_sha256": digest[(start or {}).get(k, "new")]})}
                                           for k, v in passed.items()]}))
    a = capture(tmp_path / "a/probe.log", (10, 20), hp=62, pieces=PIECES_A)
    b = capture(tmp_path / "b/probe.log", (10, 20), pieces=PIECES_B)
    flags = ["--cards", str(old), str(new), "--children", str(res), "--card", "the-card", "--manifest", str(man)]
    return a, b, flags


def test_pieces_ruling_allows_the_wear_with_equal_saved_bytes_and_children(tmp_path, capsys):
    a, b, flags = ruling_inputs(tmp_path)
    assert sc.main(["state", f"{a}@15", f"{b}@15", *flags]) == 0
    out = capsys.readouterr().out
    assert "State identity: holds (differences only in the allowed set: hp, pass, rand_calls, pieces)" in out
    assert "pieces ruling (user 2026-11-19): holds: saved piece bytes +0x480..+0x127f equal in both cards; all 2 children" in out
    assert "each started from NEW (sha256 " in out
    assert sc.main(["checkpoints", str(a), str(b), "--pass", "12", "--pass", "18", *flags]) == 0
    assert "| holds |" in capsys.readouterr().out


def test_pieces_without_the_ruling_inputs_still_fails(tmp_path, capsys):
    a, b, _ = ruling_inputs(tmp_path)
    assert sc.main(["state", f"{a}@15", f"{b}@15"]) == 1
    out = capsys.readouterr().out
    assert "fails: pieces differs outside the allowed set (hp, pass, rand_calls)" in out
    assert "not applied: no --cards/--children/--card given" in out
    assert sc.main(["state", f"{a}@15", f"{b}@15", "--allow", "hp,pass,rand_calls,pieces"]) == 2       # no shortcut
    assert "--allow pieces" in capsys.readouterr().err


@pytest.mark.parametrize("case, why", [
    ({"poke_b": {0x492: 0}}, "saved piece bytes differ at 1 offset(s) of +0x480..+0x127f (first +0x492)"),
    ({"poke_b": {0x127F: 0}}, "saved piece bytes differ at 1 offset(s) of +0x480..+0x127f (first +0x127f)"),
    ({"passed": {"child-a": True, "child-b": False}}, "children not replayed: failed: child-b"),
    ({"passed": {"child-a": True}}, "children not replayed: not run: child-b"),
    ({"kids": ()}, "no entry of"),
    ({"dirty": ("docs/x.md",)}, "the run's tree was dirty (docs/x.md)"),
    # m7-e7retire1fix: a clean run with every child passing, but from the old card (or recording no start card), grants nothing
    ({"start": {"child-a": "old", "child-b": "old"}}, "children not replays of NEW (new.mcd, sha256 "),
    ({"start": {"child-b": "old"}}, "started from another card: child-b ("),
    ({"start": {"child-a": "none"}}, "no start-card identity recorded: child-a"),
])
def test_pieces_ruling_refused_cases(tmp_path, capsys, case, why):
    a, b, flags = ruling_inputs(tmp_path, **case)
    assert sc.main(["state", f"{a}@15", f"{b}@15", *flags]) == 1
    out = capsys.readouterr().out
    assert "fails: pieces differs outside the allowed set (hp, pass, rand_calls)" in out and why in out


def test_pieces_ruling_input_errors_exit_2(tmp_path, capsys):
    a, b, flags = ruling_inputs(tmp_path, seal_b=False)
    assert sc.main(["state", f"{a}@15", f"{b}@15", *flags]) == 2                 # an unsealed card is no evidence
    assert "checksums are invalid" in capsys.readouterr().err
    assert sc.main(["state", f"{a}@15", f"{b}@15", *flags[:3]]) == 2              # --cards alone
    assert "needs all of" in capsys.readouterr().err


def test_pieces_ruling_never_excuses_another_field(tmp_path, capsys):
    a, b, flags = ruling_inputs(tmp_path)
    b.write_text(b.read_text().replace("zenny_raw=100", "zenny_raw=99"))
    assert sc.main(["state", f"{a}@15", f"{b}@15", *flags]) == 1
    assert "fails: zenny_raw differs outside the allowed set (hp, pass, rand_calls, pieces)" in capsys.readouterr().out
