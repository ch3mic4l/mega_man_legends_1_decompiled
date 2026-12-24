#!/usr/bin/env python3
"""Replay the documented PC release milestones; no window, real user card, or implicit CD timing.

`make release-check` builds only pc_game; --farm builds/runs it in one isolated farm job.
Expected facts and their provenance live in config/release_milestones.yaml. Output and
fresh cards stay in a unique build/pc/release-check directory. Exit 0 all pass, 1 failed
milestone, 2 setup error. A new lane6 route warns until its documented expectation exists.
"""
import argparse
from concurrent.futures import FIRST_COMPLETED, ThreadPoolExecutor, wait
import hashlib
import json
import math
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import time

import yaml

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import game_run as gr
import pressscript
import savesum_check
import story_card

CONFIG = 'config/release_milestones.yaml'
# m7-cdcharge1: with the stage set-up charge (the default since 2026-12-01, m7-cdcharge5), the entries this file holds replace the
# manifest's entries of the same id (the routes re-rooted under the charge); --no-stage-setup-charge (the pre-2026-12-01 default) never
# reads it.
CHARGED = 'config/release_charged.yaml'
# press files no entry replays, kept as history with a reason each (m7-relcover2): no warning for them
RETAINED = 'config/release_retained.yaml'
# The manifest's scripts are played by pc_game only, whose --press-file takes a 1-pass hold (m7-pcplay7's hand-placed `UP,3` is in the
# routes after flutter2); the Redux pad's 4-pass minimum is the cross-checks' rule, not this tool's (m7-pcplay12).
MIN_HOLD = 1
FACTS = set('chapter pending_chapter stage win x y z yaw hp gmode mode msg ask sel txt stun lock fire rand_calls area step flag0 flag4 flag605 flag606 flag608 flag609 flag7e1 flag1a title flag21 flag44 flag53 flag534 flag535 flag536 flag49 flag607 flag2a flag44b flag563 flag4c8 wsel flag604 flag521 jump flag53d boat_hp boat_max zenny_raw buster_attack buster_energy buster_range buster_rapid part0 part1 part2 flag50b flag50d flag50f hp_max flag523 flag537 flag538 flag539 sp_energy flag68 flag618 canteen canteen_max units5 units6 wrcut flag36 flag37 flag549 flag7e4'.split())
SAMPLE = re.compile(r'^S (.*)$', re.M)
STAGE_VISIT = re.compile(r'^pc_game: stage visit pass=(\d+) stage=(-?\d+) win=(\d+) area=(\d+) play=([01]) input=([01])$', re.M)
MUSEUM_FLAGS = ('flag36', 'flag37', 'flag549', 'flag7e4')
MUSEUM_TRACE = re.compile(r'^pc_game: museum flags pass=(\d+) ' +
                          ' '.join(f'{key}=([01])' for key in MUSEUM_FLAGS) + '$', re.M)


def apply_charged(doc, root=ROOT, strict=True):
    """m7-cdcharge1: replace each manifest entry that CHARGED re-roots by its charged entry (same id, same place in the order).
    Idempotent (the farm copy is the merged manifest and is merged again there). Returns the replaced ids.
    STRICT (the release manifest): every charged id must be a manifest id, which catches a typo in either file. Not strict (another
    --config, e.g. the one-entry proof of docs/release-audit-1.0.md step 4; m7-relproc1 F1): only the charged entries whose ids that
    config has are applied; the others are skipped (a malformed or repeated charged entry still stops)."""
    over = yaml.safe_load((Path(root) / CHARGED).read_text())
    if not isinstance(over, dict) or over.get('version') != 1 or not isinstance(over.get('milestones'), list):
        raise ValueError(f'{CHARGED}: expected version: 1 and a milestones list')
    index = {e.get('id'): i for i, e in enumerate(doc['milestones']) if isinstance(e, dict)}
    done, ids = [], set()
    for e in over['milestones']:
        if not isinstance(e, dict) or e.get('id') in ids:
            raise ValueError(f'{CHARGED}: entry {e.get("id") if isinstance(e, dict) else e!r} is not a manifest id, or repeats')
        ids.add(e.get('id'))
        if e.get('id') not in index:
            if strict:
                raise ValueError(f'{CHARGED}: entry {e.get("id")!r} is not a manifest id, or repeats')
            continue
        base = doc['milestones'][index[e['id']]]
        for route in base.get('press_files', [base['press_file']] if base.get('press_file') else []):
            doc.setdefault('_base_routes', set()).add(route['file'] if isinstance(route, dict) else route)
        doc['milestones'][index[e['id']]] = e
        done.append(e['id'])
    return done


