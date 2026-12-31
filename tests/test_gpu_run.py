"""tools/pc/gpu_run.py: which runs of the game count as drawn and shown on the graphics card (made-up logs and programs; the runs
themselves need a card: `gpu_run.py --selftest` in a --gpu job)."""
import json
import os
import random
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import gpu_run as cr  # noqa: E402
import game_run  # noqa: E402

CARD = "NVIDIA GeForce RTX 5080"
CPU = "llvmpipe (LLVM 20.1.2, 256 bits)"
HEADLESS = ["--renderer", "vulkan", "--frames", "10"]
WINDOW = ["--window", *HEADLESS]


def log(draws=CARD, shows=CARD, ends=CARD, falls=0, frames=10, commands=99, window=True):
    return "\n".join([f"pc_game: renderer=vulkan ({draws})", *([f"pc_game: video=x11 renderer=vulkan ({shows})"] if window else []),
                      "pc_game: frames 10 reached", f"gpu_select: renderer=vulkan ({ends}) frames={frames} commands={commands} fallbacks={falls}"]) + "\n"


def test_a_run_on_the_card():
    assert cr.judge(log(), WINDOW, CARD) == []
    assert cr.judge(log(window=False), HEADLESS, CARD) == []
    shadow = log(window=False).replace("renderer=vulkan (", "renderer=original, shadowed by vulkan (", 1).replace("gpu_select: renderer=vulkan", "gpu_select: renderer=shadow")
    assert cr.judge(shadow, ["--renderer", "shadow:5"], CARD) == []


def test_a_run_with_perf_log_is_a_run_on_the_card():
    start, window, *rest = log().splitlines()
    perf = "pc_game: perf video=x11 renderer=vulkan vsync=0 target=60Hz"      # src/pc/sdl/video.c, pc_video_measure
    assert cr.judge("\n".join([start, window, perf, *rest]), WINDOW, CARD) == []


def test_a_window_goes_to_the_desktop_only_when_there_is_one():
    env = {cr.CARD: CARD, cr.SCREEN: ":7", "DISPLAY": ":0", "WAYLAND_DISPLAY": "wayland-0"}
    x11 = cr.child_env(env, WINDOW)
    assert (x11["SDL_VIDEO_DRIVER"], x11["DISPLAY"]) == ("x11", ":7") and "WAYLAND_DISPLAY" not in x11
    way = cr.child_env({**env, cr.DESKTOP: "wayland-1"}, WINDOW)
    assert (way["SDL_VIDEO_DRIVER"], way["WAYLAND_DISPLAY"]) == ("wayland", "wayland-1")
    assert way["DISPLAY"] == ":7"           # the hidden screen, never the job's own: with none the card's driver hangs (MJS 261225-185938-7c7a2e)


@pytest.mark.parametrize("text, says", [
    (f"[INFO] [wlr] [render/gles2/renderer.c:845] GL renderer: {CARD}/PCIe/SSE2\n", None),
    (f"[INFO] GL renderer: {CPU}\n", "draws on llvmpipe"), (f"[INFO] GL renderer: {CARD} Ti/PCIe/SSE2\n", "Ti"),
    ("[INFO] Creating pixman renderer\n", "0 lines"), ("", "0 lines")])
def test_the_desktop_must_draw_on_the_card(text, says):
    why = cr.sway_problem(text, CARD)
    assert why is None if says is None else says in why


def test_a_desktop_that_cannot_be_fetched_is_no_run(tmp_path, monkeypatch):
    calls = []

    def run(command, **_):
        calls.append(command)
        return subprocess.CompletedProcess(command, 100 if command[-1] == fails else 0, "", "E: no network")
    monkeypatch.setattr(cr.subprocess, "run", run)
    monkeypatch.setattr(cr.shutil, "copy", lambda a, b: None)
    for n, fails in enumerate(("update", "sway", None)):
        folder = tmp_path / str(n)
        folder.mkdir()
        with pytest.raises(cr.CardError, match="cannot be fetched"):
            cr.fetch_sway(folder)
    assert len(calls) == 1 + 2 + 2


@pytest.mark.parametrize("args, asks", [
    (["--renderer", "vulkan"], True), (["--renderer", "shadow"], True), (["--renderer", "shadow:15"], True),
    (["--option", "graphics.renderer=high"], True), (["--option", "graphics.renderer=original"], False),
    (["--renderer", "original"], False), (["--option", "game.play_timer=off"], False), (["--renderer"], False), ([], False)])
def test_who_asks_for_vulkan(args, asks):
    assert cr.asks_vulkan(["x", *args]) is asks
    if asks:
        assert cr.judge("", args, CARD)         # and says nothing about it: refused


def test_a_random_change_of_a_good_log_is_refused():
    """A good log with one change of what the devices are: a line gone, twice, cut short, or another name in any of the three places.
    The expected answer is known from the change, never from the judge."""
    r, good = random.Random(20), log().splitlines()
    names = [CPU, "NVIDIA GeForce RTX 2080", CARD + " ", CARD.lower(), CARD[:-1], "", "Intel(R) Graphics (ADL GT2)", "softpipe"]
    told = [0, 1, 3]
    for _ in range(600):
        lines, at, how = list(good), r.choice(told), r.choice(["gone", "twice", "cut", "name"])
        if how == "gone":
            del lines[at]
        elif how == "twice":
            lines.insert(r.randrange(len(lines) + 1), lines[at])
        elif how == "cut":
            lines[at] = lines[at][:r.randrange(len(lines[at]))]
        else:
            lines[at] = lines[at].replace(CARD, r.choice(names))
        assert cr.judge("\n".join(lines) + "\n", WINDOW, CARD), (how, lines)


def test_the_original_renderer_is_not_counted():
    assert cr.judge("pc_game: frames 10 reached\n", ["--frames", "10"], CARD) is None
    # ... but a log that shows Vulkan is judged, whatever was asked
    assert cr.judge(log(draws=CPU, window=False), ["--frames", "10"], CARD)


