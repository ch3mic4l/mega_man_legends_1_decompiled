"""Run in a disposable Linux MJS checkout with the disc. See scene-census.md."""
import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from types import SimpleNamespace

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
import statecmp
from pc import release_check as release

ALLOW = ('pass', 'rand_calls', 'playtime', 'msg', 'txt', 'cd')
REQUIRED = set('stage area win x y z chapter pending_chapter flags items save request zenny_check'.split())


def compare(left, right, pacing=False):
    """Only classify a pair with both endpoint observations and all required keys."""
    allow = () if pacing else ALLOW
    tokens = []
    for text in (left, right):
        rows = re.findall(r'^end pass=.*$', text, re.M)
        if len(rows) != 1:
            return 'UNKNOWN missing endpoint'
        fields = statecmp.parse(rows[0])
        need = REQUIRED | ({f'page{i}' for i in range(512)} if pacing else set())
        if not need.issubset(dict(fields)) or any(not k or not v for k, v in fields):
            return 'UNKNOWN incomplete evidence'
        tokens.append(fields)
    c = statecmp.compare(*tokens, allow=allow)
    diff = ','.join(k for k, _, _ in c['differ'] if k in allow) or '-'
    reason = statecmp.verdict(c, allow)
    if not all('\nLOAD 1\n' in t for t in (left, right)):
        return f'UNKNOWN before next load ({reason}, approved {diff})'
    if statecmp.failed(c):
        return f'finding {reason}, approved {diff}'
    return f'PASS approved {diff}'


def link():
    release.build()
    # Reuse the normal linker command, with an independent output and three wrappers.
    command = subprocess.check_output(['ninja', '-f', 'build/pc/build.ninja', '-t', 'commands',
                                       'build/pc/pc_game'], text=True).splitlines()[-1]
    if command.count('-o build/pc/pc_game ') != 1:
        raise ValueError('unexpected pc_game link rule')
    subprocess.run(['gcc', '-O2', '-Wall', '-Werror', '-c', 'tools/pc/scene_probe.c',
                    '-o', 'build/pc/scene_probe.o'], check=True)
    args = ' '.join('-Wl,--wrap=' + fn for fn in
                    ('pc_hook_frame', 'pc_hook_pads_update', 'Scene_check_skip_request'))
    subprocess.run(command.replace('-o build/pc/pc_game ',
                                   f'-o build/pc/scene_probe build/pc/scene_probe.o {args} '),
                   shell=True, check=True)


def trial(program, script, card, visit, arm, timeout, timing='cpu', phase=''):
    cmd = [str(program), *release.gr.disc_args(None, []), '--press-file', str(script),
           '--frames', str(visit[0] + 18002), '--no-card2', '--stage-setup-charge', '--cd-timing', 'cpu']
    if isinstance(card, tuple):
        cmd[cmd.index('--no-card2'):] = ['--card2', str(card[1]), '--card2-scratch', '--no-card1',
                                         '--stage-setup-charge', '--cd-timing', 'cpu']
    else:
        cmd += ['--card1', str(card), '--card1-scratch'] if card else ['--no-card1']
    cmd[cmd.index('--cd-timing') + 1] = timing
    cmd += ['--window'] if arm == 'p' else ['--no-audio']
    if arm in ('p', 'u'):
        cmd += ['--jev-record', '--jev-log', f'build/pc/scene-{arm}.jev']
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', MML_PC_MISSING='abort',
               SCENE_TRIAL=arm + ':' + ':'.join(map(str, visit)), SCENE_PHASE=phase)
    try:
        p = subprocess.run(cmd, env=env, capture_output=True, timeout=timeout, text=True)
    except subprocess.TimeoutExpired:
        return 'timeout'
    if p.returncode:
        stop = re.search(r'^TIMEOUT (\d+) (-?\d+) (\d+) (\d+)$', p.stderr, re.M)
        if p.returncode == 5 and stop:
            return (f'scene timeout ({stop[1]} button passes, decimal mode {stop[2]}, '
                    f'state {stop[3]}/{stop[4]})')
        if p.returncode == 2:
            print(p.stderr[:300], file=sys.stderr)
        return {3: 'prefix mismatch', 4: 'choice', 5: 'scene timeout'}.get(p.returncode, f'exit {p.returncode}')
    return p.stdout


def evaluate(watch, other, arm):
    for label, text in [('watch', watch), (arm, other)]:
        result = re.search(r'^RESULT (\d+) (\d+)$', text, re.M)
        if not result:
            return 'UNKNOWN ' + label + ' ' + (text if '\n' not in text else 'no result')
        if label == 'a':
            request = re.search(r'^REQUEST (\d+)$', text, re.M)
            if not request or not int(request[1]):
                return 'UNKNOWN native gate not reached'
            if int(result[1]) <= int(request[1]):
                return 'UNKNOWN native skip had no effect'
        if label == 'b' and int(result[2]) == 0:
            return 'UNKNOWN no held input'
    verdict = compare(watch, other, arm == 'u')
    if arm == 'a' and (verdict.startswith('PASS ') or verdict.startswith('UNKNOWN before next load')):
        frames = [re.search(r'^end pass=(\d+) ', t, re.M) for t in (watch, other)]
        if not all(frames):
            return 'UNKNOWN incomplete timing'
        if int(frames[1][1]) >= int(frames[0][1]):
            return 'UNKNOWN native skip had no effect'
    return verdict


