"""Join the configured dispatch tables, stage C and scene_compare replay facts.

Run after configure in a committed MJS checkout. Writes Markdown to stdout.
"""
import argparse
from collections import defaultdict
from pathlib import Path
import json
import re

ROOT = Path(__file__).resolve().parents[2]
MAIN_TABLE_SYMBOL = 'Scene_mode_handlers'
UNIT_TRANSITION_TABLES = {
    'st00': ('St00_event_transitions', 227),
    'st02': ('St02_scene_flag_transition_rows', 126),
    'st08': ('St08_entry_transition_rows', 270),
}
NUMBER = r'(?:0[xX][0-9a-fA-F]+|[0-9]+)'
FUNC = re.compile(r'^(?:static +)?\w+[ *]+(\w+)\([^;{}]*\)\s*\{', re.M)
SKIP = 'Scene_check_skip_request()'
TABLE = re.compile(r'PS1_FN\(\w+,\s*(\w+)\s*\[')
EFFECT = re.compile(
    r'\b(?:Sce_flag_(?:set|clear|select_in_group)|Game_advance_pending_chapter|'
    r'Moji_work_stop_all|Player_clear_request|Cd_enqueue_2|Sound_key_off_voices_15_to_23|'
    r'Fade_start_task|Scene_release_spawned_actors|Sound_queue_command|Actor_work_clear|'
    r'Stage_request\w*|Game_\w*[Zz]enny\w*)\([^;{}]*?\)'
    r'|(?:\b(?:D_800C35[567]\w|Stage_request\w*|Game_zenny|Game_pending_chapter|Player_work|'
    r'\w+->(?:pos|savedFix|savedRot|savedPos|rot))[^;{}\n=]*?|\w+->(?:f04|f05|f06|state|countdown|active)|'
    r'(?:scene|rec)\[[0456]\])'
    r'\s*(?:\+\+|--|(?<![!<>=])[|&+\-]?=(?!=)[^;{}\n]+)')


def clean(s):
    return re.sub(r'/\*.*?\*/|//[^\n]*', lambda m: '\n' * m[0].count('\n'), s, flags=re.S)


def block(s, start):
    depth = 0
    for index in range(start, len(s)):
        depth += (s[index] == '{') - (s[index] == '}')
        if not depth:
            return s[start:index + 1]
    raise ValueError('unterminated block')


def functions(src):
    for match in FUNC.finditer(src):
        yield match[1], src.count('\n', 0, match.start()) + 1, block(src, match.end() - 1)


def effects(s, skip=False):
    found = []
    for match in EFFECT.finditer(s):
        token = ' '.join(match[0].split())
        if not skip and re.match(r'\w+->(?:f0[456]|state|countdown)\b|(?:scene|rec)\[[456]\]', token):
            continue
        if token not in found:
            found.append(token)
    return ', '.join(found) or 'UNKNOWN'


def skips(body, line):
    for m in re.finditer(re.escape(SKIP), body):
        start = body.rfind('if (', 0, m.start())
        brace = body.find('{', m.end())
        loc = line + body.count('\n', 0, m.start())
        if start < 0 or brace < 0 or ';' in body[start:brace] or '}' in body[start:brace]:
            yield f'L{loc} UNKNOWN'
        else:
            condition = ' '.join(body[start + 3:brace].replace(SKIP, 'G').split())
            yield f'L{loc} {condition} → {effects(block(body, brace), True)}'


def words(data):
    # Use the address column to join through stale local disassembly labels.
    for m in re.finditer(r'^dlabel (\w+)\n(.*?)^enddlabel \1$', data, re.M | re.S):
        rows = re.findall(r'/\* \w+ (\w+) (\w{8}) \*/\s+\.word (\w+)', m[2])
        if rows:
            yield m[1], int(rows[0][0], 16), [int.from_bytes(bytes.fromhex(r[1]), 'little') for r in rows]


