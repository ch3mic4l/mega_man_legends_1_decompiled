"""U2-4 twins in a disposable GPU job. No images or game state leave the job."""
import ast
import json
import sys
from unittest.mock import patch
from collections import Counter
import os
import re
import shutil
import subprocess
import tempfile
from pathlib import Path

import velocity_play as v
from velocity_play import require, reject


def rows(text, prefix, fields, passes):
    found = [x.split()[1:] for x in text.splitlines() if x.startswith(prefix + " ")]
    require(len(found) == passes > 0, f"{prefix} count {len(found)} expected {passes}")
    for i, row in enumerate(found, 1):
        require(len(row) == fields and row[0] == str(i), f"{prefix} invalid pass {i}")
    return found


def off(ref, one):
    for i, (a, b) in enumerate(zip(ref, one, strict=True), 1):
        for name, x, y in zip(("pass","x","y","width","height","movie","blank","allocation","draws","colour"), a,b, strict=True):
            require(x == y, f"off {name} differs at pass {i}")


def cuts(trace):
    """Re-label from OT inputs. Use shortest signed distances and explicit edges."""
    counts = Counter()
    old = None
    for index, row in enumerate(trace):
        p, mask, reset, *cur, generation = map(int, row)
        stage, area, scene, screen, page, movie, load, fade, placed, x,y,z,yaw,pitch = cur
        reasons = {"first": old is None}
        if old is not None:
            distance = sum(((a-b+32768)%65536-32768)**2 for a,b in zip(cur[9:12],old[9:12]))
            turn = max(abs((a-b+2048)%4096-2048) for a,b in zip(cur[12:],old[12:]))
            reasons.update(map=cur[:2]!=old[:2], scene=scene!=old[2], page=cur[3:5]!=old[3:5],
                           movie=movie!=old[5], load=load!=old[6], fade=fade>old[7],
                           camera=bool(placed or distance>1393**2 or turn>1488))
            if screen==old[3]==3 and distance==0 and not turn:
                counts["still"] += 1
            if screen==old[3]==3 and 0<turn<=1488:
                counts["turn"] += 1
        bits = dict(first=1, map=8, scene=16, page=32, movie=64, load=128, fade=256, camera=512)
        expected = sum(bits[k] for k, wanted in reasons.items() if wanted)
        require(generation > 0 and (old is None or generation >= previous), f"invalid generation at {p}")
        recreated = old is not None and generation != previous
        if recreated or mask != expected or bool(reset) != bool(expected):
            print("view edge",p,"mask",mask,"scene rules",expected,"generation",generation,
                  "neighbours",trace[max(0,index-1):index+2])
        if recreated:
            expected = bits["first"]
            counts["recreated"] += 1
        previous = generation
        require(reset in (0,1) and bool(mask)==bool(reset), f"dispatch flag at pass {p}")
        require(not mask or not expected or mask==expected, f"reason at {p}: {mask} vs {expected}")
        counts.update(k for k,wanted in reasons.items() if wanted)
        counts["cuts"] += reset
        counts["missed"] += expected and not reset
        counts["false"] += not expected and reset
        old = cur
    require(trace and not counts["missed"] and not counts["false"], f"cut errors {dict(counts)}")
    return counts


REBUILD = re.compile(r"image-rebuild move=([01]) presenter=([01]) from=(\d+) scale=(\d+)")


def rebuilds(stats, text):
    """The image sets made during the run, told twice: by the number each view carries (gpu_vk_generation at its pass) and by the
    renderer's own `image-rebuild` lines, in the order the program printed both. Every view stands on the image set of the last
    line before it (its `from` + 1), the lines count on one by one, the views step (`recreated`) as often as lines stand between
    views, and this schedule has exactly one move onto the presenter: the window's first picture. Since the renderer comes to the
    window's device with the first picture shown (9669b5cde9), that move is before the first view and the views step 0 times
    (the card run MJS 261227-202701-b62333 at f7dbfdfd25); at 89110e961d it fell at pass 213 and they stepped once. Without the
    lines any number of steps passed, each with its own reset (m7-jitter20c review, finding 1)."""
    lines, onto, between, pending, last, seen = [], 0, 0, 0, None, 0
    for s in text.splitlines():
        if s.startswith("image-rebuild "):
            m = REBUILD.fullmatch(s)
            require(m, f"image rebuilds: a line of the renderer that cannot be read: {s!r}")
            require(last is None or int(m[3]) == last + 1, f"image rebuilds: the line {s!r} after image set {last}")
            last = int(m[3])
            lines.append(s)
            onto += m[2] == "1"
            pending += seen > 0
        elif s.startswith("view "):
            made = s.split()[-1]
            require(last is not None and made == str(last + 1),
                    f"image rebuilds: {' '.join(s.split()[:2])} stands on image set {made}, the renderer's lines before it say "
                    f"{'none' if last is None else last + 1}")
            between += pending
            pending = 0
            seen += 1
    require(seen > 0, "image rebuilds: no view in the run's output")
    require(stats["recreated"] == between and onto == 1,
            f"image rebuilds: {stats['recreated']} in the views, {between} printed by the renderer between the views, "
            f"{onto} onto the presenter (1 expected)")
    return (f"image rebuilds: {stats['recreated']} in the views, {between} printed by the renderer between the views, {onto} onto "
            f"the presenter; each of the {seen} views on the image set of the line before it; the renderer printed {lines}")