def load(path=ROOT / CONFIG, root=ROOT, charged=False):
    doc = yaml.safe_load(Path(path).read_text())
    if not isinstance(doc, dict) or doc.get('version') != 1 or not doc.get('milestones'):
        raise ValueError('expected version: 1 and nonempty milestones')
    # the strict overlay check belongs to the release manifest (or its serialized copy); another --config takes the ids it has (F1)
    strict = doc.get('canonical') is True or Path(path).resolve() == (Path(root) / CONFIG).resolve()
    doc['_charged'] = apply_charged(doc, root, strict=strict) if charged else None
    entries = doc['milestones']
    if not isinstance(entries, list):
        raise ValueError('milestones must be a list')
    # the census counts a route the charged overlay replaced as played: it is the default release check's (m7-cdcharge1)
    seen, routes = set(), set(doc.get('_base_routes', ()))
    for e in entries:
        name = e['id']
        if not re.fullmatch(r'[a-z][a-z0-9_-]{0,63}', name) or name in seen:
            raise ValueError(f'invalid/duplicate milestone id: {name}')
        if e.get('start', 'new_game') != 'new_game' and e['start'] not in seen:
            raise ValueError(f'{name}: card dependency must be an earlier milestone')
        if e.get('start', 'new_game') != 'new_game':
            parent = next(x for x in entries if x['id'] == e['start'])
            if not parent.get('card'):
                raise ValueError(f'{name}: dependency produces no card')
            if not parent['card'].get('generate') and (not e.get('card') or e['card'].get('generate') and 'chain' not in e['card']):
                # the parent leaves a 2.0 card (written_card), a name pc_game refuses as --card1/--card2: only a copy can be handed on
                raise ValueError(f'{name}: starts from the card the game saved in {e["start"]}: needs a card of its own')
        seen.add(name)
        if type(e['frames']) is not int or not 1 <= e['frames'] <= 2_000_000:
            raise ValueError(f'{name}: invalid pass bound')
        if 'cd_timing' in e and e['cd_timing'] not in ('off', 'cpu'):
            raise ValueError(f'{name}: cd_timing must be off or cpu')
        if not e.get('evidence') or not e.get('checks') and not e.get('card') and not e.get('windows'):
            raise ValueError(f'{name}: missing evidence or facts')
        route_files = e.get('press_files', [e['press_file']] if e.get('press_file') else [])
        if route_files:
            e['_presses'] = []
            for route in route_files:
                # {file, skip}: a route file without its first `skip` presses (a chained card's own Continue replaces them)
                route, skip = (route['file'], route['skip']) if isinstance(route, dict) else (route, 0)
                # release_inputs/charged/: config/release_charged.yaml's routes (m7-cdcharge1)
                if not re.fullmatch(r'config/(?:release_inputs/(?:charged/)?)?[a-zA-Z0-9_-]+\.press', route):
                    raise ValueError(f'{name}: invalid route path')
                presses = pressscript.parse_script((root / route).read_text(), min_hold=MIN_HOLD)
                if type(skip) is not int or not 0 <= skip < len(presses):
                    raise ValueError(f'{name}: invalid skip for {route}')
                routes.add(route)
                e['_presses'].extend(presses[skip:])
        else:
            e['_presses'] = pressscript.parse_script('\n'.join(e.get('presses', [])), min_hold=MIN_HOLD)
        if 'input_sha256' in e and hashlib.sha256(pressscript.format_script(e['_presses'], min_hold=MIN_HOLD).encode()).hexdigest() != e['input_sha256']:
            raise ValueError(f'{name}: input checksum changed; review documented replay evidence')
        if 'press_count' in e:
            if type(e['press_count']) is not int or not 0 < e['press_count'] <= len(e['_presses']):
                raise ValueError(f'{name}: invalid press_count')
            e['_presses'] = e['_presses'][:e['press_count']]
        if len({c['pass'] for c in e.get('checks', [])}) > 64:
            raise ValueError(f'{name}: at most 64 checkpoint passes')
        if e.get('card') and (type(e['card']['files']) is not int or not 1 <= e['card']['files'] <= 15):
            raise ValueError(f'{name}: invalid card file count')
        if e.get('card') and e['card'].get('generate'):
            if type(e['card']['at']) is not int or not 1 <= e['card']['at'] <= e['frames']:
                raise ValueError(f'{name}: invalid save pass')
            if e['card']['at'] > e['frames'] or any(c['pass'] >= e['card']['at'] for c in e.get('checks', [])):
                raise ValueError(f'{name}: card generator exits at save; probes must precede it')
        if 'chain' in e.get('card', {}):
            # a generated card from another entry's card: `chain: copy` (m7-pcplay21) Continues from a copy of that card in
            # card 1 and saves on into it; without `chain` (m7-segroute32) that card is loaded as card 2 and the save goes to a fresh card 1
            if not e['card'].get('generate') or e.get('start', 'new_game') == 'new_game' or e['card']['chain'] != 'copy':
                raise ValueError(f'{name}: chain: copy requires a generated card with a start card')
        if 'chapter' in e.get('card', {}):
            if not e['card'].get('generate') or type(e['card']['chapter']) is not int or not 0 <= e['card']['chapter'] <= 127:
                raise ValueError(f'{name}: chapter requires a generated card and a value in 0..127')
        card = e.get('card', {})
        if 'equipment' in card:
            if (not card.get('generate') or not isinstance(card['equipment'], str)
                    or card['equipment'] not in story_card.EQUIPMENT):
                raise ValueError(f'{name}: equipment requires a generated card and a known preset')
        if 'player_bytes' in card:
            values = card['player_bytes']
            if (not card.get('generate') or not isinstance(values, dict)
                    or any(type(k) is not int or k not in story_card.PLAYER_BYTES
                           or type(v) is not int or not 0 <= v <= 255 for k, v in values.items())):
                raise ValueError(f'{name}: invalid generated-card player_bytes')
        for key in ('set_flags', 'clear_flags'):
            if key in card:
                flags = card[key]
                if (not card.get('generate') or not isinstance(flags, list)
                        or any(type(f) is not int or not 0 <= f < 2048 for f in flags)
                        or len(set(flags)) != len(flags)):
                    raise ValueError(f'{name}: {key} requires a generated card and distinct flags in 0..2047')
        if set(card.get('set_flags', [])) & set(card.get('clear_flags', [])):
            raise ValueError(f'{name}: a flag cannot be both set and cleared')
        if 'equipment' in card and (not card.get('generate') or card['equipment'] not in story_card.EQUIPMENT):
            # a named forged loadout (story_card --equipment), read from the user's executable at run time
            raise ValueError(f'{name}: equipment requires a generated card and a story_card.py preset')
        if any(type(w) is not int or not 19 <= w <= 49 for w in e.get('windows', [])):
            raise ValueError(f'{name}: invalid overlay window')
        for c in e.get('checks', []):
            if type(c['pass']) is not int or not 1 <= c['pass'] <= e['frames'] or not c.get('evidence'):
                raise ValueError(f'{name}: invalid checkpoint or missing provenance')
            if not c.get('facts'):
                raise ValueError(f'{name}: empty facts')
            for k, v in c['facts'].items():
                if k not in FACTS or not (type(v) is int or isinstance(v, list) and len(v) == 2 and all(type(x) is int for x in v) and v[0] <= v[1]):
                    raise ValueError(f'{name}: invalid fact {k}={v!r}')
    # m7-relcover2fix: the press-file census (a warning per unplayed file, RETAINED's cross-checks) belongs to the canonical
    # release manifest only: CONFIG itself, or its serialized farm copy (release_farm.farm_config_text writes `canonical: true`).
    # Another --config (one entry, or a diagnostic that replays a retained file on purpose) loads and runs without it.
    if 'canonical' in doc and doc['canonical'] is not True:
        raise ValueError('canonical: only true (the serialized form of the release manifest) is allowed')
    canonical = doc.get('canonical') is True or Path(path).resolve() == (Path(root) / CONFIG).resolve()
    doc['_canonical'] = canonical
    if not canonical:
        doc['_retained'] = []
        return doc, []
    retained = load_retained(root, routes, seen)
    doc['_retained'] = sorted(retained)
    warnings = [f'route {p.relative_to(root).as_posix()} has no milestone' for p in sorted((root / 'config').glob('pc_play_*.press'))
                if p.relative_to(root).as_posix() not in routes | retained]
    return doc, warnings



