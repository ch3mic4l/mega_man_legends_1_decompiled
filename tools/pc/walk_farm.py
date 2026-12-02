#!/usr/bin/env python3
"""Random walks on the compute farm: one one-core job per (stage, seed), a ranked table of the path stops (docs/commands.md; docs/hard/hard-m7-farmwalk1.md).

  .venv/bin/python tools/pc/walk_farm.py [--stages 1-30] [--seeds 1-32] [--frames 60000] [--binary PATH] [--cue FILE] [--cards-dir DIR]
                                         [--out FILE.md] [--results FILE.json] [--timeout S] [--deadline S] [--mem SIZE] [--where any|nfs|local]
                                         [--remote USER@HOST] [-v]
  .venv/bin/python tools/pc/walk_farm.py --gc N [--remote USER@HOST]

What a job does is `tools/pc/swalk.sh N SEED FRAMES` without the card generation: Continue from a card that holds stage N (a card of a forged save, made here
once per stage, see below), then the press script of `tools/pc/walkgen.py SEED` from pass 5600, `pc_game` headless on the SDL dummy drivers, `--card1-scratch`.
The same stage and seed reach the same pass and the same stop as `swalk.sh` on this machine with the same binary.

Flow. (1) The stage cards (131,072 B each, game output) are made HERE by `game_run.py --save-at ... --save-card` (pc_game builds in the repository's absolute path
and writes a new card only there, so a job cannot make one) and kept in `build/pc/walkfarm/cards-<binary sha>/`; the cards of a stage that already has one are
not made again. (2) The program and the disc image go to the farm's data share once, content-addressed: `<data dir>/walk/pc_game-<sha256>` and
`<data dir>/walk/MML-<sha256>.bin` (game data on the farm share only: user 2026-10-23; also on the node's share, so `--where any` can use it; `--gc N` keeps the
newest N programs and the newest disc image). (3) A run folder `<runs dir>/wk-<token>/` holds the job script, the cue sheet, the stage cards, one press script per
seed and the batch lists; one `farm map -d --key mml-wk-<token>-a1` runs one job per walk (`bash ftjob.sh bNNN`, one core, `--mem`, `-t` from the walk's timeout);
a job writes `res/<walk>.out` (the program's output without its press and pad lines), `.meta` (`rc=N secs=S node=X`), `.time` (peak KB, seconds) and `.info`
(`last_pass=P last_stage=S presses_down=N`: the last scripted input the game saw, a lower bound of the pass reached, within one leg of the walk). Waiting,
resubmits (a `lost` or out-of-memory job once), the node's copy of the run folder, reading each result from the side the job ran on and the cleanup on every exit
path (jobs cancelled, run folder deleted and checked to be gone) are `functest_farm.py`'s, which this script runs as a subclass.

Verdicts (`game_run.classify`): a walk REACHED the frame bound (`pc_game: frames N reached`, exit 0), STOPPED at a `pc_missing_*` stub (the path stop: the function, its
unit, its size), or FAILED (a hang past `--timeout`, a crash, a `ps1:` fatal, a second stop line, a setup error, no result). A stop is data, not a failure.
Output (`--out`, default `docs/hard/hard-m7-farmwalk1.md`): the walk per stage, then the stops ranked by the walks they ended with their stages, size and tier
(`tools/progress.py`); the full per-walk results are kept as JSON (`--results`, default `build/pc/walkfarm/last.json`, inside build/).
The last line: `walk-farm: DONE (N walks: R reached F frames, S stopped, X failed; J job(s), W s wall)`.

Exit 0 the run completed (stops listed), 1 some walk FAILED (listed), 2 setup or farm error (no program or disc image, farm unreachable, rejected submit, a walk
without a result after the one retry, a deadline, a cleanup that could not be confirmed), 130 cancelled with the cleanup confirmed.
"""
import argparse
import hashlib
import json
import os
import re
import shlex
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(ROOT / "tools"))
import functest_farm as ff  # noqa: E402
import game_run as gr  # noqa: E402
import walkgen  # noqa: E402

DEFAULT_STAGES = "1-30"
DEFAULT_SEEDS = "1-32"
FRAMES = 60000
WALK_START = 5600                   # walkgen's default: after Continue has loaded the stage
TIMEOUT = 1800.0                    # wall-clock seconds per walk (a walk takes 4-30 s; a hang ends here as that walk's FAIL)
DEADLINE = 14400.0
MEM = "512M"
MAX_WALKS = 999                     # one job per walk, named b001..b999 (functest_farm's job ids)
BUILD = ROOT / "build"
WORK = BUILD / "pc/walkfarm"
OUT_DOC = "docs/hard/hard-m7-farmwalk1.md"
CARD_TIMEOUT = 300
GEN_JOBS = 5
ENTRY0_STAGES = (18,)               # swalk.sh: stage 18's save needs --save-entry 0
WALK_RE = re.compile(r"^s(\d{2})x(\d{1,3})$")
STOP_RE = re.compile(r"^pc_missing_(func|lib): (?:(\w+):)?(\w+)(?: \((.*)\))?\s*$")
SIZE_RE = re.compile(r"(\d+) bytes")
INFO_RE = re.compile(r"last_pass=(\d*) last_stage=(\d*) presses_down=(\d+)")
FRAMES_REACHED_RE = re.compile(r"^pc_game: frames (\d+) reached$", re.M)
WALK_BIN_RE = re.compile(r"^(pc_game-[0-9a-f]{64}|MML-[0-9a-f]{64}\.bin)$")
WALK_UP_RE = re.compile(r"^(pc_game-[0-9a-f]{64}|MML-[0-9a-f]{64}\.bin)\.up-[0-9a-f]{16}$")

