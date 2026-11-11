"""R4 runner: isolated playback, protected inputs, and completion evidence."""
from pathlib import Path
import sys
from types import SimpleNamespace
import wave

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import r4_play as play  # noqa: E402


@pytest.fixture
def world(tmp_path, monkeypatch):
    for name in ("build/pc/r4-state/pre-jingle.state", "build/us/MML.cue",
                 "bin/pcsx-redux/Scph7001.bin", "redux/r4_play.lua", "bin/redux"):
        path = tmp_path / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text("input")
    monkeypatch.chdir(tmp_path)
    monkeypatch.setattr(play, "ROOT", tmp_path)
    monkeypatch.setattr(play.libsnd, "BUILD", tmp_path / "build")
    monkeypatch.setattr(play.libsnd, "REDUX", tmp_path / "bin/redux")
    return tmp_path


def fake_run(monkeypatch, text=None, **status):
    calls = []

    def run(cmd, cwd, env, **kw):
        calls.append((cmd, cwd, env))
        assert (cwd / "pcsx.json").read_text() == "{}\n"
        assert ("-debugger" in cmd) == (env["MML_R4_XA_MARKERS"] == "1")
        assert ("-no-debugger" in cmd) == (env["MML_R4_XA_MARKERS"] == "0")
        assert "-bios" in cmd and cmd[cmd.index("-bios") + 1].endswith("Scph7001.bin")
        kw["log"].write_text(text if text is not None else (
            "r4-play: jingle-key frame=320 mask=0x000007\n"
            "r4-play: PASS frames=1200 game_seconds=20.000\n"))
        return SimpleNamespace(**dict(dict(returncode=0, timed_out=False, exception=None, seconds=1.5, bios="test"), **status))

    monkeypatch.setattr(play.smoke, "run_group", run)
    return calls


def test_headroom_run_uses_dynarec_and_publishes_evidence(world, monkeypatch, capsys):
    calls = fake_run(monkeypatch)
    assert play.main(["--headless", "--unlimited"]) == 0
    cmd, cwd, env = calls[0]
    assert "-dynarec" in cmd and "-interpreter" not in cmd and "-no-ui" in cmd
    assert env["MML_R4_UNLIMITED"] == "1" and not cwd.exists()
    assert "jingle-key" in (world / "build/pc/r4-state/playback.log").read_text()
    assert "wall=1.500s game=20.000s" in capsys.readouterr().out


def test_windowed_playback_is_paced(world, monkeypatch):
    calls = fake_run(monkeypatch)
    assert play.main([]) == 0
    assert "-no-ui" not in calls[0][0] and calls[0][2]["MML_R4_UNLIMITED"] == "0"


@pytest.mark.parametrize("bios_args", [[], ["--bios", "bin/pcsx-redux/Scph7001.bin"],
                                      ["-bios", "bin/pcsx-redux/Scph7001.bin"]])
def test_relative_bios_resolves_from_repo_outside_cwd(world, monkeypatch, tmp_path, bios_args):
    elsewhere = world / "elsewhere"
    elsewhere.mkdir()
    monkeypatch.chdir(elsewhere)
    calls = fake_run(monkeypatch)
    assert play.main(bios_args) == 0
    cmd = calls[0][0]
    assert cmd[cmd.index("-bios") + 1] == str(world / "bin/pcsx-redux/Scph7001.bin")


@pytest.mark.parametrize("part,marker", [("bgm", "bgm-key"), ("door-xa", "xa-sector")])
@pytest.mark.parametrize("present", [False, True])
def test_each_part_requires_its_own_headless_evidence(world, monkeypatch, part, marker, present):
    text = "r4-play: PASS frames=5400 game_seconds=90.000\n"
    text += f"r4-play: {marker if present else 'jingle-key'} frame=300\n"
    calls = fake_run(monkeypatch, text)
    assert play.main(["--part", part, "--frames", "5400", "--headless"]) == (0 if present else 1)
    assert calls[0][2]["MML_R4_PART"] == part
    assert calls[0][2]["MML_R4_FRAMES"] == "5400"
    assert calls[0][2]["MML_R4_VERIFY_XA"] == ("1" if part == "door-xa" else "0")


