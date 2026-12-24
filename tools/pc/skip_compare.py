#!/usr/bin/env python3
"""Skip cutscene against watching (docs/pc-port.md, "Skip cutscene"): each scene is reached by the release check's own replay, then watched by a
scripted reader and, in a second run, skipped after the prompt's hold. Both must end with the same stage, position, money, items, flags, save and
music; counters, random numbers and play time may differ (the user's SKIP-Q1b). Each scene is made a first viewing unless --seen. Needs the disc and builds pc_game."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
from types import SimpleNamespace

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from pc import release_check as release  # noqa: E402

EQUAL = 'stage area win x y z yaw chapter pending_chapter hp items save request zenny music flagbits'.split()
# 04/09 (card-road-stage10) is not here: its question comes back after each of the first three choices, so watching it does not end either
SCENES = [('first-fights', '00/01'), ('boss-kattelox', '00/02'), ('boss-kattelox', '00/03'), ('seg_lake_takeoff', '07/24'),
          ('seg_lake_takeoff', '18/30'), ('seg_clozer_boss', '0d/20'), ('seg_clozer_boss', '0b/21'), ('seg_clozer_boss', '0d/22'),
          ('seg_ch9_heal_subcity1', '19/42'), ('card-cityhall-unforged-heal', '06/11'),
          ('card-cityhall-unforged-heal', '06/13'), ('card-earned-woods-license', '06/1a'), ('card-attack', '05/05'),
          ('card-attack', '09/17'), ('card-attack', '03/61'), ('card-attack', '06/0d')]
# whole routes played by their own script, option off against on: what the skip must leave alone. boot: on from the first pass; play: from the first
# walk, for the routes that press Start in the opening (which now asks for the prompt)
UNTOUCHED = [('boot-title', 'boot'), ('menu-options-cancel', 'boot'), ('reset-attract-second-game', 'play'), ('pause-return', 'play'),
             ('tutorial-question', 'play'), ('death-gameover-title', 'play'), ('city-shop-northgate', 'play'), ('stage06-continue', 'boot'),
             ('death-continue-title', 'play'), ('support-save2', 'boot'), ('seg_lake_battle', 'boot'), ('route-attack_robot1', 'boot'),
             ('seg_maingate_fight', 'boot')]
WRAPS = ('pc_hook_frame', 'pc_input_ok_held', 'pc_input_ok_bits', 'pc_video_present', 'pc_skip_start')
PROGRAM = ROOT / 'build/pc/skip_probe'


def link():
    release.build()
    lines = subprocess.check_output(['ninja', '-f', 'build/pc/build.ninja', '-t', 'commands', 'build/pc/pc_game'], cwd=ROOT, text=True)
    command = lines.splitlines()[-1]
    if command.count('-o build/pc/pc_game ') != 1:
        raise ValueError('unexpected pc_game link rule')
    subprocess.run(['gcc', '-std=gnu17', '-O2', '-Wall', '-Wextra', '-Werror', '-DVERSION_PC', '-funsigned-char', '-Iinclude', '-Isrc/pc/runtime',
                    '-c', 'tools/pc/skip_probe.c', '-o', 'build/pc/skip_probe.o'], cwd=ROOT, check=True)
    wraps = ' '.join('-Wl,--wrap=' + w for w in WRAPS)
    subprocess.run(command.replace('-o build/pc/pc_game ', f'-o build/pc/skip_probe build/pc/skip_probe.o {wraps} '), shell=True, cwd=ROOT,
                   check=True)


def parse(text):
    out = {}
    for name in ('END', 'INFO'):
        rows = re.findall(rf'^{name} (.*)$', text, re.M)
        if len(rows) != 1:
            return None
        out[name] = dict(field.split('=', 1) for field in rows[0].split())
    out['log'] = re.findall(r'^pc_game: skip: (.*)$', text, re.M)
    return out


def flag_numbers(a, b):
    """The numbers of the story flags that differ (Sce_flag_test: byte n >> 3, bit from the top)."""
    left, right = bytes.fromhex(a), bytes.fromhex(b)
    return [f'{i * 8 + k:03x}' for i in range(len(left)) for k in range(8) if (left[i] ^ right[i]) & (0x80 >> k)]


def differences(watched, skipped):
    a, b = watched['END'], skipped['END']
    out = []
    for key in EQUAL:
        if key not in a or key not in b:
            out.append(f'{key}: missing')
        elif a[key] != b[key]:
            out.append('flags ' + ','.join(flag_numbers(a[key], b[key])) if key == 'flagbits' else f'{key}: {a[key]} watched, {b[key]} skipped')
    return out


def playable(full, window=False):
    """The route's command without its card saves and its state log."""
    cmd, drop = [], 0
    for word in full:
        if drop == 'card':      # a route that saves on into a copy of its start card: play from the copy
            cmd += ['--card1', word, '--card1-scratch']
            drop = 0
        elif drop:
            drop -= 1
        elif word == '--save-card-from':
            drop = 'card'
        elif word == '--save-at':
            drop = 2
        elif word.startswith(('--save-', '--jev-')):
            drop = 1
        elif not (window and word == '--no-audio'):
            cmd.append(word)
    if not any(w.startswith('--card1') or w == '--no-card1' for w in cmd):
        cmd.append('--no-card1')
    return cmd


