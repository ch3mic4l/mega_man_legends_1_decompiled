#!/usr/bin/env python3
"""Which scenes are services, not cutscenes (Skip cutscene, src/pc/features/skip/skip.c; docs/pc-skip.md). Needs `make extract` and configure.

1. The timeline of every scene mode: the cue tables its code installs, read from the game's own overlays.
2. Every message text that opens a list or a purchase, and which scene modes' code starts it: those are the shops of skip_scenes.c.
A shop missing there or one too many, a timeline that cannot be read, a text that cannot be parsed or a mode without code ends the run with 1: nothing is left out silently.
"""
from collections import defaultdict
from pathlib import Path
import re
import struct
import sys

import yaml

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
import glyph_census  # noqa: E402
from mmlarc import walk_archive  # noqa: E402
from pc import scene_census  # noqa: E402

EXE = 0x8000F800
MESSAGES = 0x80153000       # STAGE_MSG_DATA
CHOICES = {0x97, 0xE8, 0xEA, 0xCE, 0xD9, 0xDC, 0xE2, 0xE4, 0xE9, 0xEC}
LISTS = {0xB8, 0xBE, 0xDC, 0xDD, 0xB7}          # lists of things the player owns or may buy
SHOP = {0xB8, 0xBE, 0xDC, 0xDD, 0xBC, 0xBD, 0xC4, 0xD2}      # a list of wares, a price, a payment; C8 only gives (a prize)
TABLE = ROOT / 'src/pc/features/skip/skip_scenes.c'
PRICES = {0xBC: 'BC try to pay', 0xBD: 'BD apply', 0xC4: 'C4 fee', 0xC8: 'C8 add', 0xD2: 'D2 pay'}
# where a command names other entries of its bank: offsets in the command, None: every operand byte (more than there are, never fewer)
TARGETS = {0xBF: (2,), 0x9C: (3, 4), 0xA6: (3, 4), 0x99: (2,), 0xB9: (3,), 0xBB: (4,), 0x90: (1,)}
ALL = {0xD5, 0x97, 0xE8, 0xEA, 0xB5, 0xB8, 0xBE, 0xC2, 0xC3, 0xCA, 0xD9, 0xDC, 0xE2, 0xE4, 0xEB, 0xEC}
INSTALL = re.compile(r'(?:script_record|\bfA4|Scene_script_record_address|table_address|Scene_start_script\(|QUAD_WORD\([^;]*?fA7)[^;=(]*[=(,]?\s*(?:PS1_A\()?&?\b'
                     r'(\w+(?:_cues(?:_[ab])?|_cue_rows|_cue_table|_handler_rows|_callback|_script)|D_80\w{6})\b')
MENU_TEXTS = {'SUB_KEY', 'SUB_WPN'}     # the START menu's own texts, files 204 and 205: a menu is main state 4, and the prompt needs 3 (play)
MENU_LOAD = re.compile(r'\bCd_enqueue_\w+\([^;]*\b(?:0x0*C[CD]|204|205)\b', re.I)
PAYS = re.compile(r'\bGame_zenny_add\(\s*-')       # a payment made by code, not by a text
START = re.compile(r'\b(Moji_start_stage_message|Player_post_request)\(([^;]*)\);')



def listed(text):
    """The shops of skip_scenes.c, as (stage, mode)."""
    body = re.search(r'pc_skip_shops\[\] = \{\n(.*?)^\};', text, re.S | re.M)
    rows = [re.fullmatch(r'\{0x([0-9A-F]{2}), 0x([0-9A-F]{2})\},', line.strip()) for line in body[1].splitlines()] if body else []
    if not rows or None in rows:
        raise ValueError('pc_skip_shops cannot be read')
    return {(int(r[1], 16), int(r[2], 16)) for r in rows}


def disagreement(found, table):
    """One line for each scene that only the scripts or only the table call a shop."""
    return [f'scene {s:02X}/{m:02X} {why}' for scenes, why in ((found - table, 'opens a price list or takes a payment, but is not in pc_skip_shops'),
                                                               (table - found, 'is in pc_skip_shops, but no text it starts opens a price list')) for s, m in sorted(scenes)]


def timeline(image, base, address, most=64):
    """The records {first, second, frames, handler} up to the first byte 0xFF."""
    rows, at = [], address - base
    while 0 <= at and at + 8 <= len(image):
        first, second, frames, handler = struct.unpack_from('<BBhI', image, at)
        if first == 0xFF:
            return rows
        rows.append((first, second, frames, handler))
        at += 8
        if len(rows) == most:
            break
    raise ValueError(f'timeline at {address:#x} has no end')


def held(rows):
    """One record that never ends, with the end marker behind it: a shot held until something else ends the scene."""
    return len(rows) == 1 and rows[0][2] == -1