def load_retained(root, routes, ids):
    """The files of RETAINED: each an existing press file no entry plays, with a class, its last use and a reason."""
    path = Path(root) / RETAINED
    if not path.is_file():
        return set()
    doc = yaml.safe_load(path.read_text())
    if not isinstance(doc, dict) or doc.get('version') != 1 or not isinstance(doc.get('retained'), list):
        raise ValueError(f'{RETAINED}: expected version: 1 and a retained list')
    files = set()
    for row in doc['retained']:
        f = row.get('file') if isinstance(row, dict) else None
        if not isinstance(f, str) or not re.fullmatch(r'config/pc_play_[a-zA-Z0-9_-]+\.press', f) or f in files:
            raise ValueError(f'{RETAINED}: invalid or duplicate file {f!r}')
        if not (Path(root) / f).is_file():
            raise ValueError(f'{RETAINED}: {f} does not exist; remove its row')
        if f in routes:
            raise ValueError(f'{RETAINED}: {f} is replayed by a release entry; remove its row')
        if row.get('class') not in ('superseded', 'orphan') or not isinstance(row.get('reason'), str) or not row['reason'].strip():
            raise ValueError(f'{RETAINED}: {f} needs class superseded or orphan and a reason')
        if (row['class'] == 'superseded') != ('covered_by' in row) or 'covered_by' in row and row['covered_by'] not in ids:
            raise ValueError(f'{RETAINED}: {f}: a superseded file names its covering entry (covered_by), an orphan none')
        if not isinstance(row.get('last_used'), str) or not re.fullmatch(r'[0-9a-f]{7,40}', row['last_used']):
            raise ValueError(f'{RETAINED}: {f} needs last_used, a commit')
        files.add(f)
    return files

