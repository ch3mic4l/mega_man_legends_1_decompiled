#!/usr/bin/env python3
"""Skip cutscene against watching (docs/pc-port/video.md, "Skip cutscene"): each scene is reached by the release check's own replay, then watched by a
scripted reader and, in a second run, skipped after the prompt's hold. Both must end with the same stage, position, money, items, flags, save and
music; counters, random numbers and play time may differ (the user's SKIP-Q1b). Each scene is made a first viewing unless --seen. Needs the disc and builds pc_game.
For 00/01 compare one Start press with the option off and on, from New Game.
--unseen, --times and --endings are about what a skip leaves undrawn (docs/pc-skip.md) and need the build with the Vulkan renderer: make pc-vk-skip."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
from types import SimpleNamespace

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from pc import gpu_run, probe_link, release_check as release  # noqa: E402

EQUAL = 'stage area win x y z yaw chapter pending_chapter hp items save request zenny music flagbits'.split()
# 04/09 (card-road-stage10) is not here: its question comes back after each of the first three choices, so watching it does not end either
SCENES = [('first-fights', '00/01'), ('boss-kattelox', '00/02'), ('boss-kattelox', '00/03'), ('seg_lake_takeoff', '07/24'),
          ('seg_lake_takeoff', '18/30'), ('seg_clozer_boss', '0d/20'), ('seg_clozer_boss', '0b/21'), ('seg_clozer_boss', '0d/22'),
          ('seg_ch9_heal_subcity1', '19/42'), ('card-cityhall-unforged-heal', '06/11'),
          ('card-cityhall-unforged-heal', '06/13'), ('card-earned-woods-license', '06/1a'), ('card-attack', '05/05'),
          ('card-attack', '09/17'), ('card-attack', '03/61'), ('card-attack', '06/0d')]
# whole routes played by their own script, option off against on: what the skip must leave alone. boot: on from the first pass; play: from the first
# walk, for routes that originally needed their Start presses before the first walk
UNTOUCHED = [('boot-title', 'boot'), ('menu-options-cancel', 'boot'), ('reset-attract-second-game', 'play'), ('pause-return', 'play'),
             ('tutorial-question', 'play'), ('death-gameover-title', 'play'), ('city-shop-northgate', 'play'), ('stage06-continue', 'boot'),
             ('death-continue-title', 'play'), ('support-save2', 'boot'), ('seg_lake_battle', 'boot'), ('route-attack_robot1', 'boot'),
             ('seg_maingate_fight', 'boot')]
WRAPS = ('pc_hook_frame', 'pc_input_ok_held', 'pc_input_ok_bits', 'pc_video_present', 'pc_skip_start', 'gpu_select_set_unseen', 'gpu_select_vram',
         'pc_display_rgb', 'pc_video_set_area', 'vkback_read', 'vkback_gp0', 'Scene_draw_step')
SETTLE = 120            # skip_probe.c: passes between the first walk after a scene and its end or the play
PLAY = 600
BLACK_TAIL = 6          # passes: the window stays black for 6 vblanks behind a skip (frontend.c: UNSEEN_BLANK), and a pass is one vblank at the least
MODES = {'original': '0', 'vulkan': '1', 'shadow': '2'}     # GpuSelectMode
ENDINGS = ('over', 'support', 'menu', 'reset', 'off', 'fail', 'quit')
SUPPORT_SCENE = ('card-attack', '03/61')    # the support screen has a place for the player only in the stages the support car comes to
PROGRAM = ROOT / 'build/pc/skip_probe'


def link():
    vulkan = ['-DMML_VK'] if os.environ.get('MML_VK') == '1' else []
    probe_link.link('tools/pc/skip_probe.c', PROGRAM, WRAPS, ['-std=gnu17', '-O2', '-Wall', '-Wextra', '-Werror', '-DVERSION_PC', '-funsigned-char',
                                                             *vulkan, '-Iinclude', '-Isrc/pc/runtime', '-Isrc/pc/gpu', '-Isrc/pc/gpu/vk'])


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


def launch(cmd, env, options):
    """One run of the probe with the renderer asked for: (the process, why it does not count or None)."""
    renderer = getattr(options, 'renderer', None)
    if renderer:
        cmd = [*cmd, '--renderer', renderer]
    p = subprocess.run(cmd, cwd=ROOT, env=gpu_run.child_env(env, cmd), stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=options.timeout,
                       text=True, errors='replace')
    text = p.stdout + '\n' + p.stderr
    if renderer == 'vulkan' and p.returncode == 0:
        ends = re.findall(r'^gpu_select: renderer=(\S+) .*fallbacks=(\d+)$', text, re.M)
        if ends != [('vulkan', '0')] or 'using the standard renderer' in text:
            return p, f'not drawn and shown by the Vulkan renderer to the end: {ends}'
    return p, gpu_run.check_run(text, cmd, f'skip_compare {env.get("SKIP_TRIAL", "")}') if p.returncode == 0 else None


def keep(path):
    """Into the MJS job's folder, which outlives the run."""
    folder = Path('/mjs/jobs') / os.environ.get('MJS_JOB_ID', '-')
    if path.is_file() and folder.is_dir():
        shutil.copyfile(path, folder / path.name)


