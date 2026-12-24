"""Negative controls for the game replay reader. Actual game twins run via fsr_play.py."""
from pathlib import Path
import sys
from types import SimpleNamespace

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/pc"))
import fsr_play as play  # noqa: E402


def test_replay_evidence(monkeypatch):
    sp = play.sp
    monkeypatch.setattr(sp, "probe", lambda *args: (120, {"demo": 100}, 100))
    shown = "pc_game: dumped the window of vblank 100 (640x480, scale 1) to out\n"
    pages = ("00000000",)*512
    row = (1, "cd_finish", 50, 0, 0, pages)
    chain = [(0, "main", 0, 0, 0, pages), row]
    passes = [(i, "ok") for i in range(1, 302)]
    video = "pc_game: video=offscreen renderer=vulkan (CPU)\n"
    text = video + shown + "gpu_select: renderer=vulkan (CPU) frames=0 commands=1076 fallbacks=0\n"
    args = SimpleNamespace(scheme="1.0", sheets=None)

    def trial(**fault):
        def run(*params, **kwargs):
            on = params[4].endswith("-fsr1")
            result = dict(name="demo", ok=True, text=text, passes=passes, chain=chain, trace_wrong=[],
                          sound=(200000, "ok"), line=lambda: "test", window=lambda v: (640, 480, bytes([int(on)])))
            if on:
                result.update(fault)
            return SimpleNamespace(**result)
        monkeypatch.setattr(sp, "Run", run)
        play.replay(args, "demo", [{"name": "demo"}], [], [])

    trial()
    for bad, message in [
        (dict(text=text.replace(video, "")), "expected one offscreen"),
        (dict(text=video+text), "expected one offscreen"),
        (dict(text=text.replace(video, "pc_game: video=offscreen renderer=software startup=default\n")), "expected one offscreen"),
        (dict(text=text+"pc_game: Vulkan cannot start: lost\n"), "validation"),
        (dict(text=text+"pc_game: Vulkan stopped: lost\n"), "validation"),
        (dict(text=text+"pc_game: FSR 1 unavailable\n"), "validation"),
        (dict(text=text+"pc_game: --option graphics.upscaler has no effect\n"), "validation"),
        (dict(text=text+shown), "dumps"),
        (dict(text=text+"pc_game: dumped the window ?"), "dumps"),
        (dict(text=text.replace(shown, "")), "dumps"),
        (dict(text=text+"VUID-"), "validation"),
        (dict(text=text.replace("fallbacks=0", "fallbacks=1")), "renderer fallback"),
        (dict(chain=[]), "missing CD"),
        (dict(chain=[chain[0], (2, *row[1:])]), "bad checkpoint"),
        (dict(chain=[chain[0], (*row[:5], pages[:-1])]), "bad checkpoint"),
        (dict(chain=[chain[0], (*row[:5], ("?",)+pages[1:])]), "bad checkpoint"),
        (dict(chain=[chain[0], (*row[:5], ("12345678",)+pages[1:])]), "checkpoint 1 differs"),
        (dict(sound=None), "no sound file"),
        (dict(passes=passes[:-1]), "shorter run"),
        (dict(passes=[*passes[:22], (23, "bad"), *passes[23:]]), "first differing pass 23"),
        (dict(window=lambda v: None), "missing or wrong"),
        (dict(window=lambda v: (640, 480, b"\0")), "no visible FSR"),
    ]:
        with pytest.raises(sp.Problem, match=message):
            trial(**bad)
