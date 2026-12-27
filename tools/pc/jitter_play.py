"""U2-4 twins in a disposable GPU job. No images or game state leave the job."""
from collections import Counter
import os
import re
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
    for row in trace:
        p, mask, reset, *cur = map(int, row)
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
        require(reset in (0,1) and bool(mask)==bool(reset), f"dispatch flag at pass {p}")
        require(not mask or not expected or mask==expected, f"reason at {p}: {mask} vs {expected}")
        counts.update(k for k,wanted in reasons.items() if wanted)
        counts["cuts"] += reset
        counts["missed"] += expected and not reset
        counts["false"] += not expected and reset
        old = cur
    require(trace and not counts["missed"] and not counts["false"], f"cut errors {dict(counts)}")
    return counts


def plant(trace, text):
    for broken in ("", text.partition("\nview 2 ")[0]):
        reject(lambda: rows(broken,"view",17,len(trace)), "view count")
    reject(lambda: rows(text.replace("view 2 ","view 1 ",1),"view",17,len(trace)), "invalid pass 2")
    reject(lambda: rows(text.replace("view 2 ","view 2 bad ",1),"view",17,len(trace)), "invalid pass 2")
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


def play(label, first):
    os.environ.pop("MML_VK_VELOCITY", None)
    base, tip, ms, presses, opts, windows, plan, at, states, end, frames = v.prepare(label, 1907)
    require(ms, f"no moments for {label}")
    programs = [(tip,"off","r" if first else "s"),(tip,"on","c")]
    if first:
        programs.insert(0,(base,"base","w"))
    ref = None
    for program, name, mode in programs:
        os.environ.pop("J_CAPTURE",None)
        if name=="on" and not (v.PC/"cut.bin").exists():
            os.environ["J_CAPTURE"]="1"
        one = v.run(program,label,name,2,True,ms,presses,opts,frames,
                    velocity=name=="on",capture=mode,start=end,weapons=plan,states=states)
        print(one.line())
        require(one.ok,one.text[-1200:])
        for m in ms:
            require(one.picture(m["name"]) is not None, f"missing {m['name']}")
        require(not v.sp.judge_vulkan(one,[2]),v.sp.judge_vulkan(one,[2]))
        v.pass_list(one.text,2,frames)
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
    trace = rows(one.text,"view",17,frames+1)
    stats = cuts(trace)
    print("cuts",label,dict(stats))
    print("screens",label,sorted(Counter((int(r[6]),int(r[7])) for r in trace).items()))
    print("edges",label,[(r[0], r[1]) for r in trace if int(r[1]) & 504][:45])
    if first:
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
    with tempfile.TemporaryDirectory(dir=v.PC) as folder:
        for name in ("off","on"):
            os.environ.update(P6_MODE="c" if name=="on" else "s",MML_VK_VELOCITY=str(int(name=="on")))
            wav = Path(folder).resolve()/(name+".wav")
            run = swg.game(Path(folder).resolve(),name,["--audio-wav",str(wav)],swg.events())
            v.pass_list(run[2],2,swg.END)
            require(not swg.faults_of(run[1]),swg.faults_of(run[1]))
            if name=="off":
                ref = run
                sound = v.sound_of(wav)
            else:
                require(all(ref[k]==run[k] for k in (0,1,3)),"window pads, states or RAM changed")
                print(v.window_sound(sound,v.sound_of(wav)))
                print("focus and pause twins",dict(cuts(rows(run[2],"view",17,swg.END+1))))


if __name__=="__main__":
    v.OUT.mkdir(exist_ok=True)
    os.environ["MML_VK_DEPTH"]="1"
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
