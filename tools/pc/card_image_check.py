#!/usr/bin/env python3
"""Card images across Redux's BIOS and the HLE, both directions (docs/pc-card.md, "Memory card", "T6: images across"; M7 task 19, T6).

    .venv/bin/python tools/pc/card_image_check.py [--write-images] [--captures DIR] [--out DIR] [--program PATH] [--no-build]

`make pc-card-image`. Needs `make`, `make redux`'s captures of `tools/pc/redux_libcard.py --variant xout --variant xin --variant xinbadsum
--variant xinbadsize` in --captures (default build/pc/libcard); never runs Redux.

(a) Redux -> HLE. `xout` is a Redux run in which the original BIOS wrote the cards: slot 1 Redux's own fresh card with the game's saves
    (DASH00-04 and a two-block STL00, formula data), slot 2 the `populated` image formatted and given one save. The tool loads the card copies
    the run kept (`xout.slot1.mcd`, `xout.slot2.mcd`, the probe's copies of the card files at the end of the run: their FNV-1a must be the one
    the log records) into `pc_cardtest --card-image read` (the HLE: `firstfile`/`nextfile`, `open`/`read`/`close`) and requires: the same
    names and sizes, in the same order, that Redux's own `firstfile`/`nextfile` listed during the run; the formula bytes (FNV-1a of the first N
    bytes) from every `read`, the hash Redux's `read` of the file gave too; no ERROR event; and the checksums of the image (header, the 15
    directory frames, the 20 broken-sector frames, frame 63) valid by `tools/pc/mcd_ref.py`, a second implementation of the rules, whose own
    listing must equal the HLE's.
(b) HLE -> Redux. `pc_cardtest --card-image write` makes the cards the HLE writes (create, write, format: no delete call exists in the HLE) from
    the game's save sequence into build/pc/card-image/hle1.mcd and hle2.mcd; `mcd_ref.py` validates every checksum, its listing and the bytes
    it reads equal the formula. Redux then loaded them as `-memcard1`/`-memcard2` (variant `xin`): the tool requires, from that capture, that
    the starting card copies are the files just written (FNV-1a pinned: a different file is "stale capture", exit 1), that Redux's listing has
    the same names and sizes, that its `read` of every file returns the formula bytes (the hash), that no ERROR event became ready, and that
    every call returned what it returns on a good card.
Negative controls, each of which must fail in the direction it is fed: a copy of the Redux card with one checksum byte of a directory frame
    changed, and one with a directory entry's size changed (the checksum made right again), through the HLE and `mcd_ref.py`; the same two
    changes made to the HLE's card (hle1.badsum.mcd, hle1.badsize.mcd) and given to Redux (variants `xinbadsum`, `xinbadsize`): the capture of
    each is judged by the same rules and must fail.

Everything is written under build/ (the confinement rules of the other `pc-*` checks); the data is a formula of ours, no game bytes. Output:
one line per check and a last line `pc-card-image: PASS (...)` / `FAIL (...)`. Exit 0 / 1 a difference / 2 setup error (a missing capture or
program, an unusable output path, a program that exits 2). `--write-images` only writes the HLE's cards (and the two changed ones) and exits
0: the step before the Redux capture of the `xin` variants.
"""
import argparse
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import buildpath  # noqa: E402
import cd_check  # noqa: E402
import mcd_inspect  # noqa: E402
import mcd_ref  # noqa: E402
import redux_libcard as rc  # noqa: E402
from cd_check import SetupError  # noqa: E402