def samples(text):
    out = {}
    for line in SAMPLE.findall(text):
        row = dict((k, int(v)) for k, v in re.findall(r'(\w+)=(-?\d+)', line))
        p = row.pop('pass')
        if p in out:
            raise ValueError(f'duplicate probe at pass {p}')
        out[p] = row
    return out


def wrong_fact(checks, text, trace=''):
    got = samples(text)
    museum = [(int(match[0]), dict(zip(MUSEUM_FLAGS, map(int, match[1:]))))
              for match in MUSEUM_TRACE.findall(trace)]
    for c in checks:
        p = c['pass']
        if p not in got:
            return f'pass {p}: missing state probe'
        flags = next((values for at, values in reversed(museum) if at <= p), {})
        for k, expected in c['facts'].items():
            actual = (flags if k in MUSEUM_FLAGS else got[p]).get(k)
            ok = actual is not None and (expected[0] <= actual <= expected[1] if isinstance(expected, list) else actual == expected)
            if not ok:
                return f'pass {p}: {k}={actual}, expected {expected}'
    return None


def stage_visits(text):
    """First installed, live and input passes per stage/area."""
    visits = {}
    for match in STAGE_VISIT.finditer(text):
        p, stage, window, area, play, pressed = map(int, match.groups())
        if not 0 <= stage <= 30 or window != 19 + stage:
            continue
        visit = visits.setdefault((stage, area), {'stage': stage, 'area': area, 'load': p})
        if play:
            visit.setdefault('live', p)
        if play and pressed:
            visit.setdefault('input', p)
    return list(visits.values())


def written_card(cmd):
    """The card file the pc_game command CMD saves the player's card to, or None (no card 1, a scratch one, or --save-card's new card,
    which keeps its name). A 2.0 card already there is an error: the program would play it instead of the card it is given."""
    if '--card1' not in cmd or '--card1-scratch' in cmd:
        return None
    path = Path(gr.card20_name(cmd[cmd.index('--card1') + 1]))
    if path.exists():
        raise ValueError(f'2.0 card {path.name} exists before the run')
    return path


def left_card(e, given):
    """The file that holds the card entry E leaves, when GIVEN is the card file run_local names for it: the 2.0 card beside it if the game
    saved on into a copy, GIVEN itself if --save-card made it. For the tools that start their own runs from a replay's cards."""
    card = e.get('card')
    return Path(gr.card20_name(given)) if card and not card.get('generate') else Path(given)


def card_error(path, count):
    if not path.is_file():
        return f'2.0 card {path.name} was not written' if path.stem.endswith('-2.0') else 'card was not written'
    rows = savesum_check.check_card(path.read_bytes())
    names = {n for n, _ in rows}
    expected = {f'BASLUS-00603-DASH{i:02d}' for i in range(count)}
    if names != expected:
        return f'card entries {sorted(names)}, expected {sorted(expected)}'
    for n, wrong in rows:
        if wrong:
            return f'{n}: invalid save seal'
    return None


def command(e, a, work, cards, root=ROOT):
    script = work / (e['id'] + '.press')
    script.write_text(pressscript.format_script(e['_presses'], min_hold=MIN_HOLD))
    cmd = ['nice', '-n', '19', str(a.program), *gr.disc_args(a.cue, [], root, a.chd), '--frames', str(e['frames']),
           '--no-audio', '--no-card2', '--press-file', str(script), '--trace-state']
    cmd += ['--cd-timing', e.get('cd_timing', a.cd_timing)]
    # m7-cdcharge5: the charge is pc_game's default; both states are passed explicitly so the replay never depends on the binary's default
    cmd += ['--stage-setup-charge' if getattr(a, 'stage_setup_charge', True) else '--no-stage-setup-charge']
    passes = sorted({c['pass'] for c in e.get('checks', [])})
    if passes:
        # Existing Jev observer: sparse arithmetic sampling covers every requested loop top.
        step = math.gcd(*(p - passes[0] for p in passes[1:])) or 1
        cmd += ['--jev-log', str(work / (e['id'] + '.jev')), '--jev-from', str(passes[0]), '--jev-step', str(step)]
    card = e.get('card', {})
    if card.get('generate'):
        chained = e.get('start', 'new_game') != 'new_game'
        if chained and card.get('chain') != 'copy':
            # a chained card (m7-segroute32): the generator refuses card 1, so the earlier card is loaded (Continue) from card 2
            cmd[cmd.index('--no-card2'):cmd.index('--no-card2') + 1] = ['--card2', str(cards[e['start']]), '--card2-scratch']
        cmd += ['--save-at', f"pass:{card['at']}", '0', '--save-card', cards[e['id']].name]
        if chained and card.get('chain') == 'copy':
            # `chain: copy` (m7-pcplay21): the route Continues from a copy of the earlier card in card 1 and saves on into it
            # (pc_game --save-card-from), so the new card keeps the earlier card's other files
            cmd += ['--save-card-from', str(cards[e['start']])]
        for key in ('stage', 'entry', 'pos', 'car'):
            if key in card:
                cmd += [f'--save-{key}', str(card[key])]
    elif e.get('start', 'new_game') != 'new_game':
        source = cards[e['start']]
        if card:
            shutil.copyfile(source, cards[e['id']])
            cmd += ['--card1', str(cards[e['id']])]
        else:
            cmd += ['--card1', str(source), '--card1-scratch']
    else:
        cmd += ['--no-card1']
    return cmd