def route_command(e, entries, options, work, cards):
    """The release check's own command for entry E, from the card its parent left (CARDS: entry -> the card file the release check names)."""
    parent = e.get('start', 'new_game')
    if parent != 'new_game':
        cards = {**cards, parent: release.left_card(entries[parent], cards[parent])}
    return release.command(e, options, work, cards)


def keep(path):
    """Into the MJS job's folder, which outlives the run."""
    folder = Path('/mjs/jobs') / os.environ.get('MJS_JOB_ID', '-')
    if path.is_file() and folder.is_dir():
        shutil.copyfile(path, folder / path.name)


def route_verdict(off, on, told):
    """PASS: equal in every pass. PROMPT: equal up to a Start press of the route's own in a scene, which the option answers with the prompt."""
    if off == on:
        return 'PASS', ''
    first = 1 + next((i for i, (a, b) in enumerate(zip(off, on)) if a != b), min(len(off), len(on)))
    prompt = int(re.search(r'\bfirst=(\d+)', told)[1])
    return ('PROMPT' if 0 < prompt <= first else 'FINDING'), f'; the first difference is line {first} of {len(off)} and {len(on)}'


def untouched(entry, full, options, work, since):
    """The whole route, off and on: (verdict, detail)."""
    def one(arm):
        log = Path(f'build/pc/skip-{work.name}-{entry["id"]}-{arm}.jev')
        cmd = playable(full)
        if '--card1' in cmd and '--card1-scratch' not in cmd:   # a route that saves on into its card: a copy for each run
            at = cmd.index('--card1') + 1
            card = Path(cmd[at])
            cmd[at] = str(card.with_name(f'{card.stem}-{arm}.mcd'))
            shutil.copyfile(card, cmd[at])
        cmd += ['--skip-cutscene', '--jev-log', str(log), '--jev-from', '1', '--jev-step', '1']
        env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', MML_PC_MISSING='abort', SKIP_TRIAL='idle:' + arm)
        p = subprocess.run(cmd, cwd=ROOT, env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=options.timeout, text=True, errors='replace')
        idle = re.findall(r'^IDLE (.*)$', p.stdout, re.M)
        if p.returncode != 0 or len(idle) != 1:
            return None, f'{arm}: exit {p.returncode}: ' + (p.stdout + p.stderr)[-600:]
        rows = (ROOT / log).read_bytes().splitlines()
        (ROOT / log).unlink()
        return rows, idle[0]

    with ThreadPoolExecutor(max_workers=2) as inner:
        logs, told = zip(*inner.map(one, ('off', since)))
    if None in logs:
        return 'UNKNOWN', ' / '.join(told)
    verdict, detail = route_verdict(*logs, told[1])
    return verdict, f'{len(logs[0])} passes, on from {since}: {told[1]}{detail}'


def replay(entry, full, options, work, scene, seen, skip, window=False):
    """One run up to the end of the scene; its output, or a one-line reason."""
    stage, mode = scene.split('/')
    cmd = playable(full, window)
    cmd[cmd.index('--frames') + 1] = str(entry['frames'] + 45000)
    if window:
        cmd += ['--window', '--jev-record', '--jev-log', f'build/pc/skip-{work.name}-{stage}{mode}-{int(skip)}.jev']
    if skip:
        cmd.append('--skip-cutscene')
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', MML_PC_MISSING='abort', SKIP_TRIAL=f'{stage}:{mode}:{int(skip)}:{int(seen)}')
    picture = ROOT / f'build/pc/skip-{stage}{mode}-{int(skip)}.ppm'
    if window:
        env['SKIP_PICTURE'] = str(picture)
    try:
        p = subprocess.run(cmd, cwd=ROOT, env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=options.timeout, text=True,
                           errors='replace')
    except subprocess.TimeoutExpired:
        return 'wall timeout'
    keep(picture)
    result = parse(p.stdout + '\n' + p.stderr) if p.returncode == 0 else None
    if result is None:
        lines = (p.stdout + '\n' + p.stderr).splitlines()
        told = [line for line in lines if line.startswith(('AT ', 'TIMEOUT', 'pc_game: skip', 'pc_missing', 'ps1'))]
        return f'exit {p.returncode}: ' + '\n    '.join(line[:200] for line in (told or lines)[-30:])
    return result