class Unit:
    def __init__(self, unit):
        self.name = unit
        path = 'main' if unit == 'main' else 'ovl/' + unit
        syms = (ROOT / f"config/symbols.us.{path.replace('/', '.')}.txt").read_text()
        self.symbols = {k: int(v, 16) for k, v in re.findall(r'^(\w+) = (0x\w+);', syms, re.M)}
        self.by_addr = {addr: k for k, addr in self.symbols.items()}
        self.tables = {}
        self.bodies = {}
        self.starts = defaultdict(list)
        for file in sorted((ROOT / 'src' / path).glob('*.c')):
            src = clean(file.read_text())
            for k, line, body in functions(src):
                self.bodies.setdefault(k, (file.name, line, body))
            for m in re.finditer(r'Scene_start_transition\((' + NUMBER + r')\)', src):
                self.starts[int(m[1], 0)].append(f"{file.name}:{src.count(chr(10), 0, m.start())+1}")
        for file in sorted((ROOT / 'asm/us' / path / 'data').glob('*.s')):
            for k, addr, values in words(file.read_text()):
                self.tables[addr] = values
                self.symbols.setdefault(k, addr)
        # These three starts use byte 2 in the first enabled four-byte row.
        if unit in UNIT_TRANSITION_TABLES:
            table, line = UNIT_TRANSITION_TABLES[unit]
            if table not in self.symbols:
                raise ValueError(f'{unit}: missing symbol {table}')
            addr = self.symbols[table]
            if addr not in self.tables:
                raise ValueError(f'{unit}: missing data table for {table} (0x{addr:08X})')
            for word in self.tables[addr]:
                if word & 0xffff == 0xffff:
                    break
                self.starts[(word >> 16) & 255].append(f'text.c:{line} flag {word & 65535:#x}')
        if unit == 'st07':
            for mode in (0x16, 0x24):
                self.starts[mode].append('attract_demo.c:177')

    def lookup(self, addr):
        name = self.by_addr.get(addr, f'func_{addr:08X}')
        return name if name in self.bodies else None

    def walk(self, name, seen, depth=0):
        if name in seen:
            return
        seen.add(name)
        if name not in self.bodies:
            yield name + ' UNKNOWN'
            return
        file, line, body = self.bodies[name]
        loc = f'{file}:{line}'
        gates = list(skips(body, line))
        tables = TABLE.findall(body)
        result = f'{name} ({loc})'
        if gates:
            result += ' **yes** ' + ' / '.join(gates)
        elif tables:
            result += ' via ' + ', '.join(tables)
        else:
            result += ' no direct G'
        yield result + ' · scene ' + effects(body)
        for table in tables:
            addr = self.symbols.get(table)
            values = self.tables.get(addr)
            if not values:
                yield f'{loc} {table} UNKNOWN'
                continue
            for i, target in enumerate(values):
                if not target:
                    continue
                child = self.lookup(target)
                if child:
                    for row in self.walk(child, seen, depth + 1):
                        yield f'[{i}] {row}'
                else:
                    yield f'{loc} {table}[{i}] UNKNOWN'
        if depth < 3:
            for child in re.findall(r'\b(\w+)\(', body):
                if child in self.bodies and SKIP in self.bodies[child][2]:
                    yield from self.walk(child, seen, depth + 1)


def candidates(units, mode, addr):
    if addr < 0x80100000:
        return [u for u in units.values() if u.name != 'main' and mode in u.starts]
    matches = [u for u in units.values() if u.name != 'main' and u.lookup(addr)]
    known = [u for u in matches if mode in u.starts]
    if known:
        return known
    likely = [u for u in matches if re.search('scene|dispatch_f04|cued', u.lookup(addr), re.I)]
    return likely or matches


def disposition(record, paced=False):
    if not record:
        return 'UNKNOWN · not run'
    a, b = record['a'], record['b']
    if a.startswith('PASS '):
        request, accepted = record.get('gate', (0, 0))
        if not re.match(r'^PASS approved pass(?:,|$)', a) or not 0 < request < accepted:
            a = 'UNKNOWN native skip had no effect'
    if a.startswith('PASS ') and not record['choice']:
        return "game's own path · A " + a + ' · B ' + b
    if not record["choice"] and b.startswith('PASS ') and paced:
        return 'run fast · A ' + a + ' · B ' + b
    return 'UNKNOWN · A ' + a + ' · B ' + b