def uses_equipment(doc):
    return any('equipment' in e.get('card', {}) for e in doc['milestones'])


def judge(e, a, cards, text, returncode, state):
    """The verdict on one finished replay of entry E: None, or the first thing that is wrong. TEXT is the program's output, RETURNCODE its
    exit status, STATE the Jev log the entry's `checks` are read from, CARDS the card paths by entry id. An entry with a survey card is
    forged here, before its card is checked. run_one's own judgement, factored out unchanged (m7-effectkeys20afix2) so that another
    runner of an entry (tests/interp_keys_game.py, the scenes) judges it by the same rules. It raises what the card steps raise (OSError,
    ValueError, gr.SetupError): the caller reports that as the failure."""
    why = None
    if returncode:
        why = f'process exit {returncode}: ' + next((s for s in reversed(text.splitlines()) if 'setup error' in s or 'pc_missing_' in s or 'ps1:' in s), 'see log')
    elif e.get('card', {}).get('generate'):
        if not re.search(r'^pc_game: saved .* result 0', text, re.M):
            why = 'save did not succeed'
    elif f'pc_game: frames {e["frames"]} reached' not in text.splitlines():
        why = 'pass bound was not reached'
    if not why:
        # Count actual down events, not releases, and require every recorded press.
        down = re.findall(r'^pc_game: press (\d+) .* down at pass=', text, re.M)
        if set(map(int, down)) != set(range(1, len(e['_presses']) + 1)):
            why = f'{len(set(down))}/{len(e["_presses"])} presses went down'
    if not why:
        seen = {int(w, 16) for w in re.findall(r'^pc_game: state at .* window=0x([0-9a-f]+)$', text, re.M)}
        missing = set(e.get('windows', [])) - seen
        if missing:
            why = f'overlay window(s) never loaded: {sorted(missing)}'
    if not why:
        why = wrong_fact(e.get('checks', []), state.read_text() if state.is_file() else '', text)
    card = e.get('card', {})
    if not why and any(k in card for k in ('chapter', 'set_flags', 'clear_flags', 'equipment', 'player_bytes')):
        # Forge only this invocation's fresh survey card, before unlocking consumers.
        path = cards[e['id']]
        table, energy = equipment_tables(getattr(a, 'exe', None)) if 'equipment' in card else (None, None)
        forged = story_card.forge(path.read_bytes(), chapter=card.get('chapter'),
                                  sets=card.get('set_flags', ()), clears=card.get('clear_flags', ()),
                                  player=tuple(card.get('player_bytes', {}).items()),
                                  equipment=card.get('equipment'), table=table, energy=energy)
        story_card.buildpath.publish_confined(path, forged, 'release survey card', build=data_root(a.program) / 'build',
                                              error=ValueError)
    if not why and e.get('card'):
        why = card_error(cards[e['id']], e['card']['files'])
    return why


