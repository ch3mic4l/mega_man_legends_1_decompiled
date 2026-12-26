"""One-shot observer for the charged release replay. Run inside a disposable MJS clone."""
import os
from pathlib import Path
import re
import subprocess
import sys
from types import SimpleNamespace

sys.path.insert(0, 'tools/pc')
import release_check as rc

if not __debug__:
    raise RuntimeError('GAP sweep requires assertions')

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
    marker = '        Scene_mode[0] = mode;'
    insert('src/main/scene_script.c', marker, marker + ' extern void sweep_scene(int); sweep_scene(mode);')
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
        raise ValueError(warnings)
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
    if direction == 'road':
        for line in log.splitlines():
            if line.startswith(('ROAD ', 'HALL ', 'SW spawn ')):
                print(line)
        check_road(log)
        try:
            check_road(log.replace('HALL 1A', 'HALL ff'))
        except ValueError as exc:
            print('FAULT missing scene', exc)
        else:
            raise AssertionError('lost 1A accepted')
    return rows


def check_road(log):
    stages = [int(x) for x in re.findall(r'^SW spawn \d+ \d+ (\d+) ', log, re.M)]
    if stages[:4] != [10, 17, 16, 6] or not re.search(r'^HALL 1A 10=1 19=0$', log, re.M):
        raise ValueError('GAP road did not reach City Hall scene 1A without 19')


def events(log):
    rows = []
    for line in log.splitlines():
        if not line.startswith('MISSION '):
            continue
        data, flags, why = line.split(' /')
        _, gen, p, loc, *actors = data.split()
        if (not re.fullmatch(r'\d+\.\d+\.\d+', loc) or not why
                or any(not re.fullmatch('[BF][0-9a-f]{2}', a) for a in actors)
                or any(not re.fullmatch('[0-9a-f]+', f) for f in flags.split())
                or int(gen) < 1 or int(p) < 1
                or rows and (int(gen) < int(rows[-1][0]) or int(p) <= rows[-1][1])):
            raise ValueError('GAP invalid or unordered mission record')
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
    result = compare(actors, rows) if actors else 'UNJUDGED'
    print('PROBE',tag,loc,'want',','.join(actors),'match',result,'seen',','.join(union),
          'flags',','.join(flags),'new',','.join(added),'first',rows[0][1],rows[0][5])
    if isinstance(result, int):
        broken = [(*r[:3],[x for x in r[3] if x != actors[0]],*r[4:]) for r in rows]
        assert not compare(actors,broken)
        print('FAULT',tag,'missing',actors[0],'refused')
    return tag, loc, result


def finish(expected, results):
    if not expected or len(set(expected)) != len(expected) or [r[0] for r in results] != expected:
        raise ValueError('GAP missing, duplicate or out-of-order probe')
    empty = [(tag, loc) for tag, loc, result in results if result == 'UNJUDGED']
    for tag, loc in empty:
        print('UNJUDGED', tag, loc)
    missed = sum(result is None for _, _, result in results)
    print('LOADS', len(results), 'UNJUDGED', len(empty), 'MISMATCH', missed)
    if empty or missed or any(type(r) is not int or r <= 0 for _, _, r in results):
        raise ValueError('GAP unresolved actor comparisons')
    print('MATCHED', len(results))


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
    expected = []
    road = sys.argv[1] == 'road'
    limit = 5 if road else len(route)
    if road:
        os.environ['SW_ROAD'] = '1'
    assert len(route)==38
    with rc.gr.smoke.terminate_guard() as guard, ThreadPoolExecutor(3) as pool:
        for i,e in enumerate(route[:limit]):
            images.write_bytes(b'')
            if road and i == 3:
                os.environ['SW_TRACK'] = '1'
            result = rc.run_one(e,a,work,cards,guard)
            print('LINK',i,e['id'],e['frames'],result['seconds'],result['detail'])
            text = (work/(e['id']+'.log')).read_text(errors='strict')
            assert result['pass'], text[-800:]
            if road and i == 3:
                del os.environ['SW_TRACK']
                points = [tuple(map(int, l.split()[1:])) for l in text.splitlines() if l.startswith('TRACK ')]
                with (work/'road').open('w') as path:
                    print(10, 3008, 6400, 3072, file=path)
                    for stage, start, end, door in [(17, 28445, 29500, (768,11200,2048)),
                                                    (16, 26964, 28445, (-8704,-5728,0))]:
                        way = [(x,z) for t,s,x,z,y in reversed(points) if s == stage and start <= t <= end]
                        print('PATH', stage, way[::20])
                        assert way
                        for x,z in way:
                            print(stage, x, z, -1, file=path)
                        print(stage, *door, file=path)
                    # Walk around the building until south of the front steps.
                    hall = [(x,z) for t,s,x,z,y in reversed(points) if s == 6 and 14000 < t < 26964]
                    print('PATH', 6, hall[::40])
                    for x,z in hall:
                        print(6, x, z, -1, file=path)
                        if z < 1900:
                            break
                    print(6, 512, 1900, -1, file=path)
                    print(6, 512, 2704, 2048, file=path)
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
                if road:
                    if tag == '3-1-5140-0':
                        empty = probe(tag, slot, template, snap)
                        try:
                            finish([tag], [empty])
                        except ValueError as exc:
                            print('FAULT empty', exc)
                        else:
                            raise AssertionError('empty accepted')
                    if i == 4 and snap[2].startswith('10.0.') and int(p) > 34453 and '10' in snap[4]:
                        print('Woods', tag, snap)
                        jobs.append(pool.submit(load, slot, template, tag, 'road', snap))
                    elif tag in {'0-2-5070-1', '0-48-82750-0', '2-2-7929-0',
                                '3-8-26964-0', '3-9-28445-0', '3-10-29701-0'}:
                        expected.append(tag)
                        jobs.append(pool.submit(load, slot, template, tag, 4217, snap))
                else:
                    expected.append(tag)
                    jobs.append(pool.submit(probe, tag, slot, template, snap))
        if road:
            assert len(expected) == 6 and len(jobs) == 7, expected
            for tag, job in zip(expected, jobs):
                rows = job.result()
                print('CHALLENGE', tag, rows[0], sorted({a for row in rows for a in row[3]}))
            jobs[-1].result()
        else:
            finish(expected, [j.result() for j in jobs])


if __name__=='__main__':
    {'prepare':prepare,'chain':main,'road':main}[sys.argv[1]]()
