"""Keep the Jev player playing the PC port (build/pc/pc_game of ~/MML1-jev) to find PC-port issues.

Run under `bash -ic` so JEV_API_TOKEN is in the environment (never printed, never in argv).
Each cycle: refresh the worktree to master when it moved (rebuild pc_game), one paid Jev run continuing from the
chain tip (the deepest good point so far), then free dry runs (random / frontier deciders) from the same tip.
Caps: per paid run --max-dollars PER_RUN; the loop stops once TOTAL_CAP is spent, on a balance/auth error, or when
build/pc/jev/loop/STOP exists. Findings (pc_missing_*, failed runs, replay mismatches, hangs) go to findings.log.
"""
import json, os, re, subprocess, sys, time
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from branches import integration_branch

WT = Path.home() / "MML1-jev"
LOOP = WT / "build/pc/jev/loop"
ORCH = Path.home() / "MML1/.team/orch"
PER_RUN = 0.40
TOTAL_CAP = 4.00
DRY_PER_CYCLE = 4
BASES = [(str(Path.home() / "MML1/.team/user-route-20261018.txt"), 3262), (None, 4500)]

LOOP.mkdir(parents=True, exist_ok=True)
state_f = LOOP / "state.json"
st = json.loads(state_f.read_text()) if state_f.exists() else {
    "n": 0, "spent": 0.0, "tip": list(BASES[0]), "base": 0, "stale": 0, "seed": 1, "built": None}


def save():
    state_f.write_text(json.dumps(st, indent=1))


def log(f, line):
    stamp = time.strftime("%Y-%m-%d %H:%M")
    for p in (LOOP / f, ORCH / f"jev-{f}"):
        with open(p, "a") as fh:
            fh.write(f"{stamp} {line}\n")


def sh(cmd, **kw):
    return subprocess.run(cmd, cwd=WT, capture_output=True, text=True, **kw)


def refresh():
    head = sh(["git", "-C", str(Path.home() / "MML1"), "rev-parse", "--short", integration_branch()]).stdout.strip()
    if head == st["built"]:
        return
    if sh(["git", "checkout", "-q", "--detach", head]).returncode != 0:
        log("findings.log", f"SETUP git checkout {head} failed; keeping {st['built']}")
        return
    # A demotion to INCLUDE_ASM leaves the split config unchanged, so make alone keeps a stale asm/ split.
    for cmd in (["nice", ".venv/bin/python", "configure.py", "--force-splat"],
                ["nice", "make", "-j16"], ["nice", "make", "pc-game", "-j16"]):
        r = sh(cmd)
        if r.returncode != 0:
            log("findings.log", f"BUILD {' '.join(cmd)} failed at {head}: {r.stdout[-300:]}{r.stderr[-300:]}")
            return
    st["built"] = head
    log("summary.log", f"built pc_game at {head}")
    save()


def play(kind, extra):
    st["n"] += 1
    out = LOOP / f"{st['n']:04d}-{kind}"
    preamble, from_pass = st["tip"]
    cmd = ["nice", ".venv/bin/python", "tools/pc/jev_play.py", "play", "--backend", "pc", "--out", str(out),
           "--from-pass", str(from_pass), "--end-pass", str(from_pass + 40000)]
    cmd += ["--preamble", preamble] if preamble else []
    r = sh(cmd + extra)
    text = r.stdout + r.stderr
    (LOOP / f"{st['n']:04d}-{kind}.out").write_text(text)
    res = {}
    if (out / "result.json").exists():
        res = json.loads((out / "result.json").read_text())
    m = re.search(r"= \$([0-9.]+)", res.get("budget", ""))
    dollars = float(m.group(1)) if m else 0.0
    reason = res.get("end_reason") or (re.findall(r"stop reason: (.*)", text) or ["?"])[-1]
    line = (f"{out.name} rc={r.returncode} from={from_pass} end={res.get('end_pass')} reason={reason!r} "
            f"steps={res.get('states')} ${dollars:.4f} complete={res.get('complete')}")
    log("summary.log", line)
    if r.returncode != 0 or str(reason).startswith("pc_missing") or re.search(r"\bDIFF\b|DIFFERENT", text):
        tail = " | ".join(text.strip().splitlines()[-6:])
        log("findings.log", f"{line} :: {tail[:900]}")
    if re.search(r"\b(402|401)\b|insufficient|balance|credit", text, re.I) and r.returncode != 0:
        log("findings.log", "STOP: API balance/auth error")
        st["spent"] = TOTAL_CAP
    return r.returncode, res, reason, dollars, out


while not (LOOP / "STOP").exists() and st["spent"] + PER_RUN <= TOTAL_CAP + 1e-9:
    refresh()
    rc, res, reason, dollars, out = play("jev", ["--max-dollars", f"{PER_RUN:.2f}", "--max-queries", "6000",
                                                 "--max-seconds", "2700"])
    st["spent"] = round(st["spent"] + dollars, 4)
    died = "died" in str(reason)
    advanced = rc == 0 and res.get("complete") and not died and (res.get("end_pass") or 0) > st["tip"][1]
    if advanced:
        st["tip"] = [res["script"], res["end_pass"]]
        st["stale"] = 0
    else:
        st["stale"] += 1
        if st["stale"] >= 3:
            st["base"] = 0  # user 2026-11-02: always restart from the user's recorded playthrough
            st["tip"] = list(BASES[st["base"]])
            st["stale"] = 0
            log("summary.log", f"tip reset to base {st['base']}")
    save()
    for i in range(DRY_PER_CYCLE):
        st["seed"] += 1
        play("dry", ["--dry-run", "--seed", str(st["seed"]), "--dry-decider", ("random", "frontier")[i % 2]])
        save()
    log("summary.log", f"cycle done: spent ${st['spent']:.4f} of ${TOTAL_CAP:.2f}; tip pass {st['tip'][1]}")
log("summary.log", f"loop ended: spent ${st['spent']:.4f}; stop file {(LOOP / 'STOP').exists()}")
