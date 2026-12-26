"""Temporary (m7-savelocks20b): how many passes lie between the end of each battle display and the flag that ends the fight, and what Continue does from there.

Run in a disposable MJS --game-data checkout: `boss_ends.py build`, then `raid` (City Hall alone, START's own menu) or `chain [links]` (the whole recorded play)."""
import os
from pathlib import Path
import re
import subprocess
import sys
from types import SimpleNamespace

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tests"), str(ROOT / "tools/pc"), str(ROOT / "tools")]
GAME, CARDS, WORK = ROOT / "build/pc/pc_game", ROOT / "build/pc/cards", ROOT / "build/pc/bossends"
ENV = {**os.environ, "SDL_VIDEODRIVER": "dummy", "SDL_AUDIODRIVER": "dummy", "MML_PC_MISSING": "abort"}
FEATURE = "src/pc/features/start_menu_save.c"
BASE = "74ce0d15c08c181a804274a7ad2937b7b221d52b"
ROW = """    /* City Hall raid: 626 starts the last machine's phase, 640 follows its
     * fall. The battle display is gone before that, and with 622, 625 and
     * 626 set nothing starts the phase again (Stg_step_raid_progress_cues). */
    if (stage == 6 && area == 2 && Sce_flag_test(0x626) && !Sce_flag_test(0x640))
        return "Boss battle in progress";
"""