def route_verdict(off, on, told):
    """PASS: equal in every pass. PROMPT: equal up to a Start press of the route's own in a scene, which the option answers with the prompt."""
    if off == on:
        return 'PASS', ''
    if len(off) != len(on):     # both play the same passes: one of them lost some
        return 'FINDING', f'; {len(off)} and {len(on)} lines'
    first = 1 + next(i for i, (a, b) in enumerate(zip(off, on)) if a != b)
    prompt = int(re.search(r'\bfirst=(\d+)', told)[1])
    return ('PROMPT' if 0 < prompt <= first else 'FINDING'), f'; the first difference is line {first} of {len(off)}'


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
        p, wrong = launch(cmd, env, options)
        if wrong:
            return None, f'{arm}: {wrong}'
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
    if scene == '00/01':
        cmd += ['--option', 'controls.scheme=2.0', '--option', 'game.skip_cutscenes=' + ('on' if skip else 'off')]
        skip = 4 if skip else 3
    elif skip:
        cmd.append('--skip-cutscene')
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', MML_PC_MISSING='abort', SKIP_TRIAL=f'{stage}:{mode}:{int(skip)}:{int(seen)}')
    picture = ROOT / f'build/pc/skip-{work.name}-{stage}{mode}-{int(skip)}.ppm'
    if window:
        env['SKIP_PICTURE'] = str(picture)
    try:
        p, wrong = launch(cmd, env, options)
    except subprocess.TimeoutExpired:
        return 'wall timeout'
    keep(picture)
    if wrong:
        return wrong
    result = parse(p.stdout + '\n' + p.stderr) if p.returncode == 0 else None
    if result is None:
        lines = (p.stdout + '\n' + p.stderr).splitlines()
        told = [line for line in lines if line.startswith(('AT ', 'TIMEOUT', 'pc_game: skip', 'pc_missing', 'ps1'))]
        return f'exit {p.returncode}: ' + '\n    '.join(line[:200] for line in (told or lines)[-30:])
    return result


