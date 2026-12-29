#!/usr/bin/env python3
"""Reads traces of `pc_game --drop-trace FILE` (docs/pc-port/extern-object-bounds-and-decl-vs-decl-alias-hazards-m7-pcbounds1-r1-m7-pcbounds1fix-r1.md, "Drops last longer") and prints each drop's life.

A drop is a kind 0x87 record of the 64-record effect pool. Its states (the record's byte +8): 0 start, 1 move, 2 wait (lying),
3 blink, 4 free, 5 to 7 taken by the player. The trace samples game memory at the top of each pass. A pass in which the record
did not change while the drop lay or blinked (START open: time stands still) is counted as `still`, not as a pass of the wait or
blink; the passes before it came to rest are its fall, whatever its bytes did. A line `switch PASS on|off` (pc_game --drop-switch) says
that the option changed at the top of that pass. Each line
also carries the game's mode bytes and the scene byte (Scene_work), so a survey says whether drops count down while a scene runs.

One line per drop: `drop slot S from P rest R kind K size Z wait W blink B still T end E`, where E is
  timeout  it lay, blinked and was freed by the game (state 4 seen)
  taken    the player picked it up
  gave     it went straight from lying or blinking in a pass in which the pool's give-way count rose
  cut      it went straight from another state with no give-way (an area change empties the pool)
  open     it was still there in the trace's last pass
then one summary line per (kind, size, end), and the trace's closing figures.

--expect-wait N and --expect-blink A-B[:twice] fail (exit 1) when a `timeout` drop has another count, or when there is no
`timeout` drop at all to judge. The blink must also be the countdown the game's rand() gave it (read at the blink's first
sample, 30 to 37), or with `:twice` two times that. A trace without its closing line, with a line that does not parse, or whose passes do not
rise by one where drops lie on both sides, is refused (exit 1): nothing is reported clean from a broken trace.
"""
import argparse
import re
import sys
from collections import defaultdict

LINE = re.compile(r"pass (\d+) vb (\d+) use (\d+) full (\d+) gave (\d+) mode (\d+)\.(\d+) scene (\d+) drops (\d+):((?: \d+:\d+:\d+:\d+:\d+:\d+)+)$")
SWITCH = re.compile(r"switch (\d+) (on|off)$")     # pc_game --drop-switch, PC_DROP_SWITCH_SCENE: the option changed at the top of that pass
END = re.compile(r"end passes (\d+) high (\d+) at (\d+) full (\d+) gave (\d+)$")
SLOTS = 64


class Broken(Exception):
    pass


def read(path):
    """The trace's drops (dicts) and its closing figures."""
    live, done, closing, last_pass, last_gave, n, switches = {}, [], None, None, 0, 0, []
    with open(path) as lines:
        for n, text in enumerate(lines, 1):
            text = text.rstrip("\n")
            if closing is not None:
                raise Broken(f"{path}:{n}: a line after the closing line")
            end = END.match(text)
            if end:
                closing = dict(zip(("passes", "high", "at", "full", "gave"), map(int, end.groups())))
                continue
            switch = SWITCH.match(text)
            if switch:
                if last_pass is not None and int(switch.group(1)) <= last_pass:
                    raise Broken(f"{path}:{n}: a switch at pass {switch.group(1)} after the line of pass {last_pass}")
                switches.append((int(switch.group(1)), switch.group(2) == "on"))
                continue
            m = LINE.match(text)
            if not m:
                raise Broken(f"{path}:{n}: unparsed: {text[:80]!r}")
            number, vb, use, _full, gave, _mode, _step, scene, count = (int(m.group(k)) for k in range(1, 10))
            items = [tuple(map(int, item.split(":"))) for item in m.group(10).split()]
            if count != len(items) or len({item[0] for item in items}) != count or any(item[0] >= SLOTS for item in items):
                raise Broken(f"{path}:{n}: {count} drops announced, {len(items)} items or a slot twice or out of range")
            if use < count or use > SLOTS:
                raise Broken(f"{path}:{n}: pool use {use} with {count} drops")
            if last_pass is not None and number <= last_pass:
                raise Broken(f"{path}:{n}: pass {number} after pass {last_pass}")
            gap = last_pass is not None and number != last_pass + 1     # passes without a line: no drop lay in the pool
            seen = {}
            for slot, kind, size, state, timer, shown in items:
                seen[slot] = (kind, size, state, timer, shown)
            for slot in list(live):
                drop = live[slot]
                now = seen.get(slot)
                # the same drop goes on: no gap, same kind and size, and its state did not go back to 0 or 1 from a later one
                if now is not None and not gap and now[:2] == (drop["kind"], drop["size"]) and not (now[2] < 2 <= drop["state"]):
                    continue
                if drop["state"] == 4:
                    drop["end"] = "timeout"
                elif drop["state"] >= 5:
                    drop["end"] = "taken"
                elif drop["state"] in (2, 3) and gave > last_gave and not gap:
                    drop["end"] = "gave"
                else:
                    drop["end"] = "cut"
                # after passes without a line (no drop lay in the pool) the drop went in the first of them, not in this pass
                drop["gone"] = last_pass + 1 if gap else number
                done.append(live.pop(slot))
            for slot, (kind, size, state, timer, shown) in seen.items():
                drop = live.get(slot)
                if drop is None:
                    drop = live[slot] = {"slot": slot, "from": number, "rest": None, "kind": kind, "size": size, "wait": 0, "blink": 0,
                                         "still": 0, "fall": 0, "wait150": None, "state": None, "sample": None, "first_blink": None, "end": "open",
                                         "rest_vb": None, "vblanks": None, "scene_run": 0, "scene_still": 0}
                sample = (state, timer, shown)
                if state < 2:
                    drop["fall"] += 1      # falling and bouncing: no countdown runs yet
                elif sample == drop["sample"]:
                    drop["still"] += 1
                    drop["scene_still"] += scene != 0
                else:
                    drop["scene_run"] += scene != 0 and state in (2, 3)
                    if state == 2:
                        drop["wait"] += 1
                        if drop["wait"] == 150:
                            drop["wait150"] = number     # the pass that ends the original's wait: the option is asked in it
                        if drop["rest"] is None:
                            drop["rest"], drop["rest_vb"] = number, vb
                    elif state == 3:
                        drop["blink"] += 1
                        if drop["first_blink"] is None:
                            drop["first_blink"] = timer
                if state == 4 and drop["vblanks"] is None and drop["rest_vb"] is not None:
                    # from the pass it came to rest to the pass that frees it: exactly its wait + blink passes (the freeing pass
                    # is often the trace's last line with a drop, so the time is taken here and not from a line after it)
                    drop["vblanks"] = vb - drop["rest_vb"]
                drop["state"], drop["sample"] = state, sample
            last_pass, last_gave = number, gave
    if closing is None:
        raise Broken(f"{path}: no closing line: the trace is not whole ({n} lines)")
    # a drop of the last line stays `open`; the others ended in a pass that has no line
    for slot in list(live):
        drop = live.pop(slot)
        if last_pass is not None and last_pass < closing["passes"]:
            drop["end"] = "timeout" if drop["state"] == 4 else "taken" if drop["state"] >= 5 else "cut"
            drop["gone"] = last_pass + 1
        done.append(drop)
    closing["switches"] = switches
    done.sort(key=lambda d: (d["from"], d["slot"]))
    return done, closing