def test_windowed_xa_avoids_spu_restarting_snapshots(world, monkeypatch):
    calls = fake_run(monkeypatch, "r4-play: PASS frames=1200 game_seconds=20.000\n")
    assert play.main(["--part", "door-xa"]) == 0
    assert calls[0][2]["MML_R4_VERIFY_XA"] == "0"


@pytest.mark.parametrize("extra", [["--timeout", "nan"], ["--timeout", "inf"], ["--frames", "100"],
                                   ["--unlimited"], ["--log", "build/pc/r4-state/pre-jingle.state"],
                                   ["--log", "build/us/MML.cue"], ["--log", "outside.log"]])
def test_setup_errors_never_start_redux_or_overwrite_inputs(world, monkeypatch, extra):
    calls = fake_run(monkeypatch)
    assert play.main(extra) == 2 and not calls
    assert (world / "build/us/MML.cue").read_text() == "input"
    assert (world / "build/pc/r4-state/pre-jingle.state").read_text() == "input"


@pytest.mark.parametrize("text,status", [
    ("r4-play: PASS frames=1200 game_seconds=20.000\n", {}),
    ("", {}), (None, {"timed_out": True}), (None, {"returncode": 1}), (None, {"exception": "ReservedInstruction"}),
    ("r4-play: jingle-key frame=320 mask=7\nr4-play: FAIL no tail\n", {}),
])
def test_incomplete_or_failed_playback_cannot_pass(world, monkeypatch, text, status):
    fake_run(monkeypatch, text, **status)
    assert play.main(["--headless"]) == 1


def tap_fixture(path, frames=882000):
    with wave.open(str(path), "wb") as wav:
        wav.setparams((2, 2, 44100, frames, "NONE", "not compressed"))
        wav.writeframes(bytes(frames * 4))
    return f"spu-wav: begin cycle=1000 rate=44100\nspu-wav: complete frames={frames} rate=44100 cycle={1000 + frames * 768} cd_frames=2352 cd_used=2352 cd_max_depth=2352\n"


def test_tap_requires_finalized_clock_matched_pcm(tmp_path):
    path = tmp_path / "tap.wav"
    text = tap_fixture(path)
    assert "samples=882000" in play.validate_tap(path, text, 1200)
    for bad in (text + text, text.replace("cycle=1000 ", "cycle=1768 "), text + "spu-wav: FAIL write\n"):
        with pytest.raises(play.libsnd.SetupError):
            play.validate_tap(path, bad, 1200)
    path.write_bytes(path.read_bytes()[:-4])
    with pytest.raises(play.libsnd.SetupError, match="truncated"):
        play.validate_tap(path, text, 1200)


def test_tap_publish_and_environment_isolation(world, monkeypatch):
    monkeypatch.setenv("MML_REDUX_SPU_WAV", "/outside.wav")
    monkeypatch.setenv("MML_REDUX_SPU_PARTS", "/outside.parts")
    monkeypatch.setenv("MML_REDUX_SPU_VOICES", "/outside.voices")
    calls = fake_run(monkeypatch)
    assert play.main(["--headless"]) == 0
    assert "MML_REDUX_SPU_WAV" not in calls[0][2]
    assert "MML_REDUX_SPU_PARTS" not in calls[0][2]
    assert "MML_REDUX_SPU_VOICES" not in calls[0][2]
    assert calls[0][2]["SDL_AUDIODRIVER"] == "dummy"

    def run(cmd, cwd, env, **kw):
        assert env["MML_REDUX_SPU_WAV"] == str(cwd / "spu.wav")
        text = tap_fixture(cwd / "spu.wav")
        kw["log"].write_text(text + "r4-play: jingle-key frame=320 mask=7\nr4-play: PASS frames=1200 game_seconds=20.000\n")
        return SimpleNamespace(returncode=0, timed_out=False, exception=None, seconds=1, bios="test")

    monkeypatch.setattr(play.smoke, "run_group", run)
    assert play.main(["--headless", "--spu-wav", "build/pc/tap.wav"]) == 0
    assert (world / "build/pc/tap.wav").stat().st_size == 44 + 882000 * 4