def windowed(entry, full, options, work, scene, renderer, tag, skip=1, **probe):
    """One windowed run with a renderer; (its output or a reason, the rows of its trace or None). `probe`: more variables of skip_probe.c."""
    scene, _, late = scene.partition('@')
    stage, mode = scene.split('/')
    name = f'skip-{work.name}-{stage}{mode}{late}-{renderer}-{tag}'
    if late:
        probe['SKIP_LATE'] = late
    if options.lens:
        probe['SKIP_LENS'] = '1'
    cmd = playable(full, True)
    cmd[cmd.index('--frames') + 1] = str(entry['frames'] + 45000)
    cmd += ['--window', '--jev-record', '--jev-log', f'build/pc/{name}.jev', '--renderer', renderer] + (['--skip-cutscene'] if skip else [])
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', MML_PC_MISSING='abort', SKIP_TRIAL=f'{stage}:{mode}:{skip}:0', **probe)
    picture, trace = (ROOT / f'build/pc/{name}.{kind}' for kind in ('ppm', 'trace'))
    env['SKIP_PICTURE'] = str(picture)
    if probe.get('SKIP_TRACE'):
        env['SKIP_TRACE'] = str(trace)
    try:
        p = subprocess.run(cmd, cwd=ROOT, env=gpu_run.child_env(env, cmd), stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=options.timeout, text=True, errors='replace')
    except subprocess.TimeoutExpired:
        return 'wall timeout', None
    keep(picture)
    text = p.stdout + '\n' + p.stderr
    if p.returncode == 0:
        why = gpu_run.check_run(text, cmd, name)
        if why:
            return why, None
    result = parse(text) if p.returncode == 0 else None
    if result is None and p.returncode == 0:
        quit_row = re.findall(r'^QUIT flag=(\d)$', text, re.M)
        result = {'QUIT': quit_row[0]} if len(quit_row) == 1 else None
    if result is None:
        return f'exit {p.returncode}: ' + ' / '.join(line[:200] for line in text.splitlines()[-12:]), None
    result['forced'] = re.findall(r'^ENDING (.*)$', text, re.M)
    rows = None
    if trace.is_file():
        rows = [line.split() for line in trace.read_text().splitlines()]
        trace.unlink()
    return result, rows


# a row of the trace: pass, scene, state, show, flag, ram, vram (right of the frame buffers), shown, black, the pictures one by one ('-': black)
PASS, FLAG, RAM, VRAM, SHOWN, BLACK, EACH = 0, 4, 5, 6, 7, 8, 9


def same_passes(a, b, columns):
    """'' when two traces have the same rows in these columns, else the first that differs. A missing, empty or cut trace is a difference."""
    if not a or not b:
        return 'a trace is missing or empty'
    if any(len(row) != 10 for row in a + b):
        return 'a trace has a broken row'
    for i, (x, y) in enumerate(zip(a, b)):
        for name, k in columns.items():
            if x[k] != y[k]:
                return f'{name} differs first in pass {x[PASS]} ({i} after the start of the scene): {x[k]} and {y[k]}'
    return '' if len(a) == len(b) else f'{len(a)} and {len(b)} passes'


def black_while_hidden(run, rows):
    """'' when every picture given out while the flag was on was black, none of them asked for the VRAM or came from the graphics device, and the flag was on and is off."""
    info = run['INFO']
    hidden = [row for row in rows or [] if row[FLAG] == '1']
    if not hidden or info['flags'] == '0' or info['blacks'] == '0':
        return 'nothing was hidden'
    if info['lithidden'] != '0':        # counted at each picture
        return f'{info["lithidden"]} pictures given out while the flag was on were not black'
    # the row of the pass in which the flag goes on also holds the pictures from before it did
    lit = [row[PASS] for before, row in zip(rows, rows[1:]) if before[FLAG] == row[FLAG] == '1' and row[SHOWN] != '0' * 16 and row[BLACK] != '1']
    if lit:
        return f'a picture in pass {lit[0]} was not black'
    if info['blackreads'] != '0':
        return f'{info["blackreads"]} black pictures asked for the VRAM'
    if info['blackdirect'] != '0':
        return f'the window was told to take {info["blackdirect"]} black pictures from the graphics device'
    if info['mode'] == MODES['vulkan'] and info['direct'] == '0':
        return 'no picture of the Vulkan run was taken from the graphics device: the check of the black ones saw nothing'
    return '' if info['flag'] == '0' and rows[-1][FLAG] == '0' else 'the flag is still on at the end'


def after_settling(run, rows):
    """The pictures from the pass the player walks again on."""
    first = int(run['INFO']['began']) + int(run['INFO']['passes'])
    return [row for row in rows if int(row[PASS]) >= first]


