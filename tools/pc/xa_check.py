#!/usr/bin/env python3
"""M6 exit test 4: an XA file decoded by the C decoder equals the Python reference, sample for sample; plus a WAV for the human listen
(docs/pc-port/cd-layer.md, "CD layer", "XA"; `make pc-xa`; needs `make extract` and `make`, nothing else).

    .venv/bin/python tools/pc/xa_check.py [--cue FILE ...] [--name XA1812E.XA] [--program build/pc/pc_xacheck] [--out build/pc/xa]
                                          [--no-build]

For each image (default: disks/us/MML.cue, and build/us/MML.cue when it exists) the wrapper finds the XA file's first sector in
extract/us/disc.xml and its length from the extracted file (a "mixed" file holds 2336 bytes per sector), takes the inventory of its
audio+real-time sectors per (file, channel) with tools/pc/xa_ref.py, and runs `build/pc/pc_xacheck`, which reads every one of those
streams through the CD layer the way the game does (Setmode 0xC8, Setfilter, Setloc, ReadS, the model advanced) with the C decoder
on the drive's XA sink, and writes the decoder's PCM under build/pc/xa/<image>/. The same streams are decoded by xa_ref.py straight from
the image and the two PCM byte strings are compared: per stream `MATCH` or `DIFF` (the first differing sample index and the two values, the
count of differing samples). Then two negative runs on the reference side, which must make the comparison fail: a wrong filter coefficient
and a history zeroed at every sector. A WAV per stream (the C decoder's PCM at the stream's source rate) goes to build/pc/xa/<image>/wav/;
the first one's path and the player's command line are printed for the human listen. No game data is stored: PCM and WAVs stay under
build/ (an outside or symlinked --out is a setup error), the image is only read, and the output holds counts, indices, sample values at a
first difference and SHA-1s of PCM.

Last line `pc-xa: PASS (...)` / `pc-xa: FAIL (...)`; exit 0 / 1 a comparison failed (or a run timed out) / 2 setup error.
"""
import argparse
import hashlib
import re
import subprocess
import sys
from array import array
from contextlib import contextmanager
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import cd_check  # noqa: E402
import jobs  # noqa: E402  (the one job cap, tools/pc/jobs.py)
import xa_ref  # noqa: E402

SetupError = cd_check.SetupError
DISC_XML = "extract/us/disc.xml"
CONFIG = "config/disc.us.yaml"
XA_NAME = "XA1812E.XA"
MIXED_SECTOR = 2336          # dumpsxiso's "mixed" extraction: the sector without its 12 sync and 4 header bytes
TIMEOUT = 600
STREAM_RE = re.compile(r"^stream file=(\d+) channel=(\d+) sectors=(\d+) frames=(\d+) bytes=(\d+) channels=(\d+) rate=(\d+) "
                       r"formats=(\d+) resets=(\d+) reserved=(\d+) sha1=([0-9a-f]{40})$")


def xml_lba(xml_text, name):
    m = re.search(rf'<file\b[^>]*\bname="{re.escape(name)}"[^>]*\boffs="(\d+)"', xml_text)
    if m is None:
        raise SetupError(f"{DISC_XML}: no <file> element with offs for {name}")
    return int(m.group(1))


def sectors_of(size, name=XA_NAME):
    if size <= 0 or size % MIXED_SECTOR != 0:
        raise SetupError(f"extracted {name}: {size} bytes is not a whole number of {MIXED_SECTOR}-byte sectors")
    return size // MIXED_SECTOR


def to_samples(pcm):
    a = array("h")
    a.frombytes(pcm[:len(pcm) - len(pcm) % 2])
    if sys.byteorder == "big":
        a.byteswap()
    return a