WJOB = r'''#!/bin/bash
# generated by tools/pc/walk_farm.py: runs the walks of one batch (one each), one result per walk (no game data in this file)
set -u
batch=${1:-}
case $batch in b[0-9][0-9][0-9]) ;; *) echo "ftjob: bad batch '$batch'"; exit 2;; esac
. ./env.sh      # PG DISC EXESHA FRAMES TIMEOUT and the sdl drivers
[ -x "$PG" ] || { echo "ftjob: no program $PG"; exit 2; }
[ -f "$DISC" ] || { echo "ftjob: no disc image $DISC"; exit 2; }
R=$PWD
mkdir -p res work
n=0; bad=0
while read -r w; do
  case $w in s[0-9][0-9]x[0-9]|s[0-9][0-9]x[0-9][0-9]|s[0-9][0-9]x[0-9][0-9][0-9]) ;; *) echo "ftjob: bad walk name"; exit 2;; esac
  [ -e "res/$w.meta" ] && continue
  st=${w:1:2}; seed=${w#*x}
  d="work/$batch"; rm -rf "$d"; mkdir -p "$d"
  ln -s "$DISC" "$d/MML.bin"; cp MML.cue "$d/MML.cue"
  s=$(date +%s%N)
  ( ulimit -c 0
    export MML_PC_MISSING=abort SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy
    exec /usr/bin/time -f '%M %e' -o "res/$w.time.tmp" timeout -k 10 "$TIMEOUT" "$PG" --cue "$R/$d/MML.cue" --exe-sha1 "$EXESHA" \
      --card1 "$R/cards/$st.mcd" --card1-scratch --press cd:9+400 START --press cd:9+700 DOWN --press cd:9+800 CROSS --press cd:9+1100 CROSS \
      --press cd:9+1300 CROSS --press cd:9+1500 CROSS --press-file "$R/press/$seed.txt" --frames "$FRAMES" ) > "$d/full.log" 2>&1 < /dev/null
  rc=$?
  e=$(date +%s%N)
  grep -av '^pc_game: \(press [0-9]\+ \|pad mask \)\|^timeout: the monitored command dumped core' "$d/full.log" | tail -n 80 > "res/$w.out.tmp"
  last=$(grep -a ' at pass=' "$d/full.log" | tail -n 1)
  lp=$(printf '%s\n' "$last" | sed -n 's/.* at pass=\([0-9]*\) .*/\1/p')
  ls_=$(printf '%s\n' "$last" | sed -n 's/.* stage=\([0-9]*\) .*/\1/p')
  dn=$(grep -ac '^pc_game: press [0-9]\+ .* down at pass=' "$d/full.log")
  printf 'last_pass=%s last_stage=%s presses_down=%s\n' "$lp" "$ls_" "$dn" > "res/$w.info"
  rm -rf "$d"
  mv -f "res/$w.out.tmp" "res/$w.out"; [ ! -e "res/$w.time.tmp" ] || mv -f "res/$w.time.tmp" "res/$w.time"
  printf 'rc=%s secs=%s node=%s\n' "$rc" "$(( (e - s) / 1000000 ))" "${FARM_NODE:-?}" > "res/$w.meta.tmp" && mv -f "res/$w.meta.tmp" "res/$w.meta"
  n=$((n + 1)); [ "$rc" = 0 ] || bad=$((bad + 1))
done < "in/$batch.txt"
echo "ftjob $batch walks=$n nonzero=$bad node=${FARM_NODE:-?}"
'''


def parse_range(text, what):
    """[ints] from `1-30`, `1,3,5-8`: sorted, no duplicates."""
    out = set()
    for part in text.split(","):
        m = re.match(r"^(\d+)(?:-(\d+))?$", part.strip())
        if not m:
            raise ValueError(f"{what} {text!r}: expected numbers such as 1-30 or 1,3,5-8")
        lo, hi = int(m.group(1)), int(m.group(2) or m.group(1))
        if hi < lo:
            raise ValueError(f"{what} {text!r}: {lo}-{hi} is empty")
        out.update(range(lo, hi + 1))
    return sorted(out)


def walk_name(stage, seed):
    return f"s{stage:02d}x{seed}"


def cue_text(path):
    """The cue sheet with its single FILE line pointing at `MML.bin` (the job links the image there), and the image's path; anything else is refused."""
    text = Path(path).read_text()
    files = re.findall(r'^\s*FILE\s+"([^"]+)"\s+BINARY\s*$', text, re.M)
    if len(files) != 1 or len(re.findall(r"^\s*FILE\b", text, re.M)) != 1:
        raise ff.FarmError(f"{path}: expected a cue sheet with exactly one `FILE \"...\" BINARY` line")
    return re.sub(r'^(\s*FILE\s+)"[^"]+"', r'\1"MML.bin"', text, flags=re.M), Path(path).resolve().parent / files[0]


