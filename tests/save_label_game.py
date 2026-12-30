"""The place name of a save made in the opening ruin, in the real game: New Game, the first ruin, START, Save, Quit game, a new start, Continue.

Run in a disposable MJS --game-data checkout after `make` and `make pc`, outside pytest: .venv/bin/python tests/save_label_game.py FOLDER
FOLDER gets the pictures and the cards: game data, never committed. The player is tests/pc_options_live.c, the program is started as a player
starts it. `control` is the same program without the feature's one install call: the original's labels."""
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import random
import re
import shutil
import sys

import player_start_game as places
import test_options_live as live

sys.path.insert(0, str(places.ROOT / "tools/pc"))
import redux_frame

# The rows as the font numbers them: Apple Market, No data!, Ocean Tower.
MARKET, EMPTY, TOWER = "15 40 40 3b 34 4f 21 30 42 3a 34 44 4f", "22 3f 4f 33 30 44 30 0d 4f 4f 4f 4f 4f", "23 32 34 30 3d 4f 28 3f 47 34 42 4f 4f"
WATCH = r"""
/* The labels in the six buffers the lists draw from, everything of the game a wrong hook could change, and whether START could open. */
#include "kernel.h"
void Title_run_task(void);
extern u32 Save_slot_label_buffers[];
extern u8 Save_slot_records[], Sce_flag[], Card_screen_work[];
extern s16 Fade_timer[];
extern s32 D_80098A58[];
static unsigned long long digest(unsigned long long hash, const u8 *p, size_t n) {
    while (n--) hash = (hash ^ *p++) * 1099511628211ull;
    return hash;
}
static void watch_labels(void) {
    static unsigned passes[32], open[32];
    static char last[256];
    char now[256] = "";
    const PL_WORK *pl = (const PL_WORK *)Player_work;
    unsigned pass = pc_hooks_frames_completed() + 1;
    if (Card_screen_work[0])
        for (int i = 0; i < 6; i++)
            for (int j = 0; j < 13; j++)
                sprintf(now + strlen(now), "%02x%c", PS1_P(u8, Save_slot_label_buffers[i])[j], j < 12 ? ' ' : '|');
    if (strcmp(now, last)) printf("labels %u %s\n", pass, strcpy(last, now));
    if (getenv("LIVE_SAME"))
        printf("same %u %016llx\n", pass, digest(digest(digest(digest(digest(14695981039346656037ull, Game_work, 0x210), Player_work, sizeof(PL_WORK)),
               Save_slot_records, 5 * 0x180), Sce_flag, 0x100), Card_screen_work, 0x14));
    /* Game_play_state's own test, case 2 (src/main/game_states.c) */
    if (!pc_kernel_has_entry(Title_run_task) && Game_work[0] == 3) {
        int stage = Game_stage & 31;
        passes[stage]++;
        open[stage] += Game_work[1] == 2 && !D_800C4C48[0] && !Fade_timer[0] && !(D_80098A58[0] & 0x0F000000) && pl->life >= 0 && !(s8)pl->fBD && pl->kind == 1;
        if (passes[stage] % 64 == 1 || open[stage] == 1) printf("gate %d %u %u\n", stage, passes[stage], open[stage]);
    }
}
"""
# The Quit question's answer: let go of the OK that opened it (the script stands still from there), right to Yes, then OK.
YES = """if (++question_pictures == 10) { say("mark", "question"); release(); key(SDL_SCANCODE_D, true); }
        else if (question_pictures == 14) key(SDL_SCANCODE_D, false);
        else if (question_pictures == 18) key(SDL_SCANCODE_SPACE, true);
        else if (question_pictures == 20000) exit(7);
    } else if (0) {"""
NO_INSTALL = "\nvoid __wrap_pc_save_label_install(void) {}\n"

START = "menu~Return .60 "
SAVE = START + "{D} {D} {D} {D} {D} {OK} ?main6 .400 "
RUIN = places.FIRST + places.SKIP + places.READ + "?play .30 " + SAVE + (
    "{OK} .400 =list !list {D} .60 {OK} .400 =newask !newask {OK} .600 =done !done {OK} .600 {D} .60 {D} .60 {OK} ?play .60 =play "
    + START + "{D} {D} {D} {D} {D} {D} {OK} .100 =still")