def compare(ref, got):
    """Compare two S16LE byte strings sample for sample. Returns {"match": bool, "samples": (ref, got), "first": index or None,
    "values": (ref, got) at the first difference, "differing": count (the length difference counts as differing samples)}."""
    a, b = to_samples(ref), to_samples(got)
    n = min(len(a), len(b))
    first, differing = None, 0
    if a[:n] != b[:n]:
        for i in range(n):
            if a[i] != b[i]:
                differing += 1
                if first is None:
                    first = i
    extra = abs(len(a) - len(b)) + (len(ref) % 2) + (len(got) % 2)
    if first is None and extra:
        first = n
    values = (a[first] if first is not None and first < len(a) else None, b[first] if first is not None and first < len(b) else None)
    return {"match": first is None, "samples": (len(a), len(b)), "first": first, "values": values, "differing": differing + extra}


def describe_diff(r):
    ref, got = r["values"]
    show = lambda v: "none" if v is None else str(v)  # noqa: E731
    return (f"first at sample {r['first']}: reference {show(ref)}, C {show(got)}; {r['differing']} differing samples "
            f"(reference {r['samples'][0]} samples, C {r['samples'][1]})")


@contextmanager
def wrong_filter():
    """The reference with one filter coefficient wrong (the negative run: this must not compare equal)."""
    old = xa_ref.POS
    xa_ref.POS = (old[0], old[1] + 1, old[2], old[3])
    try:
        yield
    finally:
        xa_ref.POS = old


def reference(image, lba, count, file, channel, reset_every_sector=False):
    """xa_ref's PCM of one stream; with reset_every_sector the history is zeroed before each sector (the other negative run)."""
    if not reset_every_sector:
        return xa_ref.decode_stream(image, lba, count, file, channel)[0]
    chunks = []
    for n in range(lba, lba + count):
        raw = image.read(n)
        if not xa_ref.is_xa_audio(raw) or xa_ref.subheader(raw)[:2] != (file, channel):
            continue
        r = xa_ref.decode_sector(raw, xa_ref.StreamState())
        if r is not None:
            chunks.append(xa_ref.pcm_bytes(r[3]))
    return b"".join(chunks)


def parse_stream_lines(text):
    """{(file, channel): {...}} from the program's `stream ...` lines."""
    out = {}
    for line in text.splitlines():
        m = STREAM_RE.match(line.strip())
        if m:
            f, c, sectors, frames, nbytes, channels, rate, formats, resets, reserved = (int(x) for x in m.groups()[:10])
            out[(f, c)] = {"sectors": sectors, "frames": frames, "bytes": nbytes, "channels": channels, "rate": rate,
                           "formats": formats, "resets": resets, "reserved": reserved, "sha1": m.group(11)}
    return out


def image_label(cue):
    """A directory name for an image: its path relative to the repository with the separators and the extension turned into dashes."""
    p = Path(cue)
    try:
        p = p.relative_to(ROOT)
    except ValueError:
        pass
    return re.sub(r"[^A-Za-z0-9]+", "-", p.with_suffix("").as_posix()).strip("-") or "image"


def clean_dir(d):
    """Make `d` (checked to lie under build/ without symbolic links) and remove the .pcm/.wav files an earlier run left there, so a
    stale file can never be taken for this run's output."""
    d.mkdir(parents=True, exist_ok=True)
    for sub in (d, d / "wav"):
        if sub.is_symlink():
            raise SetupError(f"{sub}: a symbolic link")
        if sub.exists():
            for f in sub.iterdir():
                if f.suffix in (".pcm", ".wav"):
                    if f.is_symlink() or not f.is_file():
                        raise SetupError(f"{f}: not a plain file")
                    f.unlink()
    (d / "wav").mkdir(exist_ok=True)


def run_program(program, argv, log, label):
    try:
        r = subprocess.run(["nice", "-n", "10", str(program)] + argv, capture_output=True, text=True, timeout=TIMEOUT,
                           cwd=ROOT)           # the program confines its --out to <repository root>/build (baked in), whatever the cwd
    except subprocess.TimeoutExpired:
        log.write(f"== {label}: timed out after {TIMEOUT} s\n")
        log.flush()
        return None, ""
    log.write(f"== {label}: exit {r.returncode}\n{r.stdout}{r.stderr}")
    log.flush()
    return r.returncode, r.stdout