def parse_stop(out):
    """(kind, unit, function, size or None, the stop line) of the first `pc_missing_*` line of a walk's output, or None."""
    for line in out.splitlines():
        m = STOP_RE.match(line)
        if m:
            sz = SIZE_RE.search(m.group(4) or "")
            return m.group(1), m.group(2) or "main", m.group(3), int(sz.group(1)) if sz else None, line.strip()
    return None


def judge_walk(entry, timeout, frames):
    """The verdict of one walk's result files, or None when it has none. A dict {kind, ...}: kind `reached`, `stop` or `fail`; `last_pass` and
    `last_stage` from the info file (None if the game saw no scripted input), `secs`, `node`, `peak_kb`, `msg` (game_run's one-line message)."""
    if entry is None or "meta" not in entry or "out" not in entry:
        return None
    m = re.match(r"^rc=(\d+) secs=(\d+) node=(\S+)\s*$", entry["meta"])
    if not m:
        return None
    rc, secs, node = int(m.group(1)), int(m.group(2)) / 1000.0, m.group(3)
    timed_out = rc == 124
    if rc > 128:
        rc = -(rc - 128)
    out = entry["out"]
    im = INFO_RE.search(entry.get("info", ""))
    last_pass = int(im.group(1)) if im and im.group(1) else None
    last_stage = int(im.group(2)) if im and im.group(2) else None
    down = int(im.group(3)) if im else 0
    t = entry.get("time", "").strip().splitlines()
    tm = re.match(r"^(\d+) ", t[-1]) if t else None
    res = {"secs": round(secs, 1), "node": node, "peak_kb": int(tm.group(1)) if tm else 0, "last_pass": last_pass, "last_stage": last_stage, "presses_down": down}
    if timed_out:
        res.update(kind="fail", msg=f"pc-game: FAIL (no exit within {timeout:g} s: hang)")
        return res
    ok, msg = gr.classify(rc, out)
    res["msg"] = msg
    stop = parse_stop(out) if ok and msg.startswith("pc-game: stopped at") else None
    if stop:
        res.update(kind="stop", stop_kind=stop[0], unit=stop[1], function=stop[2], size=stop[3], line=stop[4])
        return res
    fm = FRAMES_REACHED_RE.findall(out)
    if ok and fm and int(fm[-1]) == frames:
        res["kind"] = "reached"
        return res
    res.update(kind="fail", msg=msg if not ok else f"pc-game: FAIL (exited 0 without 'frames {frames} reached')")
    return res


# ---- the stops' size and tier (tools/progress.py) -------------------------------------------------------------------------------------------

def tier_lookup(names):
    """{(unit, function): (size, tier)} for the stop functions, from the expected objects (`make`) and the C sources (tools/progress.py). A function it cannot
    place is ("?", "?"): the table says so instead of guessing."""
    out = {k: (None, "?") for k in names}
    if not names:
        return out
    try:
        import progress  # noqa: PLC0415
        units = progress.load_units(ROOT)
    except (SystemExit, Exception) as e:    # noqa: BLE001  (a missing objdiff.json or object is a missing column, not a failed run)
        print(f"walk_farm: no tier column ({e})", file=sys.stderr)
        return out
    by_fn = {}
    for u in units:
        try:
            for fn, size in progress.object_functions(ROOT / u["target"]).items():
                by_fn.setdefault(fn, []).append((u, size))
        except Exception:       # noqa: BLE001, S112
            continue
    measured = {}
    for unit, fn in names:
        cands = by_fn.get(fn, [])
        pref = [c for c in cands if f"/{unit}/" in "/" + c[0]["source"]] if unit != "main" else []
        pref = pref or cands
        if not pref:
            continue
        u, size = pref[0]
        try:
            if u["name"] not in measured:
                measured[u["name"]] = progress.measure_unit(ROOT, u)
            out[(unit, fn)] = (size, measured[u["name"]][fn][0].lower())
        except Exception:       # noqa: BLE001
            out[(unit, fn)] = (size, "?")
    return out


# ---- the report -------------------------------------------------------------------------------------------------------------------------------

def summarize(verdicts, stages, seeds, frames):
    """(per-stage rows, ranked stops, counts) from {walk name: verdict}."""
    per_stage, stops = {}, {}
    counts = {"reached": 0, "stop": 0, "fail": 0}
    for st in stages:
        row = {"reached": [], "stop": [], "fail": []}
        for sd in seeds:
            v = verdicts[walk_name(st, sd)]
            counts[v["kind"]] += 1
            row[v["kind"]].append(sd)
            if v["kind"] == "stop":
                s = stops.setdefault((v["unit"], v["function"]), {"walks": [], "size": v.get("size"), "kind": v["stop_kind"], "line": v["line"]})
                s["walks"].append((st, sd))
        per_stage[st] = row
    ranked = sorted(stops.items(), key=lambda kv: (-len(kv[1]["walks"]), kv[1]["size"] or 10 ** 9, kv[0]))
    return per_stage, ranked, counts


def seed_list(seeds):
    """`1-4, 7, 9-12` from a sorted list."""
    out, i = [], 0
    while i < len(seeds):
        j = i
        while j + 1 < len(seeds) and seeds[j + 1] == seeds[j] + 1:
            j += 1
        out.append(str(seeds[i]) if i == j else f"{seeds[i]}-{seeds[j]}")
        i = j + 1
    return ", ".join(out)