def same_pictures(watched, skipped):
    """(passes up to the last one the skipped run's window was still black in and the watched one's was not, '' or the difference behind them).
    A pass that gives no picture, or is black in both, does not end the black start; the first lit picture does. The black time can end between two
    pictures of one pass: then those behind its last black one must be the watched run's, one by one."""
    tail, start = 0, 0
    for i, (a, b) in enumerate(zip(watched, skipped)):
        if b[BLACK] != '1' and b[SHOWN] != '0' * 16:
            seen, given = a[EACH].split(','), b[EACH].split(',')
            dark = next(k for k, picture in enumerate(given) if picture != '-')
            if dark > 0 and len(seen) == len(given) and seen[dark:] == given[dark:]:
                start = i + 1
            break
        if a[SHOWN] != b[SHOWN]:
            tail = i + 1
    if tail > BLACK_TAIL:
        return tail, f'the window stays black for {tail} passes'
    start = max(start, tail)
    return start, same_passes(watched[start:], skipped[start:], {'the window': SHOWN})


RANDOM = 'the random numbers went another way'


AGAIN = (2, 4, 6)       # vblanks the watched scene's first box waits longer, tried in turn


def other_buffer(watched, skipped):
    """The two runs drew into different display buffers when the player walked again. The lower one alone tears a polygon close to the camera (the
    game's own flicker, docs/design-2.0/flicker.md, `wrap`): only a run in the same buffer can say whether the skip changed the picture."""
    return {watched['INFO'].get('lower'), skipped['INFO'].get('lower')} == {'0', '1'}


def same_buffer(again, skipped):
    """Both runs say which buffer, and the same one."""
    return again['INFO'].get('lower') in ('0', '1') and again['INFO']['lower'] == skipped['INFO'].get('lower')


def wants_again(arms):
    """The pictures after watching differ, and they were drawn into the other buffer."""
    if any(isinstance(run, str) or 'INFO' not in run for run, _ in arms.values()):
        return False
    (skip, rows), (watched, seen) = arms['skip'], arms['watched']
    return other_buffer(watched, skip) and same_pictures(after_settling(watched, seen or []), after_settling(skip, rows or []))[1] != ''


def by_chance(why, unlike_drawn, watched, skipped):
    """`why`, or with RANDOM in front when it is not the drawing left out: the same skip with everything drawn gives the same pictures in every pass, and
    the game has asked for more or fewer random numbers than when it was watched, which it may (SKIP-Q1b). Only for a picture that differs."""
    calls = [run['END'].get('rand_calls') for run in (watched, skipped)]
    if not why.startswith('the window differs') or unlike_drawn or None in calls or calls[0] == calls[1]:
        return why
    return f'{RANDOM} ({calls[0]} calls watched, {calls[1]} skipped), and the skip with everything drawn shows the same: {why}'


