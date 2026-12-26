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
    feature = 'src/pc/features/start_menu_save.c'
    insert(feature, 'placed = 1;', 'placed = 1; extern void sweep_spawn(void); sweep_spawn();')
    with open(feature, 'a') as dest:
        dest.write(Path('tests/save_sweep.inc').read_text())
    marker = 'if ((Pad_state_port1_edge & 8) || D_800C0C24 == 0xFF)'
    insert('src/main/game_states.c', marker, 'extern void sweep_gate(void); sweep_gate(); ' + marker)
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


def load(slot, template, direction=16):
    card = carddir / 'probe.mcd'
    data = bytearray(template)
    assert len(data) == 131072 and len(slot) == 0x1f00
    data[0x2000:0x3f00] = slot
    card.write_bytes(data)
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
    loaded = re.findall(r'START world loaded (.*)', log)
    if proc.returncode or len(end) != 1 or len(loaded) != 1:
        return f'FAIL exit={proc.returncode} end={end} loaded={len(loaded)} ' + log[-450:].replace('\n', ' ')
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
    for key, val in expected.items():
        if fields[key] != val:
            issues.append(f'{key}={val}/{fields[key]}')
    if tuple(map(int, fields['pose'].split(',')[::2])) != xyz[::2]:
        issues.append('pose=' + fields['pose'])
    return ('FAIL ' + ' '.join(issues) if issues else 'PASS') + f' {opened}/{back}/{stop}'


def main():
    work.mkdir(parents=True)
    carddir.mkdir(parents=True, exist_ok=True)
    route = chain()
    print('chain', len(route), sum(e['frames'] for e in route))
    a = SimpleNamespace(program=program, cue=None, chd=None, cd_timing='cpu', timeout=1800)
    cards = {e['id']: carddir / (e['id']+'.mcd') for e in route if e.get('card')}
    images = work/'images'
    images.touch()
    with rc.gr.smoke.terminate_guard() as guard:
        for i, e in enumerate(route):
            result = rc.run_one(e, a, work, cards, guard)
            print(i, e['id'], e['frames'], result['seconds'], result['detail'])
            text = (work/(e['id']+'.log')).read_text()
            print(*re.findall('^SW .*', text, re.M), sep='\n')
            if not result['pass']:
                raise RuntimeError(text[-1200:])
            if images.stat().st_size:
                template = cards[route[0]['id']].read_bytes()
                slot = images.read_bytes()[:0x1f00]
                start = time.monotonic()
                result = load(slot, template)
                print('pilot', result, time.monotonic()-start)
                if not result.startswith('PASS'):
                    raise RuntimeError(result)
                break


if __name__ == '__main__':
    prepare() if sys.argv[1] == 'prepare' else main()