def render_doc(verdicts, stages, seeds, frames, tiers, meta):
    per_stage, ranked, counts = summarize(verdicts, stages, seeds, frames)
    n = len(stages) * len(seeds)
    L = [f"# m7-farmwalk1: random walks on the farm ({meta.get('date', '')})", ""]
    L.append(f"{n} walks ({len(stages)} stages x {len(seeds)} seeds, `tools/pc/walk_farm.py`; one one-core farm job each, `pc_game` {meta.get('binary_sha', '')[:12]} "
             f"on the lane's tree {meta.get('commit', '')[:10]}, {frames:,} frames, `walkgen.py` from pass {WALK_START}): "
             f"**{counts['reached']} reached {frames:,} frames, {counts['stop']} stopped, {counts['fail']} failed**; {meta.get('jobs', '?')} job(s), {meta.get('wall', '?')} s wall.")
    L += ["", "The frames column of a stopped walk is the last scripted input the game saw before the stop (`last_pass`), a lower bound within one leg of the walk "
          "(30-600 passes). The tier is the function's tier at the walked tree (`tools/progress.py`).", ""]
    L += ["## The stops, ranked by the walks they ended", ""]
    if ranked:
        L += ["| rank | walks | stop | unit | size | tier | stages | seeds (stage:seeds) |", "|---|---|---|---|---|---|---|---|"]
        for i, ((unit, fn), s) in enumerate(ranked, 1):
            size, tier = tiers.get((unit, fn), (None, "?"))
            size = s["size"] if s["size"] is not None else size
            by_stage = {}
            for st, sd in s["walks"]:
                by_stage.setdefault(st, []).append(sd)
            stages_s = ", ".join(str(st) for st in sorted(by_stage))
            seeds_s = "; ".join(f"{st}: {seed_list(sorted(sd))}" for st, sd in sorted(by_stage.items()))
            L.append(f"| {i} | {len(s['walks'])} | `{fn}` | {unit} | {f'{size} B' if size is not None else '?'} | {tier} | {stages_s} | {seeds_s} |")
        L += ["", "Stop messages:", ""]
        for (unit, fn), s in ranked:
            L.append(f"- `{unit}:{fn}`: `{s['line']}`")
    else:
        L.append("No walk stopped.")
    L += ["", "## The walks by stage", "", "| stage | reached | stopped | failed |", "|---|---|---|---|"]
    for st in stages:
        row = per_stage[st]
        stopped = "; ".join(f"seed {sd}: `{verdicts[walk_name(st, sd)]['unit']}:{verdicts[walk_name(st, sd)]['function']}` at pass >= {verdicts[walk_name(st, sd)]['last_pass']}" for sd in row["stop"])
        failed = "; ".join(f"seed {sd}: {verdicts[walk_name(st, sd)]['msg'][:100]}" for sd in row["fail"])
        L.append(f"| {st} | {len(row['reached'])} (seeds {seed_list(row['reached']) or 'none'}) | {stopped or '-'} | {failed or '-'} |")
    return "\n".join(L) + "\n"


# ---- the stage cards ----------------------------------------------------------------------------------------------------------------------------

def make_card(stage, sha12, cards_dir, a):
    """Make stage `stage`'s card with game_run.py (swalk.sh's generation) unless it is there. Returns (path or None, why not)."""
    dest = cards_dir / f"{stage:02d}.mcd"
    if dest.is_file() and dest.stat().st_size > 0:
        return dest, None
    name = f"wf{sha12[:8]}s{stage}.mcd"
    src = Path(a.cards_src) / name
    for p in (src, Path(str(src) + ".lock")):
        p.unlink(missing_ok=True)
    log = f"build/pc/rt/wfc_{stage}.log"
    cmd = [sys.executable, a.game_run, "--program", a.binary_rel, "--press", "cd:9+400", "START", "--press", "cd:9+700", "CROSS", "--log", log, "--frames", "10000",
           "--save-at", "pass:8000", "0", "--save-card", name, "--save-stage", str(stage), *(["--save-entry", "0"] if stage in ENTRY0_STAGES else []),
           "--timeout", str(CARD_TIMEOUT)]
    try:
        r = subprocess.run(["nice", *cmd], capture_output=True, text=True, timeout=CARD_TIMEOUT + 60, cwd=ROOT)
    except subprocess.TimeoutExpired:
        return None, "card generation timed out"
    logtext = (ROOT / log).read_text(errors="replace") if (ROOT / log).is_file() else ""
    if r.returncode != 0 or not src.is_file() or src.stat().st_size == 0 or not re.search(r"pc_game: saved .* result 0", logtext):
        first = next((l for l in r.stdout.splitlines() if l.startswith("pc-game:")), "")
        src.unlink(missing_ok=True)
        Path(str(src) + ".lock").unlink(missing_ok=True)
        return None, f"card generation (status {r.returncode}, card {'saved' if src.is_file() else 'absent'}): {first[:120]}"
    cards_dir.mkdir(parents=True, exist_ok=True)
    os.replace(src, dest)
    Path(str(src) + ".lock").unlink(missing_ok=True)
    return dest, None


# ---- the Servbot task tag -------------------------------------------------------------------------------------------------------------------------

KEY_MAX = 100                           # the farm's limit on a --key
TAG_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._-]*$")