PROGRAM = "build/pc/pc_cardtest"
TIMEOUT = 120
BLOCK = mcd_inspect.BLOCK
TITLE = rc.TITLE
READY = rc.READY
ERROR_EVENTS = (1, 5)                 # the SW and HW ERROR events of rc.EVENTS
OUT_FILES = ("hle1.mcd", "hle2.mcd", "hle1.badsum.mcd", "hle1.badsize.mcd", "card_image.log")
# what the HLE writes for `xin`: the game's save sequence per file; slot 2 first writes a file of another name and formats (the BIOS's own
# format flow), so the image it leaves is the formatted card with only the DASH file in it
HLE_EXTRA = {1: [("TMP00", 1, 100)]}
# the changes of the negative controls: (directory frame, what): the checksum byte of DASH01's frame, the size field of DASH01's frame
BADSUM_FRAME = 2
BADSIZE_FRAME = 2
BADSIZE_VALUE = 0x4000


def expected(files):
    """[(name, size, n, fnv)] of a plan's file list: the dirent name and size (blocks x 8 KiB) and the hash of the n bytes written."""
    return [(TITLE + nm, blocks * BLOCK, n, mcd_inspect.fnv1a(mcd_inspect.pattern_k(0, n))) for nm, blocks, n in files]


def seal(frame):
    frame[127] = mcd_inspect.xor_sum(frame[:127])


def change_sum(img, frame):
    """A copy of `img` with the last byte (the checksum) of 128-byte frame `frame` changed by one bit."""
    b = bytearray(img)
    b[frame * 128 + 127] ^= 1
    return bytes(b)


def change_size(img, frame, size):
    """A copy of `img` with the size field of directory frame `frame` set to `size` and the checksum made right again."""
    b = bytearray(img)
    f = bytearray(b[frame * 128:(frame + 1) * 128])
    f[4:8] = size.to_bytes(4, "little")
    seal(f)
    b[frame * 128:(frame + 1) * 128] = f
    return bytes(b)


# --- the image, by the reference -------------------------------------------------------------------------------------------------

def reference_problems(img, want):
    """What `mcd_ref.py` says about an image: formatted, every checksum of frames 0, 1-15, 16-35 and 63 valid, the listing and the bytes
    (the formula's first n of each file) equal `want` ([(name, size, n, fnv)] in directory order). Returns (problems, listing)."""
    c = mcd_ref.Card(img)
    problems = []
    if not c.formatted():
        problems.append("the reference: the card is not formatted")
        return problems, []
    for n in [0] + list(range(1, 16)) + list(range(16, 36)) + [63]:
        if not c.sum_ok(n):
            problems.append(f"the reference: the checksum of frame {n} is wrong")
    got = []
    code, e = c.first("*")
    while code == "OK":
        got.append((e["name"], e["size"], e["block"]))
        code, e = c.next()
    if [(a, b) for a, b, _k in got] != [(w[0], w[1]) for w in want]:
        problems.append(f"the reference lists {[(a, b) for a, b, _k in got]}, expected {[(w[0], w[1]) for w in want]}")
        return problems, got
    for (nm, size, k), (_n, _s, n, h) in zip(got, want):
        code, data = c.read(k, 0, n)
        if code != "OK" or mcd_inspect.fnv1a(data) != h:
            problems.append(f"the reference's read of {nm} is {code}, hash differs" if code == "OK" else f"the reference's read of {nm} is {code}")
    return problems, got


# --- the HLE ------------------------------------------------------------------------------------------------------------------------

def run_program(program, args, log, what):
    argv = ["nice", "-n", "10", str(program), "--card-image"] + [str(a) for a in args]
    try:
        r = subprocess.run(argv, capture_output=True, text=True, timeout=TIMEOUT, cwd=ROOT, start_new_session=True)
    except subprocess.TimeoutExpired:
        raise SetupError(f"{what}: timed out after {TIMEOUT} s")
    log.write(f"== {what}: exit {r.returncode}\n{r.stdout}{r.stderr}")
    if r.returncode != 0:
        raise SetupError(f"{what}: the program exits {r.returncode}: {cd_check.last_line(r.stderr) or cd_check.last_line(r.stdout)}")
    return r.stdout