def unseen(name, scene, runs, lens=False):
    """Rows (what, '' or the difference) for one scene; runs[renderer][arm] = (output, trace), arms skip, drawn (all of it drawn) and watched."""
    out = []
    for renderer, arms in runs.items():
        first = {arm: got for arm, got in arms.items() if arm != 'again'}       # `again` is judged below, where it is used
        bad = next((f'{arm}: {run}' for arm, (run, _) in first.items() if isinstance(run, str) or 'INFO' not in run), None)
        if bad is None:
            bad = next((f'{arm}: the renderer was mode {run["INFO"]["mode"]}' for arm, (run, _) in first.items()
                        if run['INFO']['mode'] != MODES[renderer]), None)
        if bad is None and lens:
            bad = next((f'{arm}: the lens was never drawn' for arm, (run, _) in first.items() if run['INFO']['lens'] == '0'), None)
        if bad is not None:
            return [*out, (f'{renderer}: the runs', bad)]
        (skip, rows), (_, drawn), (watched, seen) = arms['skip'], arms['drawn'], arms['watched']
        unlike = same_passes(rows, drawn, {'flag': FLAG, 'memory': RAM, 'VRAM': VRAM, 'the window': SHOWN})
        out.append((f'{renderer}: drawing left out against all drawn, memory, VRAM and window in every pass of {len(rows or [])}'
                    f' ({skip["INFO"]["uploads"]} uploads while hidden)', unlike))
        out.append((f'{renderer}: black while it runs, no VRAM asked for, the flag off again', black_while_hidden(skip, rows)))
        verdict, detail = judge(watched, skip)
        out.append((f'{renderer}: watched against skipped, how the scene ends', '' if verdict == 'PASS' else detail))
        tail, why = same_pictures(after_settling(watched, seen or []), after_settling(skip, rows or []))
        note = ''
        if why and 'again' in arms:     # the scene watched once more, a little longer: the same buffer as the skip, and all the rest as strict
            again, seen = arms['again']
            if isinstance(again, str) or 'INFO' not in again or not same_buffer(again, skip) or judge(again, skip)[0] != 'PASS' \
                    or again['INFO']['mode'] != MODES[renderer] or (lens and again['INFO']['lens'] == '0'):
                why += f'; watched again for the same display buffer: {again if isinstance(again, str) else "not in it, or not the same run"}'
            else:
                watched, note = again, f' (watched again to end in the same display buffer; in the other one {why})'
                tail, why = same_pictures(after_settling(again, seen or []), after_settling(skip, rows or []))
        out.append((f'{renderer}: watched against skipped, the pictures of {SETTLE} passes and {PLAY} of play, but for {tail} still black at the start{note}',
                    by_chance(why, unlike, watched, skip)))
    if 'original' in runs and 'vulkan' in runs:
        out.append(('original against vulkan, the skip, memory in every pass',
                    same_passes(runs['original']['skip'][1], runs['vulkan']['skip'][1], {'flag': FLAG, 'memory': RAM})))
    return out


def against_drawn(rows, drawn):
    why = same_passes(rows, drawn, {'flag': FLAG, 'memory': RAM, 'VRAM': VRAM, 'the window': SHOWN})
    return f'against all drawn: {why}' if why else ''


def black_after(run, rows):
    """Passes from a forced ending to the first picture that is not black (None: none came). The run with everything drawn waits as long, so the
    comparison with it cannot see a window that stays black too long: this is printed for the reader."""
    at = int(re.search(r'at pass (\d+)', run['forced'][0])[1])
    return next((int(row[PASS]) - at for row in rows if int(row[PASS]) > at + 1 and row[SHOWN] != '0' * 16 and row[BLACK] == '0'), None)


def ending_verdict(how, run, rows, drawn):
    """'' when the skip had begun, was made to end that way, and left the flag off with the picture back, and every pass is as in `drawn`: the trace
    of the same run with everything drawn."""
    if isinstance(run, str):
        return run
    if len(run['forced']) != 1 or not run['forced'][0].startswith(how + ' ') or not run['forced'][0].endswith('flag 1'):
        return 'the ending was not forced while the flag was on'
    if how == 'quit':
        return ''       # the process ends with the flag on: nothing is left that could draw
    at = int(re.search(r'at pass (\d+)', run['forced'][0])[1])
    later = [row for row in rows or [] if int(row[PASS]) > at]
    if how == 'fail':   # the skip goes on, on the original renderer, and ends as ever
        if run['INFO']['mode'] != '0':
            return 'the Vulkan renderer did not stop'
        hidden = [i for i, row in enumerate(later) if row[FLAG] == '1']
        if not hidden:
            return 'nothing was hidden after the failure'
        if run['INFO']['flag'] != '0' or later[-1][FLAG] != '0':
            return 'the flag stayed on'
        if not any(row[SHOWN] != '0' * 16 and row[BLACK] == '0' for row in later[hidden[-1] + 1:]):
            return 'no picture came back'
        return against_drawn(rows, drawn)
    on = [row[PASS] for row in later[2:] if row[FLAG] == '1']
    if not later or on or run['INFO']['flag'] != '0':
        return f'the flag was on in pass {on[0] if on else "?"}, {len(on)} passes after the ending'
    if not any(row[SHOWN] != '0' * 16 and row[BLACK] == '0' for row in later):
        return 'no picture came back'
    return against_drawn(rows, drawn)


