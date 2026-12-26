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
        return f"FAIL bad card {wrong}"
    args = [program, *rc.gr.disc_args(None, []), '--frames', '16000', '--no-audio',
            '--card1', card, '--card1-scratch', '--no-card2', '--trace-state', '--save-anywhere']
    for offset, key in zip([400, 700, 800, 1100, 1300, 1500], ['START', 'DOWN'] + ['CROSS']*4):
        args.extend(['--press', f'cd:9+{offset}', key + ',10'])
    proc = subprocess.run(args, env=dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', MML_PC_MISSING='abort', SW_LOAD=str(direction)), stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT, timeout=180)
    log = proc.stdout.decode(errors='replace')
    if sys.argv[1] == 'pilot':
        print(*[s for s in log.splitlines() if 'SW ' in s or 'START world' in s or 'main state' in s][-22:], sep=chr(10))
    end = re.findall(r'^SW end (.*)$', log, re.M)
    loaded = re.findall(r'START world spawn (.*)', log)
    placements = re.findall(r'START world placed (.*)', log.partition('START world spawn ')[2])
    if not placements or proc.returncode or len(end) != 1 or not loaded:
        debug = [s for s in log.splitlines() if 'SW ' in s or 'main state' in s]
        return f'FAIL exit={proc.returncode} end={end} loaded={len(loaded)} ' + str(debug[:18]+debug[-2:])
    stop, opened, back, moved, last, state, step, scene = map(int, end[0].split())
    issues = []
    if not (opened and back > opened and moved and stop-back >= 600 and last >= stop-2 and
            (state, step, scene) == (3, 2, 0)):
        issues.append('play=' + end[0])
    fields = dict(s.split('=') for s in loaded[0].split())
    import struct
    def digest(data):
        h = 2166136261
        for b in data:
            h = (h ^ b)*16777619 & 0xffffffff
        return f'{h:x}'
    xyz = struct.unpack_from('<hhh', slot, 0x1c0)
    ang, = struct.unpack_from('<H', slot, 0x1c8)
    expected = dict(entry=','.join(map(str, (*slot[0x194:0x196], *xyz, ang))),
                    flags=digest(slot[0x380:0x480]), items=digest(slot[0x22c:0x32c]),
                    life=str(struct.unpack_from('<h', slot, 0x1cc)[0]),
                    zenny=str(struct.unpack_from('<i', slot, 0x184)[0]))
    original = dict(s.split("=") for s in snapshot.split())
    refill = re.findall(r'^SW refill (\d) (\d+) (\d+) (\w+)$', log, re.M)
    before, after = refill[:2]
    assert before[0] == '0' and after[0] == '1' and before[1] == after[1]
    assert before[3] == expected['items']
    charged = bytearray(slot[0x22c:0x32c])
    assert 0 <= int(before[1]) < 32
    struct.pack_into('<H', charged, 8*int(before[1])+6, int(after[2]))
    assert digest(charged) == after[3]
    restored = dict(expected, items=after[3], life=str(struct.unpack_from('<h', slot, 0x1ce)[0]))
    for key, val in expected.items():
        if original[key] != val:
            issues.append(f"packed {key}={val}/{original[key]}")
        if fields[key] != restored[key]:
            issues.append(f'{key}={val}/{fields[key]}')
    pose = dict(s.split('=') for s in placements[0].split())['pose']
    if tuple(map(int, pose.split(','))) != (*xyz, ang):
        issues.append('pose=' + pose)
    return ('FAIL ' + ' '.join(issues) if issues else 'PASS') + f' {opened}/{back}/{stop} hp={expected["life"]}/{fields["life"]} charge={before[2]}/{after[2]}'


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
    seen = set()
    live = set()
    failures = []
    universe = set()
    overlays = {}
    table = {}
    attempts = {}
    installed = set()
    for n in range(ss.NSTAGES):
        try:
            ss.candidates(root, n, overlays)
            ov = overlays[n]
            count = min(len(ov.table(ov.ent_table)), len(ov.table(ov.spawn_table)))
            universe.update((n, area) for area in range(count))
        except Exception as exc:
            failures.append(str(exc))
            print('STATIC GAP', n, exc)
            break

    def probe(tag, slot, template, snapshot):
        try:
            for direction in (128, 64, 32, 16):
                result = load(slot, template, tag, direction, snapshot)
                attempts[tag] = str(direction)+' '+result
                print('ROUND', tag, direction, result)
                if result.startswith('PASS'):
                    return True
                if not result.startswith('FAIL play=') and not result.startswith('FAIL exit=0'):
                    break
        except Exception as exc:
            import traceback
            traceback.print_exc()
            print('ERROR', tag, repr(exc))
        return False

    with rc.gr.smoke.terminate_guard() as guard, ThreadPoolExecutor(3) as pool:
        for i, e in enumerate(route):
            images.write_bytes(b'')
            result = rc.run_one(e, a, work, cards, guard)
            print('LINK', i, e['id'], e['frames'], result['seconds'], result['detail'])
            text = (work/(e['id']+'.log')).read_text(errors='replace')
            if not result['pass']:
                raise RuntimeError(text[-1200:])
            visits = result['stage_visits']
            assert visits
            installed.update((v['stage'], v['area']) for v in visits)
            live.update((v['stage'], v['area']) for v in visits if 'live' in v)
            print('VISITS', i, ' '.join("%d.%d@%s/%s" % (v['stage'], v['area'], v['load'], v.get('live','-')) for v in visits))
            rows = {}
            for g, p, s, area in re.findall(r'^SW spawn (\d+) (\d+) (\d+) (\d+)', text, re.M):
                assert int(g) == len(rows)+1
                rows[g] = (p, s, area)
                seen.add((int(s), int(area)))
            first = {}
            for g, p, s, area, why in re.findall(r'^SW first (\d+) (\d+) (\d+) (\d+) (.+)$', text, re.M):
                assert g not in first and rows[g][1:] == (s, area), (i, g, s, area)
                first[g] = p+' '+why
            for g, (p, s, area) in rows.items():
                print('ENTRY', i, g, s, area, p, first.get(g, '-'))
                table[i,g] = [f'{i}.{g}', f'{s}.{area}', p, first.get(g, '-'), []]
            saves = re.findall(r'^SW save (\d+) (\d+) (\d+)', text, re.M)
            snapshots = re.findall(r'START world snapshot (.*)', text)
            data = images.read_bytes()
            assert len(data) == len(saves)*0x1f00 and len(snapshots) == len(saves)
            assert {g for g in first if first[g].endswith(' yes')} <= {g for g, _, _ in saves}
            template = cards[route[0]['id']].read_bytes()
            for k, (g, p, later) in enumerate(saves):
                slot = data[k*0x1f00:(k+1)*0x1f00]
                assert tuple(map(str,slot[0x194:0x196])) == rows[g][1:]
                tag = f'{i}-{g}-{p}-{later}'
                table[i,g][4].append((p,tag))
                if not jobs:
                    bad = bytearray(slot)
                    bad[0x380] ^= 1
                    verdict = load(bad, template, 'bad', 16, snapshots[k])
                    print('PLANTED', verdict)
                    assert verdict.startswith('FAIL bad card')
                jobs.append((tag, pool.submit(probe, tag, slot, template, snapshots[k])))
            print('CUMULATIVE', i, len(seen), len(jobs))
        print('UNENTERED', sorted(universe-seen-installed))
        print('BOOT/INSTALL', sorted(installed-seen))
        print('LIVE WITHOUT SPAWN', sorted(live-seen))
        print('EXTRA', sorted(seen-universe))
        if live-seen != {(0,0)}:
            failures.append('live without spawn')
        failures.extend(tag for tag, job in jobs if not job.result())
    for key, place, spawn, first, tests in table.values():
        print('|', key, '|', place, '|', spawn, '|', first, '|',
              ' / '.join(p+' '+attempts.get(tag,'ERROR') for p,tag in tests) or '-', '|')
    print('SUMMARY', len(route), len(seen), len(jobs), 'failures', failures)
    if failures or not jobs:
        raise SystemExit(1)


def menus():
    import savesum_check
    from test_start_menu_save import disc_walk
    work.mkdir(parents=True)
    os.environ['SW_MENU'] = '1'
    images = work/'images'
    # Save_image_build stores time separately from the game payload. The
    # header shows the time too. Compare the data the loader consumes.
    ranges = [(0x100, 0x101), (0x128, 0x134), (0x184, 0x19b), (0x19c, 0x1a0),
              (0x1c0, 0x1ca), (0x1cc, 0x1d7), (0x1d8, 0x1dd), (0x1de, 0x1e4), (0x200, 0x202),
              (0x204, 0x32c), (0x380, 0x1d00), (0x1d00, 0x1d20), (0x1d40, 0x1e30)]

    def compare(a, b):
        assert len(a) == len(b) == 0x1f00
        assert not savesum_check.wrong_words(a) and not savesum_check.wrong_words(b)
        return [hex(i) for lo, hi in ranges for i in range(lo, hi) if a[i] != b[i]]

    failed = []
    for stage in (4, 14):
        images.write_bytes(b'')
        disc_walk(stage)
        data = images.read_bytes()
        assert len(data) == 3 * 0x1f00, len(data)
        direct = data[-0x1f00:]
        menu = (carddir/f'saveany-{stage}-2.0.mcd').read_bytes()[0x2000:0x3f00]
        assert direct[0x194] == stage
        fault = bytearray(menu)
        fault[0x1c0] ^= 1
        assert compare(menu, savesum_check.seal(fault)) == ['0x1c0']
        print('MENU planted entrance mismatch caught at 0x1c0')
        differences = compare(direct, menu)
        print('MENU', stage, 'different offsets', differences)
        if differences:
            failed.append(stage)
    assert not failed, failed


if __name__ == '__main__':
    {'prepare': prepare, 'chain': main, 'menus': menus}[sys.argv[1]]()