def parse_hle(text):
    """{'slots': {s: 'present'|'none'}, 'listed': {s: [(name, size)]}, 'reads': {(s, name): (n, ret, fnv)}, 'error': N, 'done': bool,
    'writes': {(s, name): ret}, 'ready': {s: ret}}."""
    out = {"slots": {}, "listed": {}, "reads": {}, "writes": {}, "ready": {}, "error": None, "done": False, "formats": {}}
    for line in text.splitlines():
        w = line.split()
        if not w:
            continue
        if w[0] == "events":
            out["error"] = int(w[1].split("=")[1])
        elif w == ["done"]:
            out["done"] = True
        elif w[0] == "slot" and len(w) >= 3:
            s = int(w[1])
            if w[2] in ("present", "none"):
                out["slots"][s] = w[2]
            elif w[2] == "ready":
                out["ready"][s] = int(w[3].split("=")[1])
            elif w[2] == "listed":
                out["listed"].setdefault(s, [])
            elif w[2] == "file":
                out["listed"].setdefault(s, []).append((w[3], int(w[5])))
            elif w[2] == "read":
                out["reads"][(s, w[3])] = (int(w[4].split("=")[1]), int(w[5].split("=")[1]), int(w[6].split("=")[1], 16))
            elif w[2] == "write":
                out["writes"][(s, w[3])] = int(w[6].split("=")[1])
            elif w[2] == "format":
                out["formats"][s] = int(w[3].split("=")[1])
    return out


def hle_read_problems(res, want, tag):
    """The HLE's answers for slot cards `want` = {slot: [(name, size, n, fnv)]}."""
    problems = []
    if not res["done"]:
        problems.append(f"{tag}: the program did not finish")
    if res["error"] != 0:
        problems.append(f"{tag}: an ERROR event became ready ({res['error']} times)")
    for s, files in want.items():
        got = res["listed"].get(s)
        if got != [(w[0], w[1]) for w in files]:
            problems.append(f"{tag}: slot {s} listed {got}, expected {[(w[0], w[1]) for w in files]}")
        for nm, size, n, h in files:
            short = nm[len(TITLE):]
            r = res["reads"].get((s, short))
            if r is None or r[1] != n or r[2] != h:
                problems.append(f"{tag}: slot {s} read of {short}: {r}, expected n={n} ret={n} fnv={h:08X}")
    return problems


def spec_read(files_by_slot):
    return [f"{s}:{nm}:{n}" for s, files in sorted(files_by_slot.items()) for nm, _b, n in files]


# --- Redux's capture --------------------------------------------------------------------------------------------------------------

def load_capture(capdir, variant):
    path = Path(capdir) / f"{variant}.log"
    if not path.is_file():
        raise SetupError(f"{cd_check.label_of(path)} is missing (a retained capture of tools/pc/redux_libcard.py --variant {variant})")
    problems, logs = rc.revalidate(variant, path)
    if problems:
        raise SetupError(f"{cd_check.label_of(path)} does not validate against its plan: {problems[0]}")
    return logs


def redux_facts(logs):
    """{'listed': {slot: [(name, size)]}, 'reads': {(slot, index): (n, hash)}, 'opens': [ret...], 'errors': N, 'cards': {tag: (slot, fnv)}}
    from a validated log of `xout` / `xin`: the listing steps `l<slot>-first` / `l<slot>-next-<i>` (an entry counts while the call returned a
    pointer), the hash of every `g<slot>-f<i>-wait-read` step, every open's return, the READY stores to the ERROR events, the card copies."""
    f = {"listed": {}, "reads": {}, "opens": [], "errors": 0, "cards": {}, "read_rets": []}
    for st in logs:
        for i, status, _pc, _t in st.evw:
            if i in ERROR_EVENTS and status == READY:
                f["errors"] += 1
        for tag, (slot, _ln, fnv) in st.cards.items():
            f["cards"][tag] = (slot, fnv)
        t = st.tag
        if t.startswith("l") and (t.endswith("-first") or "-next-" in t):
            slot = int(t[1])
            if st.ret[0] != 0:
                raw = st.mem["dirent"][1]
                name = raw[:20].split(b"\0")[0].decode("latin-1")
                f["listed"].setdefault(slot, []).append((name, int.from_bytes(raw[0x18:0x1C], "little")))
            else:
                f["listed"].setdefault(slot, [])
        elif t.startswith("g") and t.endswith("-wait-read"):
            slot, idx = int(t[1]), int(t.split("-f")[1].split("-")[0])
            _addr, n, h = st.hashes["dst"]
            f["reads"][(slot, idx)] = (n, h)
        elif t.startswith("g") and t.endswith("-open-r"):
            f["opens"].append(st.ret[0])
    return f