@pytest.mark.parametrize("extra", [[], ["--spu-wav", "outside.wav"],
    ["--spu-wav", "build/pc/r4-state/pre-jingle.state"],
    ["--spu-wav", "build/pc/r4-state/playback.log"]])
def test_tap_protects_destinations(world, monkeypatch, extra):
    calls = fake_run(monkeypatch)
    args = ["--headless", *extra] if extra else ["--spu-wav", "build/pc/tap.wav"]
    assert play.main(args) == 2 and not calls


def test_failed_tap_preserves_previous_capture(world, monkeypatch):
    destination = world / "build/pc/tap.wav"
    destination.write_bytes(b"previous result")
    fake_run(monkeypatch)
    assert play.main(["--headless", "--spu-wav", "build/pc/tap.wav"]) == 2
    assert destination.read_bytes() == b"previous result"


@pytest.mark.parametrize('extra', [[], ['--spu-wav','build/pc/voices'],
                                  ['--spu-wav','build/pc/out.wav','--spu-parts','build/pc/voices']])
def test_voice_path_must_have_wav_and_be_distinct(world, monkeypatch, extra):
    calls = fake_run(monkeypatch)
    assert play.main(['--headless','--spu-voices','build/pc/voices',*extra]) == 2
    assert not calls


def test_truncated_voice_capture_preserves_previous_wav(world, monkeypatch):
    destination = world/'build/pc/tap.wav'
    destination.write_bytes(b'old result')
    def run(cmd,cwd,env,**kw):
        assert env['MML_REDUX_SPU_VOICES'] == str(cwd/'spu.voices')
        text = tap_fixture(cwd/'spu.wav')
        (cwd/'spu.voices').write_bytes(bytes(384))
        kw['log'].write_text(text+'r4-play: jingle-key frame=320 mask=7\nr4-play: PASS frames=1200 game_seconds=20.000\n')
        return SimpleNamespace(returncode=0,timed_out=False,exception=None,seconds=1,bios='test')
    monkeypatch.setattr(play.smoke,'run_group',run)
    assert play.main(['--headless','--spu-wav','build/pc/tap.wav','--spu-voices','build/pc/voices']) == 2
    assert destination.read_bytes() == b'old result'
    assert not (world/'build/pc/voices').exists()


@pytest.mark.parametrize('extra',[[],['--spu-wav','build/pc/wet'],
    ['--spu-wav','build/pc/wet.state'],['--spu-wav','build/pc/out.wav','--spu-voices','build/pc/wet.state']])
def test_wet_and_history_paths_need_distinct_capture_outputs(world,monkeypatch,extra):
    calls=fake_run(monkeypatch)
    assert play.main(['--headless','--spu-wet','build/pc/wet',*extra])==2
    assert not calls


def test_truncated_wet_capture_preserves_prior_outputs(world,monkeypatch):
    destination=world/'build/pc/tap.wav';destination.write_bytes(b'previous')
    def run(cmd,cwd,env,**kw):
        assert env['MML_REDUX_SPU_WET']==str(cwd/'spu.wet')
        text=tap_fixture(cwd/'spu.wav')
        (cwd/'spu.wet').write_bytes(bytes(24))
        kw['log'].write_text(text+'r4-play: jingle-key frame=320 mask=7\nr4-play: PASS frames=1200 game_seconds=20.000\n')
        return SimpleNamespace(returncode=0,timed_out=False,exception=None,seconds=1,bios='test')
    monkeypatch.setattr(play.smoke,'run_group',run)
    assert play.main(['--headless','--spu-wav','build/pc/tap.wav','--spu-wet','build/pc/wet'])==2
    assert destination.read_bytes()==b'previous' and not (world/'build/pc/wet').exists()