def loaded_in_play(units, menu):
    """The functions that load a menu text, or name one that does, and are not run by the START menu alone. No loader at all is a fault too."""
    loads = {(u, f) for u, unit in units.items() for f in unit.bodies if MENU_LOAD.search(unit.bodies[f][2])}
    if not loads:
        return ['nothing loads them']
    names = re.compile(r'\b(?:%s)\b' % '|'.join(sorted({f for _, f in loads} | {'Start_step_menu_screen'})))
    named = {(u, f) for u, unit in units.items() for f in unit.bodies if names.search(unit.bodies[f][2])}
    return [f'{u}:{f}' for u, f in sorted(loads | named) if u != 'main' or f not in menu]


def commands(text, lengths):
    pos = choices = 0
    while pos < len(text):
        op = text[pos]
        if op < 0x84:
            pos += 1
            continue
        if op == 0x93:
            size = lengths.get(0x9300 + text[pos + 1])
        elif op == 0xD5:
            size = 2 + text[pos + 1]
        elif op in (0x97, 0xE8, 0xEA):
            size, choices = 2 + choices, 0
        else:
            size = lengths.get(op)
        if not size or pos + size > len(text):
            raise ValueError(f'command {op:#x} at {pos:#x}')
        choices += op in (0x96, 0xAD, 0xB7)
        yield text[pos:pos + size]
        pos += size


def bank_entries(bank, lengths):
    """entry -> (its commands' opcodes, the entries it names)."""
    at = glyph_census.offsets(bank, 0) + [len(bank)]
    out = {}
    for n, (a, b) in enumerate(zip(at, at[1:])):
        ops, to = set(), set()
        for c in commands(bank[a:b], lengths):
            ops.add(c[0])
            if c[0] in TARGETS:
                to.update(c[i] for i in TARGETS[c[0]])
            elif c[0] in ALL:
                to.update(c[1:])
        out[n] = ops, {t for t in to if t < len(at) - 1}
    return out


def reach(entries, start):
    seen, todo = set(), [start]
    while todo:
        n = todo.pop()
        if n in seen or n not in entries:
            continue
        seen.add(n)
        todo.extend(entries[n][1])
    return seen


def closure(unit, image, base, name):
    """Every function of the overlay that the named one may run: the names in its body, and the addresses in the tables it names."""
    seen, todo = set(), [name]
    while todo:
        f = todo.pop()
        if f in seen or f not in unit.bodies:
            continue
        seen.add(f)
        for word in set(re.findall(r'\b[A-Za-z_]\w+\b', unit.bodies[f][2])):
            if word in unit.bodies:
                todo.append(word)
            elif unit.symbols.get(word, 0) >= base and unit.symbols[word] - base < len(image):
                a = unit.symbols[word] - base
                for i in range(a, min(a + 4 * 200, len(image) - 3), 4):
                    if i > a and base + i in unit.by_addr:
                        break
                    child = unit.lookup(struct.unpack_from('<I', image, i)[0])
                    if child:
                        todo.append(child)
    return seen