def run_one(e, a, work, cards, guard):
    start = time.monotonic()
    log = work / (e['id'] + '.log')
    env = {**os.environ, 'SDL_VIDEODRIVER': 'dummy', 'SDL_AUDIODRIVER': 'dummy', 'MML_PC_MISSING': 'abort'}
    why = None
    traced = False
    visits = []
    # m7-e7retire1fix: the identity of the card a chained entry starts from (sha256 of the parent's card file as loaded), and of the card
    # an entry leaves, so a result can be bound to the card it replayed (tools/statecmp.py, the 2026-11-19 pieces ruling)
    chained = e.get('start', 'new_game') != 'new_game'
    ident = {}
    try:
        if chained:
            source = cards.get(e['start'])
            ident['start_card_sha256'] = hashlib.sha256(source.read_bytes()).hexdigest() if source and source.is_file() else None
        cmd = command(e, a, work, cards)
        # from here on the entry's card is the file the program writes: it is checked, hashed and handed to the entries that start from it
        written = written_card(cmd)
        if written:
            cards[e['id']] = written
        with log.open('wb') as out:
            proc = subprocess.Popen(cmd, cwd=ROOT, env=env, stdout=out, stderr=subprocess.STDOUT, start_new_session=True)
            timed_out = False
            try:
                while proc.poll() is None and guard.signum is None:
                    if time.monotonic() - start >= a.timeout:
                        timed_out = True
                        break
                    time.sleep(0.05)
            finally:
                gr.stop_group(proc.pid, 0.3, guard)
                proc.wait(timeout=5)
        if timed_out or guard.signum is not None:
            raise ValueError('replay timed out' if timed_out else 'cancelled')
        text = log.read_text(errors='replace')
        traced = bool(STAGE_VISIT.search(text))
        visits = stage_visits(text)
        why = judge(e, a, cards, text, proc.returncode, work / (e['id'] + '.jev'))
        if not why and e.get('card'):
            ident['card_sha256'] = hashlib.sha256(cards[e['id']].read_bytes()).hexdigest()
    except (OSError, ValueError, gr.SetupError) as exc:
        why = str(exc)
    return {'id': e['id'], 'pass': not why, 'detail': why or 'all facts', 'seconds': round(time.monotonic() - start, 3),
            'cd_timing': e.get('cd_timing', a.cd_timing), 'stage_setup_charge': bool(getattr(a, 'stage_setup_charge', True)),
            'log': shown(log),
            'stage_trace': traced, 'stage_visits': visits, **ident}


def equipment_tables(exe=None):
    """The parts table and the special-weapon energy of the user's own executable (story_card.py --equipment; --exe, default
    the extracted ROCK_NEO.EXE; never stored)."""
    data = Path(exe or story_card.MAIN_EXE).read_bytes()
    return story_card.parts_table(data), (lambda slot, level: story_card.slot_energy(data, slot, level))


def revision():
    packed = os.environ.get('MML_RELEASE_REVISION', '')
    if re.fullmatch(r'[0-9a-f]{40}', packed):
        return packed
    return subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=ROOT, text=True).strip()


def dirty():
    """The tracked files with uncommitted changes, or None for a packed run (the packer knows, not this tree). With any, `revision` does not
    name the tree that ran: ten reviews in five days found release evidence cited for a commit it was not run on (tools/reportlint.py [R1])."""
    if re.fullmatch(r'[0-9a-f]{40}', os.environ.get('MML_RELEASE_REVISION', '')):
        return None
    out = subprocess.run(['git', 'status', '--porcelain', '--untracked-files=no'], cwd=ROOT, capture_output=True, text=True).stdout
    return sorted(line[3:] for line in out.splitlines() if line.strip())


def data_root(program):
    """The root whose build/ the program confines its outputs to (--jev-log, --save-card; src/pc/runtime/outpath.c): the checkout for
    the developer pc_game (its PC_REPO_ROOT), the program's own folder for a release build (PC_RELEASE, RP-Q2 (b): the checkout's
    build/pc/release/pc_game, or one unpacked anywhere else). m7-relproc1 F2: a program outside this checkout is taken as a release
    build, except one at another checkout's build/pc/pc_game (that checkout's developer build)."""
    prog = Path(program).resolve()
    try:
        rel = prog.relative_to(ROOT.resolve()).parts
    except ValueError:
        return prog.parents[2] if prog.parent.parts[-2:] == ('build', 'pc') else prog.parent
    return prog.parent if rel[:3] == ('build', 'pc', 'release') else ROOT


def shown(path):
    """PATH relative to the checkout where it lies in it, else absolute (a release program's run folder; F2)."""
    try:
        return str(Path(path).relative_to(ROOT))
    except ValueError:
        return str(path)


def keep_in_mjs(results):
    """m7-relproc1 F8: inside an MJS job (MJS_JOB_ID set, its folder on the share), copy RESULTS (results.json) to
    <share>/jobs/<id>/release-check/<run folder>/results.json, which MJS keeps after the job; the run folder itself is job scratch, gone
    with the container (docs/mjs.md, "Submit"). Returns the kept path, or None outside MJS."""
    job = os.environ.get('MJS_JOB_ID', '')
    share = Path(os.environ.get('MML_MJS_JOBS', '/mjs/jobs'))
    if not re.fullmatch(r'[A-Za-z0-9][A-Za-z0-9._-]{3,63}', job) or not (share / job).is_dir():
        return None
    dest = share / job / 'release-check' / results.parent.name
    dest.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(results, dest / 'results.json')
    return dest / 'results.json'