@pytest.mark.parametrize("text, args, says", [
    (log(shows=CPU), WINDOW, "shows on llvmpipe"),
    (log(draws=CPU), WINDOW, "draws on llvmpipe"),
    (log(ends=CPU), WINDOW, "ended drawing on llvmpipe"),
    (log(draws=CPU, shows=CPU, ends=CPU), WINDOW, "draws on llvmpipe"),
    (log(shows="NVIDIA GeForce RTX 2080"), WINDOW, "shows on NVIDIA GeForce RTX 2080"),
    (log(shows=CARD + " (llvmpipe)"), WINDOW, "shows on"),
    (log(falls=1), WINDOW, "1 falls back"),
    (log(frames=0), WINDOW, "no frame"),
    (log(commands=0), WINDOW, "no frame"),
    (log(window=False), WINDOW, "0 lines of the window's device"),
    (log(window=False) + "pc_game: video=offscreen renderer=software startup=0.10\n", WINDOW, "not shown through Vulkan"),
    (log(window=False) + "pc_game: Vulkan cannot start: the window has no Vulkan surface; using the standard renderer\n", WINDOW, "fell back"),
    (log() + "pc_game: Vulkan stopped: device lost; using the original renderer\n", WINDOW, "fell back"),
    (log() + f"pc_game: Vulkan: device lost; started again on {CPU}\n", WINDOW, "started again on llvmpipe"),
    (log() + "pc_game: renderer=something new\n", WINDOW, "cannot be read"),
    (log() + f"pc_game: upscaler on {CPU}\n", WINDOW, "a CPU driver is named"),
    (log() + "pc_game: perf video=x11 renderer=opengl vsync=0 target=60Hz\n", WINDOW, "cannot be read"),
    (log() + "pc_game: perf video=x11 renderer=vulkan vsync=0 target=60Hz on llvmpipe\n", WINDOW, "cannot be read"),
    (log(window=False) + "pc_game: perf video=x11 renderer=vulkan vsync=0 target=60Hz\n", WINDOW, "0 lines of the window's device"),
    (log().replace("gpu_select:", "gpu_sel"), WINDOW, "0 lines of the end"),
    (log() + log(), WINDOW, "2 lines of the start"),
    ("", HEADLESS, "0 lines of the start"),
])
def test_what_is_refused(text, args, says):
    assert says in "; ".join(cr.judge(text, args, CARD))


def program(tmp_path, text):
    """A stand-in for pc_game that writes `text` and ends like a run at its frame bound."""
    exe = tmp_path / "game"
    exe.write_text("#!/bin/sh\ncat <<'END'\n" + text + "END\n")
    exe.chmod(0o755)
    return exe


@pytest.mark.parametrize("shows, good", [(CARD, True), (CPU, False)])
def test_the_common_launcher_judges_every_run(tmp_path, monkeypatch, shows, good):
    monkeypatch.setattr(game_run, "classify", lambda code, text: (code == 0, "pc-game: PASS"))
    monkeypatch.setenv(cr.CARD, CARD)
    monkeypatch.setenv(cr.SCREEN, "s")
    monkeypatch.setenv(cr.LEDGER, str(tmp_path / "ledger"))
    ok, msg = game_run.run(program(tmp_path, log(shows=shows)), 10, tmp_path / "log", WINDOW)
    assert ok is good and ("not on the card" in msg) is not good
    rows = [json.loads(line) for line in (tmp_path / "ledger").read_text().splitlines()]
    assert len(rows) == 1 and bool(rows[0]["problems"]) is not good


def test_a_gpu_job_without_the_wrapper_is_refused(tmp_path, monkeypatch):
    monkeypatch.setattr(game_run, "classify", lambda code, text: (code == 0, "pc-game: PASS"))
    monkeypatch.delenv(cr.CARD, raising=False)
    monkeypatch.setenv("MJS_GPU", "1")
    exe = program(tmp_path, log(draws=CPU, ends=CPU, window=False))
    ok, msg = game_run.run(exe, 10, tmp_path / "log", HEADLESS)
    assert not ok and "outside tools/pc/gpu_run.py" in msg
    monkeypatch.delenv("MJS_GPU")       # and an ordinary job is left alone
    assert game_run.run(exe, 10, tmp_path / "log", HEADLESS)[0]


def test_a_program_with_one_device(tmp_path):
    env = {cr.CARD: CARD, cr.LEDGER: str(tmp_path / "ledger")}
    cr.check_device(CARD, "speed", env)
    with pytest.raises(cr.CardError, match="draws on llvmpipe"):
        cr.check_device(CPU, "speed", env)
    assert cr.verdict(tmp_path / "ledger", 0)[0] == 1
    cr.check_device(CPU, "speed", {})


@pytest.mark.parametrize("text, says", [
    (f"pc_game: video=x11 renderer=vulkan ({CARD})\n", None),
    (f"pc_game: video=x11 renderer=vulkan ({CARD})\ngpu_select: renderer=vulkan ({CARD}) frames=3 commands=9 fallbacks=0\n", None),
    ("pc_game: video=x11 renderer=software startup=default\n", None),         # its test wanted that
    (f"gpu_select: renderer=vulkan ({CPU}) frames=3 commands=9 fallbacks=0\n", "draws on llvmpipe"),
    (f"pc_game: video=x11 renderer=vulkan ({CARD})\ngpu_select: renderer=vulkan ({CPU}) frames=3 commands=9 fallbacks=0\n", "draws on llvmpipe"),
    (f"pc_game: video=x11 renderer=vulkan ({CARD})\npc_game: Vulkan: the device was lost; started again on {CPU}\n", "draws on llvmpipe"),
    (f"pc_game: video=x11 renderer=vulkan ({CARD}, llvmpipe)\n", "not " + CARD),
    ("gpu_select: renderer=original frames=3 commands=9 fallbacks=0\n", None),
    (f"gpu_select: renderer=original ({CPU}) frames=3 commands=9 fallbacks=0\n", "draws on llvmpipe"),     # it had started there
    ("pc_game: video=x11 renderer=vulkan\n", "no device that can be read"),
    ("pc_game: video=x11 renderer=opengl startup=default\n", "no device that can be read"),
    ("", "no device that can be read"),
])
def test_a_test_program_with_a_window(tmp_path, text, says):
    env = {cr.CARD: CARD, cr.SCREEN: "s", cr.LEDGER: str(tmp_path / "ledger")}
    assert cr.program_screen(env) == {"SDL_VIDEO_DRIVER": "x11", "DISPLAY": "s"} and cr.program_screen({}) == {"SDL_VIDEO_DRIVER": "offscreen"}
    cr.check_program(text, "p", {})
    if says:
        with pytest.raises(cr.CardError, match=says):
            cr.check_program(text, "p", env)
        assert cr.verdict(tmp_path / "ledger", 0)[0] == 1       # also when the test program's test swallows it
    else:
        cr.check_program(text, "p", env)


