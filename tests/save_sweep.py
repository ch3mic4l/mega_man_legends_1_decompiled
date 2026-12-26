"""One-shot observer for the charged release replay. Run inside a disposable MJS clone."""
import os
from pathlib import Path
import re
import subprocess
import sys
import time
from types import SimpleNamespace

sys.path.insert(0, 'tools/pc')
import release_check as rc
import stage_spawns as ss

root = Path.cwd()
work = root / 'build/pc/sweep'
carddir = root / 'build/pc/cards'
program = root / 'build/pc/pc_game'


def insert(path, marker, replacement):
    p = Path(path)
    s = p.read_text()
    assert s.count(marker) == 1, marker
    p.write_text(s.replace(marker, replacement))


def prepare():
    insert('src/main/actor_actions.c', '        Player_refill_selected_weapon();', """
        extern void sweep_refill(int);
        sweep_refill(0);
        Player_refill_selected_weapon();
        sweep_refill(1);""")
    feature = 'src/pc/features/start_menu_save.c'
    insert(feature, 'placed = 1;', 'placed = 1; extern void sweep_spawn(void); sweep_spawn();')
    with open(feature, 'a') as dest:
        dest.write(Path('tests/save_sweep.inc').read_text())
    marker = 'if ((Pad_state_port1_edge & 8) || D_800C0C24 == 0xFF)'
    insert('src/main/game_states.c', marker, 'extern void sweep_gate(int); sweep_gate(Pad_state_port1_edge & 8); ' + marker)
    main = 'src/pc/game/pc_main.c'
    marker = 'mask = pc_pad_script_step(ev, &changed);'
    insert(main, marker, marker + """
        extern unsigned sweep_pad(unsigned, unsigned);
        mask = sweep_pad(ev->pass, mask);
        if (getenv("SW_LOAD")) changed = 1;""")
    with open(main, 'a') as dest:
        dest.write("""
void sweep_pack(void) {
    extern void pc_hook_save_pack(unsigned char *);
    Save_image_build();
    pc_hook_save_pack(Cd_sector_ring.bytes);
    Save_image_seal();
    FILE *f = fopen("build/pc/sweep/images", "ab");
    if (!f || fwrite(Cd_sector_ring.bytes, 1, 0x1f00, f) != 0x1f00 || fclose(f)) abort();
}
""")


def chain():
    doc, warnings = rc.load(charged=True)
    if warnings:
        print('release warnings', warnings)
    entries = {e['id']: e for e in doc['milestones']}
    key = 'seg_lake_earned_mb_maingate_through'
    route = []
    while key != 'new_game':
        e = entries[key]
        assert e not in route
        route.append(e)
        key = e.get('start', 'new_game')
    return route[::-1]