def test_tap_cd_counters_and_door_xa_require_consumed_frames(tmp_path):
    path = tmp_path / "tap.wav"
    text = tap_fixture(path)
    assert "cd_used=2352" in play.validate_tap(path, text, 1200, "door-xa")
    for old, new in [("cd_used=2352", "cd_used=0"), ("cd_used=2352", "cd_used=2353"),
                     ("cd_max_depth=2352", "cd_max_depth=2353")]:
        with pytest.raises(play.libsnd.SetupError):
            play.validate_tap(path, text.replace(old, new), 1200, "door-xa")


@pytest.mark.parametrize("complete", [True,False])
def test_component_sidecar_is_validated_before_publication(world, monkeypatch, complete):
    destination = world / "build/pc/tap.wav"
    destination.write_bytes(b"old result")
    def run(cmd,cwd,env,**kw):
        assert env["MML_REDUX_SPU_PARTS"] == str(cwd / "spu.parts")
        text = tap_fixture(cwd / "spu.wav")
        (cwd / "spu.parts").write_bytes(bytes(882000*32-(0 if complete else 4)))
        kw["log"].write_text(text + "r4-play: jingle-key frame=320 mask=7\nr4-play: PASS frames=1200 game_seconds=20.000\n")
        return SimpleNamespace(returncode=0,timed_out=False,exception=None,seconds=1,bios="test")
    monkeypatch.setattr(play.smoke,"run_group",run)
    result = play.main(["--headless","--spu-wav","build/pc/tap.wav","--spu-parts","build/pc/tap.parts"])
    assert result == (0 if complete else 2)
    if complete:
        assert (world / "build/pc/tap.parts").stat().st_size == 882000*32
    else:
        assert destination.read_bytes() == b"old result"
        assert not (world / "build/pc/tap.parts").exists()


@pytest.mark.parametrize("present", [False, True])
def test_xa_marker_capture_requires_command_evidence(world, monkeypatch, capsys, present):
    text = "r4-play: xa-sector frame=300\nr4-play: PASS frames=1200 game_seconds=20.000\n"
    if present:
        text += "r4-xa: command=0x1b cycle=5670759111 frame=197 pc=0x80078c9c \n"
    calls = fake_run(monkeypatch, text)
    assert play.main(["--headless", "--part", "door-xa", "--xa-markers"]) == (0 if present else 2)
    assert "-interpreter" in calls[0][0] and "-dynarec" not in calls[0][0]
    if present:
        assert "mode=interpreter" in capsys.readouterr().out


@pytest.mark.parametrize('cycle,accepted', [(999, False), (1000, True), (677377000, False)])
def test_marker_outside_sample_clock_preserves_previous_wav(world, monkeypatch, cycle, accepted):
    destination = world / 'build/pc/marked.wav'
    destination.write_bytes(b'previous result')

    def run(cmd, cwd, env, **kw):
        text = tap_fixture(cwd / 'spu.wav')
        text += f'r4-xa: command=0x1b cycle={cycle} frame=1 pc=0x80078c9c \n'
        text += 'r4-play: xa-sector frame=300\nr4-play: PASS frames=1200 game_seconds=20.000\n'
        kw['log'].write_text(text)
        return SimpleNamespace(returncode=0, timed_out=False, exception=None, seconds=1, bios='test')

    monkeypatch.setattr(play.smoke, 'run_group', run)
    assert play.main(['--headless', '--part', 'door-xa', '--xa-markers',
                      '--spu-wav', 'build/pc/marked.wav']) == (0 if accepted else 2)
    if not accepted:
        assert destination.read_bytes() == b'previous result'