def judge(watched, skipped, let_go=False):
    """(verdict, detail): PASS, FINDING for a difference, UNKNOWN when a run did not get there or nothing was skipped."""
    for name, run in (('watched', watched), ('skipped', skipped)):
        if isinstance(run, str):
            return 'UNKNOWN', f'{name}: {run}'
    if let_go and (skipped['log'] or skipped['INFO']['skipped'] != '0'):
        return 'FINDING', 'skipped although OK was let go'
    if not let_go and (not skipped['log'] or skipped['INFO']['skipped'] == '0'):
        return 'UNKNOWN', 'nothing was skipped'
    if any('GAVE UP' in line for line in skipped['log']):
        return 'FINDING', 'the skip gave up'
    diff = differences(watched, skipped)
    return ('FINDING', '; '.join(diff)) if diff else ('PASS', 'equal')


def closure(doc, names):
    entries = {e['id']: e for e in doc['milestones']}
    wanted = set()
    for name in names:
        parent = entries[name].get('start', 'new_game')
        while parent != 'new_game' and parent not in wanted:
            wanted.add(parent)
            parent = entries[parent].get('start', 'new_game')
    return [e for e in doc['milestones'] if e['id'] in wanted]


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--scene', action='append', metavar='MILESTONE:STAGE/MODE', help='instead of the built-in list; repeatable')
    ap.add_argument('--windowed', action='store_true', help='skip each scene once more in a (dummy) window, paced and with a sound device')
    ap.add_argument('--seen', action='store_true', help="set each scene's seen flag first: a seen scene uses the game's own skip")
    ap.add_argument('--let-go', action='store_true', help='each scene once more: OK held for two seconds and let go, then watched')
    ap.add_argument('--untouched', nargs='*', metavar='MILESTONE', help='instead: whole routes with menus, shop, saves, fights, title and demo, option\n'
                    'off against on; all of the list, or the ones named')
    ap.add_argument('--jobs', type=int, default=8)
    ap.add_argument('--timeout', type=float, default=1800)
    a = ap.parse_args(argv)
    scenes = [tuple(s.split(':')) for s in a.scene] if a.scene else SCENES
    link()
    doc, _ = release.load(charged=True)
    entries = {e['id']: e for e in doc['milestones']}
    options = SimpleNamespace(program=PROGRAM, jobs=a.jobs, timeout=a.timeout, cue=None, chd=None, cd_timing='cpu', stage_setup_charge=True,
                              exe=release.story_card.MAIN_EXE)
    if a.untouched is not None:
        scenes = [row for row in UNTOUCHED if not a.untouched or row[0] in a.untouched]
        if len(scenes) != len(a.untouched or UNTOUCHED):
            ap.error('--untouched: not in the list')
    producers = closure(doc, [name for name, _ in scenes])
    base = ROOT / 'build/pc/release-check'
    before = set(base.glob('run-*'))
    parents = SimpleNamespace(**{**vars(options), 'program': ROOT / 'build/pc/pc_game'})
    if producers:
        release.run_local({**doc, 'milestones': producers}, parents)
        work, = set(base.glob('run-*')) - before
    else:
        work = base / f'run-skip{os.getpid()}'
        work.mkdir(parents=True)
    cards = {e['id']: ROOT / f'build/pc/cards/release-{work.name}-{e["id"]}.mcd' for e in doc['milestones']}
    # built once, before the runs that share it start: each call writes the route's input script again
    commands = {name: route_command(entries[name], entries, options, work, cards) for name in dict.fromkeys(name for name, _ in scenes)}

    if a.untouched is not None:
        bad = 0
        with ThreadPoolExecutor(max_workers=max(1, a.jobs // 2)) as pool:
            verdicts = pool.map(lambda item: untouched(entries[item[0]], commands[item[0]], options, work, item[1]), scenes)
            for (name, _), (verdict, detail) in zip(scenes, verdicts):
                bad += verdict not in ('PASS', 'PROMPT')
                print(f'skip_compare: {verdict} untouched {name}: {detail}', flush=True)
        return 1 if bad else 0

    def pair(item):
        name, scene = item
        arms = [(False, False), (True, False)] + ([(True, True), (False, True)] if a.windowed else [])
        if a.let_go:
            arms.append((2, False))
        with ThreadPoolExecutor(max_workers=len(arms)) as inner:
            watched, *rest = inner.map(lambda arm: replay(entries[name], commands[name], options, work, scene, a.seen, *arm), arms)
        return name, scene, [('headless', watched, rest[0]), *([('windowed', rest[2], rest[1])] if a.windowed else []),
                             *([('let go', watched, rest[-1])] if a.let_go else [])]

    bad = 0
    with ThreadPoolExecutor(max_workers=max(1, a.jobs // 2)) as pool:
        for name, scene, pairs in pool.map(pair, scenes):
            for kind, watched, skipped in pairs:
                verdict, detail = judge(watched, skipped, kind == 'let go')
                bad += verdict != 'PASS'
                print(f'skip_compare: {verdict} {scene} ({name}, {kind}): {detail}')
                for label, run in (('watched', watched), ('skipped', skipped)):
                    if not isinstance(run, str):
                        print(f'  {label}: {json.dumps(run["INFO"])}')
                        for line in run['log']:
                            print(f'  {label}: {line}')
                sys.stdout.flush()
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