def run_local(doc, a, made=None):
    """Replay the entries of DOC; 0 if all pass. The run's own folder is appended to the list MADE: other runs may share this tree, so a
    caller never looks for it by listing run-*."""
    base = data_root(a.program)
    workbase = base / 'build/pc/release-check'
    workbase.mkdir(parents=True, exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix='run-', dir=workbase))
    if made is not None:
        made.append(work)
    token = work.name
    carddir = base / 'build/pc/cards'
    carddir.mkdir(parents=True, exist_ok=True)
    cards = {e['id']: carddir / f'release-{token}-{e["id"]}.mcd' for e in doc['milestones'] if e.get('card')}
    results, pending = {}, list(doc['milestones'])
    started = time.monotonic()
    # A completed producer unlocks its consumers immediately, including while long-play runs.
    with gr.smoke.terminate_guard() as guard, ThreadPoolExecutor(max_workers=a.jobs) as pool:
        active = {}
        while pending or active:
            if guard.signum is not None:
                for f in active:
                    f.result()  # each worker stops and reaps its own process group
                guard.check()
            ready = [e for e in pending if e.get('start', 'new_game') == 'new_game' or e['start'] in results]
            ready.sort(key=lambda e: e['id'] != 'long-play')
            for e in ready[:max(0, a.jobs - len(active))]:
                pending.remove(e)
                parent = results.get(e.get('start'))
                if parent and not parent['pass']:
                    r = {'id': e['id'], 'pass': False, 'detail': f'dependency {parent["id"]} failed', 'seconds': 0, 'log': ''}
                    results[e['id']] = r
                    print(f'release-check: FAIL {r["id"]}: {r["detail"]} (0.000s)', flush=True)
                else:
                    active[pool.submit(run_one, e, a, work, cards, guard)] = e
            if not active:
                if pending and not ready:
                    raise ValueError('card dependency cycle')
                continue
            done, _ = wait(active, timeout=0.1, return_when=FIRST_COMPLETED)
            for f in done:
                e = active.pop(f)
                r = results[e['id']] = f.result()
                print(f'release-check: {"PASS" if r["pass"] else "FAIL"} {r["id"]}: {r["detail"]} ({r["seconds"]:.3f}s)', flush=True)
        guard.check()
    wall = time.monotonic() - started
    rows = [results[e['id']] for e in doc['milestones']]
    passed = sum(r['pass'] for r in rows)
    summary = f'release-check: {"PASS" if passed == len(rows) else "FAIL"} ({passed}/{len(rows)} milestones; {wall:.3f}s wall; default cd-timing={a.cd_timing}'
    summary += (f'; stage set-up charge on, {len(doc["_charged"])} charged entries)' if getattr(a, 'stage_setup_charge', True)
                else '; stage set-up charge off, --no-stage-setup-charge)')
    report = {'results': rows, 'seconds': round(wall, 3), 'summary': summary, 'revision': revision(), 'dirty': dirty(), 'cd_timing': a.cd_timing,
              'stage_setup_charge': bool(getattr(a, 'stage_setup_charge', True)), 'charged_entries': doc.get('_charged') or []}
    (work / 'results.json').write_text(json.dumps(report, indent=2) + '\n')
    print(summary, flush=True)
    if report['dirty']:
        print(f'release-check: NOTE {len(report["dirty"])} tracked file(s) had uncommitted changes ({", ".join(report["dirty"][:4])}'
              f'{", ..." if len(report["dirty"]) > 4 else ""}): this run is evidence for no commit; commit, then run it again', flush=True)
    print(f'release-check: evidence {shown(work)}/results.json', flush=True)
    kept = keep_in_mjs(work / 'results.json')
    if kept:
        print(f'release-check: kept {kept} (the MJS job folder; the run folder goes with the job scratch)', flush=True)
    return 0 if passed == len(rows) else 1


def check_timing_option(program, charged=True):
    usage = subprocess.run([str(program), '--help'], capture_output=True, text=True, timeout=10)
    if '--cd-timing off|cpu' not in usage.stdout + usage.stderr:
        raise ValueError('pc_game lacks --cd-timing off|cpu; rebuild with m7-cdlag3 or later')
    if charged and '--stage-setup-charge' not in usage.stdout + usage.stderr:
        raise ValueError('pc_game lacks --stage-setup-charge; rebuild with m7-cdcharge1 or later')
    if not charged and '--no-stage-setup-charge' not in usage.stdout + usage.stderr:
        raise ValueError('pc_game lacks --no-stage-setup-charge; rebuild with m7-cdcharge5 or later')