LOAD = "title~Return .30 {D} .10 {OK} .300 {OK} .400 =load !load {D} .60 {OK} .400 =loadask !loadask "
RESUME = LOAD + "{OK} ?main3 ?play .60 =cont !cont "
AGAIN = (SAVE + "{OK} .400 =save !save {D} .60 {OK} .400 =over !over {R} .60 {OK} .400 =no !no {D} .60 {D} .60 {OK} .400 =free !free {R} .60 {OK} .400 "
         "{TRI} .400 {TRI} .400 ?play .30 =out +{U} .40 =walked - ")


def script(text, mode="on"):
    return text.format(**places.KEYS[mode])


def build(folder, control):
    source = (places.ROOT / "tests/pc_options_live.c").read_text()

    def put(old, new):
        nonlocal source
        if source.count(old) != 1:
            raise RuntimeError(f"tests/pc_options_live.c: {source.count(old)} times {old!r}")
        source = source.replace(old, new)

    put("static void say(const char *kind, const char *name) {", WATCH + "static void say(const char *kind, const char *name) {")
    put("    __real_pc_hook_frame();\n", "    __real_pc_hook_frame();\n    watch_labels();\n")
    put("    } else if (++question_pictures == 10 && answer_question) {", '    } else if (getenv("LIVE_YES")) {\n        ' + YES
        + "\n    } else if (++question_pictures == 10 && answer_question) {")
    folder.mkdir()
    return live.build_game(folder, source + (NO_INSTALL if control else ""), [*live.WRAPS, *(["pc_save_label_install"] if control else [])])


def labels(run, mark):
    """The six buffers as the last pass up to the mark had them."""
    at = int(run.marks[mark]["pass"])
    rows = [(int(p), text) for p, text in re.findall(r"^labels (\d+) (.*)$", run.text, re.M) if int(p) <= at]
    if not rows or not rows[-1][1]:
        raise AssertionError(f"no labels at {mark}")
    return rows[-1][1].strip("|").split("|")


def need(ok, what, *more):
    if not ok:
        raise AssertionError(f"{what}: {more}")
    print("ok:", what, flush=True)


def lists(run, tower, marks):
    """What each mark must show, from what the scripts did: slot 1 Apple Market, slot 2 the ruin, 3 to 5 empty; +5 the slot asked about."""
    for mark, slots, asked in marks:
        got = labels(run, mark)
        want = [MARKET, {"ruin": tower, "empty": EMPTY}[slots], EMPTY, EMPTY, EMPTY]
        need(got[:5] == want, f"{mark}: the list, slot 2 {slots}", got)
        if asked is not None:
            need(got[5] == {"ruin": tower, "empty": EMPTY}[asked], f"{mark}: the question names a slot that is {asked}", got[5])


def files(card):
    """What the game itself keeps on a card: the directory and each file; the last 0x100 bytes of a block are 2.0's timer."""
    data = card.read_bytes()
    return data[:0x2000], [data[at:at + 0x1F00] for at in range(0x2000, len(data), 0x2000)]