def test_the_verdict(tmp_path):
    ledger = tmp_path / "ledger"
    assert cr.verdict(ledger, 0)[0] == 1            # none
    ledger.write_text("")
    assert cr.verdict(ledger, 0)[0] == 1            # nothing judged: no card run
    good = json.dumps({"run": "a", "problems": [], "game": True})
    bad = json.dumps({"run": "b", "problems": ["shows on llvmpipe"], "game": True})
    ledger.write_text(good + "\n")
    assert cr.verdict(ledger, 0) == (0, "gpu-run: PASS 1 runs judged, 0 not on the card")
    assert cr.verdict(ledger, 7)[0] == 7 and cr.verdict(ledger, -11)[0] == 1
    ledger.write_text(good + "\n" + bad + "\n")     # a tool that swallowed the refusal still fails
    assert cr.verdict(ledger, 0)[0] == 1 and "shows on llvmpipe" in cr.verdict(ledger, 0)[1]
    ledger.write_text(good + "\n")                  # two runs started, one judged; a program that is not the game does not stand for one
    assert cr.verdict(ledger, 0, ["x"])[0] == 0 and cr.verdict(ledger, 0, ["x", "y"])[0] == 1
    ledger.write_text(good + "\n" + good.replace("true", "false") + "\n")
    assert cr.verdict(ledger, 0, ["x", "y"])[0] == 1 and "2 runs on the Vulkan renderer were started and 1 judged" in cr.verdict(ledger, 0, ["x", "y"])[1]
    for broken in ('{"run"', "[]", '{"run": "a"}'):
        ledger.write_text(good + "\n" + broken + "\n")
        assert cr.verdict(ledger, 0)[0] == 1


ASK = ["build/pc/pc_game", "--option", "graphics.renderer=high", "--option", "graphics.resolution=4x", "--chd", "no-disc.chd"]


def test_a_program_that_was_only_asked_is_no_run(tmp_path):
    """optionpairs.py asks the game which values it greys, with the renderer among the arguments (94 such programs in MJS
    261226-072731-18e5f1 made every good card run a failure). Taken out of the runs nobody judged is exactly that command line; the
    nearest cases stay: the same arguments with one more, a question whose program showed a window or drew, one answered on another
    device than the card, and questions alone. The program's lines are those of renderer_opt.c start(): it does start its device
    (MJS 261226-092203-795921: the first form of this rule refused that line, and no list could be made)."""
    ledger = tmp_path / "ledger"
    env = {cr.CARD: CARD, cr.LEDGER: str(ledger)}
    good = json.dumps({"run": "a", "problems": [], "game": True})
    game = "build/pc/pc_game --window --option graphics.renderer=high --play door.rec "      # the run that `good` judged, as Starts saw it
    said = "pc_game: --option graphics.resolution has no effect: it needs the renderer=vulkan (llvmpipe) of Renderer\npc_game: no-disc.chd: cannot open\n"
    # the lines of the real program (MJS 261226-094211-f95695, `=== ASK with VK`; there the device was the CPU driver)
    last = "gpu_select: renderer=vulkan (%s) frames=0 commands=0 fallbacks=0\ngpu_select: seen: dithered polygons=0, textured under a texture window=0, lines=0; done by the switch on the CPU: copies=0, reads=0\n"
    said = "pc_game: scale 4\npc_game: setup error: the disc image: CHD: no-disc.chd: file not found\n" + said
    answer = "pc_game: renderer=vulkan (" + CARD + ")\n" + said + last % CARD
    ledger.write_text(good + "\n")
    assert cr.check_asked(answer, ASK, "asks", env) is None
    seen = " ".join(ASK) + " "                      # as Starts keeps a command line of /proc
    assert cr.verdict(ledger, 0, [game, seen]) == (0, "gpu-run: PASS 1 runs judged, 0 not on the card")
    assert cr.verdict(ledger, 0, [game, seen, seen])[0] == 0    # asked twice: the same program, the same answer
    for other in (seen + "--play ", seen.replace("4x", "8x"), " ".join(ASK[:3]) + " "):
        code, line = cr.verdict(ledger, 0, [game, seen, other])
        assert code == 1 and "2 runs on the Vulkan renderer were started and 1 judged, so 1 may have been drawn anywhere" in line
    ledger.write_text("")                           # questions alone: nothing was judged
    assert cr.check_asked(answer, ASK, "asks", env) is None and cr.verdict(ledger, 0, [seen])[0] == 1
    assert cr.check_asked(answer, ["build/pc/pc_game", "--option", "graphics.filter=linear"], "asks", env) is None
    assert len(ledger.read_text().splitlines()) == 1            # a question without the renderer is nobody's business
    cannot = "pc_game: Vulkan cannot start: this program was built without the Vulkan renderer; using the original renderer"
    cpu = "pc_game: renderer=vulkan (llvmpipe (LLVM 20.1.2, 256 bits))"
    for spoke, why_card, why_plain in (
            ("pc_game: video=x11 renderer=vulkan (" + CARD + ")", "a renderer spoke", "a renderer spoke"),
            ("pc_game: video=dummy renderer=software startup=default", "a renderer spoke", "a renderer spoke"),
            ("gpu_select: renderer=vulkan (" + CARD + ") frames=5 commands=9 fallbacks=0", "a renderer spoke", "a renderer spoke"),
            ("gpu_select: renderer=vulkan (" + CARD + ") frames=0 commands=0 fallbacks=1", "a renderer spoke", "a renderer spoke"),
            ("gpu_select: renderer=vulkan (" + CARD + ") frames=0 commands=1 fallbacks=0", "a renderer spoke", "a renderer spoke"),
            ("gpu_select: renderer=vulkan (" + CARD + ") frames=0 commands=0 fallbacks=0", "the device's last line names", "the device's last line names"),
            ("gpu_select: renderer=vulkan (some other card) frames=0 commands=0 fallbacks=0", "the device's last line names", "the device's last line names"),
            ("pc_game: Vulkan stopped: device lost; using the original renderer", "a renderer spoke", "a renderer spoke"),
            ("pc_game: the last start with the High resolution renderer did not finish; using the original renderer", "a renderer spoke", "a renderer spoke"),
            ("pc_game: renderer=vulkan (" + CARD + ")", "2 lines of a device's start", "2 lines of a device's start")):
        ledger.write_text(good + "\n")
        why = cr.check_asked(answer + spoke + "\n", ASK, "asks", env)
        assert why and why_card in why and (why_card != "a renderer spoke" or spoke[:40] in why)
        code, line = cr.verdict(ledger, 0, [game, seen])        # noted as a failure, and its command line excuses nothing
        assert code == 1 and why_card in line and "so 1 may have been drawn anywhere" in line
        assert why_plain in cr.check_asked(answer + spoke + "\n", ASK, "asks", {})     # outside a card run the same answer, and no ledger
    for first, why_card in ((cpu, "asked on llvmpipe (LLVM 20.1.2, 256 bits), not " + CARD), (cannot, "asked in a card run, but Vulkan cannot start")):
        ledger.write_text(good + "\n")              # answered by another device, or by the original renderer: the card's rows may not use it
        tail = last % first[26:-1] if first is cpu else ""       # the CPU driver's whole answer, as the job printed it
        assert tail or first is cannot
        why = cr.check_asked(first + "\n" + said + tail, ASK, "asks", env)
        assert why and why_card in why
        code, line = cr.verdict(ledger, 0, [game, seen])
        assert code == 1 and why_card in line and "so 1 may have been drawn anywhere" in line
        assert cr.check_asked(first + "\n" + said + tail, ASK, "asks", {}) is None        # the CPU driver's test, and a program without the renderer
    assert cr.check_asked(answer, ASK, "asks", {}) is None and cr.check_asked(said, ASK, "asks", {}) is None
    assert "started was none" in cr.check_asked(said + last % CARD, ASK, "asks", {})      # a last line without a start
    ledger.write_text("")                           # a card run whose program says no word of a device: its answers are not the card's
    assert cr.check_asked(said, ASK, "asks", env) == "asked in a card run, but no line names a device"
    assert cr.verdict(ledger, 0, [seen], asked_only=True)[0] == 1


