"""Temporary (m7-place61520a): why a card at place 6/15 aborts, and whether a player can make such a save. Run in a disposable MJS --game-data checkout.

    place615.py scan      the tables: who leads into 6.5, which file each area loads, what those files lack
    place615.py card      the made card, traced, and the same card in chapter 1
    place615.py player    the recorded raid through 6.5: START at every pass there; then a save by START's own menu in 6.2, continued
"""
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
from types import SimpleNamespace

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tests"), str(ROOT / "tools/pc"), str(ROOT / "tools")]
GAME, CARDS, WORK = ROOT / "build/pc/pc_game", ROOT / "build/pc/cards", ROOT / "build/pc/place615"
ENV = {**os.environ, "SDL_VIDEODRIVER": "dummy", "SDL_AUDIODRIVER": "dummy", "MML_PC_MISSING": "abort"}


def scan():
    import bootflow
    import datawalk
    import stage_spawns as ss
    data = bootflow.ROCKNEO_PATH.read_bytes()
    base, = struct.unpack_from("<I", data, 0x18)
    at = lambda a, f: struct.unpack_from(f, data, a - base + 0x800)
    symbols = {n: int(a, 16) for n, a in re.findall(r"^(\w+) = 0x(\w+);", (ROOT / "config/symbols.us.main.txt").read_text(), re.M)}
    names = bootflow.parse_disc_xml(bootflow.DISC_XML_PATH)
    files = {i: names.get(at(symbols["Cd_file_table"] + 12 * i, "<I")[0], "?") for i in range(248)}
    folder = ROOT / "extract/us/disc/CDDATA/DAT"
    # the ids each selector can store, by the address it stores to: every constant of the C, chapters and flags left out
    source, chosen = (ROOT / "src/main/stage_sounds.c").read_text(), {}
    for body in re.findall(r"^void Stage_set_\w+\(.*?^}", source, re.M | re.S):
        given = {}
        for name, value in re.findall(r"(\w+) = (-?\w+);", body):
            given.setdefault(name, set()).add(value)
        for name, values in given.items():
            if name.endswith(("_bank_id", "_sound_id")) and name.startswith("Stage_"):
                flat = set().union(*(given.get(v, {v}) for v in values))
                chosen.setdefault(symbols[name], set()).update(int(v, 0) for v in flat)
    tables = {}

    def ebd(i):
        if i not in tables:
            path = folder / files[i]
            tables[i] = None
            if path.exists():
                for c in datawalk.load_archive(path).chunks:
                    if c.base == 0x8016C000:
                        n, = struct.unpack_from("<I", c.data)
                        tables[i] = {tuple(c.data[4 + 16 * r:7 + 16 * r]) for r in range(n)}
        return tables[i]

    copies = symbols["Stage_halfword_copies"]
    for stage in range(ss.NSTAGES):
        bank, = at(symbols["Stage_sound_banks"] + 4 * stage, "<I")
        count, src, dst = at(copies + 12 * stage, "<3I")
        ov = ss.Overlay.load(ROOT, stage)
        areas = min(len(ov.table(ov.ent_table)), len(ov.table(ov.spawn_table)))

        def ids(slot):
            a = bank + 2 * slot
            if a in chosen:
                return sorted(chosen[a])
            if count and dst <= a < dst + 2 * count:
                a = src + a - dst
            return [at(a, "<h")[0]]
        print(f"STAGE {stage} bank {[(hex(i), files.get(i), len(ebd(i) or ())) for i in ids(0)]}")
        for area in range(areas):
            have = {i: ebd(i) if i >= 0 else None for i in ids(area + 1)}
            print(f"  {stage}.{area}: " + ", ".join(f"{i:#x} {files.get(i, '-')} {'none' if t is None else len(t)}" for i, t in have.items()))
            for i, t in have.items():
                for j, u in have.items():
                    if i != j and t is not None and u is not None and t - u:
                        print(f"    in {i:#x}, not in {j:#x}: " + " ".join(f"{a:02x}/{b:02x}/{c:02x}" for a, b, c in sorted(t - u)))
            p, need = ov.table(ov.spawn_table)[area], []
            while ov.inside(p, 1) and ov.word(p, "<b")[0] != -1:
                _, kind, a, b = struct.unpack_from("<bBBB", ov.data, p - ss.BASE)
                if kind and kind != 0xC0:
                    need.append((0x10 if kind == 0x60 and a >= 0x80 else kind, a, b))
                p += ss.SPAWN_SIZE
            for i, t in have.items():
                t = t if t is not None else set().union(*(ebd(k) or set() for k in ids(0)))
                lacks = sorted({(k, a) for k, a, _ in need} - {x[:2] for x in t})
                if lacks:
                    print(f"    SPAWN LIST not in {i:#x}: " + " ".join(f"{k:02x}/{a:02x}" for k, a in lacks))
        for area, k, flags, b6, b7, pos, to in ov.entries():
            if b6 == 6 and b7 == 5:
                print(f"DOOR INTO 6.5: {stage}.{area} #{k} flags {flags:#x}")
    for k, c in enumerate(ss.candidates(ROOT, 6)):
        print("6/%d: area %d %s" % (k, c["area"], c["source"]))