def load(slot, template, tag, direction, snapshot):
    card = carddir / (tag + '.mcd')
    data = bytearray(template)
    assert len(data) == 131072 and len(slot) == 0x1f00
    data[0x2000:0x3f00] = slot
    card.write_bytes(data)
    import savesum_check
    wrong = savesum_check.wrong_words(data[0x2000:0x3f00])
    if wrong:
        raise ValueError((tag,wrong))
    args = [program, *rc.gr.disc_args(None, []), '--frames', '16000', '--no-audio',
            '--card1', card, '--card1-scratch', '--no-card2', '--trace-state', '--save-anywhere']
    for offset, key in zip([400, 700, 800, 1100, 1300, 1500], ['START', 'DOWN'] + ['CROSS']*4):
        args.extend(['--press', f'cd:9+{offset}', key + ',10'])
    proc = subprocess.run(args, env=dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', MML_PC_MISSING='abort', SW_LOAD=str(direction)), stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT, timeout=180)
    log = proc.stdout.decode(errors='replace')
    assert not proc.returncode and log.count('SW end ') == 1 and 'START world placed ' in log, (tag,proc.returncode,log[-500:])
    rows = events(log)
    assert rows and rows[0][2].split(".")[:2] == snapshot[2].split(".")[:2], (tag,rows[:1],snapshot)
    if rows[0][2] != snapshot[2]: print("CHAPTER",tag,snapshot[2],rows[0][2])
    if snapshot[2].startswith("25.0."):
        assert "34" in snapshot[4] and "52" not in snapshot[4] and "WIN52" not in log
        print("BAD Uptown no WIN52",tag,direction)
    return rows


def events(log):
    rows = []
    for line in log.splitlines():
        if not line.startswith('MISSION '):
            continue
        data, flags, why = line.split(' /')
        _, gen, p, loc, *actors = data.split()
        rows.append((gen,int(p),loc,actors,flags.split(),why))
    return rows


def compare(expected, rows):
    from collections import Counter
    need = Counter(expected)
    assert need and rows
    return next((p for _,p,_,actors,_,_ in rows if not need-Counter(actors)),None)


def probe(tag, slot, template, snapshot):
    _,p,loc,actors,flags,why = snapshot
    assert why == 'yes'
    rows = load(slot,template,tag,1731,snapshot)
    union = sorted({k for r in rows for k in r[3]})
    added = sorted({k for r in rows for k in r[4]}-set(flags))
    result = compare(actors,rows) if actors else None
    print('PROBE',tag,loc,'want',','.join(actors),'match',result,'seen',','.join(union),
          'flags',','.join(flags),'new',','.join(added),'first',rows[0][1],rows[0][5])
    if loc.startswith("25.0."):
        load(slot,template,tag,5734,snapshot)
    if tag == '1-1-9196-0':
        assert 'F1c' in actors and not compare(['F1c'],rows)
        print('BAD Downtown missing F1c',tag)
        for seed in (991,5734):
            twin = load(slot,template,tag,seed,snapshot)
            assert not compare(['F1c'],twin)
            print('BAD Downtown seed',seed,'missing F1c')
    if result:
        broken = [(*r[:3],[x for x in r[3] if x != actors[0]],*r[4:]) for r in rows]
        assert not compare(actors,broken)
        print('FAULT',tag,'missing',actors[0],'refused')
    return tag

def main():
    work.mkdir(parents=True)
    carddir.mkdir(parents=True, exist_ok=True)
    route = chain()
    print('chain', len(route), sum(e['frames'] for e in route))
    a = SimpleNamespace(program=program, cue=None, chd=None, cd_timing='cpu', timeout=1800)
    cards = {e['id']: carddir / (e['id']+'.mcd') for e in route if e.get('card')}
    images = work/'images'
    images.touch()
    from concurrent.futures import ThreadPoolExecutor
    import savesum_check
    jobs = []
    assert len(route)==38
    with rc.gr.smoke.terminate_guard() as guard, ThreadPoolExecutor(3) as pool:
        for i,e in enumerate(route[:int(sys.argv[2])]):
            images.write_bytes(b'')
            result = rc.run_one(e,a,work,cards,guard)
            print('LINK',i,e['id'],e['frames'],result['seconds'],result['detail'])
            text = (work/(e['id']+'.log')).read_text(errors='strict')
            assert result['pass'], text[-800:]
            if i == 31:
                wins = re.findall(r"WIN52 (\d+)",text)
                print("RECORDED WIN52",wins)
                assert wins and int(wins[0]) > 29716
            saves = re.findall(r'^SW save (\d+) (\d+) (\d+)',text,re.M)
            data = images.read_bytes()
            snapshots = events(text)
            assert len(data)==len(saves)*0x1f00 and len(snapshots)==len(saves)
            template = cards[route[0]['id']].read_bytes()
            for k,(g,p,later) in enumerate(saves):
                slot = data[k*0x1f00:(k+1)*0x1f00]
                tag = f'{i}-{g}-{p}-{later}'
                snap = snapshots[k]
                assert (g,int(p))==snap[:2] and tuple(map(int,snap[2].split('.')[:2]))==tuple(slot[0x194:0x196])
                jobs.append(pool.submit(probe,tag,slot,template,snap))
        tags = []
        for j in jobs:
            try: tags.append(j.result())
            except Exception as exc: print("GAP",repr(exc))
        assert len(tags)==len(jobs)
        assert len(tags)==len(set(tags)) and '1-1-9196-0' in tags
        if int(sys.argv[2])==38:
            assert len(tags)==383
        print('COMPLETE',len(tags))

if __name__=='__main__':
    {'prepare':prepare,'chain':main}[sys.argv[1]]()