def span(values):
    return f"{min(values)}" if min(values) == max(values) else f"{min(values)}-{max(values)}"


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("traces", nargs="+")
    ap.add_argument("--expect-wait", type=int, help="every timeout drop lay this many passes")
    ap.add_argument("--expect-blink", help="A-B or A-B:twice: every timeout drop blinked that many passes: its own countdown, or twice that")
    ap.add_argument("--quiet", action="store_true", help="no line per drop")
    args = ap.parse_args(argv)
    blink = None
    if args.expect_blink:
        m = re.fullmatch(r"(\d+)-(\d+)(:twice)?", args.expect_blink)
        if not m:
            ap.error("--expect-blink A-B[:twice]")
        blink = (int(m.group(1)), int(m.group(2)), bool(m.group(3)))
    status = 0
    for path in args.traces:
        try:
            drops, closing = read(path)
        except (Broken, OSError) as err:
            print(f"drop_trace: FAIL: {err}")
            status = 1
            continue
        groups = defaultdict(list)
        for d in drops:
            if not args.quiet:
                print(f"drop slot {d['slot']} from {d['from']} rest {d['rest'] if d['rest'] is not None else '-'} kind {d['kind']} size {d['size']} "
                      f"wait {d['wait']} blink {d['blink']} still {d['still']} end {d['end']}" + (f" vblanks {d['vblanks']}" if d["vblanks"] is not None else ""))
            groups[(d["kind"], d["size"], d["end"])].append(d)
        for (kind, size, end), group in sorted(groups.items()):
            print(f"{path}: kind {kind} size {size} end {end}: {len(group)} drops, wait {span([d['wait'] for d in group])}, "
                  f"blink {span([d['blink'] for d in group])}, still {span([d['still'] for d in group])}")
        print(f"{path}: {len(drops)} drops; pool high {closing['high']} of {SLOTS} at pass {closing['at']}, full {closing['full']}, "
              f"gave {closing['gave']}, {closing['passes']} passes")
        for number, on in closing["switches"]:
            print(f"{path}: the option was switched {'on' if on else 'off'} at pass {number}")
        if any(d["scene_run"] or d["scene_still"] for d in drops):     # the scene byte (Scene_work) was not 0 while drops lay
            print(f"{path}: with a scene running: {sum(d['scene_run'] for d in drops)} passes of {sum(1 for d in drops if d['scene_run'])} drops counted down, "
                  f"{sum(d['scene_still'] for d in drops)} passes of {sum(1 for d in drops if d['scene_still'])} drops stood still")
        judged = [d for d in drops if d["end"] == "timeout"]
        timed = [d for d in judged if d["vblanks"] is not None and d["still"] == 0]
        if timed:     # the time a player sees: vblanks from the pass a drop came to rest to the pass that frees it
            rates = sorted(d["vblanks"] / (d["wait"] + d["blink"]) for d in timed)
            print(f"{path}: {len(timed)} drops ran out their time unheld: {span([d['vblanks'] for d in timed])} vblanks, "
                  f"{rates[0]:.3f} to {rates[-1]:.3f} vblanks a pass (median {rates[len(rates) // 2]:.3f})")
        if args.expect_wait is not None or blink is not None:
            bad = [d for d in judged if (args.expect_wait is not None and d["wait"] != args.expect_wait) or
                   (blink is not None and (not blink[0] <= d["blink"] <= blink[1] or d["blink"] != d["first_blink"] * (2 if blink[2] else 1)))]
            for d in bad:
                print(f"drop_trace: FAIL: {path}: the drop of slot {d['slot']} from pass {d['from']} lay {d['wait']} and blinked {d['blink']} "
                      f"(countdown {d['first_blink']} at the blink's start)")
            if not judged:
                print(f"drop_trace: FAIL: {path}: no drop ran out its time: nothing to judge")
            if bad or not judged:
                status = 1
            else:
                print(f"drop_trace: OK: {path}: {len(judged)} drops ran out their time as expected")
    return status


if __name__ == "__main__":
    sys.exit(main())