PROBE = r"""
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
extern s32 Hud_row_words[];
extern void be_pack(void);
static unsigned be_now, be_first, be_open, be_last, be_same;
static int be_hud, be_after;
static int be_load(void) { static int v = -1; if (v < 0) v = getenv("BE_LOAD") != NULL; return v; }
static int hud(void) { return Hud_rows_taken || (u8)Hud_row5_mode[0]; }
static u8 *hud_object(int i) { u32 a = (u32)Hud_row_words[i * 9 + 8]; return (u8)Hud_row_words[i * 9] && a >= 0x80000000 ? PS1_P(u8, a) : NULL; }
void be_flag(unsigned n) {
    if (n < 0x700 && !Sce_flag_test(n)) fprintf(stderr, "\nBE FLAG %u %x %u.%u\n", be_now, n, (u8)Game_work[0x50], (u8)Game_work[0x51]);
}
static void snapshot(void) {
    fflush(NULL);
    pid_t pid = fork();
    if (pid < 0) abort();
    if (!pid) { origin = MENU_SCREEN; be_pack(); _exit(0); }
    int status;
    if (waitpid(pid, &status, 0) != pid || status) abort();
    fprintf(stderr, "\nBE SAVE %u %u.%u after the end at %d\n", be_now, (u8)Game_work[0x50], (u8)Game_work[0x51], be_after);
}
/* The game asks for START here and only here. */
void be_gate(void) {
    static char said[200];
    char row[200];
    const char *was = reason_base(), *why = reason();
    if (!be_first) be_first = be_now;
    snprintf(row, sizeof row, "%u.%u hud %d f626 %d f640 %d base %s now %s", (u8)Game_work[0x50], (u8)Game_work[0x51], hud(), !!Sce_flag_test(0x626), !!Sce_flag_test(0x640),
             was ? "NO" : "yes", why ? why : "yes");
    if (strcmp(row, said)) {
        fprintf(stderr, "\nBE GATE %u %s (before: %u passes to %u)\n", be_now, row, be_same, be_last);
        strcpy(said, row), be_same = 0;
    }
    be_same++, be_last = be_now;
    if (be_after && !was && !be_load() && !getenv("BE_VISIT") && ++be_open <= 8192 && (be_open & (be_open - 1)) == 0) snapshot();
}
unsigned be_pad(unsigned pass, unsigned mask) {
    static unsigned fought, stood;
    be_now = pass;
    if (Game_work[0] >= 3 && hud() != be_hud) {
        be_hud = hud();
        fprintf(stderr, "\nBE HUD %u %d %u.%u", pass, be_hud, (u8)Game_work[0x50], (u8)Game_work[0x51]);
        for (int i = 0; i < 3; i++) if (be_hud && hud_object(i)) fprintf(stderr, " kind %02x life %d", hud_object(i)[2], *(s16 *)(hud_object(i) + 0x6E));
        fprintf(stderr, "\n");
        be_after = be_hud ? 0 : (int)pass, be_open = 0;
    }
    if (!be_load()) return mask;
    if (!be_first) return pass > 5200 && pass % 40 < 6 ? 0x4000 : mask; /* the place begins with a scene: its texts */
    PL_WORK *pl = (PL_WORK *)Player_work;
    static int life;
    if (pl->life > 0 && !life) life = pl->life;
    if (life && pl->life < life) pl->life = (s16)life;          /* he is never beaten */
    int quiet = D_800C4C48 == 0 && be_last + 2 >= pass;
    fought = quiet && be_hud ? fought + 1 : 0, stood += quiet;
    if (pass % 5000 == 0) fprintf(stderr, "\nBE ROW %u %u.%u hud %d quiet %d stood %u\n", pass, (u8)Game_work[0x50], (u8)Game_work[0x51], be_hud, quiet, stood);
    if (getenv("BE_RAID")) {                                     /* City Hall: he stands; the machines' flags stand in for the kills, the last machine dies by its own end */
        static unsigned step;
        const char *f = getenv("BE_RAID");
        if ((u8)Game_work[0x50] == 6 && (u8)Game_work[0x51] == 2) {
            if (!step && stood > 400) {
                for (; *f; f += strcspn(f, " "), f += *f == ' ') { unsigned n = (unsigned)strtoul(f, NULL, 16); Sce_flag_set(n); }
                step = pass;
            }
            if (step && Sce_flag_test(0x626) && !Sce_flag_test(0x640) && fought > 300 && hud_object(0)) {
                u8 *o = hud_object(0);
                o[9] = 4, *(u16 *)(o + 0x440) |= 1;             /* PS1-layout: Stg_update_flyer's own end: free, clear the row, make the falling machine */
                fprintf(stderr, "\nBE LAST MACHINE DOWN %u\n", pass);
                fought = 0;
            }
        }
        return (D_800C4C48 != 0 || be_last + 100 < pass) && pass % 12 < 6 ? 0x4000 : 0;
    }
    if (fought > 600) for (int i = 0; i < 3; i++) if (hud_object(i) && *(s16 *)(hud_object(i) + 0x6E) > 1) *(s16 *)(hud_object(i) + 0x6E) = 1;
    if (be_last + 100 < pass && pass % 40 < 6) return 0x4000;    /* texts */
    static unsigned seed = 1731, held, until;
    if (pass >= until) seed = seed * 1103515245u + 12345u, held = 16u << (seed >> 20 & 3), until = pass + 20 + (seed >> 22) % 60;
    return held | (pass % 20 < 7 ? 0x8000 : 0) | (pass % 120 < 60 ? 2 : 0);
}
"""


def change(path, *edits):
    text = (ROOT / path).read_text()
    for old, new in edits:
        assert text.count(old) == 1, (path, old, text.count(old))
        text = text.replace(old, new)
    (ROOT / path).write_text(text)


def body(text):
    return re.search(r"^static const char \*reason\(void\) \{\n.*?^\}\n", text, re.M | re.S)[0]