def test_a_test_program_has_to_name_the_device_it_draws_on(tmp_path):
    ledger = tmp_path / "ledger"
    env = {cr.CARD: CARD, cr.LEDGER: str(ledger)}
    good, begun = f"drawing device: {CARD}\n", f"pc_game: renderer=vulkan ({CARD})\n"
    for said, draws in ((good, True), (begun, True), (begun + good, True), ("", False), ("gpuselect: a word\n", False)):
        cr.check_drawing(said, "t", draws, env)
        cr.check_drawing(said, "t", draws, {})
    assert cr.verdict(ledger, 0)[0] == 0
    for said, draws, why in (("", True, "it names no device"), ("a drawing device: " + CARD, True, "it names no device"), ("drawing device: ", True, "it names no device"),
                             (good, False, "was to start no device"), (begun, False, "was to start no device")):
        for where in (env, {}):                     # outside a card run too
            ledger.write_text("")
            with pytest.raises(cr.CardError, match=why):
                cr.check_drawing(said, "t", draws, where)
            assert cr.verdict(ledger, 0)[0] == 1
    for said in ("drawing device: another card\n", good + "drawing device: another card\n", good + "pc_game: renderer=vulkan (another card)\n", f"drawing device: {CARD} Ti\n"):
        ledger.write_text("")
        with pytest.raises(cr.CardError, match="not on the card: draws on "):
            cr.check_drawing(said, "t", True, env)
        assert cr.verdict(ledger, 0)[0] == 1        # one good device beside it does not help
        cr.check_drawing(said, "t", True, {})       # no card run: any device


def test_a_command_that_only_asks(tmp_path):
    """--asked-only (the list of optionpairs.py): questions on the card alone pass, and only there. Each other ledger is one change away."""
    ledger = tmp_path / "ledger"
    env = {cr.CARD: CARD, cr.LEDGER: str(ledger)}
    seen, answer = " ".join(ASK) + " ", "pc_game: renderer=vulkan (" + CARD + ")\npc_game: no-disc.chd: cannot open\n"
    assert cr.check_asked(answer, ASK, "asks", env) is None
    question = ledger.read_text()
    run = json.dumps({"run": "a", "problems": [], "game": True}) + "\n"
    assert cr.verdict(ledger, 0, [seen], asked_only=True) == (0, "gpu-run: PASS 1 questions asked on the card, nothing drawn")
    assert cr.verdict(ledger, 0, [seen])[0] == 1                        # without the option: no run was judged
    assert cr.verdict(ledger, 3, [seen], asked_only=True)[0] == 3       # the command's own status
    game = "build/pc/pc_game --window --option graphics.renderer=high --play door.rec "
    for text, started, says in ((question, [seen, game], "1 runs on the Vulkan renderer were started and 0 judged"),       # drew, and nobody looked
                                (question + run, [seen, game], "1 runs judged"),        # drew, on the card: that is no question
                                (question + run, [seen], "1 runs judged"),              # the same, too short for Starts to see
                                ("", [], "0 questions asked"), ("", [seen], "0 questions asked"), (run, [game], "0 questions asked")):
        ledger.write_text(text)
        code, line = cr.verdict(ledger, 0, started, asked_only=True)
        assert code == 1 and line.startswith("gpu-run: FAIL --asked-only wants questions alone: ") and says in line
    ledger.write_text(question)
    assert cr.check_asked(answer.replace(CARD, "llvmpipe (LLVM 20.1.2, 256 bits)"), ASK, "asks", env)
    code, line = cr.verdict(ledger, 0, [seen], asked_only=True)
    assert code == 1 and "asked on llvmpipe" in line


