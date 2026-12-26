"""Real-game scheme comparisons for MJS game-data jobs, outside pytest.

Build the tip as build/scheme-tip and BASE as build/pc/pc_game in one job.
Only the input scripts and summary measurements belong outside build/.
"""
from itertools import groupby
from pathlib import Path
import subprocess
import sys
import tempfile

import yaml

DISC = "disks/us/MEGAMAN_LEGENDS.chd"
ROAD = "card-road-stage10"
PREFIX = "".join(line for line in Path("config/pc_play_area2.press").read_text().splitlines(True)
                 if line.startswith("pass:") and int(line.split(":")[1].split()[0]) < 740)


def chain_cards(work, *names):
    """The cards of these milestones, each made by the release checker from its press files and its parents'."""
    # Only the ancestors of the ordinary, earned cards. The release
    # checker applies the default stage charge and verifies every parent.
    routes = yaml.safe_load(Path("config/release_milestones.yaml").read_text())["milestones"]
    rows = {row["id"]: row for row in routes}
    chain = []
    for name in names:
        while name != "new_game" and rows[name] not in chain:
            chain.append(rows[name])
            name = rows[name].get("start", "new_game")
    chain = [row for row in routes if row in chain]
    config = work / "chain.yaml"
    config.write_text(yaml.safe_dump(dict(version=1, milestones=chain)))
    cards = Path("build/pc/cards")
    old = set(cards.glob("release-*.mcd"))
    subprocess.run([sys.executable, "tools/pc/release_check.py", "--no-build", "--jobs", "4",
                    "--chd", DISC, "--config", config], check=True)
    new = set(cards.glob("release-*.mcd")) - old
    return [next(card for card in new if card.name.endswith(f"-{name}.mcd")) for name in names]


def road_card(work):
    return chain_cards(work, ROAD, "card-cityhall-unforged-heal")


def compare(work, name, script, end, card=None, dump=None, shoot=False):
    press = work / (name + ".press")
    press.write_text(script)
    logs = []
    for mode in ("base", "off", "on"):
        log = work / f"{name}-{mode}.jev"
        logs.append(log)
        cmd = ["build/pc/pc_game" if mode == "base" else "build/scheme-tip",
               "--chd", DISC, "--no-audio", "--no-card2", "--frames", str(end),
               "--press-file", press, "--jev-log", log, "--jev-step", "1", "--jev-foe"]
        cmd += ["--card1", card, "--card1-scratch"] if card else ["--no-card1"]
        if dump:
            cmd += ["--jev-ramdump", f"{dump[0]}-{dump[1]}"]
        if mode == "on":
            cmd += ["--option", "controls.scheme=2.0"]
        if shoot:
            cmd += ["--run-shoot"]
        subprocess.run(cmd, check=True, stdout=subprocess.DEVNULL)
        rows = [dict(field.split("=", 1) for field in line.split() if "=" in field)
                for line in log.read_text().splitlines() if line.startswith("S ")]
        assert len(rows) >= end - 1
        print(name, mode, "states", len(rows), "paths",
              [k for k, _ in groupby((r["gmode"], r["stage"], r["area"]) for r in rows)][:30],
              "active", {k: sum(int(r[k]) != 0 for r in rows) for k in ("msg", "ask", "lock", "fire", "jump")},
              "armed", sorted({r["mode"] for r in rows if r["gmode"] == "3"}),
              "boss", sorted({r["foe"] for r in rows if r["stage"] == "10" and int(r["foe"]) > 0})[:20],
              "energy", [k for k, _ in groupby(r["sp_energy"] for r in rows if r["stage"] == "10")],
              flush=True)
        if dump:
            actions = []
            for tick in range(dump[0], dump[1] + 1):
                ram = Path(f"{log}.{tick}.ram")
                actor = ram.read_bytes()[0xb51b0:0xb57a4]
                ram.unlink()
                actions.append((actor[9], actor[0x170], actor[0x171], actor[0x174] & 0xe0))
            print(name, mode, "action, special, normal, attack flags",
                  [(k, len(list(g))) for k, g in groupby(actions)], flush=True)
            if name == "snap":
                assert any(action == 5 for action, *_ in actions), "quick turn not reached"
            if name == "unarmed":
                assert any(action and not special and not normal for action, special, normal, _ in actions)
    for a, b in zip(logs, logs[1:]):
        subprocess.run([sys.executable, "tools/statecmp.py", "lines", a, b], check=True)
    assert [s for s in logs[0].read_bytes().splitlines() if s.startswith(b"S ")] == [
        s for s in logs[1].read_bytes().splitlines() if s.startswith(b"S ")]


def run(work):
    if sys.argv[1:] == ["woods"]:
        card, city = road_card(work)
        script = Path("config/release_inputs/charged/cdphase3-route-woods_boss_mines.press").read_text()
        compare(work, "woods", script, 7606, card)
        # Fire before the first digital turn, which the mouse scheme replaces.
        compare(work, "mines", script.split("pass:7336 ")[0] + "pass:7336 TRIANGLE,90\n",
                7440, card, dump=(7336, 7365))
        load = "".join(line for line in Path("config/pc_play_road_stage10_shop.press").read_text().splitlines(True)
                       if line.startswith("cd:"))
        compare(work, "unarmed", load + "pass:5200 DOWN,15\npass:5215 TRIANGLE,24\n",
                5260, city, dump=(5200, 5240))
        return
    compare(work, "jump", PREFIX + "pass:740 CROSS,15\n", 790, dump=(740, 775))
    compare(work, "walk", PREFIX + "pass:740 UP+CIRCLE,18\n", 790, dump=(740, 775))
    compare(work, "lock", PREFIX + "pass:740 R2+L2,36\n", 790, dump=(740, 775))
    compare(work, "kick", PREFIX + "pass:740 TRIANGLE,30\n", 790, dump=(740, 775))
    compare(work, "run", PREFIX + "pass:740 UP+SQUARE,36\npass:780 UP+CIRCLE,20\npass:806 CROSS,12\n",
            880, dump=(740, 775), shoot=True)
    compare(work, "start", PREFIX + "pass:740 START,6\npass:860 START,6\n", 960)
    compare(work, "barrier", Path("config/pc_play_area2_barrier.press").read_text(), 6802)
    compare(work, "snap", PREFIX + "pass:740 DOWN,2\npass:742 DOWN+CIRCLE,12\n", 790, dump=(740, 775))


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(dir="build") as folder:
        run(Path(folder))
