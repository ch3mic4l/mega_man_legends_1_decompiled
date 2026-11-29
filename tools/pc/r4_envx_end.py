#!/usr/bin/env python3
"""Measure CPU and mixer ENVX across a synthetic one-shot ADPCM ending in Redux.

The RAM runner prints the pre-KON ENDX bit. Its verdict uses the pre-KON
ENVX value and requires a post-KON ENDX clear before counting the terminal set.
"""
import argparse
import math
import os
import re
import struct
import sys
import tempfile
from pathlib import Path

import r4_kon_gap
from redux_vram import REDUX, ROOT, SetupError, build_guest, redux_command, smoke, syms_lua

TICKS_PER_SAMPLE = 96
OFFSETS = (-1, *range(0, 129, 4), 512)
VOICE = struct.Struct("<4i")  # ENVX, raw, dry left and dry right
FRAME_SIZE = 24 * VOICE.size


def measure(log, capture):
    rows = [tuple(map(int, row)) for row in
            re.findall(r"^envx-end: (\d+) (\d+) (\d+)[ \t]*$", log, re.M)]
    if len(rows) != len(OFFSETS) or not re.search(r"^envx-end: 35 rows\s*$", log, re.M):
        raise SetupError(f"incomplete CPU mailbox ({len(rows)} rows)")
    if rows[0][0] != 0xffff or any(
        abs(ticks - offset * TICKS_PER_SAMPLE) > 2
        for offset, (ticks, _, _) in zip(OFFSETS[1:], rows[1:])
    ):
        raise SetupError("CPU mailbox timer does not follow the guest schedule")
    if any(endx not in (0, 1) or not 0 <= envx <= 0xffff for _, endx, envx in rows):
        raise SetupError("invalid CPU mailbox value")
    frame_count = re.search(r"^spu-wav: complete frames=(\d+)", log, re.M)
    if frame_count is None:
        raise SetupError("no spu-wav frame count")
    frames = int(frame_count[1])
    stores, keys = r4_kon_gap.parse(log)
    if len(keys) != 1 or keys[0][1] != 0 or "spu-off:" in log:
        raise SetupError("expected a single voice-0 KON and no KOFF")
    key, _ = keys[0]
    if sum(s.reg == 0xd88 and s.sample == key and s.value == 1 for s in stores) != 1:
        raise SetupError("voice tap key disagrees with store clock")
    if capture.stat().st_size != frames * FRAME_SIZE or key < 1 or frames < key + 512:
        raise SetupError("missing or truncated mixer frames")

    # Both taps start on the same sample clock. The guest can finish just
    # before the mixer renders +512, in which case the final frame is +511.
    with capture.open("rb") as stream:
        stream.seek((key - 1) * FRAME_SIZE)
        data = stream.read((min(frames - key, 513) + 1) * FRAME_SIZE)
    mixer = [VOICE.unpack_from(data, start) for start in range(0, len(data), FRAME_SIZE)]
    last_offset = len(mixer) - 2
    print(f"envx-end: KON sample {key}; mixer captured through +{last_offset}")
    print("offset timer_ticks CPU_ENDX CPU_ENVX mixer_offset mixer_ENVX")
    for offset, (ticks, endx, envx) in zip(OFFSETS, rows):
        mixer_offset = min(offset, last_offset)
        print(f"{offset:6d} {ticks:11d} {endx:8d} {envx:8d} "
              f"{mixer_offset:12d} {mixer[mixer_offset + 1][0]:10d}")

    # The first post-KON samples can still see ENDX from before KON.
    first_clear = next((i for i in range(1, len(rows)) if rows[i][1] == 0), None)
    if first_clear is None:
        print("envx-end: inconclusive (ENDX never cleared after KON)")
        return 1
    first_endx = next((OFFSETS[i] for i in range(first_clear + 1, len(rows)) if rows[i][1] == 1), None)
    last_audible = max((offset for offset, (envx, _, left, right) in enumerate(mixer[1:])
                        if envx or left or right), default=None)
    silent = last_audible + 1 if last_audible is not None and last_audible < last_offset else None
    _, late_endx, late_envx = rows[-1]
    ok = (rows[0][2] == 0 and first_endx == 36 and silent == 60 and
          (late_endx, late_envx) == (1, 0x3fff))
    endx_text = "unset" if first_endx is None else f"{first_endx:+d}"
    silent_text = "unobserved" if silent is None else f"+{silent}"
    print(f"envx-end: {'PASS' if ok else 'FAIL'}, {len(rows)} CPU rows, first ENDX {endx_text}, "
          f"mixer silent {silent_text}, CPU ENDX {late_endx} and ENVX 0x{late_envx:04x} at +512")
    return 0 if ok else 1


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--redux", type=Path, default=REDUX, help="CPU-clocked Redux capture build")
    parser.add_argument("--timeout", type=float, default=120, help="Redux wall-clock limit in seconds")
    args = parser.parse_args()
    try:
        redux = args.redux.resolve()
        if not redux.is_file() or not math.isfinite(args.timeout) or args.timeout <= 0:
            raise SetupError("need a Redux binary and a finite positive timeout")
        with tempfile.TemporaryDirectory(prefix="r4-envx-end-") as folder:
            work = Path(folder)
            exe, symbols = build_guest(work, ROOT / "tools/trace/r4_envx_end.S",
                                       ROOT / "tools/pc/redux/gte_player.ld", "r4_envx_end",
                                       ("results", "results_end", "finished_spin"))
            syms, log, voices = (work / name for name in ("syms.lua", "redux.log", "spu.voices"))
            syms.write_text(syms_lua(symbols))
            env = {name: value for name, value in os.environ.items() if not name.startswith("MML_REDUX_SPU_")}
            env.update(SDL_AUDIODRIVER="dummy", MML_ENVX_SYMBOLS=str(syms), MML_REDUX_SPU_LIVE="1",
                       MML_REDUX_SPU_WAV=str(work / "spu.wav"), MML_REDUX_SPU_VOICES=str(voices),
                       MML_REDUX_SPU_STORES="1")
            cmd = redux_command(redux, exe, ROOT / "redux/r4_envx_end.lua",
                                (work / "mc1.mcd", work / "mc2.mcd"))
            run = smoke.run_group(cmd, cwd=work, env=env, timeout=args.timeout, log=log)
            if run.returncode != 0 or run.exception or run.timed_out:
                raise SetupError(f"Redux exit {run.returncode}, timeout={run.timed_out}: "
                                 + " | ".join(list(run.tail)[-4:]))
            return measure(log.read_text(errors="replace"), voices)
    except (SetupError, OSError, ValueError, smoke.SetupError, smoke.Terminated) as exc:
        print(f"envx-end: error: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