def test_a_run_nobody_judged_is_seen(tmp_path):
    """The planted fault: a tool that starts the game by itself inside a card run. Not counted are the original renderer, a program from
    elsewhere, a run of the gpu_run.py beside this one and the game's own forked copy; counted are their nearest cases: a run that
    names no ledger, and a game started by a game with other arguments."""
    import shutil
    import time
    build = tmp_path / ("long-" * 40) / "build"     # a job's folders are long: the command line is kept whole
    build.mkdir(parents=True)
    ledger = tmp_path / "ledger"
    starts = cr.Starts(ledger, build)
    game, other = build / "game", tmp_path / "other"
    for exe in (game, other):
        shutil.copy(shutil.which("bash"), exe)
    ours, theirs = {**os.environ, cr.LEDGER: str(ledger)}, {**os.environ, cr.LEDGER: str(tmp_path / "ledger2")}
    none = {k: v for k, v in os.environ.items() if k != cr.LEDGER}
    wait, forks = "read x", "(read x; true); true"
    starts_one = f"{game} -c 'read x; true' game --renderer vulkan --name child; true"
    procs = [subprocess.Popen([exe, "-c", code, "game", *args], stdin=subprocess.PIPE, env=env) for exe, code, args, env in [
        (game, wait, [*WINDOW, "--name", "ours"], ours), (game, wait, [*WINDOW, "--name", "nameless"], none),
        (game, forks, [*WINDOW, "--name", "forks"], ours), (game, starts_one, [*WINDOW, "--name", "parent"], ours),
        (game, wait, [*WINDOW, "--name", "beside"], theirs), (game, wait, ["--renderer", "original"], ours), (other, wait, WINDOW, ours)]]
    want = ["child", "forks", "nameless", "ours", "parent"]

    def names():
        return sorted(line.split("--name ")[-1].split()[0] for line in list(starts.seen.values()))
    try:
        starts.start()
        end = time.monotonic() + 20
        while names() != want and time.monotonic() < end:
            time.sleep(0.05)
        time.sleep(0.5)
    finally:
        starts.stop.set()
        starts.join(20)
        for p in procs:
            p.communicate(b"\n", timeout=20)
    assert names() == want


def test_the_window_goes_to_the_hidden_screen():
    env = {cr.CARD: CARD, cr.SCREEN: "s", "SDL_VIDEO_DRIVER": "offscreen", "SDL_VIDEODRIVER": "dummy", "DISPLAY": ":0", "X": "1"}
    assert cr.child_env(env, WINDOW) == {cr.CARD: CARD, cr.SCREEN: "s", "X": "1", "SDL_VIDEO_DRIVER": "x11", "DISPLAY": "s"}
    assert cr.child_env(env, HEADLESS) == env
    outside = {k: v for k, v in env.items() if k != cr.CARD}
    assert cr.child_env(outside, WINDOW) == outside
    none = cr.child_env({**env, cr.PLANT: "no-surface"}, WINDOW)            # the self-test's two plants
    assert none["SDL_VIDEO_DRIVER"] == "dummy"
    two = cr.child_env({**env, cr.PLANT: "cpu-presenter", "VK_DRIVER_FILES": "card", "MML_CARD_CPU_ICD": "cpu"}, WINDOW)
    assert two["SDL_VIDEO_DRIVER"] == "x11" and two["VK_DRIVER_FILES"] == two["VK_ICD_FILENAMES"] == "cpu"


@pytest.mark.parametrize("args, build", [([], None), (["--renderer", "vulkan"], "1")])
def test_skip_compare_builds_the_renderer_it_is_asked_for(monkeypatch, args, build):
    """It builds pc_game itself: a build without Vulkan would replace the one the job made (MJS 261224-015655-3723f1)."""
    sys.path.insert(0, str(ROOT / "tools"))
    from pc import skip_compare
    monkeypatch.setenv("MML_VK", "x")       # so that it is put back afterwards
    monkeypatch.delenv("MML_VK")
    seen = []

    def link():
        seen.append(os.environ.get("MML_VK"))
        raise InterruptedError
    monkeypatch.setattr(skip_compare, "link", link)
    with pytest.raises(InterruptedError):
        skip_compare.main(args)
    assert seen == [build]


@pytest.mark.parametrize("mode", ["--unseen", "--times", "--endings"])
def test_skip_compares_own_window_selection(monkeypatch, capsys, mode):
    """Only unseen keeps its renderer throughout and checks the device on the card."""
    sys.path.insert(0, str(ROOT / "tools"))
    from pc import skip_compare

    def link():
        raise InterruptedError
    monkeypatch.setattr(skip_compare, "link", link)
    monkeypatch.setenv("MML_VK", "1")
    monkeypatch.delenv(cr.CARD, raising=False)
    with pytest.raises(InterruptedError):
        skip_compare.main([mode])
    with pytest.raises(SystemExit):
        skip_compare.main([mode, "--renderer", "vulkan"])
    assert "no --renderer" in capsys.readouterr().err
    monkeypatch.setenv(cr.CARD, CARD)
    if mode == "--unseen":
        with pytest.raises(InterruptedError):
            skip_compare.main([mode])
        return
    with pytest.raises(SystemExit):
        skip_compare.main([mode])
    assert "do not run on the card" in capsys.readouterr().err


def test_no_tool_has_the_name_of_a_windows_tool():
    """tests/test_run_remote.py imports the Windows tools by name with both folders in sys.path: this tool was card_run.py first, and was
    imported instead of tools/pc/win/card_run.py (MJS 261224-070654-10de25)."""
    here, there = ({p.stem for p in (ROOT / "tools/pc" / d).glob("*.py")} for d in (".", "win"))
    assert "gpu_run" in here and "card_run" in there and not here & there