def servbot_tag():
    """The Servbot task this process works for (`servbot current`), or "" when there is none (no `servbot`, exit 1, empty or odd output). Asked once per run:
    the farm keys of a task's jobs end in `@TASK` (Servbot links the jobs to the task by that suffix)."""
    try:
        r = subprocess.run(["servbot", "current"], capture_output=True, text=True, timeout=20)
    except (OSError, subprocess.SubprocessError):
        return ""
    tag = r.stdout.strip() if r.returncode == 0 else ""
    return tag if TAG_RE.match(tag) else ""


def tag_room(key_prefix, tag):
    """How many characters of the run's token a key can hold beside the prefix, `-a99@` and the tag (KEY_MAX in all)."""
    return KEY_MAX - len(key_prefix) - len("-a99@") - len(tag)


# ---- the run ------------------------------------------------------------------------------------------------------------------------------------


def retry_ids(first, count):
    """The job ids of `count` retry jobs after `first` first-round jobs: b{first+1}..; they must stay inside functest_farm's three-digit
    namespace (b001..b999), so a run that would need an id past MAX_WALKS is refused (the walks that were lost are named by the caller)."""
    if first + count > MAX_WALKS:
        raise ff.FarmError(f"{count} walk(s) need a retry but only {max(MAX_WALKS - first, 0)} job id(s) are free after the first round's {first} "
                           f"(the ids are b001..b{MAX_WALKS}); run fewer walks, so that walks + lost walks stay at most {MAX_WALKS}")
    return [f"b{first + i + 1:03d}" for i in range(count)]


class WalkRun(ff.Run):
    run_prefix = "wk-"
    run_re = re.compile(r"^wk-[0-9a-f]{16}$")
    key_prefix = "mml-wk-"
    job_name = "mml-wk"

    def __init__(self, a, rem, sig, walks, binary, sha, disc_bin, disc_sha, cue, cards, exe_sha, out=None, tag=""):
        super().__init__(a, rem, sig, [walk_name(st, sd) for st, sd in walks], binary, sha, "game", {}, None, {}, out)
        self.walks, self.disc_bin, self.disc_sha, self.cue, self.cards, self.exe_sha = walks, disc_bin, disc_sha, cue, cards, exe_sha
        self.bin_path = f"{a.data_dir}/walk/pc_game-{sha}"
        self.disc_path = f"{a.data_dir}/walk/MML-{disc_sha}.bin"
        self.slow = 1 if a.avx2 else ff.MIXED_CPU_SLOWDOWN
        self.tag = tag                  # the Servbot task (asked once, by main); "" = none
        room = tag_room(self.key_prefix, tag)
        if tag and room < len(self.token):
            self.prefix = f"{self.key_prefix}{self.token[:room]}-"     # the token's part is cut, never the tag; the prefix still starts every key

    def job_key(self, attempt):
        return f"{self.prefix}a{attempt}" + (f"@{self.tag}" if self.tag else "")

    def say(self, msg):
        print(f"walk_farm: {msg}", file=sys.stderr, flush=True)

    def ensure_binary(self):
        sides = [(self.rem, self.a.data_dir, self.a.runs_dir, "farm", "tmp_upload")]
        if self.node:
            sides.append((self.node.rem, self.node.data_dir, self.node.runs_dir, self.node.name, "tmp_upload_node"))
        for rem, d, runs, label, attr in sides:
            self.put_binary(rem, d, runs, f"{d}/walk/pc_game-{self.sha}", label, attr, what="pc_game")
            self.put_binary(rem, d, runs, f"{d}/walk/MML-{self.disc_sha}.bin", label, attr, src=self.disc_bin, sha=self.disc_sha, what="disc image", mode="444")

    def job_files(self):
        a = self.a
        env = [f"PG={ff.q(self.bin_path)}", f"DISC={ff.q(self.disc_path)}", f"EXESHA={ff.q(self.exe_sha)}", f"FRAMES={int(a.frames)}", f"TIMEOUT={int(a.timeout)}"]
        files = {"ftjob.sh": (WJOB.encode(), 0o755), "env.sh": (("\n".join(env) + "\n").encode(), 0o644), "MML.cue": (self.cue.encode(), 0o644)}
        for sd in sorted({sd for _, sd in self.walks}):
            files[f"press/{sd}.txt"] = (walkgen.script(sd, WALK_START, a.frames).encode(), 0o644)
        for st, path in sorted(self.cards.items()):
            files[f"cards/{st:02d}.mcd"] = (Path(path).read_bytes(), 0o644)
        return files

    def retry_batches(self, group, batches, ids, missing):
        """As functest_farm's, but one walk per job again."""
        recs = {}
        for r in self.rem.records(self.cwd, self.prefix):
            m = re.search(r"\[(b\d{3})\]$", r.get("name", ""))
            if m:
                recs[m.group(1)] = r
        again, hopeless, mem = [], [], self.a.mem
        index = {n: ids[i] for i, b in enumerate(batches) for n in b}
        for n in missing:
            r = recs.get(index[n], {})
            reason = str(r.get("reason") or "")
            if r.get("state") == "lost":
                again.append(n)
            elif r.get("state") == "failed" and "out of memory" in reason:
                again.append(n)
                mem = ff.bump_mem(self.a.mem)
            else:
                hopeless.append(f"{n} (job {r.get('id', '?')} {r.get('state', 'not in the records')}: {reason[:80] or 'no result'})")
        if hopeless:
            raise ff.FarmError("no result and no retry for: " + ", ".join(hopeless))
        retry_ids(len(batches), len(again))                 # refuses before any job is submitted
        return ([[n] for n in again], mem) if again else None

    def tsecs(self):
        return int(self.a.timeout * self.slow + 180)

    def execute(self):
        a = self.a
        t0 = time.monotonic()
        deadline_at = t0 + a.deadline
        self.setup_node()
        self.ensure_binary()
        self.expire_stale()
        batches = [[n] for n in self.names]
        ids = [f"b{i + 1:03d}" for i in range(len(batches))]
        self.stage(batches, 1)
        group, jobs = self.submit(ids, a.mem, self.tsecs(), 1)
        njobs = len(batches)
        self.say(f"{njobs} job(s) submitted (group {group}), {a.mem} each, -t {self.tsecs()}s; waiting")
        self.wait(group, jobs.values(), deadline_at)
        results = self.fetch()
        missing = [n for n in self.names if judge_walk(results.get(n), a.timeout, a.frames) is None]
        if missing:
            retry = self.retry_batches(group, batches, ids, missing)
            if retry:
                rbatches, rmem = retry
                rids = retry_ids(len(batches), len(rbatches))
                self.stage(rbatches, len(batches) + 1)
                group2, jobs2 = self.submit(rids, rmem, self.tsecs(), 2)
                njobs += len(rbatches)
                self.say(f"resubmitted {len(rbatches)} job(s) once (group {group2}, {rmem})")
                self.wait(group2, jobs2.values(), deadline_at)
                results = self.fetch()
        self.report_nodes(self.rem.records(self.cwd, self.prefix))
        verdicts = {n: judge_walk(results.get(n), a.timeout, a.frames) for n in self.names}
        missing = [n for n, v in verdicts.items() if v is None]
        if missing:
            raise ff.FarmError("no result for: " + ", ".join(missing[:20]) + (f" (+{len(missing) - 20})" if len(missing) > 20 else ""))
        return verdicts, njobs, time.monotonic() - t0


