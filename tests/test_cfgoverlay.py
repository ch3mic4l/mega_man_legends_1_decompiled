"""tools/cfgoverlay.py (m7-cfgsplit1): a tracked config with an untracked overlay of per-day choices. The merge (mappings key by key, other
values replace), a missing overlay = the tracked values, a broken or chained one an error, `show`, `diff`, and `set-pane` (the writer
.team/orch/lane4-switch.sh uses: one pane line updated or added, comments kept). Temp files only."""
import subprocess
import sys
from pathlib import Path

import pytest
import yaml

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import cfgoverlay as co  # noqa: E402

TOOL = ROOT / "tools" / "cfgoverlay.py"
TRACKED = "root: ..\noverlay: local/s.local.yaml\nprompt_extra: x\npanes:\n  a: {model: opus, lane: l1, sections: [Coder rules]}\n  b: {model: codex, roles: [review]}\n"


def run(*args):
    return subprocess.run([sys.executable, str(TOOL), *map(str, args)], capture_output=True, text=True)


@pytest.fixture
def cfg(tmp_path):
    (tmp_path / "config" / "local").mkdir(parents=True)
    p = tmp_path / "config" / "s.yaml"
    p.write_text(TRACKED)
    return p


def test_merge_is_key_by_key_for_mappings_and_replaces_anything_else():
    base = {"a": {"x": 1, "y": [1, 2], "z": {"k": 1}}, "b": 2}
    assert co.merge(base, {"a": {"y": [3], "z": {"j": 2}, "w": None}, "c": 3}) == \
        {"a": {"x": 1, "y": [3], "z": {"k": 1, "j": 2}, "w": None}, "b": 2, "c": 3}
    assert co.merge(base, {"a": 5})["a"] == 5 and base["a"]["y"] == [1, 2]          # the base is not changed


def test_a_missing_overlay_is_the_tracked_values_and_a_present_one_is_laid_on_top(cfg):
    assert co.load(cfg) == yaml.safe_load(TRACKED)
    ov = cfg.parent / "local" / "s.local.yaml"
    ov.write_text("panes:\n  a: {enabled: false}\n  c: {model: neon}\n")
    got = co.effective(cfg)
    assert "overlay" not in got and got["prompt_extra"] == "x"
    assert got["panes"] == {"a": {"model": "opus", "lane": "l1", "sections": ["Coder rules"], "enabled": False},
                            "b": {"model": "codex", "roles": ["review"]}, "c": {"model": "neon"}}
    assert co.load(cfg, overlay=False) == yaml.safe_load(TRACKED)
    ov.write_text("")
    assert co.load(cfg) == yaml.safe_load(TRACKED)


@pytest.mark.parametrize("text, why", [("panes: [unclosed", "not YAML"), ("- a\n", "not a mapping"), ("overlay: x.yaml\n", "one level only")])
def test_a_broken_or_chained_overlay_is_an_error(cfg, text, why):
    (cfg.parent / "local" / "s.local.yaml").write_text(text)
    with pytest.raises(co.OverlayError, match=why):
        co.load(cfg)
    r = run("show", cfg)
    assert r.returncode == 2 and why in r.stderr


def test_show_and_diff(cfg, tmp_path):
    (cfg.parent / "local" / "s.local.yaml").write_text("panes:\n  a: {model: codex}\n")
    r = run("show", cfg, "--json")
    assert r.returncode == 0 and '"model": "codex"' in r.stdout and '"overlay"' not in r.stdout
    flat = tmp_path / "flat.yaml"
    flat.write_text(yaml.safe_dump(co.effective(cfg)))
    r = run("diff", cfg, flat)
    assert r.returncode == 0 and "the same effective config" in r.stdout
    flat.write_text(TRACKED.replace("overlay: local/s.local.yaml\n", ""))
    r = run("diff", cfg, flat)
    assert r.returncode == 1 and "panes.a.model: 'codex' != 'opus'" in r.stdout and "1 difference(s)" in r.stdout


def test_set_pane_updates_a_line_keeps_its_comment_and_adds_missing_panes(cfg):
    ov = cfg.parent / "local" / "s.local.yaml"
    ov.write_text("# head\npanes:\n  a: {model: opus, enabled: true}   # why a\n  b: {model: codex}\n\nother: 1\n")
    assert run("set-pane", cfg, "a", "model=neon").returncode == 0
    text = ov.read_text()
    assert "  a: {model: neon, enabled: true}   # why a\n" in text and text.startswith("# head\n") and "other: 1" in text
    assert run("set-pane", cfg, "c", "model=opus", "enabled=false").returncode == 0
    got = yaml.safe_load(ov.read_text())
    assert got["panes"]["c"] == {"model": "opus", "enabled": False} and got["other"] == 1 and got["panes"]["b"] == {"model": "codex"}
    assert co.effective(cfg)["panes"]["a"]["lane"] == "l1"                          # the tracked keys stay


def test_set_pane_writes_a_new_overlay_and_refuses_what_it_cannot_edit(cfg, tmp_path):
    ov = cfg.parent / "local" / "s.local.yaml"
    assert run("set-pane", cfg, "a", "model=neon").returncode == 0                  # no overlay yet: written with a panes: block
    assert yaml.safe_load(ov.read_text()) == {"panes": {"a": {"model": "neon"}}}
    ov.write_text("panes:\n  a:\n    model: opus\n")                                 # a block mapping: by hand
    r = run("set-pane", cfg, "a", "model=neon")
    assert r.returncode == 2 and "by hand" in r.stderr and ov.read_text() == "panes:\n  a:\n    model: opus\n"
    assert run("set-pane", cfg, "a", "model").returncode == 2                        # not KEY=VALUE
    plain = tmp_path / "plain.yaml"
    plain.write_text("panes: {}\n")
    r = run("set-pane", plain, "a", "model=x")
    assert r.returncode == 2 and "names no overlay" in r.stderr