def test_outside_a_gpu_job():
    env = {k: v for k, v in os.environ.items() if k != "MJS_GPU"}
    p = subprocess.run([sys.executable, cr.__file__, "--", "true"], capture_output=True, text=True, env=env)
    assert p.returncode == 2 and "--gpu" in p.stderr
    assert subprocess.run([sys.executable, cr.__file__], capture_output=True, env=env).returncode == 2


STUBS = {"nvidia-smi": '#!/bin/sh\ncase "$1" in *memory*) echo 100;; *) echo "' + CARD + '";; esac\n',
         "Xvfb": "#!" + sys.executable + "\nimport os, sys, time\nopen(os.path.dirname(sys.argv[0]) + '/xvfb.args', 'w').write(' '.join(sys.argv[1:]))\n"
                 "os.write(int(sys.argv[2]), b'7\\n')\ntime.sleep(60)\n"}


@pytest.fixture
def job(tmp_path, monkeypatch):
    """main() in a made-up --gpu job: stand-ins for nvidia-smi and the hidden screen."""
    for name, text in STUBS.items():
        (tmp_path / name).write_text(text)
        (tmp_path / name).chmod(0o755)
    (tmp_path / "icd.json").touch()
    monkeypatch.setenv("PATH", f"{tmp_path}:{os.environ['PATH']}")
    monkeypatch.setenv("MJS_GPU", "1")
    code = "import sys; sys.path.insert(0, sys.argv.pop(1)); import gpu_run as c; c.ICDS = (sys.argv.pop(1),); sys.exit(c.main())"

    def start(*command, options=()):
        return subprocess.Popen([sys.executable, "-c", code, str(ROOT / "tools/pc"), str(tmp_path / "icd.json"), *options, "--", *command],
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    return start


def runs(device):
    return ("import sys; sys.path.insert(0, %r); import gpu_run as c\ntry: c.check_device(%r, 'x')\nexcept c.CardError: pass"
            % (str(ROOT / "tools/pc"), device))


@pytest.mark.parametrize("command, code, says", [
    ([sys.executable, "-c", runs(CARD)], 0, "gpu-run: PASS 1 runs judged"),
    ([sys.executable, "-c", runs(CPU)], 1, "gpu-run: FAIL 1 runs judged, 1 not on the card"),
    (["true"], 1, "gpu-run: FAIL 0 runs judged"),
    (["sh", "-c", "exit 3"], 3, "ended with status 3"),
    (["no-such-program"], 2, "gpu-run: error"),
])
def test_the_whole_program(job, command, code, says):
    p = job(*command)
    out = p.communicate(timeout=60)[0]
    assert p.returncode == code and says in out, out


@pytest.mark.parametrize("options, size", [((), "3840x2160"), (("--screen", "1024x768"), "1024x768")])
def test_the_hidden_screen_has_the_size_asked_for(job, tmp_path, options, size):
    p = job(sys.executable, "-c", runs(CARD), options=options)
    out = p.communicate(timeout=60)[0]
    assert p.returncode == 0 and f"hidden screen {size} up" in out, out
    assert (tmp_path / "xvfb.args").read_text().split()[2:5] == ["-screen", "0", f"{size}x24"]


@pytest.mark.parametrize("size", ["1024", "1024x", "0x768", "big", "1024x768x24", "-1024x768"])
def test_a_size_of_the_screen_that_is_none_is_refused(job, tmp_path, size):
    p = job("true", options=("--screen=" + size,))
    out = p.communicate(timeout=60)[0]
    assert p.returncode == 2 and "want WIDTHxHEIGHT" in out and not (tmp_path / "xvfb.args").exists(), out


@pytest.mark.parametrize("screen, says", [
    ("exit 1", "no hidden screen"),                             # it does not start
    ("echo x >&$2; sleep 60", "cannot be read"),                # a number nobody can read
    ("echo 7 >&$2; sleep 1", "FAIL the hidden screen ended"),   # it ends under the runs
])
def test_a_broken_screen(job, tmp_path, screen, says):
    (tmp_path / "Xvfb").write_text("#!/bin/bash\n" + screen + "\n")
    p = job(sys.executable, "-c", runs(CARD) + "\nimport time; time.sleep(3)")
    out = p.communicate(timeout=60)[0]
    assert p.returncode in (1, 2) and says in out and "PASS" not in out, out


@pytest.mark.parametrize("manager, code, says", [
    ('eval "$3"; exec sleep 60', 0, "gpu-run: PASS 1 runs judged"),        # --sm-disable --startup CMD
    ("echo no screen; exit 1", 2, "no window manager: no screen"),
    ('eval "$3"; sleep 1', 1, "FAIL the window manager ended"),
])
def test_the_window_manager(job, tmp_path, manager, code, says):
    (tmp_path / "openbox").write_text("#!/bin/bash\n" + manager + "\n")
    (tmp_path / "openbox").chmod(0o755)
    p = job(sys.executable, "-c", runs(CARD) + "\nimport time; time.sleep(3)", options=["--window-manager"])
    out = p.communicate(timeout=60)[0]
    assert p.returncode == code and says in out, out


@pytest.mark.parametrize("options, manager", [((), False), (("--window-manager",), True)])
def test_a_game_gets_a_screen_like_the_runs_own(job, tmp_path, options, manager):
    """own_screen inside a card run: of the size and with the window manager that --screen and --window-manager gave the run (m7-fin20c1a)."""
    (tmp_path / "openbox").write_text(f'#!/bin/bash\necho x >>{tmp_path}/managers\neval "$3"; exec sleep 60\n')
    (tmp_path / "openbox").chmod(0o755)
    (tmp_path / "own").mkdir()
    p = job(sys.executable, "-c", runs(CARD) + f"\nfrom pathlib import Path\nPath({str(tmp_path / 'xvfb.args')!r}).unlink()\n"
            f"with c.own_screen(Path({str(tmp_path / 'own')!r})) as (env, ended): print('own', env[c.SCREEN], ended())", options=("--screen", "1024x768", *options))
    out = p.communicate(timeout=60)[0]
    assert p.returncode == 0 and "own :7 []" in out, out
    assert "-screen 0 1024x768x24" in (tmp_path / "xvfb.args").read_text()
    assert (tmp_path / "managers").exists() == manager and (not manager or (tmp_path / "managers").read_text() == "x\nx\n")


@pytest.mark.parametrize("env", [{}, {cr.CARD: CARD}, {cr.CARD: CARD, cr.SCREEN_SIZE: "1024x768"}, {cr.CARD: CARD, cr.SCREEN_SIZE: "1024x768", cr.MANAGED: "yes"},
                                 {cr.CARD: CARD, cr.SCREEN_SIZE: "1024x768", cr.MANAGED: "1", cr.DESKTOP: "wayland-1"}])
def test_no_screen_of_its_own_where_the_runs_screen_is_not_known(tmp_path, env):
    with pytest.raises(cr.CardError, match="no screen of its own"), cr.own_screen(tmp_path, env):
        pass


SCREEN_WORKS = ("#!" + sys.executable + "\nimport os, sys, time\nos.write(int(sys.argv[2]), b'7\\n')\nend = time.monotonic() + %s\n"
                "while time.monotonic() < end:\n    t = time.monotonic() + 0.02\n    while time.monotonic() < t: pass\n    time.sleep(0.05)\ntime.sleep(60)\n")


@pytest.mark.parametrize("busy, says, never", [
    (60, "no exit within 6 s: slow, or stuck with its picture still drawn; not stopped", "hang"),
    (0, "no exit within 6 s: hang", "slow"),                # a program that shows nothing
    (2, "no exit within 6 s: hang", "slow"),                # one that showed pictures and stopped
])
def test_a_slow_run_is_told_from_one_that_stopped(job, tmp_path, busy, says, never):
    (tmp_path / "Xvfb").write_text(SCREEN_WORKS % busy)
    game = tmp_path / "game"
    game.write_text("#!/bin/sh\nexec sleep 60\n")
    game.chmod(0o755)
    p = job(sys.executable, "-c", f"import sys; sys.path[:0] = [{str(ROOT / 'tools')!r}, {str(ROOT / 'tools/pc')!r}]; import game_run; "
            f"ok, msg = game_run.run({str(game)!r}, 6, {str(tmp_path / 'log')!r}, {WINDOW!r}); print(ok, msg); sys.exit(not ok)")
    out = p.communicate(timeout=60)[0]
    assert p.returncode == 1 and "False pc-game: FAIL (" + says in out and never not in out.split("FAIL (")[1].splitlines()[0], out


@pytest.mark.parametrize("busy, says", [
    (4.5, "no pass advance within 6 s: hang at pass 1"),       # pictures until the last pass, none after it
    (60, "no pass advance within 6 s: slow, or stuck with its picture still drawn; not stopped"),
])
def test_the_screen_is_looked_at_again_after_a_new_pass(job, tmp_path, busy, says):
    """A run under 60 s is timed from its last pass: a look at the screen from before that pass (here at 3 s, the pass at 4 s) does not count."""
    (tmp_path / "Xvfb").write_text(SCREEN_WORKS % busy)
    game = tmp_path / "game"
    game.write_text("#!/bin/sh\nsleep 4\necho 'pc_game: progress 1'\nexec sleep 60\n")
    game.chmod(0o755)
    p = job(sys.executable, "-c", f"import sys; sys.path[:0] = [{str(ROOT / 'tools')!r}, {str(ROOT / 'tools/pc')!r}]; import game_run; "
            f"ok, msg = game_run.run({str(game)!r}, 6, {str(tmp_path / 'log')!r}, {WINDOW!r}); print(ok, msg); sys.exit(not ok)")
    out = p.communicate(timeout=60)[0]
    assert p.returncode == 1 and "False pc-game: FAIL (" + says in out, out


def test_only_a_window_on_the_hidden_screen_is_told_so():
    env = {cr.CARD: CARD, cr.SCREEN_PID: str(os.getpid())}
    assert cr.screen_time(WINDOW, env) > 0
    assert cr.screen_time(["--frames", "3"], env) is None                       # no window
    assert cr.screen_time(WINDOW, {**env, cr.DESKTOP: "wayland-1"}) is None     # the pictures go elsewhere
    assert cr.screen_time(WINDOW, {cr.SCREEN_PID: str(os.getpid())}) is None    # no card run
    assert cr.screen_time(WINDOW, {**env, cr.SCREEN_PID: "0"}) is None          # the screen is gone
    for before, after in ((None, 5.0), (5.0, None), (5.0, 5.0), (5.0, 5.19)):
        assert cr.no_end(before, after, 10) == "hang"
    assert cr.no_end(5.0, 5.21, 10).startswith("slow")


SWAY = "echo '[INFO] GL renderer: %s/PCIe/SSE2'; touch \"$XDG_RUNTIME_DIR/wayland-1\"; "


@pytest.mark.parametrize("sway, nodes, code, says", [
    (SWAY % CARD + "exec sleep 60", 1, 0, "gpu-run: PASS 1 runs judged"),
    ("echo no card; exit 1", 1, 2, "no desktop: no card"),
    (SWAY % CPU + "exec sleep 60", 1, 2, "the compositor draws on " + CPU.split("/")[0]),
    (SWAY % CARD + "sleep 1", 1, 1, "FAIL the desktop ended"),
    (SWAY % CARD + "exec sleep 60", 2, 2, "2 render nodes"),
    (SWAY % CARD + "exec sleep 60", 0, 2, "0 render nodes"),
])
def test_the_desktop(job, tmp_path, monkeypatch, sway, nodes, code, says):
    """The whole program with a stand-in for sway; only fetching its packages is left out (test_a_desktop_that_cannot_be_fetched_is_no_run)."""
    program = tmp_path / "sway"
    program.write_text("#!/bin/bash\n" + sway + "\n")
    program.chmod(0o755)
    for n in range(nodes):
        (tmp_path / f"renderD{128 + n}").touch()
    (tmp_path / "sitecustomize.py").write_text(
        f"import sys, pathlib; sys.path.insert(0, {str(ROOT / 'tools/pc')!r}); import gpu_run as c\n"
        f"c.DRI = pathlib.Path({str(tmp_path)!r}); c.fetch_sway = lambda folder: (pathlib.Path({str(program)!r}), folder)\n")
    monkeypatch.setenv("PYTHONPATH", str(tmp_path))
    p = job(sys.executable, "-c", runs(CARD) + "\nimport time; time.sleep(3)", options=["--desktop"])
    out = p.communicate(timeout=60)[0]
    assert p.returncode == code and says in out and (code == 0 or "PASS" not in out), out


@pytest.mark.parametrize("answer, says", [
    ("echo 'no devices were found'; exit 6", "nvidia-smi name: exit 6"),
    ("printf 'Card One\\nCard Two\\n'", "exit 0, 2 answers"),        # which of the two?
    ("true", "exit 0, 0 answers"),
    ("echo", "exit 0, 1 answers"),
])
def test_a_card_that_cannot_be_named(job, tmp_path, answer, says):
    """The card's name is what every device is compared with: without it nothing runs."""
    (tmp_path / "nvidia-smi").write_text("#!/bin/sh\n" + answer + "\n")
    p = job("touch", str(tmp_path / "ran"))
    out = p.communicate(timeout=60)[0]
    assert p.returncode == 2 and says in out and "PASS" not in out and not (tmp_path / "ran").exists(), out


@pytest.mark.parametrize("files", [[], ["a.json", "b.json"]])
def test_the_cards_driver_file(tmp_path, monkeypatch, capsys, files):
    """None, or two: both would let a run choose."""
    for f in files:
        (tmp_path / f).touch()
    monkeypatch.setenv("MJS_GPU", "1")
    monkeypatch.setattr(cr, "ICDS", tuple(str(tmp_path / f) for f in ("a.json", "b.json")))
    monkeypatch.setattr(cr, "query", lambda field: CARD)
    monkeypatch.setattr(cr.signal, "signal", lambda *a: None)
    assert cr.main(["--", "touch", str(tmp_path / "ran")]) == 2
    assert f"{len(files)} Vulkan driver files of the card, not 1" in capsys.readouterr().err and not (tmp_path / "ran").exists()


@pytest.mark.parametrize("code, out", [(1, "x.json"), (0, "")])
def test_a_selftest_without_the_cpu_driver_fails(tmp_path, monkeypatch, code, out):
    monkeypatch.setattr(cr.subprocess, "run", lambda *a, **k: subprocess.CompletedProcess(a, code, out, "gone"))
    with pytest.raises(cr.CardError, match=f"swdriver: exit {code}"):
        cr.selftest({}, tmp_path)


def test_a_stopped_job_is_no_result(job, tmp_path):
    p = job("sh", "-c", f"touch {tmp_path}/up; exec sleep 50")
    import time
    end = time.monotonic() + 30
    while not (tmp_path / "up").exists() and time.monotonic() < end:
        time.sleep(0.05)
    p.terminate()
    out = p.communicate(timeout=30)[0]
    assert p.returncode == cr.STOPPED and "NO RESULT" in out and "FAIL" not in out and "PASS" not in out


def test_wrong_order_of_device_lines_is_refused():
    start, window, frames, end = log().splitlines()
    again = f"pc_game: Vulkan: device lost; started again on {CARD}"
    # Good orders: start -> window -> end, start -> window -> again -> end, and headless start -> end
    assert cr.judge("\n".join([start, window, frames, end]), WINDOW, CARD) == []
    assert cr.judge("\n".join([start, window, again, frames, end]), WINDOW, CARD) == []
    assert cr.judge("\n".join([start, frames, end]), HEADLESS, CARD) == []
    # Every non-identity permutation of (start, window, end) is refused
    for perm in [
        [window, start, end],
        [start, end, window],
        [end, start, window],
        [end, window, start],
        [window, end, start],
    ]:
        problems = cr.judge("\n".join(perm), WINDOW, CARD)
        assert problems and any("out of order" in p for p in problems), (perm, problems)
    # Headless end before start is refused
    problems = cr.judge("\n".join([end, frames, start]), HEADLESS, CARD)
    assert problems and any("out of order" in p for p in problems), problems
    # Restart outside window..end or in a headless run is refused
    for lines, args in [
        ([again, start, window, end], WINDOW),
        ([start, again, window, end], WINDOW),
        ([start, window, end, again], WINDOW),
        ([start, again, end], HEADLESS),
    ]:
        problems = cr.judge("\n".join(lines), args, CARD)
        assert problems and any("out of order" in p for p in problems), (lines, problems)


@pytest.mark.parametrize("shows", [CARD, CPU])
def test_unseen_window_checks_presenter(monkeypatch, tmp_path, shows):
    from types import SimpleNamespace
    sys.path.insert(0, str(ROOT / "tools"))
    from pc import skip_compare

    monkeypatch.setenv(cr.CARD, CARD)
    monkeypatch.setenv(cr.SCREEN, ":99")
    monkeypatch.setenv(cr.LEDGER, str(tmp_path / "ledger"))

    def run(cmd, **kwargs):
        assert kwargs["env"]["DISPLAY"] == ":99"
        assert kwargs["env"]["SDL_VIDEO_DRIVER"] == "x11"
        return subprocess.CompletedProcess(cmd, 0, "QUIT flag=1\n", log(shows=shows))

    monkeypatch.setattr(subprocess, "run", run)
    result, _ = skip_compare.windowed({"frames": 10}, ["game", "--frames", "10"], SimpleNamespace(lens=False, timeout=1),
                                      tmp_path, "00/02", "vulkan", "skip")
    assert (result["QUIT"] == "1" if shows == CARD else "not on the card" in result)
    assert bool(json.loads((tmp_path / "ledger").read_text())["problems"]) == (shows != CARD)
