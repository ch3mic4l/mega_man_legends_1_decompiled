#!/usr/bin/env python3
"""Play R4's jingle, door-XA or stage-BGM state in plain Redux.

Run from the repository: .venv/bin/python tools/pc/r4_play.py
By default the window closes after 1,200 vsyncs (20 game seconds). Start the recorder first.
--headless --unlimited measures headroom; unlimited is unsuitable for monitor recording.
--headless --spu-wav FILE captures the emulated sample clock independently of host speed.
All generated files, including Redux's settings and scratch cards, stay under build/.
"""
import argparse
import math
import os
from pathlib import Path
import re
import shutil
import sys
import tempfile
import wave

import redux_libsnd as libsnd

smoke = libsnd.smoke
ROOT = libsnd.ROOT


def validate_tap(path, text, vsyncs, part="jingle"):
    """Require finalized PCM and a sample count tied to Redux's CPU clock."""
    starts = re.findall(r"^spu-wav: begin cycle=(\d+) rate=44100$", text, re.M)
    ends = re.findall(r"^spu-wav: complete frames=(\d+) rate=44100 cycle=(\d+) cd_frames=(\d+) cd_used=(\d+) cd_max_depth=(\d+)$", text, re.M)
    if len(starts) != 1 or len(ends) != 1 or "spu-wav: FAIL" in text:
        raise libsnd.SetupError("WAV tap did not complete exactly once")
    frames, end, cd_frames, cd_used, cd_max_depth = map(int, ends[0])
    if not (0 <= cd_used <= min(cd_frames, frames) and
            0 <= cd_max_depth <= min(cd_frames, 44100 * 4)):
        raise libsnd.SetupError("WAV tap CD queue counters are inconsistent")
    if part == "door-xa" and cd_used == 0:
        raise libsnd.SetupError("door-xa tap consumed no CD frames")
    if frames != (end - int(starts[0])) // 768:
        raise libsnd.SetupError("WAV sample count differs from elapsed CPU cycles / 768")
    try:
        with wave.open(str(path), "rb") as wav:
            if (wav.getnchannels(), wav.getsampwidth(), wav.getframerate(), wav.getnframes()) != (2, 2, 44100, frames):
                raise libsnd.SetupError("WAV tap format/count differs from completion record")
            if len(wav.readframes(frames)) != frames * 4 or path.stat().st_size != 44 + frames * 4:
                raise libsnd.SetupError("WAV tap is truncated or has trailing data")
    except (wave.Error, EOFError) as e:
        raise libsnd.SetupError(f"invalid WAV tap: {e}") from e
    if abs(frames / 44100 - vsyncs / 60) > vsyncs / 60 * .01:
        raise libsnd.SetupError("WAV duration differs from nominal vsync duration by over 1%")
    return f"r4-play: spu-wav rate=44100 channels=2 bits=16 samples={frames} seconds={frames / 44100:.9f} vsyncs={vsyncs} cycles={end - int(starts[0])} cd_frames={cd_frames} cd_used={cd_used} cd_max_depth={cd_max_depth}"