# ---- gc, arguments, main --------------------------------------------------------------------------------------------------------------------------

def gc(a, rem):
    """Keep the newest `a.gc` programs and the newest disc image in <data dir>/walk (and the node's), remove the rest and upload leftovers over a day old.
    Refused while a job with an mml-wk- key is active."""
    rc, out, err = rem.farm(a.runs_dir, "ls --json --active")
    if rc != 0:
        raise ff.FarmError(f"`farm ls --json --active` failed (exit {rc}): {(err or out).strip()[:200]}")
    try:
        busy = [r["id"] for r in json.loads(out) if str(r.get("key") or "").startswith("mml-wk-")]
    except (ValueError, KeyError, TypeError) as e:
        raise ff.FarmError(f"`farm ls --json --active` gave unparsable output: {e}") from e
    if busy:
        raise ff.FarmError(f"--gc refused: active walk jobs: {', '.join(busy)}")
    gc_dir(a, rem, f"{a.data_dir}/walk")
    if a.where != "nfs":
        try:
            node = ff.probe_node(a, ff.Remote(a.ssh, a.node_host, rem.sig, None))
        except ff.NodeError as e:
            print(f"walk_farm: gc: the node's data share is not cleaned ({e})", file=sys.stderr)
        else:
            gc_dir(a, node.rem, f"{node.data_dir}/walk", node.name)
    return 0


def gc_dir(a, rem, d, label="farm"):
    rc, out, err = rem.text(f"cd {ff.q(d)} && ls -t")
    if rc != 0:
        raise ff.FarmError(f"cannot list {d} (exit {rc}): {err.strip()[:200]}")
    names = out.split()
    keep = {"pc_game": a.gc, "MML": 1}
    seen = {"pc_game": 0, "MML": 0}
    removed, kept = [], 0
    for n in names:
        if WALK_BIN_RE.match(n):
            k = n.split("-", 1)[0]
            seen[k] += 1
            if seen[k] <= keep[k]:
                kept += 1
            else:
                removed.append(n)
    if any(WALK_UP_RE.match(n) for n in names):
        rc, old, _ = rem.text(f"cd {ff.q(d)} && find . -maxdepth 1 -name '*.up-*' -mmin +1440 -printf '%f\\n'")
        removed += [n for n in old.split() if WALK_UP_RE.match(n)]
    for n in removed:
        rc, _, err = rem.text(f"rm -f -- {ff.q(d + '/' + n)}; test ! -e {ff.q(d + '/' + n)}")
        if rc != 0:
            raise ff.FarmError(f"cannot remove {n}: {err.strip()[:120]}")
    print(f"walk_farm: gc: kept {kept}, removed {len(removed)} in {d} ({label})" + "".join(f"\n  removed {n}" for n in removed))