def changed(one, two):
    """The box of what differs in two pictures, in the game's pixels of 320 by 240."""
    (w, h, p), (w2, h2, q) = (redux_frame.read_png(path.read_bytes()) for path in (one, two))
    if (w, h) != (w2, h2):
        raise AssertionError("pictures of two sizes")
    points = [(i // 3 % w, i // 3 // w) for i in range(0, len(p), 3) if p[i:i + 3] != q[i:i + 3]]
    if not points:
        return None
    xs, ys = zip(*points)
    return tuple(round(v * s) for v, s in ((min(xs), 320 / w), (min(ys), 240 / h), (max(xs), 320 / w), (max(ys), 240 / h)))


def same_state(what, one, two):
    states = [re.findall(r"^same (\d+) (\w+)$", text, re.M) for text in (one, two)]
    first = next((a for a, b in zip(*states) if a != b), None)
    need(len(states[0]) == len(states[1]) > 1000 and first is None, f"{what}: the same state in all {len(states[0])} passes", first, *map(len, states))


def same_card(what, one, two, whole=False):
    need(one.read_bytes() == two.read_bytes() if whole else files(one) == files(two), f"{what}: the same files on the card")


def picture(mark, one, two, named):
    """named: the slots shown hold the ruin's, so the name must be there; a picture of an empty slot must be the original's."""
    box = changed(one, two)
    need((box is not None) == named, f"{mark}: the picture {'has the name' if named else 'is the original'}", box)


def closed(text):
    gate = {int(s): (int(n), int(o)) for s, n, o in re.findall(r"^gate (\d+) (\d+) (\d+)$", text, re.M)}
    print("gate: stage -> passes in play, passes START could open:", gate)
    passes, opened = zip(*(gate.get(stage, (0, 0)) for stage in (0, 1, 7)))
    need(opened[0] > 0 and passes[1] > 60 and passes[2] > 600, "the watch saw the title's stage, the demo and the ruin", gate)
    need(opened[1] == opened[2] == 0, "START cannot open in stages 1 and 7", gate)


def refuses(fault, refusal, check, *args):
    try:
        check(*args)
    except AssertionError as refused:
        if refusal not in str(refused):
            raise AssertionError(f"{fault}: refused by another check: {refused}") from None
        print("fault:", fault, "->", str(refused)[:70], flush=True)
    else:
        raise AssertionError(f"{fault}: not refused")


def main(folder):
    folder = Path(folder).resolve()
    folder.mkdir(parents=True)
    # what does not wait for another part runs beside it: both programs and the seed card; then the demo and the save; then every replay
    pool = ThreadPoolExecutor(int(os.environ.get("MJS_CPUS", 4)))
    seeded = pool.submit(places.dev, "--press", "cd:9+400", "START", "--press", "cd:9+700", "CROSS", "--frames", 8100, "--save-at", "pass:8000", 0,
               "--save-card", "label-seed.mcd", "--save-stage", 4)
    tip, control = pool.map(build, (folder / "tip", folder / "control"), (False, True))
    seeded.result()
    seed = places.CARDS / "label-seed.mcd"

    def play(name, program, text, card, mode="on", more=None, *options):
        home = folder / f"run-{name}"     # beside the two programs' own folders
        home.mkdir()
        shutil.copy(card, home / "card.mcd")
        kept = card.with_name("card-2.0.mcd")
        if kept.is_file():
            shutil.copy(kept, home / "card-2.0.mcd")
        run = live.play(program, home, script(text, mode), "--card1", str(home / "card.mcd"), *options, shots=folder / f"shots-{name}", new=mode == "on",
                        timeout=1500, more=more)
        (folder / f"{name}.txt").write_text(run.text + run.errors)
        return run, home / "card.mcd"

    watched = pool.submit(play, "demo", tip, ".300 .600 .2000 .1000 .600 .1000 .1000 .2000 title~Return .30 =menu Return ?game " + places.FIRST.split("?game ")[1] + places.SKIP
                   + "text~{U} .60 =ruin", seed)

    # New Game, the first ruin, START, Save, Quit game: Yes
    made, card = play("make", tip, RUIN, seed, more={"LIVE_YES": "1"})
    need(made.code == 0 and "question" in made.marks and "still" not in made.marks, "saved, then Quit game closed the game", made.code, sorted(made.marks), made.errors[-500:])
    lists(made, TOWER, [("list", "empty", None), ("newask", "empty", "empty"), ("done", "empty", "ruin")])
    ruin = files(card.with_name("card-2.0.mcd"))[1][1]
    need(ruin[:2] == b"SC" and ruin[0x100] == 0 and ruin[0x194] == 0, "the file of slot 2 is a save of stage 0, its label byte still 0")

    # a new start, Continue, the save list: the same card in each run; without the feature, and with 1.0's settings (no Save in START there)
    loads = [("load", "ruin", None), ("loadask", "ruin", "ruin")]
    saves = [("save", "ruin", None), ("over", "ruin", "ruin"), ("no", "ruin", None), ("free", "ruin", "empty")]
    steady = ("--option", "game.play_timer=off", "--option", "game.fast_loading=off")
    same = {"LIVE_SAME": "1"}
    jobs = {"tip": (tip, RESUME + AGAIN, "on", same, *steady), "control": (control, RESUME + AGAIN, "on", same, *steady), "player": (tip, RESUME + AGAIN, "on", None),
            "old": (tip, RESUME, "off", None)}
    for seed in range(4):
        rng = random.Random(2900 + seed)
        dice = "".join(f"{rng.choice(['{U}', '{D}', '{L}', '{R}', '{OK}', '{OK}', '{OK}', '{TRI}'])} .{rng.randrange(20, 160)} " for _ in range(40))
        for who, program in (("tip", tip), ("control", control)):
            jobs[f"dice{seed}-{who}"] = (program, RESUME + SAVE + dice, "on", same, *steady)
    runs = {name: pool.submit(play, name, program, text, card, mode, more, *options) for name, (program, text, mode, more, *options) in jobs.items()}
    runs = {name: job.result() for name, job in runs.items()}
    for name, (run, copy) in runs.items():
        need(run.code == 0 and "end" in run.marks, f"{name}: played to its end", run.code, sorted(run.marks), run.errors[-500:])
        cont = run.marks["cont"]
        need((cont["stage"], cont["main"]) == ("0", "3"), f"{name}: Continue plays in the first ruin", cont)
        if not name.startswith("dice"):
            same_card(f"{name}, before and after", copy.with_name("card-2.0.mcd"), card.with_name("card-2.0.mcd"), True)
    for name in ("tip", "player"):
        lists(runs[name][0], TOWER, loads + saves)
        out, walked = runs[name][0].marks["out"], runs[name][0].marks["walked"]
        need((out["x"], out["z"]) != (walked["x"], walked["z"]), f"{name}: he walks on after Continue and the lists")
    lists(runs["old"][0], TOWER, loads)
    lists(runs["control"][0], EMPTY, loads + saves)
    refuses("the program without the feature", "load: the list", lists, runs["control"][0], TOWER, loads)
    refuses("the empty text expected for the ruin", "load: the list", lists, runs["tip"][0], EMPTY, loads)
    refuses("a name expected for the empty slot", "free: the question", lists, runs["tip"][0], TOWER, [("free", "ruin", "ruin")])

    pairs = [("tip", "control"), *((f"dice{n}-tip", f"dice{n}-control") for n in range(4))]
    kept = {name: copy.with_name("card-2.0.mcd") for name, (run, copy) in runs.items()}
    for one, two in pairs:
        same_state(f"{one} and {two}", runs[one][0].text, runs[two][0].text)
        same_card(f"{one} and {two}", kept[one], kept[two])
    wrote = [one for one, _ in pairs[1:] if files(kept[one]) != files(card.with_name("card-2.0.mcd"))]
    need(wrote, "random presses saved in the ruin too, with the same file as without the feature", wrote)
    text = runs["tip"][0].text
    at = text.rindex("\nsame ")
    refuses("one digit of the last pass's state", "the same state", same_state, "fault", text, text[:at] + re.sub(r"\w(?=\n)", "x", text[at:], count=1))
    refuses("no pass at all", "the same state", same_state, "fault", "", "")
    spoiled = folder / "spoiled.mcd"
    for whole, at in ((False, 0x2000), (False, 0x5EFF), (True, 0x5FFF)):
        data = bytearray(kept["tip"].read_bytes())
        data[at] ^= 1
        spoiled.write_bytes(data)
        refuses(f"one bit of the card at {at:#x}", "the same files", same_card, "fault", kept["tip"], spoiled, whole)

    shots = {name: folder / f"shots-{name}" for name in ("tip", "control")}
    for mark in ("load", "loadask", "save", "over", "no", "free"):
        picture(mark, shots["tip"] / f"{mark}.png", shots["control"] / f"{mark}.png", mark != "free")
    refuses("the original's list", "has the name", picture, "load", shots["control"] / "load.png", shots["control"] / "load.png", True)
    refuses("a name in the empty slot's question", "is the original", picture, "free", shots["tip"] / "over.png", shots["control"] / "free.png", False)

    # where START could open at all: every pass of the title, the attract demo and a new game's start
    demo, _ = watched.result()
    need(demo.code == 0 and "ruin" in demo.marks, "demo: played to its end", demo.code, demo.errors[-500:])
    closed(demo.text)
    refuses("START open once in the demo", "cannot open", closed, demo.text + "\ngate 7 9999 1\n")
    refuses("a watch that never saw the demo", "the watch saw", closed, re.sub(r"(?m)^gate 7 .*$", "", demo.text))
    print("save_label_game: PASS")


if __name__ == "__main__":
    main(*sys.argv[1:])