def check_image(cue, lba, count, program, out_root, log, wav_paths):
    """Returns (failures: [str], summary dict). Prints one line per stream."""
    label = image_label(cue)
    out = under_out(out_root / label)
    clean_dir(out)
    image = xa_ref.Image(cue)
    try:
        streams, _other = xa_ref.inventory(image, lba, count)
        if not streams:
            raise SetupError(f"{label}: no XA audio sectors in LBA {lba}..{lba + count - 1}")
        argv = ["--cue", str(cue), "--lba", str(lba), "--count", str(count), "--out", str(out)]
        for (f, c) in sorted(streams):
            argv += ["--stream", f"{f}:{c}"]
        code, stdout = run_program(program, argv, log, label)
        failures = []
        if code == 2:
            raise SetupError(f"{label}: the program reports a setup error: {cd_check.last_line(stdout)}")
        if code != 0 or not cd_check.last_line(stdout).startswith("pc-xacheck: PASS"):
            return [f"{label}: pc_xacheck {cd_check.describe(code)}: {cd_check.last_line(stdout)}"], {}
        lines = parse_stream_lines(stdout)
        total_samples = 0
        refs = {}
        for key in sorted(streams):
            f, c = key
            tag = f"{label} file {f} channel {c}"
            pcm_path = out / f"f{f:02x}c{c:02x}.pcm"
            if key not in lines or not pcm_path.is_file():
                failures.append(f"{tag}: the program wrote no result")
                print(f"DIFF {tag}: no result from the program")
                continue
            ref = reference(image, lba, count, f, c)
            refs[key] = ref
            got = pcm_path.read_bytes()
            r = compare(ref, got)
            info = lines[key]
            problems = []
            if info["sectors"] != streams[key]["sectors"]:
                problems.append(f"the C decoder took {info['sectors']} sectors, the inventory has {streams[key]['sectors']}")
            if info["resets"] or info["reserved"] or info["formats"] != 1:
                problems.append(f"resets {info['resets']}, reserved {info['reserved']}, formats {info['formats']}")
            if hashlib.sha1(got).hexdigest() != info["sha1"]:
                problems.append("the PCM file's SHA-1 is not the one the program printed")
            if r["match"] and not problems:
                total_samples += r["samples"][0]
                print(f"MATCH {tag}: {info['sectors']} sectors, {r['samples'][0]} samples, {info['channels']} channel(s) at "
                      f"{info['rate']} Hz, sha1 {info['sha1']}")
                wav = out / "wav" / f"f{f:02x}c{c:02x}.wav"
                xa_ref.write_wav(wav, got, info["channels"], info["rate"])
                wav_paths.append(wav)
            else:
                msg = describe_diff(r) if not r["match"] else "; ".join(problems)
                if r["match"] is False and problems:
                    msg += "; " + "; ".join(problems)
                failures.append(f"{tag}: {msg}")
                print(f"DIFF {tag}: {msg}")
        # the negative runs: a wrong filter and a history zeroed at every sector must make the comparison fail
        if not failures:
            for what, kwargs, ctx in (("wrong filter coefficient", {}, wrong_filter()), ("history zeroed every sector",
                                                                                      {"reset_every_sector": True}, None)):
                differing = 0
                if ctx is not None:
                    with ctx:
                        differing = sum(not compare(reference(image, lba, count, f, c), refs[(f, c)])["match"] for (f, c) in refs)
                else:
                    differing = sum(not compare(reference(image, lba, count, f, c, **kwargs), refs[(f, c)])["match"] for (f, c) in refs)
                print(f"negative {label}: {what}: {differing} of {len(refs)} streams compare unequal")
                if differing == 0:
                    failures.append(f"{label}: the negative run '{what}' did not make any stream differ")
        return failures, {"label": label, "streams": len(streams), "samples": total_samples}
    finally:
        image.close()