def build():
    """pc_game of this tree. One caller at a time: ninja does not expect a second one in its build folder."""
    import fcntl    # not on Windows, whose release_replay.py imports this file and never builds
    # The outer ninja limit does not cap nested SDL3/libchdr builds.
    env = {**os.environ, 'PC_JOBS': '8'}
    (ROOT / 'build/pc').mkdir(parents=True, exist_ok=True)
    with open(ROOT / 'build/pc/.release-build.lock', 'w') as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        subprocess.run(['nice', '-n', '19', sys.executable, 'tools/pc/configure_pc.py'], cwd=ROOT, env=env, check=True)
        subprocess.run(['nice', '-n', '19', 'ninja', '-f', 'build/pc/build.ninja', '-j8', 'build/pc/pc_game'], cwd=ROOT, env=env, check=True)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--config', type=Path, default=ROOT / CONFIG)
    ap.add_argument('--program', type=Path, default=ROOT / 'build/pc/pc_game')
    ap.add_argument('--jobs', type=int, default=8, help='parallel replays, 1..8')
    ap.add_argument('--timeout', type=float, default=1800, help='wall seconds per replay')
    ap.add_argument('--cd-timing', choices=('off', 'cpu'), default='cpu', help='mode for entries without cd_timing (default cpu, the game default)')
    ap.add_argument('--stage-setup-charge', action=argparse.BooleanOptionalAction, default=True,
                    help=f'on by default since 2026-12-01 (m7-cdcharge5; opt-in from m7-cdcharge1): pc_game --stage-setup-charge for every '
                         f'entry, and {CHARGED} replaces the entries it re-roots; --no-stage-setup-charge, the pre-2026-12-01 default, '
                         f'runs the manifest alone with pc_game --no-stage-setup-charge (for comparisons)')
    ap.add_argument('--no-build', action='store_true')
    ap.add_argument('--exe', type=Path, default=story_card.MAIN_EXE,
                    help="the main executable an entry's card equipment reads its tables from (default the extracted ROCK_NEO.EXE)")
    ap.add_argument('--farm', action='store_true', help='one isolated farm job, including the minimal game build')
    ap.add_argument('--keep-captures', action='store_true', help='with --farm: fetch the run\'s per-entry logs, .jev captures, press '
                    'scripts and cards into captures/ beside results.json (m7-e7retire1fix: reviewable child and ending captures)')
    ap.add_argument('--callmap', action='store_true', help='with --farm: the call-map build of pc_game (configure_pc.py --callmap) '
                    'replays the manifest and the farm job merges its per-leg tables into callmap.tsv beside results.json (tools/pc/callmap.py)')
    disc = ap.add_mutually_exclusive_group()
    disc.add_argument('--cue')
    disc.add_argument('--chd')
    a = ap.parse_args(argv)
    if a.farm:
        import farm_gate
        farm_gate.require()
    if not 1 <= a.jobs <= 8 or not 0 < a.timeout <= 14400:
        ap.error('--jobs must be 1..8, --timeout in (0,14400]')
    if a.farm and a.program != ROOT / 'build/pc/pc_game':
        ap.error('--farm builds its own pc_game; --program is local only')
    if a.keep_captures and not a.farm:
        ap.error('--keep-captures needs --farm (a local run keeps its captures under build/pc/release-check/run-*/ and build/pc/cards/)')
    if a.callmap and not a.farm:
        ap.error('--callmap needs --farm (locally: build/pc-callmap/pc_game with PC_CALLMAP_DIR set, then tools/pc/callmap.py merge)')
    try:
        # --farm --stage-setup-charge: the farm copy is the unmerged manifest, which the farm side merges (its census then sees the
        # default routes); the merged one is loaded here first so a bad overlay fails before the upload (m7-cdcharge1)
        if a.farm and a.stage_setup_charge:
            load(a.config, ROOT, charged=True)
        doc, warnings = load(a.config, ROOT, charged=a.stage_setup_charge and not a.farm)
        for warning in warnings:
            print(f'release-check: WARN {warning}', flush=True)
        if doc['_charged'] is not None and not doc['_canonical']:
            # m7-relproc1 F1: a given --config takes only the charged entries whose ids it has; say which
            print(f"release-check: NOTE {CHARGED}: {len(doc['_charged'])} charged entr{'y' if len(doc['_charged']) == 1 else 'ies'} "
                  f"applied to this --config ({', '.join(doc['_charged']) or 'none of its ids is charged'})", flush=True)
        if doc['_retained']:
            print(f"release-check: NOTE {len(doc['_retained'])} press file(s) without an entry are kept as history ({RETAINED})", flush=True)
        if a.farm:
            import release_farm
            return release_farm.run(a, doc)
        if not a.no_build:
            build()
        a.program = a.program.absolute()   # replays start in the checkout; data_root reads the same path (F2)
        if not a.program.is_file():
            raise ValueError('pc_game missing; run without --no-build')
        check_timing_option(a.program, a.stage_setup_charge)
        return run_local(doc, a)
    except gr.smoke.Terminated:
        print('release-check: cancelled; replay process groups stopped', file=sys.stderr)
        return 130
    except (OSError, ValueError, KeyError, TypeError, yaml.YAMLError, subprocess.CalledProcessError, gr.SetupError) as exc:
        print(f'release-check: setup error: {exc}', file=sys.stderr)
        return 2


if __name__ == '__main__':
    sys.exit(main())