def start_card(e, entries, folder, token):
    """The card a trial of entry E starts from (always as a scratch card), or None for a new game."""
    parent = e.get('start', 'new_game')
    if parent == 'new_game':
        return None
    if e.get('card') and not e['card'].get('generate'):
        # it saved on into a copy: the copy is still as it was given, and has a name pc_game takes (a -2.0 card's is refused)
        return folder / f'release-{token}-{e["id"]}.mcd'
    card = release.left_card(entries[parent], folder / f'release-{token}-{parent}.mcd')
    # A generator loading card 2 must keep the same slot.
    return ('slot2', card) if e.get('card') and e['card'].get('chain') != 'copy' else card


def run(args):
    link()
    program = ROOT / 'build/pc/scene_probe'
    options = SimpleNamespace(program=program, jobs=args.jobs, timeout=1800, cue=None, chd=None,
                              cd_timing='cpu', stage_setup_charge=True, exe=release.story_card.MAIN_EXE)
    doc, _ = release.load(charged=True)
    if args.pacing_only:
        # Independent machinery check, with no prerequisite card chain.
        entry = next(e for e in doc['milestones'] if e['id'] == 'first-fights')
        script = ROOT / 'build/pc/scene-first.press'
        script.write_text(release.pressscript.format_script(entry['_presses'], min_hold=release.MIN_HOLD))
        trace = subprocess.check_output([str(program), *release.gr.disc_args(None, []),
                                         '--press-file', str(script), '--frames', str(entry['frames']),
                                         '--no-card1', '--no-card2', '--no-audio', '--stage-setup-charge',
                                         '--cd-timing', 'cpu'], text=True)
        frame = int(re.search(r'^VISIT (\d+) 0 1$', trace, re.M)[1])
        result = evaluate(*(trial(program, script, None, (frame, 0, 1), arm, args.timeout)
                            for arm in ('p', 'u')), 'u')
        print('first-fights 00/01', frame, result)
        args.output.write_text(json.dumps(dict(frame=frame, result=result)))
        return 0
    base = ROOT / 'build/pc/release-check'
    old = set(base.glob('run-*'))
    rc = release.run_local(doc, options)
    work, = set(base.glob('run-*')) - old
    results = json.loads((work / 'results.json').read_text())
    entries = {e['id']: e for e in doc['milestones']}
    visits, choices = {}, set()
    for row in results['results']:
        if not row['pass']:
            continue
        name = row['id']
        text = (work / (name + '.log')).read_text()
        for kind, frame, stage, mode in re.findall(r'^(VISIT|CHOICE) (\d+) (\d+) (\d+)$', text, re.M):
            key = f'{int(stage):02x}/{int(mode):02x}'
            if kind == 'CHOICE':
                choices.add(key)
            else:
                visits.setdefault(key, []).append((int(frame), name))
    if not visits:
        raise RuntimeError('no scene visits recorded')
    output = {'summary': results['summary'], 'complete': rc == 0, 'scenes': {}}
    for key in sorted(visits):
        rows = sorted(visits[key])
        output['scenes'][key] = dict(entries=sorted({n for _, n in rows}), choice=key in choices,
                                     sample=rows[0], a='not run', b='not run')
    def save():
        args.output.write_text(json.dumps(output, sort_keys=True, indent=2) + '\n')
    save()

    def pair(key):
        rec = output['scenes'][key]
        frame, name = rec['sample']
        e = entries[name]
        card = start_card(e, entries, ROOT / 'build/pc/cards', work.name)
        visit = (frame, *(int(x, 16) for x in key.split('/')))
        def one(arm, phase=''):
            return trial(program, work / (name + '.press'), card, visit, arm, args.timeout,
                         e.get('cd_timing', 'cpu'), phase)
        watch = one('w')
        trace = re.search(r'^PHASE ((?:[0-9a-f]{4})+)$', watch, re.M)
        if trace:
            native = one('a', trace[1])
            answers = dict(a=evaluate(watch, native, 'a'), b=evaluate(watch, one('b'), 'b'))
            gates = re.search(r'^REQUEST (\d+)\nRESULT (\d+) ', native, re.M)
            if gates:
                answers['gate'] = list(map(int, gates.groups()))
            result = re.search(r'^RESULT \d+ (\d+)$', watch, re.M)
            if result:
                answers['buttons'] = int(result[1])
        else:
            why = evaluate(watch, 'missing phase trace', 'a')
            answers = dict(a=why, b=why)
        if args.pacing == key:
            answers['pacing'] = evaluate(one('p'), one('u'), 'u')
        return key, answers

    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        for key, answers in pool.map(pair, sorted(visits, key=lambda k: min(visits[k]))):
            output['scenes'][key].update(answers)
            print('comparison', key, answers, flush=True)
            save()
    return rc


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path)
    parser.add_argument('--jobs', type=int, choices=range(1, 9), default=8)
    parser.add_argument('--timeout', type=int, default=600)
    parser.add_argument('--pacing', help='also run comparison 1 on stage/mode (hex, e.g. 00/01)')
    parser.add_argument('--pacing-only', action='store_true', help='compare first-fights 00/01 independently')
    sys.exit(run(parser.parse_args()))