def build():
    text = (ROOT / FEATURE).read_text()
    old = subprocess.check_output(["git", "show", f"{BASE}:{FEATURE}"], cwd=ROOT, text=True)
    assert text.count(ROW) == 1 and body(text).replace(ROW, "") == body(old), "the row is not the only change to reason()"
    print("reason() without the row is BASE's, byte for byte")
    (ROOT / FEATURE).write_text(text + "\n" + body(old).replace("*reason(void)", "*reason_base(void)") + PROBE)
    found = 0
    for path in (ROOT / "src/main").glob("*.c"):
        text = path.read_text()
        m = re.search(r"^void Sce_flag_set\((\w+) (\w+)\) \{\n", text, re.M)
        if m:
            path.write_text(text[:m.end()] + f"    {{ extern void be_flag(unsigned); be_flag({m[2]}); }}\n" + text[m.end():])
            found += 1
    assert found == 1, found
    marker = "            if ((Pad_state_port1_edge & 8) || D_800C0C24 == 0xFF) {"
    change("src/main/game_states.c", (marker, "            { extern void be_gate(void); be_gate(); }\n" + marker))
    marker = "mask = pc_pad_script_step(ev, &changed);"
    change("src/pc/game/pc_main.c", (marker, marker + '\n        { extern unsigned be_pad(unsigned, unsigned); mask = be_pad(ev->pass, mask); if (getenv("BE_LOAD")) changed = 1; }'))
    with open(ROOT / "src/pc/game/pc_main.c", "a") as out:
        out.write("""
void be_pack(void) {
    extern void pc_hook_save_pack(unsigned char *);
    Save_image_build();
    pc_hook_save_pack(Cd_sector_ring.bytes);
    Save_image_seal();
    FILE *f = fopen("build/pc/bossends/images", "ab");
    if (!f || fwrite(Cd_sector_ring.bytes, 1, 0x1f00, f) != 0x1f00 || fclose(f)) abort();
}
""")
    subprocess.run([sys.executable, "tools/pc/configure_pc.py"], cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
    subprocess.run(["ninja", "-j4", "-f", "build/pc/build.ninja", "build/pc/pc_game"], cwd=ROOT, check=True)


CONTINUE = [x for at, key in zip((400, 700, 800, 1100, 1300, 1500), ["START", "DOWN"] + ["CROSS"] * 4) for x in ("--press", f"cd:9+{at}", key)]


def run(name, *args, save=True, **env):
    import release_check as rc
    done = subprocess.run([str(GAME), *rc.gr.disc_args(None, []), "--no-audio", "--trace-state", *(["--save-anywhere"] if save else []), *map(str, args)],
                          cwd=ROOT, env={**ENV, **env}, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=1500)
    log = done.stdout.decode(errors="replace")
    (WORK / f"{name}.log").write_text(log)
    assert done.returncode == 0, (name, done.returncode, log[-800:])
    return log


def rows(log, *more, limit=60):
    out = [x for x in log.splitlines() if x.startswith("BE ") or any(m in x for m in more)]
    return "\n".join("    " + x for x in (out if len(out) <= limit else out[:limit // 2] + [f"... {len(out) - limit} rows ..."] + out[-(limit // 2):]))


def route():
    import release_check as rc
    doc, warnings = rc.load(charged=True)
    assert not warnings, warnings
    entries, key, out = {e["id"]: e for e in doc["milestones"]}, "seg_lake_earned_mb_maingate_through", []
    while key != "new_game":
        out.insert(0, entries[key])
        key = entries[key].get("start", "new_game")
    assert len(out) == 38, len(out)
    return out


def links(count):
    """Replay the recorded play; for each link its log and the images packed in it."""
    import release_check as rc
    a = SimpleNamespace(program=GAME, cue=None, chd=None, cd_timing="cpu", timeout=1800)
    chosen = route()[:count]
    cards = {e["id"]: CARDS / (e["id"] + ".mcd") for e in chosen if e.get("card")}
    images = WORK / "images"
    with rc.gr.smoke.terminate_guard() as guard:
        for i, e in enumerate(chosen):
            images.write_bytes(b"")
            got = rc.run_one(e, a, WORK, cards, guard)
            log = (WORK / (e["id"] + ".log")).read_text(errors="replace")
            print("LINK", i, e["id"], e["frames"], got["seconds"], "PASS" if got["pass"] else "FAIL", got["detail"], flush=True)
            assert got["pass"]
            yield i, e, log, images.read_bytes(), cards


def raid():
    """City Hall with START's own menu at three passes of the recorded raid, then four ways to win it after Continue."""
    from concurrent.futures import ThreadPoolExecutor
    from test_start_menu_save import SAVE, presses
    import release_check as rc
    for i, e, log, _, cards in links(3):
        pass
    print(rows("\n".join(x for x in log.splitlines() if " 6.2" in x or " 6.4" in x or " 6.5" in x), limit=90))
    gates = [(int(p), rest) for p, rest in re.findall(r"^BE GATE (\d+) (.*)$", log, re.M)]
    falling = next(p for p, r in gates if r.startswith("6.2 hud 0 f626 1 f640 0 base yes"))
    ended = [(p, r) for p, r in gates if "f640 1 base yes" in r]
    fights = [(int(re.search(r"before: \d+ passes to (\d+)", r)[1]), old) for (_, old), (_, r) in zip(gates, gates[1:]) if old.startswith("6.2 hud 0 f626 0 f640 0 base yes now yes")]
    print("falling", falling, "ended", ended[:1], "before the last phase", fights[-1:])
    script = (WORK / (e["id"] + ".press")).read_text().splitlines(True)

    def visit(name, at, save=True):
        mine, short = CARDS / f"{name}.mcd", WORK / f"{name}.press"
        mine.write_bytes(cards[e["start"]].read_bytes())
        out = Path(rc.gr.card20_name(str(mine)))
        short.write_text("".join(x for x in script if not x.startswith("pass:") or int(re.match(r"pass:(\d+)", x)[1]) < at))
        got = run(name, "--card1", mine, "--no-card2", "--cd-timing", "cpu", "--press-file", short, *presses(at, ["START"]), *presses(at + 400, ["DOWN"] * 5 + ["CROSS"], 100),
                  *presses(at + 1300, SAVE), "--press", f"pass:{at + 3400}", "START", *(x for k in range(160) for x in ("--press", f"pass:{at + 3800 + 60 * k}", "CROSS")), "--frames", at + 14000, save=save, BE_VISIT="1")
        packed = re.findall(r"START packing.*", got)
        print(f"VISIT {name} at {at}: menu says {re.findall(r'START save (.*)', got)} packed {packed} card written {got.count('START card 1/5/4')} times")
        print(rows("\n".join(x for x in got.splitlines() if (m := re.match(r"BE \w+ (\d+)", x)) and int(m[1]) >= at - 5)))
        return got, packed, out

    wrong = []

    def need(what, true):
        print("CHECK", "ok" if true else "WRONG", what)
        if not true:
            wrong.append(what)

    reopened = r"^BE GATE \d+ 6\.\d hud 0 f626 1 f640 1 base yes now yes"
    first = max(p for p, r in gates if r.startswith("6.2 hud 0 f626 0 f640 0 base yes now yes") and p < fights[-1][0])
    with ThreadPoolExecutor(4) as pool:          # every visit and every win is a game of its own
        begun, before, fall, end, off = [pool.submit(visit, *x) for x in (("begun", first + 60), ("before", fights[-1][0]), ("falling", falling), ("ended", ended[0][0]), ("option-off", falling, False))]
        got, packed, early = begun.result()
        need("the raid has begun: menu saves", packed and got.count("START card 1/5/4") and "START save stage=6 area=2 available" in got)
        got, packed, late = before.result()
        need("just before the last phase: menu saves", packed and got.count("START card 1/5/4") and "START save stage=6 area=2 available" in got)
        got, packed, _ = fall.result()
        need("the last machine falls: menu refuses, nothing packed or written", not packed and "START card" not in got and "START save stage=6 area=2 Boss battle in progress" in got and "available" not in got)
        need("after that refusal Save opens again", re.search(reopened, got, re.M))
        got, packed, after = end.result()
        need("after the raid: menu saves", packed and got.count("START card 1/5/4") and "START save stage=6 area=4 available" in got)
        got, packed, _ = off.result()
        need("option off: no row, nothing packed", not packed and "START save" not in got)
        wins = [pool.submit(win, card, *x) for card, *x in ((early, "one-shot", "628"), (early, "three-shot", "627 628"), (early, "three-shot-hall-burnt", "623 624 625 629 627 628"), (early, "hall-burnt", "623 624 625 629 628"), (late, "saved-just-before", "628"))]
        got = run("continue-ended", "--card1", after, "--card1-scratch", "--no-card2", *CONTINUE, "--frames", 9000, BE_LOAD="1")
        print("CONTINUE after the raid\n" + rows(got))
        need("Continue after the raid: Save open", re.search(reopened, got, re.M))
        for w in wins:
            text, results = w.result()
            print(text)
            for what, true in results:
                need(what, true)
    assert not wrong, wrong


def win(early, name, flags):
    got = run("win-" + name, "--card1", early, "--card1-scratch", "--no-card2", *CONTINUE, "--frames", 40000, BE_LOAD="1", BE_RAID=flags)
    text = f"WIN {name} with {flags}\n" + rows(got)
    down, won = re.search(r"^BE LAST MACHINE DOWN (\d+)", got, re.M), re.search(r"^BE FLAG (\d+) 640 ", got, re.M)
    between = [r for p, r in re.findall(r"^BE GATE (\d+) (.*)$", got, re.M) if int(down[1]) <= int(p) < int(won[1])] if down and won else []
    return text, [(f"{name}: raid finished, gap {int(won[1]) - int(down[1]) if down and won else None} passes", down and won),
                  (f"{name}: refused in the whole gap", any("base yes now Boss" in r for r in between) and not any("now yes" in r for r in between)),
                  (f"{name}: Save opens again after it", re.search(r"^BE GATE \d+ 6\.\d hud 0 f626 1 f640 1 base yes now yes", got, re.M))]


def chain(count):
    """Every end of a battle display in the recorded play, and Continue from the first and the last pass of each gap in which BASE lets him save."""
    from concurrent.futures import ThreadPoolExecutor
    jobs, table = [], []
    with ThreadPoolExecutor(3) as pool:
        for i, e, log, images, cards in links(count):
            events = [(m[1], int(m[2]), m[3]) for m in re.finditer(r"^BE (HUD|FLAG|SAVE|GATE) (\d+) (.*)$", log, re.M)]
            saves = [(p, r) for k, p, r in events if k == "SAVE"]
            assert len(images) == 0x1F00 * len(saves), (len(images), len(saves))
            if i == 0:
                seed = cards[e["id"]].read_bytes()
            for k, (kind, at, rest) in enumerate(events):
                if kind != "HUD" or not rest.startswith("0 "):
                    continue
                start = [(p, r) for k2, p, r in events[:k] if k2 == "HUD" and r.startswith("1 ")][-1:]
                near = [(p, r) for k2, p, r in events if k2 == "FLAG" and at - 200 <= p <= at + 3000][:14]
                gate = [(p, r) for k2, p, r in events[k:] if k2 == "GATE"][:4]
                mine = [(n, p) for n, (p, r) in enumerate(saves) if r.endswith(f"end at {at}")]
                print(f"END {i} pass {at} at {rest[2:]} began {start}\n    flags {near}\n    gate {gate}\n    saves {[p for _, p in mine]}", flush=True)
                table.append((i, at))
                flag = next((p for p, r in near if p >= at), None)
                inside = [(n, p) for n, p in mine if flag is None or p <= flag]
                for n, p in ({inside[0], inside[-1]} if inside else mine[:1]):
                    jobs.append(pool.submit(load, f"{i}-{at}-{p}", seed, images[0x1F00 * n:0x1F00 * (n + 1)], "in the gap" if inside else "after the flag"))
        for job in jobs:
            print(job.result(), flush=True)
    print("ENDS", len(table), "LOADS", len(jobs))
    assert table and jobs


def load(name, seed, slot, where):
    import savesum_check
    card = bytearray(seed)
    card[0x2000:0x3F00] = slot
    assert len(card) == 131072 and not savesum_check.wrong_words(slot)
    path = CARDS / f"{name}.mcd"
    path.write_bytes(card)
    log = run("load-" + name, "--card1", path, "--card1-scratch", "--no-card2", *CONTINUE, "--frames", 16000, BE_LOAD="1")
    return f"LOAD {name} saved {where} at {slot[0x194]}.{slot[0x195]}\n" + rows(log, limit=50)


def street():
    """The third Sub-City street (29.2): flag 68 ends the fight there, long after the train's display. The recorded fight is played again from saves of the whole window."""
    from concurrent.futures import ThreadPoolExecutor
    import release_check as rc
    for i, e, log, images, cards in links(36):
        pass
    assert e["id"] == "card-lake-earned-mb-maingate-entry"
    saves = [(int(p), at) for p, at in re.findall(r"^BE SAVE (\d+) 29\.2 after the end at (\d+)", log, re.M)]
    count = len(re.findall(r"^BE SAVE", log, re.M))
    assert len(images) == 0x1F00 * count, (len(images), count)
    slots = {}
    for n, p in enumerate(int(x) for x in re.findall(r"^BE SAVE (\d+)", log, re.M)):
        slots[p] = images[0x1F00 * n:0x1F00 * (n + 1)]
    end, dead, won = int(saves[0][1]), int(re.search(r"^BE FLAG (\d+) 71 29\.2", log, re.M)[1]), int(re.search(r"^BE FLAG (\d+) 68 29\.2", log, re.M)[1])
    window = [p for p, _ in saves if p < won]
    before, after = [p for p in window if p < dead], [p for p in window if p >= dead]
    print("STREET display ends", end, "flag 71", dead, "flag 68", won, "saves in the window", window)
    assert before and after
    chosen = sorted({before[0], after[0], after[len(after) // 2], after[-1]})
    parent = cards[e["start"]].read_bytes()
    assert tuple(parent[0x2194:0x2196]) == (29, 2), tuple(parent[0x2194:0x2196])

    def again(name, slot, until):
        card = bytearray(parent)
        card[0x2000:0x3F00] = slot
        mine, work = CARDS / f"{name}.mcd", WORK / name
        work.mkdir()
        mine.write_bytes(card)
        cmd = rc.command(e, SimpleNamespace(program=GAME, cue=None, chd=None, cd_timing="cpu"), work, {e["start"]: mine, e["id"]: CARDS / f"{name}-out.mcd"})
        script = work / (e["id"] + ".press")
        script.write_text("".join(x for x in script.read_text().splitlines(True) if not x.startswith("pass:") or int(re.match(r"pass:(\d+)", x)[1]) < until))
        cmd[cmd.index("--frames") + 1] = "66000"
        done = subprocess.run(cmd, cwd=ROOT, env={**ENV, "BE_VISIT": "1"}, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=1500)
        got = done.stdout.decode(errors="replace")
        fight, down, clear = (re.search(x, got, re.M) for x in (r"^BE HUD (\d+) 1 29\.2", r"^BE HUD (\d+) 0 29\.2", r"^BE FLAG (\d+) 68 29\.2"))
        on = clear and re.search(r"^BE GATE (?!0)\d+ 29\.5 .*now yes", got[clear.end():], re.M)
        return (f"AGAIN {name} exit {done.returncode}: fight {fight and fight[1]} train down {down and down[1]} flag 68 {clear and clear[1]} walks on and may save {bool(on)}\n" + rows(got, limit=50),
                done.returncode == 0 and bool(fight and down and clear and on))

    with ThreadPoolExecutor(4) as pool:
        jobs = [(f"save-{p}", True, pool.submit(again, f"save-{p}", slots[p], 1 << 30)) for p in chosen]
        jobs.append(("plant: the same save, he stops fighting at 30000", False, pool.submit(again, "plant", slots[chosen[0]], 30000)))
        wrong = []
        for name, want, job in jobs:
            text, finished = job.result()
            print(text)
            print("CHECK", "ok" if finished == want else "WRONG", name, "finished", finished, flush=True)
            if finished != want:
                wrong.append(name)
    assert not wrong, wrong


if __name__ == "__main__":
    WORK.mkdir(parents=True, exist_ok=True)
    CARDS.mkdir(parents=True, exist_ok=True)
    {"build": build, "raid": raid, "street": street, "chain": lambda: chain(int(sys.argv[2]) if len(sys.argv) > 2 else 38)}[sys.argv[1]]()
