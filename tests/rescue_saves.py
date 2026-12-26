"""Temporary (m7-saverescue20b), run in a disposable MJS checkout: replay the recorded play to a link's start and let the released test5.1 program save by START's own menu.
saves.py OLD_PROGRAM OUT LAST ID:NAME:PASS:STAGE:AREA ..."""
import os, re, shutil, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from types import SimpleNamespace
ROOT = Path.cwd()
sys.path[:0] = [str(ROOT / "tools/pc"), str(ROOT / "tests"), str(ROOT / "tools")]
import release_check as rc, savesum_check
from test_start_menu_save import SAVE, CANCEL, presses
old, out, last = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3]
wants = [w.split(":") for w in sys.argv[4:]]
out.mkdir(parents=True, exist_ok=True)
work, cards_dir = ROOT / "build/pc/sr", ROOT / "build/pc/cards"
work.mkdir(parents=True, exist_ok=True); cards_dir.mkdir(parents=True, exist_ok=True)
E = {e["id"]: e for e in rc.load(charged=True)[0]["milestones"]}
route, k = [], last
while k != "new_game":
    route.insert(0, E[k]); k = E[k].get("start", "new_game")
cards = {e["id"]: cards_dir / (e["id"] + ".mcd") for e in route if e.get("card")}
ENV = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", MML_PC_MISSING="abort")
def save(link, name, at, stage, area):
    at = int(at); mine = cards_dir / f"t5-{name}.mcd"; e = E[link]
    shutil.copyfile(cards[e["start"]], mine)
    script = rc.pressscript.format_script(e["_presses"], min_hold=rc.MIN_HOLD).splitlines(True)
    short = work / f"{name}.press"
    short.write_text("".join(x for x in script if not x.startswith("pass:") or int(re.match(r"pass:(\d+)", x)[1]) < at))
    cmd = [str(old), *rc.gr.disc_args(None, []), "--no-audio", "--trace-state", "--save-anywhere", "--card1", str(mine), "--no-card2", "--cd-timing", "cpu", "--stage-setup-charge", "--press-file", str(short),
           *presses(at, ["START"]), *presses(at + 400, ["DOWN"] * 5 + ["CROSS"], 100), *presses(at + 1300, SAVE + CANCEL), "--frames", str(at + 6000)]
    d = subprocess.run(list(map(str, cmd)), cwd=ROOT, env=ENV, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=1500)
    log = d.stdout.decode(errors="replace"); (out / f"{name}.log").write_text(log[-400000:])
    c = Path(rc.gr.card20_name(str(mine)))
    text = f"SAVE {name} pass {at} exit {d.returncode} menu {re.findall(r'START save (.*)', log)} packed {re.findall(r'START packing.*', log)} card {c.is_file()}"
    if c.is_file():
        b = c.read_bytes(); shutil.copyfile(c, out / f"{name}.mcd")
        s = b[0x2000 + 0x380:0x2000 + 0x480]
        text += f" place {b[0x2194]}.{b[0x2195]} damaged {savesum_check.check_card(b, 'BASLUS-00603-DASH00')} flags {[f'{n:x}' for n in range(0x800) if s[n >> 3] & 0x80 >> n % 8]}"
    else: text += " " + log[-600:]
    print(text, flush=True)
a = SimpleNamespace(program=ROOT / "build/pc/pc_game", cue=None, chd=None, cd_timing="cpu", timeout=1800)
jobs = []
with ThreadPoolExecutor(3) as pool, rc.gr.smoke.terminate_guard() as guard:
    ready = {w[0]: E[w[0]]["start"] for w in wants}
    for e in route:
        t = time.monotonic(); got = rc.run_one(e, a, work, cards, guard)
        print("LINK", e["id"], "PASS" if got["pass"] else "FAIL", got["detail"], round(time.monotonic() - t), flush=True)
        assert got["pass"]
        if e["id"] in ready.values(): shutil.copyfile(cards[e["id"]], out / (e["id"] + ".mcd"))
        jobs += [pool.submit(save, *w) for w in wants if ready[w[0]] == e["id"]]
    for j in jobs: j.result()
print("saves.py: end", flush=True)