def render(data, control=None):
    units = {k: Unit(k) for k in ['main'] + [f'st{i:02x}' for i in range(31)]}
    main = units['main']
    if MAIN_TABLE_SYMBOL not in main.symbols:
        raise ValueError(f'main: missing symbol {MAIN_TABLE_SYMBOL}')
    main_addr = main.symbols[MAIN_TABLE_SYMBOL]
    if main_addr not in main.tables:
        raise ValueError(f'main: missing data table for {MAIN_TABLE_SYMBOL} (0x{main_addr:08X})')
    slots = main.tables[main_addr]
    if len(slots) != 100:
        raise ValueError(f'incomplete {MAIN_TABLE_SYMBOL}')
    print("""# Scene census

Generated by `tools/pc/scene_census.py` after configure. Hex stage/mode, decimal table indices.
Source locations are relative to `src/ovl/stXX/` or `src/main/`. G means a Start edge plus
either Game_scene_skip_allowed or seen flag 0x380 + mode (main/scene_script.c:65).
Completion sets that flag (main/cd_loader.c:3566). Every nonempty dispatch slot is below.
An inferred stage has no literal start or replay proof. UNKNOWN at a handler line also covers
indirect text/actor effects and choices outside replay coverage. No direct G describes only that body.
The scene column lists visible effect sites across all branches, including shared tails and skip blocks.
A gate arrow lists effects inside its conditional. A selector in brackets indexes the preceding table.
No native path is authorized on static evidence.

Replay with `.venv/bin/python tools/pc/scene_compare.py visits.json --pacing 00/01`, then
`.venv/bin/python tools/pc/scene_census.py visits.json`. Use a disposable MJS game-data checkout.
A answers yes until the scene state or substate diverges from the watch at the same pass,
or the scene ends early. Gate pairs show first request → observed change (0 means absent).
A also requires an earlier play endpoint. B holds Triangle and Cross during the scene.
Comparison 1 uses a paced SDL dummy window and the same neutral input headless with sound output off.
Comparison 2 presses Cross only at an unvoiced 9F wait after its delay in watch and A,
and after the scene in B. Button counts are watch passes. Both use the first idle play step after the scene.
Before a load the comparison is diagnostic only. State comparisons use tools/statecmp.py.
The probe hashes the packed save excluding play time and header, flags, items and stage request.
Comparison 1 also requires every pc_ramhash_ram page. Choice means a visible question in a sampled visit.
A sample is the earliest loop-top visit among passing charged release entries for that stage/mode.
Decisions apply to the sampled entry and step only. A gate hit with no timing difference does
not prove a speedup. Load detection uses a stage or area change or departure from play state 3
followed by return to idle play. No-load endpoints cannot approve either path.
UNKNOWN choices include unobserved branches, number input and name entry.
""")
    print(data.get('summary', 'Replay coverage UNKNOWN.'))
    scenes = data.get('scenes', {})
    if control:
        print(f"\nIndependent comparison 1 (`--pacing-only`, first-fights 00/01 at pass {control['frame']}) "
              + control['result'])
    paced = (control['result'].startswith('PASS ') if control else
             any(r.get('pacing', '').startswith('PASS ') for r in scenes.values()))
    groups = defaultdict(list)
    for key, rec in scenes.items():
        if not key.endswith('/ff'):
            groups[disposition(rec, paced).split(' · ')[0]].append(key)
    print('\nSampled stage/mode decisions excluding the FF sentinel — ' +
          ', '.join(f'{k} {len(v)}' for k, v in sorted(groups.items())))
    print()
    for label, keys in sorted(groups.items()):
        print(f"- {label} — " + ', '.join(sorted(keys)))
    print("- Offer no skip for UNKNOWN or unsampled entries.")
    print('\nEmpty modes (hex) ' + ', '.join(f'{i:02x}' for i, v in enumerate(slots) if not v))
    print('\n| Mode | Stage and start | Handler, gate → block · scene effects | Choice and replay | Implementation |')
    print('|---|---|---|---|---|')
    for mode, addr in enumerate(slots):
        if not addr:
            continue
        owners = candidates(units, mode, addr)
        measured = [units['st' + k[:2]] for k in data.get('scenes', {}) if k.endswith(f'/{mode:02x}') and 'st' + k[:2] in units]
        if measured:
            owners = list(dict.fromkeys(owners + measured))
        for u in owners or [None]:
            handler = main if addr < 0x80100000 else u
            name = handler.lookup(addr) if handler else None
            detail = '<br>'.join(handler.walk(name, set())) if name else f'UNKNOWN Scene_mode_handlers[{mode}]'
            stage = u.name if u else 'UNKNOWN'
            rec = data.get('scenes', {}).get(f'{stage[2:]}/{mode:02x}')
            start = u.starts.get(mode) if u else None
            origin = ', '.join(start) if start else ('observed' if rec else f'inferred UNKNOWN [{mode}]')
            if mode in main.starts:
                origin += ' · main/' + main.starts[mode][0]
            replay = 'UNKNOWN' if not data.get('complete') else 'none'
            choice = 'UNKNOWN'
            if rec:
                replay = ', '.join(rec['entries']) + f" (sample {rec['sample'][1]} @ {rec['sample'][0]})"
                choice = 'yes' if rec['choice'] else 'none observed'
                if 'gate' in rec:
                    replay += ' · gate %d → %d' % tuple(rec['gate'])
                if rec.get('buttons'):
                    replay += f" · {rec['buttons']} button passes"
            result = disposition(rec, paced)
            if rec and 'pacing' in rec:
                result += ' · pacing ' + rec['pacing']
            row = [f'{mode:02x}', stage + ' ' + origin, detail, choice + ' · ' + replay, result]
            print('| ' + ' | '.join(x.replace('|', '&#124;') for x in row) + ' |')
    print('\nMode FF bypasses dispatch (main/cd_loader.c:3562). Excluded observations follow.\n')
    for key, rec in scenes.items():
        if key.endswith('/ff'):
            print(f"- {key} — " + ', '.join(rec['entries']))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('visits', type=Path, nargs='?')
    parser.add_argument("--control", type=Path, help="independent --pacing-only result")
    args = parser.parse_args()
    render(json.loads(args.visits.read_text()) if args.visits else {},
           json.loads(args.control.read_text()) if args.control else None)