def parse(argv):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--stages", default=DEFAULT_STAGES, help="stage numbers, e.g. 1-30 or 1,9,18 (default %(default)s)")
    ap.add_argument("--seeds", default=DEFAULT_SEEDS, help="walkgen seeds (default %(default)s)")
    ap.add_argument("--frames", type=int, default=FRAMES, help="the frame bound of each walk (default %(default)s)")
    ap.add_argument("--binary", default="build/pc/pc_game", help="the pc_game program (default %(default)s)")
    ap.add_argument("--cue", default=gr.DEFAULT_CUE, help="the disc image's cue sheet (default %(default)s)")
    ap.add_argument("--cards-dir", default=None, help="the stage cards NN.mcd (default build/pc/walkfarm/cards-<binary sha>/; a card that is missing is made with game_run.py)")
    ap.add_argument("--cards-src", default=str(ROOT / "build/pc/cards"), help="where game_run.py writes a new card (default %(default)s)")
    ap.add_argument("--game-run", dest="game_run", default=str(ROOT / "tools/pc/game_run.py"), help="the card generator (default %(default)s)")
    ap.add_argument("--out", default=OUT_DOC, help="the report (default %(default)s)")
    ap.add_argument("--results", default=str(WORK / "last.json"), help="the per-walk results as JSON, inside build/ (default %(default)s)")
    ap.add_argument("--timeout", type=float, default=TIMEOUT, help="wall-clock seconds per walk (default %(default)s)")
    ap.add_argument("--deadline", type=float, default=DEADLINE, help="seconds the whole run may wait for the jobs; then they are cancelled, exit 2 (default %(default)s)")
    ap.add_argument("--mem", default=MEM, help=f"memory cap per job (default %(default)s; at most {ff.MEM_CAP})")
    ap.add_argument("--remote", default=ff.REMOTE, help="user@host of the container that has `farm` (default $FARM_REMOTE or %(default)s)")
    ap.add_argument("--ssh", default=os.environ.get("FARM_SSH", "ssh -o BatchMode=yes -o ConnectTimeout=20 -o ServerAliveInterval=30"), help="the ssh command (default %(default)s)")
    ap.add_argument("--data-dir", default=ff.DATA_DIR, help="persistent inputs on the container (default %(default)s)")
    ap.add_argument("--runs-dir", default=ff.RUNS_DIR, help="per-run folders on the container (default %(default)s)")
    ap.add_argument("--avx2", action="store_true", help="require AVX2 support")
    ap.add_argument("--where", choices=ff.WHERE, default="any", help="which copy of the files the jobs use: any (default), nfs = the lab machines only, local = the node only")
    ap.add_argument("--node-host", default=ff.NODE_HOST, help="user@host of the farm node (default %(default)s)")
    ap.add_argument("--node-name", default=ff.NODE_NAME, help="the node's id in the farm (default %(default)s)")
    ap.add_argument("--node-config", default=ff.NODE_CONFIG, help="the node's own config on the node (default %(default)s)")
    ap.add_argument("--node-runs-dir", default=None)
    ap.add_argument("--node-data-dir", default=None)
    ap.add_argument("--gen-jobs", type=int, default=GEN_JOBS, help="cards made at once here (default %(default)s)")
    ap.add_argument("--gc", type=int, default=None, metavar="N", help="do nothing else: keep the newest N programs (and the newest disc image) on the farm, remove the rest")
    ap.add_argument("-v", "--verbose", action="store_true", help="print every walk's line")
    a = ap.parse_args(argv)
    for opt in ("remote", "node_host"):
        if not ff.HOST_RE.match(getattr(a, opt)):
            ap.error(f"--{opt.replace('_', '-')} {getattr(a, opt)[:40]!r}: expected user@host")
    for opt in ("data_dir", "runs_dir", "node_data_dir", "node_runs_dir"):
        v = getattr(a, opt)
        if v is not None and (not ff.PATH_RE.match(v) or ".." in v or v.endswith("/") or "//" in v):
            ap.error(f"--{opt.replace('_', '-')} {v[:40]!r}: expected an absolute path of plain names")
    if not ff.SIZE_RE.match(a.mem) or ff.mem_bytes(a.mem) > ff.mem_bytes(ff.MEM_CAP):
        ap.error(f"--mem {a.mem[:20]!r}: expected a size such as 512M, at most {ff.MEM_CAP}")
    if a.gc is not None and a.gc < 1:
        ap.error("--gc N: N must be at least 1")
    if a.frames < 6000 or a.timeout <= 0 or a.deadline <= 0 or a.gen_jobs < 1:
        ap.error("--frames must be at least 6000 (the walk starts at pass 5600), --timeout, --deadline and --gen-jobs positive")
    try:
        a.stage_list, a.seed_list = parse_range(a.stages, "--stages"), parse_range(a.seeds, "--seeds")
    except ValueError as e:
        ap.error(str(e))
    if any(not 0 <= s <= 99 for s in a.stage_list) or any(not 0 <= s <= 999 for s in a.seed_list):
        ap.error("stages are 0..99, seeds 0..999")
    if len(a.stage_list) * len(a.seed_list) > MAX_WALKS:
        ap.error(f"{len(a.stage_list) * len(a.seed_list)} walks: at most {MAX_WALKS} per run (one job each); split the run")
    a.ssh = shlex.split(a.ssh)
    a.min_job, a.max_jobs, a.mem_gb = 1.0, MAX_WALKS, 0     # what functest_farm.Run reads
    return a


def confine(path):
    """`path` resolved, when it is a file inside build/ (not through a link); else None."""
    p = Path(path)
    p = p if p.is_absolute() else ROOT / p
    build = BUILD.resolve()
    return p if build in p.resolve().parents and not p.is_symlink() else None


def git_commit():
    r = subprocess.run(["git", "rev-parse", "HEAD"], capture_output=True, text=True, cwd=ROOT)
    return r.stdout.strip() if r.returncode == 0 else ""


