"""Generated asm ownership and pruning, using invented split outputs."""
import json
import subprocess

import pytest

from tools import split_asm


@pytest.mark.parametrize("legacy_stamp", [True, False])
def test_prune_only_obsolete_generated_asm(tmp_path, monkeypatch, capsys, legacy_stamp):
    root = tmp_path
    asm_dir = root / "asm/us/main"
    asm_dir.mkdir(parents=True)
    subprocess.run(["git", "init", "-q", str(root)], check=True)
    (root / ".gitignore").write_text("/asm/\n")
    obsolete = asm_dir / "old.s"
    retained = asm_dir / "current.s"
    tracked = asm_dir / "handwritten.s"
    notes = asm_dir / "notes.txt"
    outside = root / "asm/us/logo/other.s"
    outside.parent.mkdir()
    for path in (obsolete, retained, tracked, notes, outside):
        path.write_text("original\n")
    subprocess.run(["git", "-C", str(root), "add", "-f", str(tracked)], check=True)
    stamp = asm_dir / ".splat-stamp"
    stamp.write_text("" if legacy_stamp else json.dumps([obsolete.name, retained.name, tracked.name]))
    unowned = asm_dir / "unowned.s"
    if not legacy_stamp:
        unowned.write_text("added after the previous split\n")

    def fake_split(*args, **kwargs):
        retained.write_text("current split\n")

    monkeypatch.setattr(split_asm.split, "main", fake_split)
    split_asm.split_asm("main.yaml", asm_dir, root)

    assert not obsolete.exists()
    assert retained.read_text() == "current split\n"
    assert tracked.read_text() == notes.read_text() == outside.read_text() == "original\n"
    assert json.loads(stamp.read_text()) == [retained.name]
    assert capsys.readouterr().out.splitlines() == ["split_asm: would remove asm/us/main/old.s"]
    if not legacy_stamp:
        assert unowned.read_text() == "added after the previous split\n"