def main():
    problems = []
    lengths = glyph_census.dispatch((glyph_census.ROOT / 'disc/ROCK_NEO.EXE').read_bytes())
    exe = (glyph_census.ROOT / 'disc/ROCK_NEO.EXE').read_bytes()
    units = {k: scene_census.Unit(k) for k in ['main'] + [f'st{i:02x}' for i in range(31)]}
    bases = {u['id']: int(u['vram'], 16) for u in yaml.safe_load((ROOT / 'config/overlays.us.yaml').read_text())['units']}
    images = {k: ((glyph_census.ROOT / f'ovl/{k}.bin').read_bytes(), bases[k]) for k in units if k != 'main'}
    images['main'] = exe, EXE

    banks, others = defaultdict(set), defaultdict(set)
    for path in sorted((glyph_census.ROOT / 'disc/CDDATA/DAT').glob('*.BIN')):
        for chunk in walk_archive(path.read_bytes()):
            h = chunk.header
            if h.path.lower().endswith('.msg'):
                (banks if h.param == MESSAGES else others)[chunk.payload[:h.size]].add(path.stem)
    texts = {}
    for bank, names in banks.items():
        try:
            texts[bank] = bank_entries(bank, lengths)
        except (ValueError, IndexError, struct.error) as e:
            problems.append(f'text bank of {sorted(names)}: {e}')
    menu = closure(units['main'], exe, EXE, 'Start_menu_state')
    for bank, names in others.items():      # texts loaded elsewhere have no scene here, so none but the START menu's may open a list
        try:
            sells = [n for n, (ops, _) in bank_entries(bank, lengths).items() if ops & SHOP]
        except (ValueError, IndexError, struct.error) as e:
            sells = [f'unreadable: {e}']
        else:
            if sells and names <= MENU_TEXTS:
                sells = [f'in play, by {f}' for f in loaded_in_play(units, menu)]
                print(f"texts of the START menu alone: {' '.join(sorted(names))}: {'no' if sells else 'yes'}")
        if sells:
            problems.append(f'text bank of {sorted(names)}, not at {MESSAGES:#x}: entries {sells} open a price list or cannot be read')
    print(f'banks at another address: {len(others)}')
    print(f'banks {len(banks)} in {sum(map(len, banks.values()))} archives, entries {sum(map(len, texts.values()))}')

    slots = units['main'].tables[units['main'].symbols['Scene_mode_handlers']]
    starts = defaultdict(set)       # (stage, entry) -> modes; entry None: worked out at run time, so any text of the stage
    alike, pay = [], set()
    print('\n## Timelines')
    for mode, address in enumerate(slots):
        if not address:
            continue
        found = scene_census.candidates(units, mode, address) if address >= 0x80100000 else [units['main']]
        if not found:
            problems.append(f'mode {mode:02X}: no code')
        for unit in found:
            image, base = images[unit.name]
            root = unit.lookup(address)
            functions = closure(unit, image, base, root) if root else set()
            if not functions:
                problems.append(f'mode {mode:02X} {unit.name}: no code at {address:#x}')
            tables = sorted({t for f in functions for t in INSTALL.findall(unit.bodies[f][2])})
            shapes = []
            for t in tables:
                if t not in unit.symbols:
                    problems.append(f'mode {mode:02X} {unit.name}: no address for {t}')
                    continue
                try:
                    rows = timeline(image, base, unit.symbols[t])
                except ValueError as e:
                    problems.append(f'mode {mode:02X} {unit.name} {t}: {e}')
                    continue
                shapes.append(f"{t}[{' '.join(str(r[2]) for r in rows[:12])}{' ...' if len(rows) > 12 else ''}]")
                if held(rows):
                    alike.append((unit.name, mode, t))
            entries = set()
            if any(PAYS.search(unit.bodies[f][2]) for f in functions):
                pay.add((unit.name, mode))
            for f in functions:
                for call, args in START.findall(unit.bodies[f][2]):
                    entries.add(args.strip() if call.startswith('Moji') else 'post ' + args.strip())
                    last = args.split(',')[1 if call.startswith('Moji') else 2].strip() if args.count(',') else ''
                    starts[unit.name, int(last.rstrip('Uu'), 0) if re.fullmatch(scene_census.NUMBER + '[Uu]?', last) else None].add(mode)
            print(f"{unit.name}/{mode:02X} {root}: {' '.join(shapes) or 'NONE'} | spawns {any('Scene_spawn' in unit.bodies[f][2] for f in functions)} | texts {sorted(entries)}")
    print('\n## One record that never ends')
    for row in alike:
        print('%s/%02X %s' % row)

    print('\n## Texts with a list or a purchase, and the scene modes that start them')
    payers = {(name, f) for name, u in units.items() for f in u.bodies if PAYS.search(u.bodies[f][2])}
    if not payers:
        problems.append('no code takes a payment: Game_zenny_add is no longer how')
    print('payments by code:', ' '.join(f'{u}:{f}' for u, f in sorted(payers)))
    print('scenes whose code takes a payment:', ' '.join(f'{u}/{m:02X}' for u, m in sorted(pay)) or 'none')
    shops = {(int(u[2:], 16), m) for u, m in pay if u != 'main'}
    problems += [f'main scene {m:02X} takes a payment in every stage' for u, m in sorted(pay) if u == 'main']
    for bank, names in sorted(banks.items(), key=lambda x: sorted(x[1])):
        entries = texts.get(bank, {})
        for n in entries:
            ops = set().union(*(entries[k][0] for k in reach(entries, n)))
            if not ops & (LISTS | set(PRICES)):
                continue
            own = entries[n][0]
            who = {(name[:4].lower(), m) for name in names for e in (n, None) for m in starts.get((name[:4].lower(), e), ())}
            modes = {m for _, m in who}
            if ops & SHOP:
                shops |= {(int(unit[2:], 16), m) for unit, m in who}
            if own & (LISTS | set(PRICES)) or modes:
                print(f"{min(names)}(+{len(names) - 1}) entry {n}: own {' '.join(f'{o:02X}' for o in sorted(own & (LISTS | set(PRICES) | CHOICES)))}"
                      f" reach {' '.join(f'{o:02X}' for o in sorted(ops & (LISTS | set(PRICES) | CHOICES)))} scenes {[f'{m:02X}' for m in sorted(modes)]}")
    print('\n## Shops', ' '.join(f'{s:02X}/{m:02X}' for s, m in sorted(shops)) or 'none')
    problems += disagreement(shops, listed(TABLE.read_text()))
    for p in problems:
        print('PROBLEM', p)
    print(f'skip-talks: {len(problems)} problems')
    return 1 if problems else 0


if __name__ == '__main__':
    sys.exit(main())