def under_out(path):
    return cd_check.under_build(path)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--cue", action="append", help="an image to check (default: the config's cue, and the rebuilt one if present)")
    ap.add_argument("--name", default=XA_NAME, help="the XA file on the disc (default %(default)s)")
    ap.add_argument("--program", default="build/pc/pc_xacheck")
    ap.add_argument("--out", default="build/pc/xa")
    ap.add_argument("--no-build", action="store_true", help="do not run ninja for the program first")
    args = ap.parse_args(argv)
    try:
        return check(args)
    except (SetupError, xa_ref.XaError, OSError, ValueError, yaml.YAMLError) as e:
        print(f"pc-xa: setup error: {e}")
        return 2


def check(args):
    out = cd_check.under_build(args.out)
    program = cd_check.under_build(args.program)
    cd_check.preflight(out, ["xacheck.log"])        # before the first mkdir or subprocess (the image directories follow below)
    config = yaml.safe_load((ROOT / CONFIG).read_text())
    if not (ROOT / DISC_XML).is_file():
        raise SetupError(f"{DISC_XML} is missing (make extract)")
    lba = xml_lba((ROOT / DISC_XML).read_text(), args.name)
    extracted = ROOT / "extract/us/disc/CDDATA/XA" / args.name
    if not extracted.is_file():
        raise SetupError(f"{extracted.relative_to(ROOT)} is missing (make extract)")
    count = sectors_of(extracted.stat().st_size, args.name)
    cues = [ROOT / c for c in args.cue] if args.cue else [ROOT / config["cue"]]
    if not args.cue and (ROOT / "build/us/MML.cue").is_file():
        cues.append(ROOT / "build/us/MML.cue")
    for c in cues:
        if not c.is_file():
            raise SetupError(f"{c}: no such image (make extract / make disc)")
    # every output is judged before the first mkdir or subprocess: the log and, per image, its directory and the wav one below it
    stream = "f[0-9a-f][0-9a-f]c[0-9a-f][0-9a-f]"              # the generated names: f<file>c<channel>.pcm / .wav
    cd_check.preflight(out, [], [(f"{image_label(c)}{sub}", f"{stream}.{ext}") for c in cues for sub, ext in (("", "pcm"), ("/wav", "wav"))])
    out.mkdir(parents=True, exist_ok=True)
    if not args.no_build:
        r = subprocess.run(["nice", "-n", "19", "ninja", "-f", "build/pc/build.ninja", "-j", str(jobs.PC_JOBS), str(program.relative_to(ROOT))], cwd=ROOT)
        if r.returncode != 0:
            raise SetupError("building the program failed")
    if not program.is_file():
        raise SetupError(f"{program}: not built")

    failures, wavs, summaries = [], [], []
    with cd_check.open_log(out / "xacheck.log") as log:
        for cue in cues:
            f, s = check_image(cue, lba, count, program, out, log, wavs)
            failures += f
            if s:
                summaries.append(s)
    if wavs:
        first = wavs[0]
        print(f"listen: {cd_check.label_of(first)} (a WAV per stream is under {cd_check.label_of(first.parent)}); or play a stream through "
              f"the CD layer, the decoder and SDL3:")
        print(f"  build/pc/pc_xaplay --listen --cue disks/us/MML.cue --lba {lba} --count {count} --file 1 --channel 0")
    if failures:
        print(f"pc-xa: FAIL ({'; '.join(failures)}; log {cd_check.label_of(out / 'xacheck.log')})")
        return 1
    n_streams = sum(s["streams"] for s in summaries)
    n_samples = sum(s["samples"] for s in summaries)
    print(f"pc-xa: PASS ({len(cues)} image(s), {args.name} at LBA {lba} ({count} sectors), {n_streams} streams, {n_samples} samples "
          f"sample-exact equal, a wrong filter and a history reset make the comparison fail)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