def main(argv=None):
    ff.farm_gate.require()
    a = parse(argv)
    sig_ = ff.Signals()
    if a.gc is not None:
        try:
            with sig_:
                return gc(a, ff.Remote(a.ssh, a.remote, sig_, None))
        except ff.Cancelled:
            return 130
        except ff.FarmError as e:
            print(f"walk_farm: {e}", file=sys.stderr)
            return 2
    binary = Path(a.binary) if Path(a.binary).is_absolute() else ROOT / a.binary
    a.binary_rel = os.path.relpath(binary, ROOT)
    if not os.access(binary, os.X_OK):
        print(f"walk_farm: {binary} is not built (make pc)", file=sys.stderr)
        return 2
    results_path = confine(a.results)
    if results_path is None:
        print(f"walk_farm: --results {a.results} must be a file inside {BUILD}", file=sys.stderr)
        return 2
    try:
        cue, disc_bin = cue_text(a.cue if Path(a.cue).is_absolute() else ROOT / a.cue)
        exe_sha = gr.exe_sha1()
    except (ff.FarmError, gr.SetupError, OSError) as e:
        print(f"walk_farm: {e}", file=sys.stderr)
        return 2
    if not disc_bin.is_file():
        print(f"walk_farm: the disc image {disc_bin} does not exist (`make extract` writes it)", file=sys.stderr)
        return 2
    sha, disc_sha = ff.sha256_file(binary), ff.sha256_file(disc_bin)
    cards_dir = Path(a.cards_dir) if a.cards_dir else WORK / f"cards-{sha[:12]}"
    cards_dir.mkdir(parents=True, exist_ok=True)
    print(f"walk_farm: stage cards in {cards_dir}", file=sys.stderr)
    cards, card_fail = {}, {}
    with ThreadPoolExecutor(max_workers=a.gen_jobs) as pool:
        for st, (path, why) in zip(a.stage_list, pool.map(lambda s: make_card(s, sha, cards_dir, a), a.stage_list)):
            if path:
                cards[st] = path
            else:
                card_fail[st] = why
                print(f"walk_farm: stage {st}: {why}", file=sys.stderr)
    walks = [(st, sd) for st in a.stage_list if st in cards for sd in a.seed_list]
    if not walks:
        print("walk_farm: no stage has a card; nothing to run", file=sys.stderr)
        return 2
    tag = servbot_tag()
    if tag and tag_room(WalkRun.key_prefix, tag) < 4:
        print(f"walk_farm: the Servbot task id {tag!r} is too long for a farm key ({KEY_MAX} characters)", file=sys.stderr)
        return 2
    code, verdicts, njobs, wall, problems = 2, {}, 0, 0.0, []
    with sig_:
        rem = ff.Remote(a.ssh, a.remote, sig_, None)
        run = WalkRun(a, rem, sig_, walks, binary, sha, disc_bin, disc_sha, cue, cards, exe_sha, tag=tag)
        try:
            verdicts, njobs, wall = run.execute()
            code = 0
        except ff.Cancelled:
            code = 130
        except ff.FarmError as e:
            print(f"walk_farm: {e}", file=sys.stderr)
            code = 2
        finally:
            problems = run.cleanup()
    for p in problems:
        print(f"walk_farm: cleanup: {p}", file=sys.stderr)
    if problems:
        if code == 130:
            print("walk_farm: interrupted, and NOT everything was cleaned up (see above); exit 2", file=sys.stderr)
        code = 2
    if code == 130:
        print("walk_farm: cancelled", file=sys.stderr)
        return 130
    if code != 0:
        print("walk_farm: no verdict", file=sys.stderr)
        return code
    for st, why in card_fail.items():
        for sd in a.seed_list:
            verdicts[walk_name(st, sd)] = {"kind": "fail", "msg": f"pc-game: FAIL: {why}", "secs": 0, "node": "-", "peak_kb": 0, "last_pass": None, "last_stage": None, "presses_down": 0}
    stops = {(v["unit"], v["function"]) for v in verdicts.values() if v["kind"] == "stop"}
    tiers = tier_lookup(stops)
    meta = {"date": time.strftime("%Y-%m-%d"), "binary_sha": sha, "commit": git_commit(), "jobs": njobs, "wall": f"{wall:.0f}"}
    doc = render_doc(verdicts, a.stage_list, a.seed_list, a.frames, tiers, meta)
    out_doc = Path(a.out) if Path(a.out).is_absolute() else ROOT / a.out
    out_doc.parent.mkdir(parents=True, exist_ok=True)
    out_doc.write_text(doc)
    results_path.parent.mkdir(parents=True, exist_ok=True)
    results_path.write_text(json.dumps({"meta": meta, "frames": a.frames, "walks": verdicts}, indent=1, sort_keys=True))
    _, _, counts = summarize(verdicts, a.stage_list, a.seed_list, a.frames)
    if a.verbose:
        for n in sorted(verdicts):
            v = verdicts[n]
            print(f"{n}: {v['kind']} " + (f"{v['unit']}:{v['function']} " if v["kind"] == "stop" else "") + f"last_pass={v['last_pass']} ({v['secs']} s on {v['node']})")
    print(f"walk_farm: report {a.out}, results {results_path}")
    print(f"walk-farm: DONE ({len(verdicts)} walks: {counts['reached']} reached {a.frames} frames, {counts['stop']} stopped, {counts['fail']} failed; {njobs} job(s), {wall:.0f} s wall)")
    return 1 if counts["fail"] else 0


if __name__ == "__main__":
    sys.exit(main())