def redux_problems(facts, want, tag):
    """`want` = {slot: [(name, size, n, fnv)]}: Redux's listing and read hashes, no ERROR event, every open succeeded."""
    problems = []
    if facts["errors"]:
        problems.append(f"{tag}: Redux made an ERROR event ready ({facts['errors']} times)")
    for s, files in want.items():
        got = facts["listed"].get(s)
        if got != [(w[0], w[1]) for w in files]:
            problems.append(f"{tag}: Redux's listing of slot {s} is {got}, expected {[(w[0], w[1]) for w in files]}")
        for i, (nm, _size, n, h) in enumerate(files):
            r = facts["reads"].get((s, i))
            if r is None or r != (n, h):
                problems.append(f"{tag}: Redux's read of slot {s} file {nm}: {None if r is None else (r[0], f'{r[1]:08x}')}, expected {(n, f'{h:08x}')}")
    if any(r < 0 for r in facts["opens"]):
        problems.append(f"{tag}: a Redux open for reading failed")
    return problems


# --- the two directions -----------------------------------------------------------------------------------------------------------

def direction_a(program, capdir, outdir, log, img1, img2, tag):
    """Redux's cards through the HLE and the reference: the problems found. `img1`/`img2` are the cards (the unchanged copies, or a changed
    one for a negative control)."""
    want = {1: expected([(nm, b, n) for nm, b, n in rc.XOUT_FILES[0]]), 2: expected(rc.XOUT_FILES[1])}
    problems = []
    for s, img in ((1, img1), (2, img2)):
        pr, _ = reference_problems(img, want[s])
        problems += [f"{tag}: slot {s}: {p}" for p in pr]
    p1, p2 = outdir / f"{tag}.1.mcd", outdir / f"{tag}.2.mcd"
    publish(p1, img1, "a card image")
    publish(p2, img2, "a card image")
    spec = spec_read({1: rc.XOUT_FILES[0], 2: rc.XOUT_FILES[1]})
    res = parse_hle(run_program(program, ["read", p1.relative_to(ROOT), p2.relative_to(ROOT)] + spec, log, f"read {tag}"))
    problems += hle_read_problems(res, want, f"{tag}: the HLE")
    return problems


def direction_b(capdir, variant, want, images, tag):
    """A Redux capture of the HLE's cards (`xin*`): its starting card copies are `images` ({slot: bytes}), its listing and reads equal `want`."""
    logs = load_capture(capdir, variant)
    f = redux_facts(logs)
    problems = []
    for slot, tagname in ((1, "snap-start-1"), (2, "snap-start-2")):
        got = f["cards"].get(f"xin:{tagname}")
        if got is None:
            raise SetupError(f"{variant}.log has no card copy {tagname!r}")
        if got[1] != mcd_inspect.fnv1a(images[slot]):
            problems.append(f"{tag}: stale capture: Redux's slot {slot} started from a card with hash {got[1]:08x}, the file written now has "
                            f"{mcd_inspect.fnv1a(images[slot]):08x} (rerun redux_libcard.py --variant {variant})")
    problems += redux_problems(f, want, f"{tag}: Redux")
    return problems


def publish(path, data, what):
    buildpath.publish_confined(path, data, what, build=ROOT / "build", error=SetupError)