def publish_wav(source, destination):
    """Publish validated binary output atomically, preserving an older result on failure."""
    libsnd.checked_destination(destination, "--spu-wav")
    destination.parent.mkdir(parents=True, exist_ok=True)
    fd, name = tempfile.mkstemp(prefix=destination.name + ".", dir=destination.parent)
    try:
        with os.fdopen(fd, "wb") as out, source.open("rb") as src:
            shutil.copyfileobj(src, out)
            out.flush()
            os.fsync(out.fileno())
        libsnd.checked_destination(destination, "--spu-wav")
        os.replace(name, destination)
    finally:
        if os.path.exists(name):
            os.unlink(name)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--state", default="build/pc/r4-state/pre-jingle.state")
    ap.add_argument("--part", choices=("jingle", "door-xa", "bgm"), default="jingle",
                    help="sound to verify after loading the corresponding prepared state")
    ap.add_argument("--bios", "-bios", default="bin/pcsx-redux/Scph7001.bin", help="BIOS passed to Redux's -bios flag")
    ap.add_argument("--redux", type=Path, help="override the installed PCSX-Redux executable")
    ap.add_argument("--headless", action="store_true")
    ap.add_argument("--unlimited", action="store_true")
    ap.add_argument("--interpreter", action="store_true", help="fallback if dynarec fails")
    ap.add_argument("--frames", type=int, default=1200)
    ap.add_argument("--timeout", type=float, default=120)
    ap.add_argument("--log", default="build/pc/r4-state/playback.log")
    ap.add_argument("--spu-wav", help="patched Redux sample-clock PCM, a plain file under build/; requires --headless")
    ap.add_argument("--spu-parts", help="optional raw s32 component sidecar under build/; requires --spu-wav")
    ap.add_argument("--spu-voices", help="optional 24 x (env, raw, dry L, dry R) s32 per frame; requires --spu-wav")
    ap.add_argument("--spu-wet", help="optional EON/control registers per frame and work-RAM checkpoints; requires --spu-wav")
    ap.add_argument("--alloc-input", action="store_true", help="observe allocator inputs via interpreter Exec breakpoints")
    ap.add_argument("--xa-markers", action="store_true", help="observe CD command writes in CPU cycles (requires interpreter debugger)")
    args = ap.parse_args(argv)
    try:
        if not 1200 <= args.frames <= 16000 or not math.isfinite(args.timeout) or args.timeout <= 0:
            raise libsnd.SetupError("--frames must be 1200..16000 and --timeout finite and positive")
        if args.unlimited and not args.headless:
            raise libsnd.SetupError("--unlimited requires --headless")
        state = libsnd.under_build(ROOT / args.state, "--state")
        log = libsnd.checked_destination(ROOT / args.log, "--log")
        wav = libsnd.checked_destination(ROOT / args.spu_wav, "--spu-wav") if args.spu_wav else None
        parts = libsnd.checked_destination(ROOT / args.spu_parts, "--spu-parts") if args.spu_parts else None
        voices = libsnd.checked_destination(ROOT / args.spu_voices, "--spu-voices") if args.spu_voices else None
        wet = libsnd.checked_destination(ROOT / args.spu_wet, "--spu-wet") if args.spu_wet else None
        history = Path(str(wet) + '.state') if wet else None
        if wet:
            history = libsnd.checked_destination(history, "--spu-wet state")
            if not wav or any(x in (wav, parts, voices, state, log) for x in (wet, history)):
                raise libsnd.SetupError("--spu-wet needs --spu-wav and distinct outputs")
        if voices and (not wav or voices in (wav, parts, state, log)):
            raise libsnd.SetupError("--spu-voices needs --spu-wav and a distinct output")
        if parts and (not wav or parts == wav or parts in (state, log)):
            raise libsnd.SetupError("--spu-parts needs --spu-wav and a distinct output")
        if wav and not args.headless:
            raise libsnd.SetupError("--spu-wav requires --headless")
        bios = (ROOT / args.bios).resolve()
        redux = (ROOT / args.redux).resolve() if args.redux else libsnd.REDUX
        cue = ROOT / "build/us/MML.cue"
        script = ROOT / "redux/r4_play.lua"
        for path in (state, bios, cue, script, redux):
            if not path.is_file():
                raise libsnd.SetupError(f"missing input: {path}")
        if log in (state, cue, bios, redux, script):
            raise libsnd.SetupError("--log must differ from the playback inputs")
        if wet in (cue, bios, redux, script) or history in (cue, bios, redux, script):
            raise libsnd.SetupError("--spu-wet must differ from playback inputs")
        if voices in (cue, bios, redux, script):
            raise libsnd.SetupError("--spu-voices must differ from playback inputs")
        if parts in (cue, bios, redux, script) or wav in (state, cue, bios, redux, script, log):
            raise libsnd.SetupError("--spu-wav must differ from inputs and --log")
        parent = libsnd.under_build(ROOT / "build/pc/r4-state", "scratch directory")
        parent.mkdir(parents=True, exist_ok=True)
        log.parent.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="play-", dir=parent) as work:
            work = Path(work)
            # Empty local config isolates the user's OpenBIOS preference and saved debugger settings.
            (work / "pcsx.json").write_text("{}\n")
            subtick = os.getenv("MML_R4_SUBTICK") == "1"
            debugger = args.xa_markers or args.alloc_input or subtick
            if subtick and not args.interpreter:
                raise libsnd.SetupError("MML_R4_SUBTICK=1 requires --interpreter")
            cmd = ["nice", "-n", "10", "stdbuf", "-oL", "-eL", str(redux),
                   "-lua_stdout", "-debugger" if debugger else "-no-debugger", "-no-gdb", "-no-webserver",
                   "-interpreter" if args.interpreter or debugger else "-dynarec", "-softgpu", "-bios", str(bios),
                   "-memcard1", str(work / "mc1.mcd"), "-memcard2", str(work / "mc2.mcd"),
                   "-iso", str(cue), "-run", "-dofile", str(script)]
            if args.headless:
                cmd.append("-no-ui")
            env = dict(os.environ, MML_R4_STATE=str(state), MML_R4_FRAMES=str(args.frames),
                       MML_R4_UNLIMITED="1" if args.unlimited else "0", MML_R4_PART=args.part,
                       MML_R4_VERIFY_XA="1" if args.headless and args.part == "door-xa" else "0")
            env["MML_R4_ALLOC_SCRIPT"] = str(ROOT / "redux/r4_alloc_input.lua") if args.alloc_input else ""
            env["MML_R4_XA_MARKERS"] = "1" if args.xa_markers else "0"
            env.pop("MML_REDUX_SPU_WAV", None)
            env.pop("MML_REDUX_SPU_PARTS", None)
            env.pop("MML_REDUX_SPU_VOICES", None)
            env.pop("MML_REDUX_SPU_WET", None)
            if wet:
                env["MML_REDUX_SPU_WET"] = str(work / "spu.wet")
            if voices:
                env["MML_REDUX_SPU_VOICES"] = str(work / "spu.voices")
            if parts:
                env["MML_REDUX_SPU_PARTS"] = str(work / "spu.parts")
            if args.headless:
                env["SDL_AUDIODRIVER"] = "dummy"
            if wav:
                env["MML_REDUX_SPU_WAV"] = str(work / "spu.wav")
            with smoke.terminate_guard():
                result = smoke.run_group(cmd, cwd=work, env=env, timeout=args.timeout, grace=5, log=work / "redux.log")
            text = (work / "redux.log").read_text(errors="replace")
            libsnd.write_output(log, text, "--log")
            if args.alloc_input:
                from r4_alloc_input import validate_redux
                validate_redux(text)
            if args.xa_markers:
                commands = re.findall(r"^r4-xa: command=0x1b cycle=(\d+) frame=\d+ pc=0x[0-9a-f]+\s*$", text, re.M)
                if not commands:
                    raise libsnd.SetupError("XA marker capture lacks a ReadS command write (see --log)")
                if wav:
                    starts = re.findall(r"^spu-wav: begin cycle=(\d+) rate=44100$", text, re.M)
                    ends = re.findall(r"^spu-wav: complete frames=\d+ rate=44100 cycle=(\d+) ", text, re.M)
                    if len(starts) != 1 or len(ends) != 1 or not all(int(starts[0]) <= int(c) < int(ends[0]) for c in commands):
                        raise libsnd.SetupError("ReadS command marker lies outside the WAV clock (see --log)")
            if wav:
                if result.returncode or result.timed_out or result.exception or "r4-play: FAIL" in text:
                    raise libsnd.SetupError("playback failed; WAV not published (see --log)")
                metadata = validate_tap(work / "spu.wav", text, args.frames, args.part)
                if not re.search(rf"^r4-play: PASS frames={args.frames} game_seconds={args.frames / 60:.3f}\s*$", text, re.M):
                    raise libsnd.SetupError("playback incomplete; WAV not published (see --log)")
                marker = {"jingle": "jingle-key", "door-xa": "xa-sector", "bgm": "bgm-key"}[args.part]
                if f"r4-play: {marker} " not in text:
                    raise libsnd.SetupError("playback lacks sound evidence; WAV not published (see --log)")
                if wet:
                    import r4_wet
                    with wave.open(str(work / "spu.wav"), "rb") as captured:
                        try:
                            r4_wet.validate_redux(work / "spu.wet", captured.getnframes())
                        except ValueError as error:
                            raise libsnd.SetupError(str(error)) from error
                if voices:
                    with wave.open(str(work / "spu.wav"), "rb") as captured:
                        if (work / "spu.voices").stat().st_size != captured.getnframes() * 384:
                            raise libsnd.SetupError("SPU voice count differs from WAV")
                if parts:
                    with wave.open(str(work / "spu.wav"), "rb") as captured:
                        if (work / "spu.parts").stat().st_size != captured.getnframes() * 32:
                            raise libsnd.SetupError("SPU component count differs from WAV")
                if wet:
                    publish_wav(work / "spu.wet", wet)
                    publish_wav(work / "spu.wet.state", history)
                if voices:
                    publish_wav(work / "spu.voices", voices)
                if parts:
                    publish_wav(work / "spu.parts", parts)
                publish_wav(work / "spu.wav", wav)
                libsnd.write_output(log, text + metadata + "\n", "--log")
                print(metadata)
        passed = re.findall(rf"^r4-play: PASS frames={args.frames} game_seconds={args.frames / 60:.3f}\s*$", text, re.M)
        marker = {"jingle": "jingle-key", "door-xa": "xa-sector", "bgm": "bgm-key"}[args.part]
        # XA snapshots are headless-only: real-time recording must not restart the SPU thread.
        evidence = (args.part == "door-xa" and not args.headless) or f"r4-play: {marker} " in text
        ok = (result.returncode == 0 and not result.timed_out and not result.exception
              and len(passed) == 1 and evidence and "r4-play: FAIL" not in text)
        print(f"r4-play: {'PASS' if ok else 'FAIL'} wall={result.seconds:.3f}s game={args.frames / 60:.3f}s "
              f"mode={'interpreter' if args.interpreter or args.xa_markers or args.alloc_input else 'dynarec'} speed={'unlimited' if args.unlimited else 'real-time'} "
              f"({smoke.bios_text(result.bios)}) log={log}")
        return 0 if ok else 1
    except (libsnd.SetupError, smoke.SetupError, OSError) as e:
        print(f"r4-play: setup error: {e}", file=sys.stderr)
        return 2
    except smoke.Terminated as e:
        return 128 + e.signum


if __name__ == "__main__":
    raise SystemExit(main())