def doors():
    """Every door record that leads into an area whose Continue finds no table of its own, and what stands in its spawn list."""
    import stage_spawns as ss
    bare = {(3, 3), (3, 4), (3, 5), (3, 8), (11, 0), (11, 1), (11, 2), (11, 3), (11, 4), (11, 5), (11, 6), (11, 7), (19, 10), (19, 13), (27, 3), (27, 4), (27, 5), (27, 8)} | {(26, a) for a in (10, 11, 12, 13, 14, 16)}
    into = {}
    for stage in range(ss.NSTAGES):
        ov = ss.Overlay.load(ROOT, stage)
        for area, k, flags, b6, b7, pos, to in ov.entries():
            into.setdefault((b6, b7), []).append(f"{stage}.{area}#{k}/{flags:#x}")
        for area, p in enumerate(ov.table(ov.spawn_table)):
            if (stage, area) in bare:
                kinds = []
                while ov.inside(p, 1) and ov.word(p, "<b")[0] != -1:
                    kinds.append("%02x/%02x" % struct.unpack_from("<BB", ov.data, p - ss.BASE + 1))
                    p += ss.SPAWN_SIZE
                print(f"BARE {stage}.{area} spawns {kinds}")
    for place in sorted(bare | {(6, 5), (6, 2)}):
        print(f"DOORS INTO {place[0]}.{place[1]}: {into.get(place, 'none')}")


def change(path, *edits):
    text = (ROOT / path).read_text()
    for old, new in edits:
        assert text.count(old) == 1, (path, old, text.count(old))
        text = text.replace(old, new)
    (ROOT / path).write_text(text)


