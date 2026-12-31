"""Negative controls for the game replay reader. Actual game twins run via fsr_play.py."""
from pathlib import Path
import sys
from types import SimpleNamespace

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/pc"))
import fsr_play as play  # noqa: E402


def test_replay_evidence(monkeypatch, tmp_path):
    sp = play.sp
    shown = "pc_game: dumped the window of vblank 100 (640x480, scale 1) to out\n"
    pages = ("00000000",)*512
    row = (1, "cd_finish", 50, 0, 0, pages)
    chain = [(0, "main", 0, 0, 0, pages), row]
    passes = [(i, "ok") for i in range(1, 302)]
    video = "pc_game: video=offscreen renderer=vulkan (CPU)\n"
    text = video + shown + "gpu_select: renderer=vulkan (CPU) frames=0 commands=1076 fallbacks=0\n"
    args = SimpleNamespace(scheme="1.0", sheets=None, pictures=None)

    def trial(moment="demo", **fault):
        monkeypatch.setattr(sp, "probe", lambda *args: (120, {moment: 100}, 100))
        def run(*params, **kwargs):
            on = params[4].endswith("-fsr1")
            result = dict(name="demo", ok=True, text=text, passes=passes, chain=chain, trace_wrong=[],
                          sound=(200000, "ok"), line=lambda: "test", window=lambda v: (640, 480, bytes([int(on)])))
            if on:
                result.update(fault)
            return SimpleNamespace(**result)
        monkeypatch.setattr(sp, "Run", run)
        play.replay(args, "demo", [{"name": moment}], [], [])

    trial()

    def same(v):
        return 640, 480, b"\0"

    for moment in ("death-game-over", "start-items", "start-parts", "title-logo"):
        trial(moment, window=same)
        with pytest.raises(sp.Problem, match=f"{moment} FSR changed screen graphics"):
            trial(moment)
    for moment in ("death-title", "death-fight", "shop-list", "menu-new-game", "wall-corner", "near-railing", "facing-trees",
                   "tree-green", "town-approach"):
        trial(moment)
        with pytest.raises(sp.Problem, match=f"{moment} no visible FSR"):
            trial(moment, window=same)
    args.pictures = tmp_path
    with pytest.raises(sp.Problem, match="facing-trees no visible FSR"):
        trial("facing-trees", window=same)
    for option in ("off", "fsr1"):
        assert (tmp_path / f"facing-trees-2-1-{option}-100.png").read_bytes().startswith(b"\x89PNG")
    args.pictures = None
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


# The window line of a real run on the card (MJS 261224-041850-4bcace, `gpu_run.py -- fsr_play.py shop`), and its form on the other drivers.
X11 = "pc_game: video=x11 renderer=vulkan (NVIDIA GeForce RTX 2080)\n"
CARD_RUN = {play.gpu_run.CARD: "NVIDIA GeForce RTX 2080", play.gpu_run.SCREEN: ":77"}


@pytest.mark.parametrize("env,line,says", [
    ({}, X11.replace("x11", "offscreen"), None), ({}, X11, "expected one offscreen Vulkan window"), ({}, X11.replace("x11", "wayland"), "expected one offscreen"),
    (CARD_RUN, X11, None), (CARD_RUN, X11.replace("x11", "offscreen"), "expected one x11 Vulkan window"), (CARD_RUN, X11.replace("x11", "wayland"), "expected one x11"),
    (CARD_RUN, X11.replace("x11", "dummy"), "expected one x11"), (CARD_RUN, X11 + X11, "expected one x11"), (CARD_RUN, "", "expected one x11"),
    (CARD_RUN, X11.replace("renderer=vulkan (NVIDIA GeForce RTX 2080)", "renderer=software startup=default"), "expected one x11"),
    ({**CARD_RUN, play.gpu_run.DESKTOP: "wayland-9"}, X11.replace("x11", "wayland"), None), ({**CARD_RUN, play.gpu_run.DESKTOP: "wayland-9"}, X11, "expected one wayland"),
    ({**CARD_RUN, play.gpu_run.PLANT: "no-surface"}, X11, "expected one dummy")])