def write_hle_images(program, outdir, log):
    """The HLE's cards, then the two changed ones: returns (img1, img2)."""
    p1, p2 = outdir / "hle1.mcd", outdir / "hle2.mcd"
    spec = []
    for s in (1, 2):
        files = rc.XIN_FILES[s - 1]
        if s == 2:
            spec += [f"2:{nm}:{b}:{n}" for nm, b, n in HLE_EXTRA[1]] + ["2:format"]
        spec += [f"{s}:{nm}:{b}:{n}" for nm, b, n in files]
    res = parse_hle(run_program(program, ["write", p1.relative_to(ROOT), p2.relative_to(ROOT)] + spec, log, "write the HLE cards"))
    problems = []
    if not res["done"] or res["error"] != 0:
        problems.append("the HLE write run did not finish cleanly")
    img1, img2 = p1.read_bytes(), p2.read_bytes()
    publish(outdir / "hle1.badsum.mcd", change_sum(img1, BADSUM_FRAME), "the changed card")
    publish(outdir / "hle1.badsize.mcd", change_size(img1, BADSIZE_FRAME, BADSIZE_VALUE), "the changed card")
    return img1, img2, res, problems


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--write-images", action="store_true", help="only write the HLE's cards and the two changed ones, then exit 0")
    ap.add_argument("--captures", default="build/pc/libcard", metavar="DIR")
    ap.add_argument("--out", default="build/pc/card-image", metavar="DIR")
    ap.add_argument("--program", default=PROGRAM)
    ap.add_argument("--no-build", action="store_true", help="do not run ninja for the program first")
    args = ap.parse_args(argv)
    try:
        return check(args)
    except (SetupError, OSError, ValueError, KeyError) as e:
        print(f"pc-card-image: setup error: {e}")
        return 2