def plant_rebuilds(stats, trace, text):
    """The planted faults of rebuilds(), each on the run's own output: the views' side, then the renderer's lines."""
    reject(lambda: rebuilds(cuts(extra_rebuild(trace)), text), f"image rebuilds: {stats['recreated'] + 1} in the views, ")
    out = text.splitlines(keepends=True)
    at = [i for i, s in enumerate(out) if s.startswith("view ")]
    shown = out[at[-1]].split()
    stepped = out.copy()
    stepped[at[-1]] = " ".join([*shown[:-1], str(int(shown[-1]) + 1)]) + "\n"
    reject(lambda: rebuilds(stats, "".join(stepped)), f"view {shown[1]} stands on image set {int(shown[-1]) + 1}")
    reject(lambda: rebuilds(stats, text.replace("image-rebuild ", "image-rebuilt ")), "the renderer's lines before it say none")
    made = int(shown[-1])
    middle = at[len(at) // 2]
    more = out[:middle] + [f"image-rebuild move=1 presenter=0 from={made} scale=2\n"] + out[middle:]
    reject(lambda: rebuilds(stats, "".join(more)), f"stands on image set {made}, the renderer's lines before it say {made + 1}")
    final = max(int(REBUILD.fullmatch(s.rstrip("\n"))[3]) for s in out if s.startswith("image-rebuild "))
    reject(lambda: rebuilds(stats, text + f"image-rebuild move=1 presenter=1 from={final + 1} scale=2\n"), "2 onto the presenter")
    reject(lambda: rebuilds(stats, text.replace(" presenter=1 ", " presenter=0 ")), "0 onto the presenter")
    reject(lambda: rebuilds(stats, text + "image-rebuild move=1 presenter=0 from=x scale=2\n"), "cannot be read")
    reject(lambda: rebuilds(stats, text + f"image-rebuild move=1 presenter=0 from={final + 2} scale=2\n"), f"after image set {final}")
    print("planted: 8 faults of the image rebuilds refused (a step in the views alone, a view on another set, no line, a line "
          "between views, a second and no move onto the presenter, an unreadable line, a line out of count)")


def extra_rebuild(trace):
    """The planted fault of rebuilds(): one more generation step with its own reset, at a pass that had none. cuts() accepts it."""
    at = next(i for i in range(len(trace)-1, 0, -1) if trace[i][1:3] == ["0", "0"] and trace[i-1][-1] == trace[-1][-1])
    bad = [r.copy() for r in trace]
    bad[at][1:3] = ["1", "1"]
    for r in bad[at:]:
        r[-1] = str(int(r[-1])+1)
    return bad


def plant(trace, text):
    for broken in ("", text.partition("\nview 2 ")[0]):
        reject(lambda: rows(broken,"view",18,len(trace)), "view count")
    reject(lambda: rows(text.replace("view 2 ","view 1 ",1),"view",18,len(trace)), "invalid pass 2")
    reject(lambda: rows(text.replace("view 2 ","view 2 bad ",1),"view",18,len(trace)), "invalid pass 2")
    for flag in ("1","0"):
        bad = [r.copy() for r in trace]
        next(r for r in bad if r[2]==flag)[1:3] = ["0","0"] if flag=="1" else ["1","1"]
        reject(lambda: cuts(bad), "cut errors")
    bad = [r.copy() for r in trace]
    bad[0][1] = "8"
    reject(lambda: cuts(bad), "reason at 1")


def outcomes(label, trace):
    targets = {"death": {2900:9}, "shop": {8600:4, 9280:4, 10980:3},
               "screens": {3600:7, 4120:4, 4280:4}}
    for p, screen in targets[label].items():
        require(int(trace[p-1][6])==screen, f"{label} screen {screen} at {p}")
    if label=="death":
        require(trace[4999][3]=="7" and trace[6899][3]=="1", "attract to title")
    if label=="shop":
        require(trace[8599][7]!=trace[9279][7], "no parts page")



OLD_JOB = "261226-165826-f5581a"
OLD_REV = "f18a2ed1dabd91f7437cc72cf410cc296e1229f9"
OLD = "played scene machine death shop boss flight played2 mines save screens".split()
NEW = ["special", "weapons", "window"]
W_JOB = "261226-194643-bc61dd"
W_REV = "3065923ca9b4c6127abafd5ba8fe6be1b0a491ba"


CARDED = [k for k in OLD + NEW[:2] if v.GROUPS[k][1]]      # the groups that start from a memory card, in the order they are played


def prepared_only():
    """While it holds, a card is only taken from the prepared set (jitter_play.sh prepare, a job on a CPU): the card job makes none.
    A card that is not there, or whose key or bytes are another's, is refused before the generator would start."""
    def refuse(*_a, **_k):
        raise ValueError("missing card: not in the prepared set, and the card job makes none")
    real = v.frame_card.ensure

    def ensure(name, spec, program, *a, **k):
        # a plain card first: its maker would delete the stale files before it starts
        if not spec.get("release_card") and not v.frame_card.cached(name, spec, Path(program)):
            refuse()
        with patch.object(v.frame_card, "replay_release", side_effect=refuse), patch.object(v.frame_card.game_run, "run", side_effect=refuse):
            path, sha, made = real(name, spec, program, *a, **k)
        require(not made, "missing card: made in the card job")
        return path, sha, made
    return patch.object(v.frame_card, "ensure", side_effect=ensure)


def cards(command):
    require(len(CARDED) == 9 and set(CARDED) | {"played", "played2", "death", "screens"} == set(v.GROUPS), "the groups with a card changed")
    if command == "prepare":
        for label in CARDED:
            v.setup(label, v.PC/"pc_game")
        return
    with prepared_only():
        for label in CARDED:
            v.setup(label, v.PC/"generator")
            with patch.object(v.frame_card, "cached_card", return_value=None):
                reject(lambda: v.setup(label, v.PC/"generator"), "missing card")
    print("prepared set:", len(CARDED), "groups' cards taken, none made; planted: each one missing refused")


def jump(samples):
    require([p for p, _, y in samples] == list(range(5700,6121)), "jump gap")
    floor = samples[110][2]
    require(all(abs(y-floor)<=2 for _,_,y in samples[100:111]), "unstable jump start")
    airborne = [(p,y) for p,_,y in samples[111:151] if y < floor-50]
    require(airborne, "no takeoff")
    peak, top = min(airborne, key=lambda pair: pair[1])
    landed = [p for p,_,y in samples if p>peak and abs(y-floor)<=2]
    require(landed and landed[0]<6100, "no landing")
    print("jump ground", floor, "peak", peak, top, "landed", landed[0])


def shots(text, slot, start, end):
    hits = [int(p) for p,k in v.W_SHOT.findall(text) if int(k)==128+slot and start<=int(p)<=end]
    require(hits, f"no shot for slot {slot}")
    print("slot",slot,"shots",len(hits),"first",hits[0])


def actions(label, text, at):
    if label=="special":
        print(v.judge_fired(text,"special-weapon",5936,6420,8,v.W_ATTACK))
        ranges = [(8,5936,6420)]
    else:
        samples = [tuple(map(int,row)) for row in re.findall(r"^jump (\d+) (\d+) (-?\d+)$",text,re.M)]
        jump(samples)
        reject(lambda: jump([(p,a,0) for p,a,y in samples]), "no takeoff")
        reject(lambda: jump([(p,a,y if p<=5810 else -50000) for p,a,y in samples]), "no landing")
        require(list(at)==[0,*range(2,14)], "missing equipment")
        print(*v.judge_weapons(text,at),sep="\n")
        reject(lambda: v.judge_weapons(text.replace(" give=0 ", " give=1 "),at),"not in his hand")
        ranges = [(slot,p+v.W_CHANGE+80,p+v.W_STRETCH-1) for slot,p in at.items()]
    for slot,start,end in ranges:
        shots(text,slot,start,end)
        bad = v.W_SHOT.sub(lambda m: "" if int(m[2])==128+slot else m[0],text)
        reject(lambda: shots(bad,slot,start,end),"no shot for slot")


def coverage(label,text,end):
    total,exact,mixed,lost = map(int,rows(text,"corners",5,end)[-1][1:])
    require(0<exact<=total and 0<=mixed<=total-exact and 0<=lost<=total-exact,"corner counts")
    reject(lambda: rows(text.replace("corners 1 ","missing 1 ",1),"corners",5,end),"corners count")
    print(f"{label} corners {total} exact {exact} whole {total-exact} {(total-exact)/total:.6%} "
          f"mixed missing {mixed} {mixed/total:.6%} known lost {lost} {lost/total:.6%}")


def focus(text):
    events = re.findall(r"^focus-event ([01])$",text,re.M)
    require("10" in "".join(events), "missing focus transition")
    print("focus events",events)


def captions(text):
    glyphs = re.findall(r"^caption (\d+) (\d+) ([0-9a-f]{40})$",text,re.M)
    require([int(p) for p,n,h in glyphs]==list(range(740,750)), "missing caption")
    require(all(0<int(n)<2048 for p,n,h in glyphs), "blank caption")
    return glyphs


def kept(text):
    require(re.findall(r"^mjs-entry: rev=(\S+)", text,re.M)==[OLD_REV], "wrong revision")
    require(re.findall(r"^moments (\S+) .+$",text,re.M)==OLD,"old moments")
    for pattern in (r"passes +(\S+) on: [1-9]\d* passes, RAM equal to off's on every pass",
                    r"chain +(\S+) on: [1-9]\d* checkpoints, equal to off's",
                    r"sound +(\S+) on: [1-9]\d* bytes, equal to off's"):
        require(re.findall("^"+pattern+"$",text,re.M)==OLD,"old twins")
    require(re.findall(r"^replay .+$",text,re.M)==["replay played [('375', '6494')]"],"old capture")
    for version,changed in [(23,807090),(31,873303)]:
        require(re.findall(fr"^FSR {version} prior history changed (.+)$",text,re.M)==
                ["0 cut pixels with reset",f"{changed} cut pixels without reset"],"history")
    records = []
    for label,data in re.findall(r"^cuts (\S+) (.+)$",text,re.M):
        try:
            counts = ast.literal_eval(data)
        except (SyntaxError,ValueError) as error:
            raise ValueError("malformed cuts") from error
        records.append([OLD_JOB,OLD_REV,label,counts])
    return records


def aggregate(records, expected):
    require(all(isinstance(r,list) and len(r)==4 for r in records)
            and [r[:3] for r in records]==expected, "wrong group or origin")
    total = Counter()
    for _,_,_,counts in records:
        require(isinstance(counts,dict) and all(type(n) is int and n>=0 for n in counts.values())
                and counts.get("first")==1 and counts.get("cuts",0)>0
                and counts.get("missed")==counts.get("false")==0, "invalid cuts")
        total.update(counts)
    require(all(total[k] for k in ("map","scene","page","load","fade","camera","still","turn")), "missing situation")
    return total


def saved(text):
    return [json.loads(line) for line in text.splitlines()]


def retained(text, log):
    records = saved(text)
    require(re.findall(r"^mjs-entry: rev=(\S+)",log,re.M)==[W_REV],"foreign producer")
    emitted = [[W_JOB,W_REV,k,ast.literal_eval(data)] for k,data in
               re.findall(r"^cuts (\S+) (.+)$",log,re.M)]
    require(records==emitted,"producer mismatch")
    return records


def first_part(jobs, first, rev):
    """The records of the first card job of two (`resume PREPARED first`), for the second: its own job, this revision, ended whole
    (its last file), and every record the one its log printed, in the groups' order."""
    folder = Path(jobs)/first
    try:
        ended = (folder/"exit").read_text()
        done = (folder/"work"/"jitter-first.done").read_text()
        text = (folder/"work"/"jitter-results.jsonl").read_text()
        log = (folder/"out.log").read_text()
    except OSError as error:
        raise ValueError(f"first part missing: {error.filename}") from error
    require(ended.strip() == "0" and done == f"{rev} {first}\n", "first part foreign or not ended")
    require(re.findall(r"^mjs-entry: rev=(\S+)", log, re.M) == [rev], "first part of another revision")
    records = saved(text)
    emitted = [[first, rev, k, ast.literal_eval(data)] for k, data in re.findall(r"^cuts (\S+) (.+)$", log, re.M)]
    require(records == emitted and [r[2] for r in records] == OLD, "first part's records are not its log's")
    require(len(re.findall(r"^replay \S+ \[", log, re.M)) == 1 and len(re.findall(r"^off equal played ", log, re.M)) == 1,
            "first part without its capture or its reference twin")
    return records


def resume():
    """`jitter_play.sh resume PREPARED [first | rest FIRST]` at the tree it is called from: every group and the window at this
    revision, the cards only from the prepared set. Nothing is taken from an older tree's job. One card job (all), or two: `first`
    plays the eleven groups of the full run with its reference twin and its capture, `rest` the two with the weapon probes and the
    window, and judges the fourteen records of both."""
    job, rev, part = os.environ["MJS_JOB_ID"], os.environ["J_REV"], os.environ["J_PART"]
    require(part in ("all", "first", "rest"), "unknown part")
    require(set(OLD + NEW[:2]) == set(v.GROUPS) and len(OLD + NEW) == 14, "routes changed")
    mine = dict(all=OLD + NEW, first=OLD, rest=NEW)[part]
    records, expected = [], []
    if part == "rest":
        jobs, first = os.environ["J_JOBS"], os.environ["J_FIRST"]
        records = first_part(jobs, first, rev)
        expected = [[first, rev, k] for k in OLD]
    else:
        require(not (v.PC/"cut.bin").exists(), "old capture")
    work = Path(os.environ["GAME_WORK"])
    path = work/"jitter-results.jsonl"
    captures, failures = 0, []
    with path.open("w") as out, prepared_only():
        for label in mine:
            try:
                if label == "window":
                    os.environ["J_WINDOW"] = "1"
                    stats = window()
                    os.environ.pop("J_WINDOW")
                else:
                    stats, number = play(label, label == "played", label in NEW, v.PC/"generator")
                    captures += number
            except (ValueError, subprocess.CalledProcessError) as error:
                # the other groups are still played and named; the job fails all the same, and its records are short
                print("FAILED", label, error)
                failures.append(label)
                if len(failures) == 2:
                    raise
                continue
            print(json.dumps([job, rev, label, stats]), file=out, flush=True)
    require(not failures, f"failed routes {failures}")
    require(captures == (part != "rest"), f"{captures} captures")
    expected += [[job, rev, k] for k in mine]
    records += saved(path.read_text())
    if part == "first":
        require([r[:3] for r in records] == expected, "wrong group or origin")
        (work/"jitter-first.done").write_text(f"{rev} {job}\n")
        print("jitter-play first: PASS", len(records), "groups at", rev, "the rest: resume", os.environ["J_PREPARED"], "rest", job)
        return
    total = aggregate(records, expected)
    require(len(records) == 14, "incomplete collection")
    print("aggregate", len(records), expected, dict(total))
    if part == "rest":
        with tempfile.TemporaryDirectory(dir=v.PC) as folder:
            def other(change):
                bad = Path(folder)/first
                shutil.rmtree(bad, ignore_errors=True)
                (bad/"work").mkdir(parents=True)
                for name in ("out.log", "exit", "work/jitter-first.done", "work/jitter-results.jsonl"):
                    shutil.copy(Path(jobs)/first/name, bad/name)
                change(bad)
                return lambda: first_part(folder, first, rev)

            def edit(name, old, new):
                def change(bad):
                    text = (bad/name).read_text()
                    require(old in text, f"nothing to plant in {name}")
                    (bad/name).write_text(text.replace(old, new, 1))
                return change
            reject(other(lambda bad: (bad/"work"/"jitter-first.done").unlink()), "first part missing")
            reject(other(edit("work/jitter-first.done", rev, "0"*40)), "first part foreign or not ended")
            reject(other(edit("exit", "0", "124")), "first part foreign or not ended")
            reject(other(edit("out.log", "mjs-entry: rev="+rev, "mjs-entry: rev="+"0"*40)), "first part of another revision")
            reject(other(edit("out.log", "\ncuts screens ", "\ncuts other ")), "first part's records are not its log's")
            reject(other(edit("work/jitter-results.jsonl", '"cuts": ', '"cuts": 1')), "first part's records are not its log's")
            reject(other(lambda bad: (bad/"work"/"jitter-results.jsonl").write_text(
                "".join((bad/"work"/"jitter-results.jsonl").read_text().splitlines(True)[:-1]))), "first part's records are not its log's")
            reject(other(edit("out.log", "\nreplay ", "\nreplayed ")), "first part without its capture")
            reject(other(edit("out.log", "\noff equal played ", "\noff other played ")), "first part without its capture")
    for i in (0,11,12,13):
        row = records[i]
        for name,replacement in (("missing",[]),("doubled",[row,row])):
            print(name,row[2])
            reject(lambda: aggregate(records[:i]+replacement+records[i+1:],expected),"wrong group or origin")
        for field,value in enumerate(("foreign-job","0"*40,"other",dict(row[3],missed=1))):
            bad = [r.copy() for r in records]
            bad[i][field] = value
            print("foreign",row[2],field)
            reject(lambda: aggregate(bad,expected),"invalid cuts" if field==3 else "wrong group or origin")
    reject(lambda: aggregate(records[::-1],expected),"wrong group or origin")
    print("jitter-play resume: PASS 13 groups and the window at", rev)


def window_only():
    """The mode `window` of the tree of 89110e961d (jitter_play.sh refuses it at any other tree): the window alone, beside the kept
    rows of that tree's two jobs."""
    job,rev = os.environ["MJS_JOB_ID"],os.environ["J_REV"]
    log = Path(f"/mjs/jobs/{OLD_JOB}/out.log").read_text()
    records = kept(log)
    expected = [[OLD_JOB,OLD_REV,k] for k in OLD]
    before = Path(f"/mjs/jobs/{W_JOB}/work/jitter-results.jsonl").read_text()
    producer = Path(f"/mjs/jobs/{W_JOB}/out.log").read_text()
    records += retained(before,producer)
    expected += [[W_JOB,W_REV,k] for k in NEW[:2]]
    aggregate(records,expected)
    require(set(OLD+NEW[:2])==set(v.GROUPS),"routes changed")
    path = Path(os.environ["GAME_WORK"])/"jitter-results.jsonl"
    with path.open("w") as out:
        os.environ["J_WINDOW"]="1"
        print(json.dumps([job,rev,"window",window()]),file=out,flush=True)
    expected += [[job,rev,"window"]]
    records += saved(path.read_text())
    total = aggregate(records,expected)
    require(len(records)==14,"incomplete collection")
    print("aggregate",len(records),expected,dict(total))

    reject(lambda: kept(log.replace(OLD_REV,rev)), "wrong revision")
    reject(lambda: kept(log.partition("moments screens")[0]), "old moments")
    reject(lambda: kept(log.replace("passes  played on:", "passes  other on:")), "old twins")
    reject(lambda: kept(log.replace("replay played", "replay other")), "old capture")
    reject(lambda: kept(log.replace("807090 cut", "0 cut")), "history")
    reject(lambda: kept(log.replace("cuts played {","cuts played !",1)), "malformed cuts")
    reject(lambda: saved(before.rstrip()[:-1]),"Expecting")
    reject(lambda: retained(before,producer.replace(W_REV,rev)),"foreign producer")
    reject(lambda: retained(before.replace("163","162",1),producer),"producer mismatch")
    for i in (0,11,12,13):
        row = records[i]
        for name,replacement in (("missing",[]),("doubled",[row,row])):
            print(name,row[2])
            reject(lambda: aggregate(records[:i]+replacement+records[i+1:],expected),"wrong group or origin")
        for field,value in enumerate(("foreign-job","0"*40,"other",dict(row[3],missed=1))):
            bad = [r.copy() for r in records]
            bad[i][field] = value
            print("foreign",row[2],field)
            reject(lambda: aggregate(bad,expected),"invalid cuts" if field==3 else "wrong group or origin")
    reject(lambda: aggregate(records[::-1],expected),"wrong group or origin")


def play(label, first, continuation=False, generator=None):
    """One group: the tip with the sample point off and on (and before both, when `first`, the reference program). `continuation`:
    the two groups with the weapon probes, judged by their actions and their corners too. `generator`: the program the prepared
    cards were made with (resume); None: the full run, which makes its cards with the tip."""
    os.environ.pop("MML_VK_VELOCITY", None)
    base, tip, ms, presses, opts, windows, plan, at, states, end, frames = v.prepare(
        label, 977 if continuation else 1907, generator)
    if continuation and plan:
        presses.append({"spec":"pass:5810","button":"CROSS","hold":18})
    require(ms, f"no moments for {label}")
    programs = [(tip,"off","r" if first else "s"),(tip,"on","c")]
    if first:
        programs.insert(0,(base,"base","w"))
    ref = None
    for program, name, mode in programs:
        os.environ.pop("J_CAPTURE",None)
        if not continuation and name=="on" and not (v.PC/"cut.bin").exists():
            os.environ["J_CAPTURE"]="1"
        one = v.run(program,label,name,2,True,ms,presses,opts,frames,
                    velocity=name=="on",capture=mode,start=end,weapons=plan,states=states)
        print(one.line())
        require(one.ok,one.text[-1200:])
        for m in ms:
            require(one.picture(m["name"]) is not None, f"missing {m['name']}")
        require(not v.sp.judge_vulkan(one,[2]),v.sp.judge_vulkan(one,[2]))
        v.pass_list(one.text,2,frames)
        if continuation:
            actions(label,one.text,at)
            if name=="on":
                coverage(label,one.text,frames+1)
        if ref is not None:
            errors, lines = v.sp.judge_definition(ref,one)
            print(*lines,sep="\n")
            require(not errors,errors)
            require(one.states==ref.states,f"{label} different state rows")
            if first and name=="on":
                for attr in ("sound","chain","passes"):
                    original_value = getattr(one,attr)
                    setattr(one,attr,[] if attr=="passes" else None)
                    errors, _ = v.sp.judge_definition(ref,one)
                    require(errors, f"accepted missing {attr}")
                    print("planted:", errors[0])
                    setattr(one,attr,original_value)
        if name=="base":
            original = rows(one.text,"off",10,frames+1)
        if name=="off" and first:
            got = rows(one.text,"off",10,frames+1)
            off(original,got)
            require(int(got[-1][-2])>0 and int(got[-1][-3])>0,"empty off counters")
            print("off equal",label,len(got),"passes, allocated and draws",*got[-1][-3:-1])
            for i,field in enumerate(("colour","draws","allocation","blank"),1):
                bad = [r.copy() for r in got]
                bad[-1][-i] += "1"
                reject(lambda: off(original,bad),"off "+field)
        ref = one
    trace = rows(one.text,"view",18,frames+1)
    stats = cuts(trace)
    print("cuts",label,dict(stats))
    print("screens",label,sorted(Counter((int(r[6]),int(r[7])) for r in trace).items()))
    print("edges",label,[(r[0], r[1]) for r in trace if int(r[1]) & 504][:45])
    if first or continuation:
        plant(trace,one.text)
    if label in ("death","shop","screens"):
        outcomes(label,trace)
        if label=="death":
            bad = [r.copy() for r in trace]
            bad[6899][3] = "7"
            reject(lambda: outcomes(label,bad), "attract to title")
        for field in (6,7) if label=="shop" else (6,):
            bad = [r.copy() for r in trace]
            for r in bad:
                r[field] = "-1"
            reject(lambda: outcomes(label,bad), "screen" if field==6 else "no parts page")
    print("moments",label,*(m["name"] for m in ms))
    for name,w in windows.items():
        issues, lines = v.sc.judge_needs(name,w,one.states,presses,None,0) if w["needs"] else ([],[])
        require(not issues,issues)
        print("situation",label,name,w["first"],w["last"],*lines)
        if name in v.FIRED.get(label,{}):
            print(v.judge_fired(one.text,name,w["first"],w["last"],*v.FIRED[label][name]))
    if plan:
        print(*v.judge_weapons(one.text,at),sep="\n")
    capture = re.findall(r"^captured cut (\d+) covered (\d+)$",one.text,re.M)
    if capture:
        require(len(capture)==1 and trace[int(capture[0][0])-1][2]=="1","unlabelled capture")
        print("replay",label,capture)
        subprocess.run([v.PC/"pc_jitter_replay"],check=True)
    return stats, len(capture)


def window():
    import steady_window_game as swg
    swg.SCALE = 2
    os.environ.pop("J_CAPTURE",None)
    os.environ.pop("P6_WEAPONS",None)
    trace_path = Path(os.environ["GAME_WORK"])/"window.views"
    os.environ["J_TRACE"] = str(trace_path)
    with tempfile.TemporaryDirectory(dir=v.PC) as folder:
        for name in ("off","on"):
            os.environ.update(P6_MODE="c" if name=="on" else "s",MML_VK_VELOCITY=str(int(name=="on")))
            wav = Path(folder).resolve()/(name+".wav")
            run = swg.game(Path(folder).resolve(),name,["--audio-wav",str(wav),"--option","graphics.steady_models=on"],swg.events())
            print(name,[s for s in run[2].splitlines() if s.startswith("image-rebuild ")])
            v.pass_list(run[2],2,swg.END)
            require(not swg.faults_of(run[1]),swg.faults_of(run[1]))
            if "J_REV" in os.environ:
                focus(run[2])
                reject(lambda: focus(run[2].replace("focus-event 1","")), "missing focus")
                wrong = dict(run[1])
                wrong[820] = (3,*wrong[820][1:])
                require(swg.faults_of(wrong),"accepted missing pause")
                print("paused",swg.RESUME-swg.PAUSE-20,"passes, resumed",run[1][swg.END-2][0])
                pixels = captions(run[2])
            if name=="off":
                ref = run
                sound = v.sound_of(wav)
            else:
                require(all(ref[k]==run[k] for k in (0,1,3)),"window pads, states or RAM changed")
                print(v.window_sound(sound,v.sound_of(wav)))
                if "J_REV" in os.environ:
                    def same(other):
                        require(other==captions(ref[2]), "caption moved")
                    same(pixels)
                    digest = pixels[0][2]
                    changed = ("0" if digest[0]!="0" else "1")+digest[1:]
                    reject(lambda: same([(*pixels[0][:2],changed),*pixels[1:]]),"caption moved")
                    print("equal caption pixels",pixels)
                    coverage("window",run[2],swg.END+1)
                trace = rows(run[2],"view",18,swg.END+1)
                def persisted(text):
                    require(rows(text,"view",18,swg.END+1)==trace,"saved views differ")
                saved_trace = trace_path.read_text()
                persisted(saved_trace)
                stats = cuts(trace)
                print("focus and pause twins",dict(stats))
                # in every mode: each tip build prints the renderer's lines (jitter_play.sh), the full run's too
                print(rebuilds(stats,run[2]))
                plant_rebuilds(stats,trace,run[2])
                reject(lambda: persisted(saved_trace.replace("view 1 1 ","view 1 0 ",1)),"saved views differ")
                plant(trace,run[2])
                bad = [r.copy() for r in trace]
                bad[-1][-1] = "0"
                reject(lambda: cuts(bad),"invalid generation")
                # a new image set without its reset, and a reset without one: at each step of the views, or (a run whose views
                # never step: the move onto the presenter is before the first) at a step put into them, which cuts() accepts
                stepped = trace if stats["recreated"] else extra_rebuild(trace)
                steps = [i for i in range(1,len(stepped)) if stepped[i][-1]!=stepped[i-1][-1]]
                require(steps,"no image set step in the views to plant a missing reset at")
                for i in steps:
                    bad = [r.copy() for r in stepped]
                    bad[i][1:3] = ["0","0"]
                    reject(lambda: cuts(bad),"cut errors")
                    bad = [r.copy() for r in stepped]
                    for r in bad[i:]:
                        r[-1] = stepped[i-1][-1]
                    reject(lambda: cuts(bad),"cut errors")
                print("planted: a new image set without its reset and a reset without one refused at",len(steps),"step(s)")
                return stats


if __name__=="__main__":
    v.OUT.mkdir(exist_ok=True)
    if sys.argv[1:] in (["prepare"],["verify"]):
        cards(sys.argv[1])
        sys.exit(0)
    os.environ["MML_VK_DEPTH"]="1"
    if sys.argv[1:] in (["resume"],["window"]):
        resume() if sys.argv[1:]==["resume"] else window_only()
        sys.exit(0)
    require(not sys.argv[1:],"unknown mode")
    total, captures = Counter(), 0
    require(not (v.PC/"cut.bin").exists(),"old capture")
    groups = ("played","scene","machine","death","shop","boss","flight","played2","mines","save","screens","special","weapons")
    require(set(groups)==set(v.GROUPS),"velocity routes changed")
    failures = []
    for label in groups:
        try:
            stats, number = play(label,label=="played")
            total.update(stats)
            captures += number
        except (ValueError, subprocess.CalledProcessError) as error:
            print("FAILED",label,error)
            failures.append(label)
            if len(failures)==2 and not total:
                raise
    print("all routes",dict(total))
    window()
    require(not failures, f"failed routes {failures}")
    require(captures==1 and all(total[k] for k in ("map","scene","page","load","fade","camera","still","turn")),
            "missing capture or situation")