def test_the_replays_window_is_on_the_driver_its_launcher_asked_for(monkeypatch, env, line, says):
    """m7-pairsdist20a review, finding 3: `gpu_run.py -- fsr_play.py` puts the window on the hidden X screen (game_run.run, gpu_run.child_env), and
    the check wanted `offscreen` whoever called. Through play.replay itself: outside a card run only offscreen, in one only the screen's driver."""
    sp = play.sp
    for k in (play.gpu_run.CARD, play.gpu_run.SCREEN, play.gpu_run.DESKTOP, play.gpu_run.PLANT):
        monkeypatch.delenv(k, raising=False)
    for k, v in env.items():
        monkeypatch.setenv(k, v)
    monkeypatch.setattr(sp, "probe", lambda *args: (120, {"demo": 100}, 100))
    pages = ("00000000",)*512
    chain = [(0, "main", 0, 0, 0, pages), (1, "cd_finish", 50, 0, 0, pages)]
    text = (line + "pc_game: dumped the window of vblank 100 (640x480, scale 1) to out\n"
            "gpu_select: renderer=vulkan (NVIDIA GeForce RTX 2080) frames=0 commands=1076 fallbacks=0\n")

    def run(*params, **kwargs):
        return SimpleNamespace(name="demo", ok=True, text=text, passes=[(i, "ok") for i in range(1, 302)], chain=chain, trace_wrong=[], sound=(200000, "ok"),
                               line=lambda: "test", window=lambda v: (640, 480, bytes([int(params[4].endswith("-fsr1"))])))
    monkeypatch.setattr(sp, "Run", run)
    args = (SimpleNamespace(scheme="1.0", sheets=None, pictures=None), "demo", [{"name": "demo"}], [], [])
    if says:
        with pytest.raises(sp.Problem, match=says):
            play.replay(*args)
    else:
        play.replay(*args)
    # the driver expected is the one a window's run is really given
    given = play.gpu_run.child_env({**play.os.environ, "SDL_VIDEO_DRIVER": "offscreen"}, ["--window"])["SDL_VIDEO_DRIVER"]
    assert play.gpu_run.window_driver() == given == ("offscreen" if not env else "wayland" if play.gpu_run.DESKTOP in env else "dummy" if play.gpu_run.PLANT in env else "x11")


@pytest.mark.parametrize("driver", [None, "", "x11|offscreen", ".*", "x11 ", 3])
def test_a_driver_that_is_no_name_is_no_window(driver):
    text = X11 + "gpu_select: renderer=vulkan (NVIDIA GeForce RTX 2080) frames=0 commands=1076 fallbacks=0\n"
    assert play.vk_window.problem(text, "x11") is None and "no video driver to expect" in play.vk_window.problem(text, driver)


def test_death_cli_reaches_shadow_probe(monkeypatch):
    """Exercise both probe layers with the real CLI namespace and death route."""
    for key in ("MML_VK_TEST", "SDL_VIDEO_DRIVER", "SDL_AUDIO_DRIVER", "DISPLAY", "WAYLAND_DISPLAY"):
        monkeypatch.setenv(key, "")
    monkeypatch.setattr(sys, "argv", ["fsr_play.py", "death", "--scheme", "2.0"])
    monkeypatch.setattr(play.sp.game_run, "disc_args", lambda cue, rest: [])
    calls = []

    def refuse_game(program, timeout, log, args):
        calls.append(args)
        return False, "pc-game: planted launch refusal"

    monkeypatch.setattr(play.sp.game_run, "run", refuse_game)
    with pytest.raises(play.sp.Problem, match="did not reach its moments .*planted launch refusal"):
        play.main()
    assert len(calls) == 1
    assert calls[0].count("--dump-at") == 4
    assert "--exit-after-dumps" in calls[0] and "--press-file" in calls[0]
    assert "controls.scheme=2.0" in calls[0]


@pytest.mark.parametrize("scheme", ["1.0", "2.0"])
@pytest.mark.parametrize("group", ["shop", "story"])
def test_route_cli_moments(monkeypatch, scheme, group):
    for key in ("MML_VK_TEST", "SDL_VIDEO_DRIVER", "SDL_AUDIO_DRIVER", "DISPLAY", "WAYLAND_DISPLAY"):
        monkeypatch.setenv(key, "")
    monkeypatch.setattr(sys, "argv", ["fsr_play.py", group, "--scheme", scheme])
    monkeypatch.setattr(play.sp.frame_card, "ensure", lambda *args: ("card", None, None))
    seen = []
    monkeypatch.setattr(play, "replay", lambda args, label, group, *rest: seen.extend((m["name"], m["spec"]) for m in group))
    play.main()
    if group == "story":
        assert len(seen) == 6
        assert seen[-1] == (("tree-green", "cd:11+1774") if scheme == "1.0" else ("town-approach", "cd:11+570"))
        return
    world = (["shop-street", "shop-choice", "shop-list"] if scheme == "1.0"
             else ["wall-corner", "near-railing", "facing-trees"])
    assert seen == list(zip(world, ["pass:6560", "pass:7580", "pass:7920"])) + [
        ("start-items", "pass:8600"), ("start-parts", "pass:9280")
    ] + ([("shop-indoors", "pass:10980")] if scheme == "1.0" else [])


def test_pictures_refuses_existing_or_repo_directory(monkeypatch, tmp_path):
    for dest in (tmp_path, play.sp.ROOT / "build" / "shots"):
        monkeypatch.setattr(sys, "argv", ["fsr_play.py", "shop", "--pictures", str(dest)])
        with pytest.raises(SystemExit) as status:
            play.main()
        assert status.value.code == 2