def opening(off, on):
    for enabled, run in enumerate((off, on)):
        if isinstance(run, str):
            return 'UNKNOWN', run
        info = run['INFO']
        if info['installed'] != str(enabled) or info['prompts'] != '0' or info['skipped'] != '0' or run['log']:
            return 'FINDING', f'option {enabled}: unexpected installation, prompt or skip'
        start, fade = int(info['start']), int(info['fade'])
        if not (0 < start < fade <= start + 4):
            return 'FINDING', f'option {enabled}: Start at {start}, no immediate fade ({fade})'
    diff = differences(off, on)
    if off['END'] != on['END'] or off['INFO']['fade'] != on['INFO']['fade']:
        diff.append('different end state or fade pass')
    return ('FINDING', '; '.join(diff)) if diff else ('PASS', 'one Start, equal with option off and on')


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


def prepare(names, jobs, timeout, program=PROGRAM):
    """The start cards the routes need, made by pc_game itself, and each route's command for `program`: (entries, options, work, commands)."""
    doc, _ = release.load(charged=True)
    entries = {e['id']: e for e in doc['milestones']}
    options = SimpleNamespace(program=program, jobs=jobs, timeout=timeout, cue=None, chd=None, cd_timing='cpu', stage_setup_charge=True,
                              exe=release.story_card.MAIN_EXE)
    producers = closure(doc, names)
    base = ROOT / 'build/pc/release-check'
    parents = SimpleNamespace(**{**vars(options), 'program': ROOT / 'build/pc/pc_game'})
    if producers:
        made = []
        if release.run_local({**doc, 'milestones': producers}, parents, made):
            raise RuntimeError(f'a start card is not to be trusted: {made[0]}/results.json')
        work, = made
    else:
        base.mkdir(parents=True, exist_ok=True)
        work = Path(tempfile.mkdtemp(prefix=f'run-{program.name}-', dir=base))
    cards = {e['id']: ROOT / f'build/pc/cards/release-{work.name}-{e["id"]}.mcd' for e in doc['milestones']}
    # built once, before the runs that share it start: each call writes the route's input script again
    return entries, options, work, {name: route_command(entries[name], entries, options, work, cards) for name in dict.fromkeys(names)}


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--scene', action='append', metavar='MILESTONE:STAGE/MODE', help='instead of the built-in list; repeatable. With --unseen,\n'
                    '--times and --endings also STAGE/MODE@N: the skip is asked for N vblanks after the scene began')
    ap.add_argument('--windowed', action='store_true', help='skip each scene once more in a (dummy) window, paced and with a sound device')
    ap.add_argument('--seen', action='store_true', help="set each scene's seen flag first: only proven repeats use the game's own skip")
    ap.add_argument('--let-go', action='store_true', help='each scene once more: OK held for two seconds and let go, then watched')
    ap.add_argument('--untouched', nargs='*', metavar='MILESTONE', help='instead: whole routes with menus, shop, saves, fights, title and demo, option\n'
                    'off against on; all of the list, or the ones named')
    ap.add_argument('--renderer', choices=('vulkan',), help='every compared run on this renderer (needs `make pc-vk-sdk` and a Vulkan driver)')
    ap.add_argument('--unseen', action='store_true', help='instead: what a skip leaves undrawn, original and Vulkan: the skip against the same skip with\n'
                    'everything drawn and against watching, pass by pass, and 600 passes of play after each')
    ap.add_argument('--times', action='store_true', help='instead: each scene skipped in the original, Vulkan and shadow mode, one after the other, and where the time goes')
    ap.add_argument('--endings', action='store_true', help='instead: the skip of each scene made to end in every other way, original and Vulkan')
    ap.add_argument('--ending-at', type=int, default=60, metavar='N', help='with --endings: N passes after the skip began (default 60)')
    ap.add_argument('--lens', action='store_true', help='with --unseen: the effect that samples the picture drawn in every pass of the scene and after it')
    ap.add_argument('--jobs', type=int, default=8)
    ap.add_argument('--timeout', type=float, default=1800)
    a = ap.parse_args(argv)
    scenes = [tuple(s.split(':')) for s in a.scene] if a.scene else SCENES
    if not a.untouched and (a.unseen or a.times or a.endings or a.let_go):
        if a.scene and any(scene.partition('@')[0] == '00/01' for _, scene in scenes):
            ap.error('00/01 has no hold or hidden run')
        scenes = [item for item in scenes if item[1] != '00/01']
    if any('@' in scene for _, scene in scenes) and not (a.unseen or a.times or a.endings):
        ap.error('--scene with @N needs --unseen, --times or --endings')
    if a.lens and not a.unseen:
        ap.error('--lens needs --unseen')
    if a.unseen or a.times or a.endings:        # they start their windowed runs by themselves, some of them made to leave the renderer
        if a.renderer:
            ap.error('--unseen, --times and --endings choose their renderers themselves: no --renderer')
        if gpu_run.CARD in os.environ and (a.times or a.endings):
            ap.error('--times and --endings do not run on the card: timing or intentional renderer loss')
    if a.renderer:
        os.environ['MML_VK'] = '1'      # link() configures and builds pc_game itself: without this, one that has no Vulkan renderer
    link()
    if a.untouched is not None:
        scenes = [row for row in UNTOUCHED if not a.untouched or row[0] in a.untouched]
        if len(scenes) != len(a.untouched or UNTOUCHED):
            ap.error('--untouched: not in the list')
    ended = [*scenes, *([SUPPORT_SCENE] if a.endings and SUPPORT_SCENE not in scenes else [])]
    entries, options, work, commands = prepare([name for name, _ in ended], a.jobs, a.timeout)
    options.lens = a.lens
    options.renderer = a.renderer

    if a.untouched is not None:
        bad = 0
        with ThreadPoolExecutor(max_workers=max(1, a.jobs // 2)) as pool:
            verdicts = pool.map(lambda item: untouched(entries[item[0]], commands[item[0]], options, work, item[1]), scenes)
            for (name, _), (verdict, detail) in zip(scenes, verdicts):
                bad += verdict not in ('PASS', 'PROMPT')
                print(f'skip_compare: {verdict} untouched {name}: {detail}', flush=True)
        return 1 if bad else 0

    if a.times:
        bad = 0
        for name, scene in scenes:
            for renderer in MODES:
                for arm, probe in (('skip', {}), ('drawn', {'SKIP_DRAW': '1'})):
                    if arm == 'drawn' and renderer == 'shadow':
                        continue        # it draws everything anyway
                    run, _ = windowed(entries[name], commands[name], options, work, scene, renderer, arm, **probe)
                    good = not isinstance(run, str) and run['log'] and run['INFO']['mode'] == MODES[renderer]
                    bad += not good
                    print(f'skip_compare: TIME {scene} ({name}) {renderer} {arm}: {json.dumps(run["INFO"]) if good else run}', flush=True)
                    for line in run['log'] if good else []:
                        print(f'  {line}', flush=True)
        return 1 if bad else 0

    if a.endings:
        def ending(item):
            (name, scene), renderer, how, draw = item
            return windowed(entries[name], commands[name], options, work, scene, renderer, how + '-drawn' * draw, SKIP_ENDING=how, SKIP_ENDING_AT=str(a.ending_at), SKIP_TRACE='1',
                            **({'SKIP_DRAW': '1'} if draw else {}))
        todo = [(s, r, how) for s in scenes for r in ('original', 'vulkan') for how in ENDINGS if (r, how) != ('original', 'fail') and how != 'support']
        todo += [(SUPPORT_SCENE, r, 'support') for r in ('original', 'vulkan')]
        bad = 0
        with ThreadPoolExecutor(max_workers=max(1, a.jobs)) as pool:
            runs = pool.map(ending, [(*item, draw) for item in todo for draw in (0, 1)])
            for ((name, scene), renderer, how), (run, rows), (_, drawn) in zip(todo, runs, runs):
                why = ending_verdict(how, run, rows, drawn)
                bad += why != ''
                print(f'skip_compare: {"FINDING" if why else "PASS"} {scene} ({name}) {renderer} ending {how}: {why or "quit with it on" * (how == "quit") or f"the flag is off, the picture is back, {len(rows)} passes as with all drawn, the first picture {black_after(run, rows)} passes after it"}'
                      f' {run if isinstance(run, str) else run.get("forced")}', flush=True)
        return 1 if bad else 0

    if a.unseen:
        arms = {'skip': (1, {}), 'drawn': (1, {'SKIP_DRAW': '1'}), 'watched': (0, {})}

        def one(item):
            (name, scene), renderer, arm = item
            skip, probe = arms[arm]
            return windowed(entries[name], commands[name], options, work, scene, renderer, arm, skip, SKIP_TRACE='1', SKIP_PLAY=str(PLAY), **probe)
        todo = [(s, r, arm) for s in scenes for r in ('original', 'vulkan') for arm in arms]
        bad = 0
        with ThreadPoolExecutor(max_workers=max(1, a.jobs)) as pool:
            done = dict(zip(todo, pool.map(one, todo)))

            def once_more(item):
                (name, scene), renderer = item
                run = 'not tried', None
                for wait in AGAIN:
                    run = windowed(entries[name], commands[name], options, work, scene, renderer, f'again{wait}', 0, SKIP_TRACE='1', SKIP_PLAY=str(PLAY), SKIP_WAIT=str(wait))
                    if not isinstance(run[0], str) and same_buffer(run[0], done[(name, scene), renderer, 'skip'][0]):
                        break
                return run
            torn = [(s, r) for s in scenes for r in ('original', 'vulkan') if wants_again({arm: done[s, r, arm] for arm in arms})]
            again = dict(zip(torn, pool.map(once_more, torn)))
        for name, scene in scenes:
            runs = {r: {arm: done[(name, scene), r, arm] for arm in arms} for r in ('original', 'vulkan')}
            for r in runs:
                if ((name, scene), r) in again:
                    runs[r]['again'] = again[(name, scene), r]
            for what, why in unseen(name, scene, runs, a.lens):
                chance = why.startswith(RANDOM)
                bad += why != '' and not chance
                print(f'skip_compare: {"DIFFERS" if chance else "FINDING" if why else "PASS"} {scene} ({name}) {what}{": " + why if why else ""}', flush=True)
            for renderer, by_arm in runs.items():
                for arm, (run, _) in by_arm.items():
                    if not isinstance(run, str):
                        print(f'  {renderer} {arm}: {json.dumps(run["INFO"])}', flush=True)
        uploads = sum(int(run['INFO']['uploads']) for (_, _, arm), (run, _) in done.items() if arm == 'skip' and not isinstance(run, str) and 'INFO' in run)
        if uploads == 0:
            print('skip_compare: FINDING no scene of this run uploads anything while hidden: that uploads go on is not shown', flush=True)
        return 1 if bad or uploads == 0 else 0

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
                verdict, detail = opening(watched, skipped) if scene == '00/01' else judge(watched, skipped, kind == 'let go')
                bad += verdict != 'PASS'
                print(f'skip_compare: {verdict} {scene} ({name}, {kind}): {detail}')
                labels = ('off', 'on') if scene == '00/01' else ('watched', 'skipped')
                for label, run in zip(labels, (watched, skipped)):
                    if not isinstance(run, str):
                        print(f'  {label}: {json.dumps(run["INFO"])}')
                        for line in run['log']:
                            print(f'  {label}: {line}')
                sys.stdout.flush()
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