def build():
    """The program with rows at the lookup that misses, at each file it loads, scene it starts and flag of the raid it sets."""
    change("src/main/actor_math.c", ("    *(s32 *)MEMMAP_PTR(ENTRY_NOT_FOUND_TRAP) = 0;\n", """    {
        extern int backtrace(void **, int), dprintf(int, const char *, ...);
        extern void backtrace_symbols_fd(void *const *, int, int);
        void *stack[24];
        extern u8 Game_work[];
        dprintf(2, "\\nP6 MISS kind %02x sub %02x key %d class %02x table of %d, place %d.%d chapter %d\\n", rec[1], rec[2], key ? *key : -1, cls, n, Game_work[0x50], Game_work[0x51], Game_work[0x52]);
        backtrace_symbols_fd(stack, backtrace(stack, 24), 2);
    }
    *(s32 *)MEMMAP_PTR(ENTRY_NOT_FOUND_TRAP) = 0;
"""))
    say = 'extern int dprintf(int, const char *, ...); extern u8 Game_work[]; dprintf(2, "\\nP6 %s %%x at %%d.%%d chapter %%d\\n", (unsigned)(%s), Game_work[0x50], Game_work[0x51], Game_work[0x52]);'
    change("src/main/scene_script.c", ("    s32 word_index;\n\n    if (((PL_WORK *)Player_work)->life >= 0) {", "    s32 word_index;\n    { %s }\n    if (((PL_WORK *)Player_work)->life >= 0) {" % (say % ("scene", "mode"))))
    for path in (ROOT / "src/main").glob("*.c"):
        text = path.read_text()
        for name, arg, only in (("Cd_enqueue_6", "file", "1"), ("Sce_flag_set", "flag", "(arg0 & 0xFFFFFF80) == 0x600")):
            m = re.search(r"^void " + name + r"\((\w+) (\w+)\) \{\n", text, re.M)
            if m:
                text = text[:m.end()] + "    if (%s) { %s }\n" % (only.replace("arg0", m[2]), say % (arg, m[2])) + text[m.end():]
                print("row at", path.name, name)
        path.write_text(text)
    change("src/main/game_states.c", ("            if ((Pad_state_port1_edge & 8) || D_800C0C24 == 0xFF) {", "            { extern void p6_gate(int); p6_gate(Pad_state_port1_edge & 8); }\n            if ((Pad_state_port1_edge & 8) || D_800C0C24 == 0xFF) {"),
           ("    Scene_step_transition();\n    Player_step_request();\n", "    Scene_step_transition();\n    { extern void p6_pass(int, int, int, int); extern u8 D_800C4C48; p6_pass(rec->sub, spawn->mode, D_800C4C48, Pad_state_port1_edge & 8); }\n    Player_step_request();\n"))
    with open(ROOT / "src/pc/features/start_menu_save.c", "a") as out:
        out.write(r"""
#include <stdlib.h>
static unsigned p6_now, p6_there, p6_edges, p6_idle;
/* Would Continue load the file that is loaded now? Asked again whenever the place, the chapter, a flag or the answer to Save changes: the game's own
 * selectors run on the saved state (Continue makes the pending chapter the chapter), then everything is put back. */
static void p7_look(const char *why) {
    extern u8 ps1ram[];
    extern u32 Stage_sound_banks[];
    void Stage_refresh_entry_tables(void);
    static u8 keep[PS1_RAM_SIZE], work[0x54];
    static u32 last, asked, told[256][2], tolds;
    u32 now = digest(Sce_flag, 256) ^ digest(Game_work + 0x50, 4) * 31 ^ (why != NULL) ^ digest(Game_work + 0x68, 4) * 7, key[2];
    s16 *ids, bank, file;
    if (now == last) return;
    last = now;
    if (why) return;
    asked++;
    memcpy(keep, ps1ram, sizeof(keep)), memcpy(work, Game_work, sizeof(work));
    Game_work[0x52] = getenv("P7_PLANT") ? 6 : Game_work[0x53];
    Stage_refresh_entry_tables();
    ids = PS1_P(s16, Stage_sound_banks[(u8)Game_work[0x50]]);
    bank = ids[0], file = ids[(u8)Game_work[0x51] + 1];
    memcpy(ps1ram, keep, sizeof(keep)), memcpy(Game_work, work, sizeof(work));
    s16 *have = (s16 *)(Game_work + 0x68);
    key[0] = (u8)Game_work[0x50] << 24 | (u8)Game_work[0x51] << 16 | (u8)bank << 8 | (u8)file, key[1] = (u8)have[0] << 8 | (u8)have[1] | (have[0] == bank && have[1] == file) << 16;
    for (u32 k = 0; k < tolds; k++) if (told[k][0] == key[0] && told[k][1] == key[1]) return;
    if (tolds == 256) abort();
    told[tolds][0] = key[0], told[tolds++][1] = key[1];
    fprintf(stderr, "\nP7 %s pass %u at %u.%u chapter %u/%u loaded %d %d continue %d %d asked %u\n", have[0] == bank && have[1] == file ? "SAME" : "OTHER", p6_now,
            (u8)Game_work[0x50], (u8)Game_work[0x51], (u8)Game_work[0x52], (u8)Game_work[0x53], have[0], have[1], bank, file, asked);
}
void p6_gate(int start) {            /* the game asks for START here, and only here */
    const char *why = reason();
    p7_look(why);
    {   /* the raid's last phase is asked for or fought (0x626), and not yet won (0x640): what START's Save says, pass by pass where that changes */
        static const char *said = "-";
        static unsigned open_from, open_count;
        int phase = (u8)Game_work[0x50] == 6 && (u8)Game_work[0x51] == 2 && Sce_flag_test(0x626) && !Sce_flag_test(0x640);
        if (phase && !why && ++open_count == 1) open_from = p6_now;
        if (phase && why != said) fprintf(stderr, "\nP7 LAST PHASE pass %u scene %d file %x flag 621 %d save: %s\n", p6_now, D_800C4C48, *(u16 *)(Game_work + 0x6A), Sce_flag_test(0x621) != 0, why ? why : "yes"), said = why;
        if (!phase && open_count) fprintf(stderr, "\nP7 LAST PHASE open in %u passes from %u\n", open_count, open_from), open_count = 0;
    }
    if ((u8)Game_work[0x50] == 6 && (((u8)Game_work[0x51] == 5 && p6_now % 100 == 0) || start))
        fprintf(stderr, "\nP6 GATE pass %u at %u.%u start %d save: %s\n", p6_now, (u8)Game_work[0x50], (u8)Game_work[0x51], start != 0, why ? why : "yes");
    else if ((u8)Game_work[0x50] == 6 && p6_now % 1000 == 0)
        fprintf(stderr, "\nP6 OPEN pass %u at %u.%u chapter %u save: %s\n", p6_now, (u8)Game_work[0x50], (u8)Game_work[0x51], (u8)Game_work[0x52], why ? why : "yes");
}
void p6_pass(int step, int mode, int scene, int start) {     /* every pass of play, after the scene's step */
    static int was = -1;
    int place = (u8)Game_work[0x50] * 100 + (u8)Game_work[0x51];
    if (place != was) fprintf(stderr, "\nP6 PLACE %d.%d chapter %d at pass %u scene %d; before it %u passes in 6.5, %u of them with a START press, %u without a scene or a request\n",
                              place / 100, place % 100, (u8)Game_work[0x52], p6_now, scene, p6_there, p6_edges, p6_idle);
    was = place;
    if (place == 605) p6_there++, p6_edges += start != 0, p6_idle += scene == 0 && mode == 0 && step == 2;
}
unsigned p6_pad(unsigned pass, unsigned mask) {
    p6_now = pass;
    static int forced;
    extern u8 D_800C4C48;
    int area = (u8)Game_work[0x51];
    if (getenv("P8_AT") && pass == (unsigned)atoi(getenv("P8_AT"))) {      /* the raid's flags as another fight would have left them, before START's save */
        for (const char *s = getenv("P8_FLAGS"); s && *s; s += strcspn(s, " "), s += *s == ' ') {
            unsigned flag = (unsigned)strtoul(s + 1, NULL, 16);
            if (*s == '+') Sce_flag_set(flag); else Sce_flag_clear(flag);
            fprintf(stderr, "\nP8 %c%x at pass %u\n", *s, flag, pass);
        }
    }
    if (getenv("P8_PLAY") && Game_work[0] >= 3 && (u8)Game_work[0x50] == 6) {      /* he only stands, is never beaten, and presses texts on */
        extern s32 St06_raid_tile_last_hp[];
        static unsigned stood, fought, killed;
        static int life, scene = -1, file = -1;
        PL_WORK *pl = (PL_WORK *)Player_work;
        int now = *(u16 *)(Game_work + 0x6A), low = 0x7FFFFFFF;
        if (area == 2) {
            if (pl->life > 0 && !life) life = pl->life;
            if (life && pl->life < life) pl->life = (s16)life;
            for (int k = 0; k < 7; k++) if (St06_raid_tile_last_hp[k] < low) low = St06_raid_tile_last_hp[k];
            stood += D_800C4C48 == 0;
            fought = D_800C4C48 == 0 && now == 0x60 ? fought + 1 : 0;
            if (getenv("P8_KILL") && stood > 600 && !killed) killed = 1, Sce_flag_set(0x627), fprintf(stderr, "\nP8 three small machines down (0x627) at pass %u\n", pass);
            if (fought == 300 && !Sce_flag_test(0x640)) Sce_flag_set(0x640), fprintf(stderr, "\nP8 the last machine down (0x640) at pass %u\n", pass);
        }
        if (D_800C4C48 != scene || now != file || pass % 4000 == 0) {
            fprintf(stderr, "\nP8 ROW pass %u at 6.%d chapter %d scene %x file %x hall %d flags", pass, area, (u8)Game_work[0x52], D_800C4C48, now, area == 2 ? low : -1);
            for (int f = 0x620; f <= 0x641; f++) if (Sce_flag_test(f)) fprintf(stderr, " %x", f);
            fprintf(stderr, "\n");
        }
        scene = D_800C4C48, file = now;
        return D_800C4C48 != 0 && pass % 12 < 6 ? 0x4000 : 0;
    }
    if (getenv("P7_RANDOM") && Game_work[0] >= 3) {      /* any buttons but START and SELECT, from a fixed seed */
        static unsigned seed, held, until, shots, passes, was = -1u, place;
        if (!seed) seed = (unsigned)atoi(getenv("P7_RANDOM")) * 2654435761u + 1;
        if (pass >= until) seed = seed * 1103515245u + 12345u, held = seed >> 8 & seed >> 14 & 0xFFF0, until = pass + 2 + (seed >> 20) % 30;
        place = (u8)Game_work[0x50] * 100 + area;
        if (place != was || passes % 2000 == 1999) fprintf(stderr, "\nP7 RANDOM pass %u now %u.%02u; %u passes of play, %u with a shot or effect up\n", pass, place / 100, place % 100, passes, shots);
        was = place, passes += D_800C4C48 == 0;
        for (int k = 0; k < 16; k++) if (Pool_child_effect_records[0x10C * k]) { shots++; break; }
        return held;
    }
    if (Game_work[0] < 3 || (u8)Game_work[0x50] != 6) return mask;
    /* the raid's own order: 0x628 brings its last phase (scene 0x10, file 0x60), and only an actor of that phase sets 0x640 */
    static unsigned quiet;
    quiet = D_800C4C48 == 0 ? quiet + 1 : 0;
    if (getenv("P6_WIN") && area == 2 && quiet > 200 && pass >= (unsigned)atoi(getenv("P6_WIN")) && forced < 2 && (forced == 0 || Sce_flag_test(0x626))) {
        fprintf(stderr, "\nP6 FORCED flag %x at pass %u\n", forced ? 0x640 : 0x628, pass);
        Sce_flag_set(forced ? 0x640 : 0x628), forced++;
    }
    if (getenv("P6_HAMMER")) {          /* START in 6.5 and wherever the file of the raid's end is chosen; else a text is pressed on */
        if (area == 5) return pass % 4 < 2 ? 8 : 0;
        if (Sce_flag_test(0x630) && area != 4) return pass % 8 < 2 ? 8 : pass % 8 >= 4 && pass % 8 < 6 ? 0x4000 : 0;
        if (getenv("P6_WIN") && D_800C4C48 != 0) return pass % 12 < 6 ? 0x4000 : 0;
    }
    return mask;
}
""")
    change("src/pc/game/pc_main.c", ("mask = pc_pad_script_step(ev, &changed);", 'mask = pc_pad_script_step(ev, &changed);\n        { extern unsigned p6_pad(unsigned, unsigned); unsigned was = mask; mask = p6_pad(ev->pass, mask); if (mask != was || getenv("P6_HAMMER")) changed = 1; }'))
    subprocess.run([sys.executable, "tools/pc/configure_pc.py"], cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
    subprocess.run(["ninja", "-j4", "-f", "build/pc/build.ninja", "build/pc/pc_game"], cwd=ROOT, check=True)


CONTINUE = [x for at, key in zip((400, 700, 800, 1100, 1300, 1500), ["START", "DOWN"] + ["CROSS"] * 4) for x in ("--press", f"cd:9+{at}", key)]


def run(name, *args, **env):
    import release_check as rc
    done = subprocess.run([str(GAME), *rc.gr.disc_args(None, []), "--no-audio", "--trace-state", "--save-anywhere", *map(str, args)], cwd=ROOT, env={**ENV, **env}, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=1500)
    log = done.stdout.decode(errors="replace")
    (WORK / f"{name}.log").write_text(log)
    print(f"\n== {name}: exit {done.returncode}")
    return done.returncode, log


def rows(log, *more):
    out = [x for x in log.splitlines() if x.startswith("P6 ") or any(m in x for m in more)]
    print("\n".join(out if len(out) < 160 else out[:80] + [f"... {len(out) - 160} rows ..."] + out[-80:]))


def places(log):
    """What the function of each frame of the miss's stack is."""
    stack = re.findall(r"\[(0x[0-9a-f]+)\]", log)
    if stack:
        print(subprocess.run(["addr2line", "-f", "-s", "-e", str(GAME), *stack], capture_output=True, text=True).stdout)


def card():
    import crosshair_foes as foes
    import lock_shots as shots
    name = foes.make_card("6/15")
    for card in (name,):
        _, log = run(card.removesuffix(".mcd").replace("+", "-"), "--card1", CARDS / card, "--card1-scratch", "--no-card2", "--frames", 12000, *CONTINUE)
        rows(log, "ps1_to_host", "pc-game")
        places(log)


def crash():
    """The run that lock_shots.py itself reported, with its own program, keys and card; the whole of what the program says."""
    change("tools/pc/lock_shots.py", ("done.stderr[-800:]", "done.stderr[-20000:]"))
    import lock_shots as shots
    here = WORK / "shots"
    game = shots.program(here)
    cases = shots.areas({"6/15"})
    for name in [n for n in cases if n.endswith(("-pad", "-original"))]:
        print("\n==", name)
        try:
            shots.play(game, here, name, cases[name])
            print("no abort")
        except ValueError as exc:
            log = str(exc)
            rows(log, "ps1_to_host", "PS1 RAM", "exit ")
            stack = re.findall(r"\[(0x[0-9a-f]+)\]", log)
            print(subprocess.run(["addr2line", "-f", "-s", "-e", str(game), *stack], capture_output=True, text=True).stdout)


def player():
    import release_check as rc
    from test_start_menu_save import SAVE, presses
    doc, _ = rc.load(charged=True)
    entries, key, route = {e["id"]: e for e in doc["milestones"]}, "seg_lake_earned_mb_maingate_through", []
    while key != "new_game":
        route.insert(0, entries[key])
        key = entries[key].get("start", "new_game")
    route = route[:3]
    a = SimpleNamespace(program=GAME, cue=None, chd=None, cd_timing="cpu", timeout=1800)
    cards = {e["id"]: CARDS / (e["id"] + ".mcd") for e in route if e.get("card")}
    with rc.gr.smoke.terminate_guard() as guard:
        for e in route:
            got = rc.run_one(e, a, WORK, cards, guard)
            print("LINK", e["id"], e["frames"], got["seconds"], "PASS" if got["pass"] else "FAIL", got["detail"])
    log = (WORK / (route[2]["id"] + ".log")).read_text(errors="replace")
    rows(log)
    e = route[2]
    script, start = WORK / (e["id"] + ".press"), cards[e["start"]]
    # a save by the menu itself, at the last quiet pass of the fight in 6.2 that the replay above named
    open_ = [int(p) for p in re.findall(r"^P6 OPEN pass (\d+) at 6\.2 chapter 0 save: yes", (WORK / (e["id"] + ".log")).read_text(errors="replace"), re.M)]
    print("START with Save open in 6.2:", open_[:1], "to", open_[-1:], len(open_), "samples")
    for cut in (open_[-1],):
        mine = CARDS / f"p6-{cut}.mcd"
        mine.write_bytes(start.read_bytes())
        short = WORK / f"cut-{cut}.press"
        short.write_text("".join(x for x in script.read_text().splitlines(True) if not x.startswith("pass:") or int(re.match(r"pass:(\d+)", x)[1]) < cut))
        code, log = run(f"save-{cut}", "--card1", mine, "--no-card2", "--press-file", short, "--cd-timing", "cpu", *presses(cut, ["START"]), *presses(cut + 400, ["DOWN"] * 5 + ["CROSS"], 100),
                        *presses(cut + 1300, SAVE), "--frames", cut + 3600)
        rows(log, "START packing", "START choice", "main state 4", "main state 6", "START card")
        saved = Path(rc.gr.card20_name(str(mine)))
        print("card written:", saved.name, saved.exists())
        code, log = run(f"continue-{cut}", "--card1", saved, "--card1-scratch", "--no-card2", *CONTINUE, "--frames", 26000, P6_WIN="9000", P6_HAMMER="1")
        rows(log, "ps1_to_host")
        places(log)


def saved(name, start, press, at, frames=16000, more=(), seed="1", chapter=None):
    """START's own Save at pass `at`, then Continue on that card with random buttons. One result line."""
    from test_start_menu_save import SAVE, presses
    import release_check as rc
    mine = CARDS / f"{name}.mcd"
    mine.write_bytes(start.read_bytes())
    out = Path(rc.gr.card20_name(str(mine)))
    code, log = run(f"save-{name}", "--card1", mine, "--no-card2", *more, *presses(at, ["START"]), *presses(at + 400, ["DOWN"] * 5 + ["CROSS"], 100),
                    *presses(at + 1300, SAVE), *(("--press-file", press) if press else ()), "--frames", at + 3600)
    packed = re.findall(r"START packing.*", log)
    gate = re.findall(r"^P7 (?:SAME|OTHER).*", log, re.M)
    if not (out.exists() and packed) or code:
        return f"P7 RESULT {name}: NO SAVE exit {code} {packed} {gate[-1:]} {re.findall(r'P6 (?:OPEN|GATE).*', log)[-1:]}"
    before = gate[-1:]
    code, log = run(f"continue-{name}", "--card1", out, "--card1-scratch", "--no-card2", *CONTINUE, "--frames", frames, P7_RANDOM=seed)
    return (f"P7 RESULT {name}: {packed[-1][-30:]} from {before} exit {code} MISS {re.findall(r'^P6 MISS.*', log, re.M)} {re.findall(r'ps1_to_host.*', log)[:1]}\n    "
            + "\n    ".join(re.findall(r"^P7 (?:RANDOM|SAME|OTHER).*", log, re.M)[:14]))


def whole():
    """The whole recorded play: every state in which START can save and Continue would load another file; each saved by the menu and continued."""
    from concurrent.futures import ThreadPoolExecutor
    import release_check as rc
    doc, _ = rc.load(charged=True)
    entries, key, route = {e["id"]: e for e in doc["milestones"]}, "seg_lake_earned_mb_maingate_through", []
    while key != "new_game":
        route.insert(0, entries[key])
        key = entries[key].get("start", "new_game")
    a = SimpleNamespace(program=GAME, cue=None, chd=None, cd_timing="cpu", timeout=1800)
    cards = {e["id"]: CARDS / (e["id"] + ".mcd") for e in route if e.get("card")}
    found, same, jobs = {}, set(), []
    with rc.gr.smoke.terminate_guard() as guard, ThreadPoolExecutor(4) as pool:
        for i, e in enumerate(route):
            got = rc.run_one(e, a, WORK, cards, guard)
            log = (WORK / (e["id"] + ".log")).read_text(errors="replace")
            rows_ = re.findall(r"^P7 (SAME|OTHER) pass (\d+) at (\S+) chapter (\S+) loaded (.*) asked", log, re.M)
            print("LINK", i, e["id"], e["frames"], got["seconds"], "PASS" if got["pass"] else "FAIL", got["detail"], "rows", len(rows_), "MISS", log.count("P6 MISS"), flush=True)
            for kind, at, place, chapter, files in rows_:
                if kind == "SAME":
                    same.add((place, files))
                elif (place, files) not in found:
                    found[place, files] = f"{i} pass {at} chapter {chapter}"
                    print("OTHER", place, files, found[place, files], flush=True)
                    short = WORK / f"cut-{i}-{at}.press"
                    script = WORK / (e["id"] + ".press")
                    short.write_text("".join(x for x in script.read_text().splitlines(True) if not x.startswith("pass:") or int(re.match(r"pass:(\d+)", x)[1]) < int(at)))
                    start = cards.get(e.get("start"), cards[route[0]["id"]])
                    jobs.append(pool.submit(saved, f"w{i}-{at}", start, short, int(at), more=("--cd-timing", "cpu")))
        for j in jobs:
            print(j.result())
    print("SAME", len(same), sorted(same))
    print("OTHER", len(found), sorted(found.items()))
    e = route[0]        # planted: with another chapter in the saved state the same look must find other files
    os.environ["P7_PLANT"] = "1"
    rc.run_one(e, a, WORK, cards, guard)
    log = (WORK / (e["id"] + ".log")).read_text(errors="replace")
    print("PLANTED chapter 6:", re.findall(r"^P7 OTHER.*", log, re.M)[:3])


def raid():
    """The recorded raid alone: START's Save in its last phase, pass by pass; each opening saved by the menu and continued."""
    import release_check as rc
    doc, _ = rc.load(charged=True)
    entries, key, route = {e["id"]: e for e in doc["milestones"]}, "seg_lake_earned_mb_maingate_through", []
    while key != "new_game":
        route.insert(0, entries[key])
        key = entries[key].get("start", "new_game")
    route = route[:3]
    a = SimpleNamespace(program=GAME, cue=None, chd=None, cd_timing="cpu", timeout=1800)
    cards = {e["id"]: CARDS / (e["id"] + ".mcd") for e in route if e.get("card")}
    with rc.gr.smoke.terminate_guard() as guard:
        for e in route:
            got = rc.run_one(e, a, WORK, cards, guard)
            print("LINK", e["id"], "PASS" if got["pass"] else "FAIL", got["detail"], flush=True)
    log = (WORK / (e["id"] + ".log")).read_text(errors="replace")
    rows("\n".join(x for x in log.splitlines() if x.startswith("P7 ") or re.match(r"P6 (flag 6[24]|scene|file)", x)), "P7 ")
    script = (WORK / (e["id"] + ".press")).read_text().splitlines(True)
    for at in re.findall(r"^P7 LAST PHASE pass (\d+) .* save: yes", log, re.M):
        short = WORK / f"cut-raid-{at}.press"
        short.write_text("".join(x for x in script if not x.startswith("pass:") or int(re.match(r"pass:(\d+)", x)[1]) < int(at)))
        print(saved(f"raid-{at}", cards[e["start"]], short, int(at), more=("--cd-timing", "cpu")))
        print(re.findall(r"P7 LAST PHASE.*|START packing.*", (WORK / f"save-raid-{at}.log").read_text(errors="replace")))


def lost():
    """START's save in the raid's last opening, with the flags of four fights; continued: does the last phase ever come back, and can the raid be won?"""
    import release_check as rc
    from test_start_menu_save import SAVE, presses
    doc, _ = rc.load(charged=True)
    entries, key, route = {e["id"]: e for e in doc["milestones"]}, "seg_lake_earned_mb_maingate_through", []
    while key != "new_game":
        route.insert(0, entries[key])
        key = entries[key].get("start", "new_game")
    route = route[:3]
    a = SimpleNamespace(program=GAME, cue=None, chd=None, cd_timing="cpu", timeout=1800)
    cards = {e["id"]: CARDS / (e["id"] + ".mcd") for e in route if e.get("card")}
    with rc.gr.smoke.terminate_guard() as guard:
        for e in route:
            got = rc.run_one(e, a, WORK, cards, guard)
            print("LINK", e["id"], "PASS" if got["pass"] else "FAIL", got["detail"], flush=True)
    log = (WORK / (e["id"] + ".log")).read_text(errors="replace")
    at = int(re.search(r"^P7 LAST PHASE pass (\d+) .* save: yes", log, re.M)[1])
    short = WORK / "cut-lost.press"
    short.write_text("".join(x for x in (WORK / (e["id"] + ".press")).read_text().splitlines(True) if not x.startswith("pass:") or int(re.match(r"pass:(\d+)", x)[1]) < at))
    # the recorded fight left 623 624 625 626 628 629 set and 622 627 clear: the hall burnt down and he had not killed three small machines in time
    for name, flags, kill in (("recorded", "", True), ("recorded-no-kill", "", False), ("three-killed-hall-burnt", "+627 +622", True), ("three-killed-hall-stands", "+627 +622 -623 -624 -625 -629", True)):
        mine = CARDS / f"lost-{name}.mcd"
        mine.write_bytes(cards[e["start"]].read_bytes())
        code, log = run(f"save-lost-{name}", "--card1", mine, "--no-card2", "--cd-timing", "cpu", *presses(at, ["START"]), *presses(at + 400, ["DOWN"] * 5 + ["CROSS"], 100),
                        *presses(at + 1300, SAVE), "--press-file", short, "--frames", at + 3600, P8_AT=str(at - 1), P8_FLAGS=flags)
        print("\n".join(re.findall(r"P8 .*|P7 LAST PHASE.*|START packing.*", log)))
        out = Path(rc.gr.card20_name(str(mine)))
        assert out.exists() and "START packing" in log, "no save"
        code, log = run(f"continue-lost-{name}", "--card1", out, "--card1-scratch", "--no-card2", *CONTINUE, "--frames", 60000, P8_PLAY="1", **({"P8_KILL": "1"} if kill else {}))
        print("\n".join(re.findall(r"^P8 .*|^P6 (?:FORCED|MISS).*|^P6 (?:scene|PLACE).*|ps1_to_host.*", log, re.M)[:90]))
        won = "P8 the last machine down" in log and re.search(r"^P8 ROW .* at 6\.4 ", log, re.M) is not None
        print(f"P8 RESULT {name}: exit {code}, the raid is {'WON' if won else 'NOT WON'} in 60000 passes, last phase came back: {'file 60' in log}", flush=True)


def bare():
    """The areas whose file has no table: a card there, armed and in several chapters, saved by START's menu, continued with random buttons."""
    from concurrent.futures import ThreadPoolExecutor
    import crosshair_foes as foes
    jobs = []
    with ThreadPoolExecutor(6) as pool:
        for stage, wanted in ((3, (3, 4, 5, 8)), (19, (10, 13))):
            picks = {}
            for k, c in enumerate(foes.spawn_candidates(stage)):
                picks.setdefault(c["area"], k)
            for area in wanted:
                if area not in picks:
                    print("NO PLACE", stage, area)
                    continue
                made = foes.make_card(f"{stage}/{picks[area]}")
                for chapter in (0, 1, 3, 6):
                    for gear in (None, "lake"):
                        name = f"b{stage}.{area}-c{chapter}-{gear or 'plain'}"
                        card_ = CARDS / f"start-{name}.mcd"
                        done = subprocess.run([sys.executable, "tools/pc/story_card.py", CARDS / made, card_, "--chapter", str(chapter), *(["--set-flag", "0x2c", "--set-flag", "0x52b"] if chapter > 1 else []),
                                               *(["--equipment", gear] if gear else [])], cwd=ROOT, capture_output=True, text=True)
                        assert done.returncode == 0, done.stderr[-500:]
                        jobs.append(pool.submit(saved, name, card_, None, 6500, more=CONTINUE, seed=str(area + 1)))
        for j in jobs:
            print(j.result(), flush=True)


if __name__ == "__main__":
    WORK.mkdir(parents=True, exist_ok=True)
    CARDS.mkdir(parents=True, exist_ok=True)
    if sys.argv[1] == "build":
        build()
    else:
        {"lost": lost, "raid": raid, "whole": whole, "bare": bare, "doors": doors, "scan": scan, "card": card, "crash": crash, "player": player}[sys.argv[1]]()