def check(args):
    out = cd_check.under_build(args.out)
    program = cd_check.under_build(args.program)
    capdir = cd_check.under_build(args.captures)
    cd_check.preflight(out, list(OUT_FILES) + [f"{n}.{k}.mcd" for n in ("a-good", "a-badsum", "a-badsize") for k in (1, 2)], [("", ("*.mcd",))])
    out.mkdir(parents=True, exist_ok=True)
    if not args.no_build:
        r = subprocess.run(["nice", "-n", "19", "ninja", "-f", str((program.parent / "build.ninja").relative_to(ROOT)), "-j3",
                            str(program.relative_to(ROOT))], cwd=ROOT)
        if r.returncode != 0:
            raise SetupError("building the program failed")
    if not program.is_file():
        raise SetupError(f"{cd_check.label_of(program)}: not built")
    findings = []
    lines = []

    def report(name, problems, must_fail=False):
        if must_fail:
            ok = bool(problems)
            who = {k: sum(1 for p in problems if k in p) for k in ("the reference", "the HLE", "Redux")}
            by = ", ".join(f"{k} {n}" for k, n in who.items() if n)
            lines.append(f"{name}: {'FAILS as it must' if ok else 'PASSES (it must fail)'}" + (f" [{by}] ({problems[0]})" if ok else ""))
            if not ok:
                findings.append(f"{name}: the negative control did not fail")
        else:
            lines.append(f"{name}: {'MATCH' if not problems else 'DIFF'}")
            for p in problems:
                lines.append("    " + p)
            findings.extend(problems)

    with cd_check.open_log(out / "card_image.log") as log:
        img1, img2, hle_res, wp = write_hle_images(program, out, log)
        if args.write_images:
            for p in wp:
                print(p)
            print(f"pc-card-image: wrote the HLE's cards under {cd_check.label_of(out)} (hle1 {mcd_inspect.fnv1a(img1):08x}, hle2 "
                  f"{mcd_inspect.fnv1a(img2):08x}); capture the xin variants of redux_libcard.py next")
            return 1 if wp else 0
        findings.extend(wp)
        # (b) the HLE's cards: the reference validates, the HLE lists and reads them back
        want_b = {1: expected(rc.XIN_FILES[0]), 2: expected(rc.XIN_FILES[1])}
        pb = []
        for s, img in ((1, img1), (2, img2)):
            pr, _ = reference_problems(img, want_b[s])
            pb += [f"hle{s}: {p}" for p in pr]
        res = parse_hle(run_program(program, ["read", (out / "hle1.mcd").relative_to(ROOT), (out / "hle2.mcd").relative_to(ROOT)]
                                    + spec_read({1: rc.XIN_FILES[0], 2: rc.XIN_FILES[1]}), log, "read the HLE's cards back"))
        pb += hle_read_problems(res, want_b, "the HLE reads its own cards")
        report("HLE image, reference + HLE read-back", pb)
        # (b) Redux loads them
        report("HLE -> Redux (xin)", direction_b(capdir, "xin", want_b, {1: img1, 2: img2}, "xin"))
        bad1 = (out / "hle1.badsum.mcd").read_bytes()
        bad2 = (out / "hle1.badsize.mcd").read_bytes()
        report("HLE -> Redux, one checksum byte wrong (xinbadsum)",
               direction_b(capdir, "xinbadsum", want_b, {1: bad1, 2: img2}, "xinbadsum"), must_fail=True)
        report("HLE -> Redux, one directory size changed (xinbadsize)",
               direction_b(capdir, "xinbadsize", want_b, {1: bad2, 2: img2}, "xinbadsize"), must_fail=True)
        rp1, _ = reference_problems(bad1, want_b[1])
        rp2, _ = reference_problems(bad2, want_b[1])
        report("HLE image with one checksum byte wrong, reference", rp1, must_fail=True)
        report("HLE image with one directory size changed, reference", rp2, must_fail=True)
        # (a) Redux's cards
        r1, r2 = capdir / "xout.slot1.mcd", capdir / "xout.slot2.mcd"
        for p in (r1, r2):
            if not p.is_file():
                raise SetupError(f"{cd_check.label_of(p)} is missing (redux_libcard.py --variant xout writes it)")
        x1, x2 = r1.read_bytes(), r2.read_bytes()
        xlogs = load_capture(capdir, "xout")
        xf = redux_facts(xlogs)
        want_a = {1: expected(rc.XOUT_FILES[0]), 2: expected(rc.XOUT_FILES[1])}
        pa = []
        for s, img, tag in ((1, x1, "xout:snap-end-1"), (2, x2, "xout:snap-end-2")):
            if xf["cards"].get(tag, (None, None))[1] != mcd_inspect.fnv1a(img):
                pa.append(f"{tag}: the kept card file is not the copy the log records")
        pa += redux_problems(xf, want_a, "xout: Redux's own run")
        pa += direction_a(program, capdir, out, log, x1, x2, "a-good")
        report("Redux -> HLE (xout)", pa)
        report("Redux card with one checksum byte wrong, through the HLE",
               direction_a(program, capdir, out, log, change_sum(x1, BADSUM_FRAME), x2, "a-badsum"), must_fail=True)
        report("Redux card with one directory size changed, through the HLE",
               direction_a(program, capdir, out, log, change_size(x1, BADSIZE_FRAME, BADSIZE_VALUE), x2, "a-badsize"), must_fail=True)
        for ln in lines:
            print(ln)
            log.write(ln + "\n")
    n_files = sum(len(v) for v in rc.XOUT_FILES.values()) + sum(len(v) for v in rc.XIN_FILES.values())
    if findings:
        print(f"pc-card-image: FAIL ({len(findings)} finding(s); log {cd_check.label_of(out / 'card_image.log')})")
        return 1
    print(f"pc-card-image: PASS (Redux -> HLE {sum(len(v) for v in rc.XOUT_FILES.values())} files in 2 slots, HLE -> Redux "
          f"{sum(len(v) for v in rc.XIN_FILES.values())} files in 2 slots, names, sizes and hashes equal, no ERROR event; 6 negative controls fail "
          f"as they must; {n_files} file checks)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
