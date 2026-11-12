#!/usr/bin/env python3
"""The press script: scripted pad input as a text file (docs/emulator.md, "Input recording and the Jev player").

A press script is the artefact every input source leaves behind (a human recorded with `jev_play.py record`, the Jev player, a hand-written
list): one press per line, in the spelling of `pc_game --press`,

    MOMENT BUTTON[+BUTTON...][,HOLD]        e.g.   cd:9+400 START      pass:4600 UP,100      pass:5980 R2+SQUARE,10

`MOMENT` is `pass:P` (the P-th arrival at the top of the game's frame loop) or `cd:N+K`; HOLD is a count of passes (default 6). Blank lines
and `#` comments are ignored. The same file is replayed by `pc_game` (`script_to_pc_args`), by `redux/frame_probe.lua` through
`tools/pc/redux_frame.py` (`script_to_presses`) and by `redux/jev_probe.lua`'s replay mode. Presses may overlap; the pad is given the union
of the buttons of the presses that are down (the semantics of frame_probe.lua and of the PC pad core).

`samples_to_presses` turns a pad recording (the pad mask at each pass where it changed) into presses. Pure Python, no Redux.
"""
import re

BUTTONS = ("SELECT", "START", "UP", "RIGHT", "DOWN", "LEFT", "L1", "L2", "R1", "R2", "TRIANGLE", "CIRCLE", "CROSS", "SQUARE")
DEFAULT_HOLD = 6
MIN_REDUX_HOLD = 4        # redux/frame_probe.lua MIN_HOLD: the pad is never shown a tap shorter than four frames
MAX_HOLD = 1_000_000
MAX_PRESSES = 200_000

PASS_RE = re.compile(r"pass:([1-9][0-9]{0,9})$")
CD_RE = re.compile(r"cd:([1-9][0-9]{0,9})\+([1-9][0-9]{0,9})$")
LINE_RE = re.compile(r"(\S+)\s+([A-Z0-9]+(?:\+[A-Z0-9]+)*)(?:,(\d+))?$")

# the Redux pad's button numbers (PCSX.CONSTS.PAD.BUTTON): bit i of the SIO mask; redux/jev_probe.lua prints a recorded pad as this mask
BUTTON_BIT = {"SELECT": 0, "L3": 1, "R3": 2, "START": 3, "UP": 4, "RIGHT": 5, "DOWN": 6, "LEFT": 7,
              "L2": 8, "R2": 9, "L1": 10, "R1": 11, "TRIANGLE": 12, "CIRCLE": 13, "CROSS": 14, "SQUARE": 15}


class ScriptError(ValueError):
    pass


def valid_moment(spec):
    m = PASS_RE.fullmatch(spec) or CD_RE.fullmatch(spec)
    return bool(m) and all(int(g) <= 0x7FFFFFFF for g in m.groups())


def norm_buttons(names):
    """The buttons of a chord in BUTTONS' order, each once; an unknown name is a ScriptError."""
    s = set(names)
    bad = sorted(s - set(BUTTONS))
    if bad or not s:
        raise ScriptError("not a pad button: " + (", ".join(bad) or "(none)"))
    return "+".join(b for b in BUTTONS if b in s)


def parse_script(text, min_hold=MIN_REDUX_HOLD):
    """[{spec, button, hold}] from a press script's text; a malformed line is a ScriptError naming its number. `min_hold` 1 is for
    scripts only pc_game plays (its --press-file takes a 1-pass hold; m7-pcplay7's hand-placed `UP,3`)."""
    out = []
    for n, raw in enumerate(text.splitlines(), 1):
        line = raw.split("#", 1)[0].strip()
        if not line:
            continue
        m = LINE_RE.fullmatch(line)
        if not m:
            raise ScriptError(f"line {n}: not `MOMENT BUTTON[+BUTTON...][,HOLD]`: {raw.strip()!r}")
        spec, buttons, hold = m.group(1), m.group(2), m.group(3)
        if not valid_moment(spec):
            raise ScriptError(f"line {n}: {spec!r} is not pass:P or cd:N+K with counts of at least 1")
        try:
            button = norm_buttons(buttons.split("+"))
        except ScriptError as e:
            raise ScriptError(f"line {n}: {e}") from e
        h = int(hold) if hold is not None else DEFAULT_HOLD
        if not min_hold <= h <= MAX_HOLD:
            raise ScriptError(f"line {n}: the hold must be {min_hold}..{MAX_HOLD} passes"
                              + (" (the Redux pad needs four frames)" if min_hold >= MIN_REDUX_HOLD else ""))
        out.append({"spec": spec, "button": button, "hold": h})
        if len(out) > MAX_PRESSES:
            raise ScriptError(f"more than {MAX_PRESSES} presses")
    return out


def format_script(presses, header=(), min_hold=MIN_REDUX_HOLD):
    """The text of a press script; `header` lines become `# ` comments. Parsed back by `parse_script` (same `min_hold`) to the same
    presses."""
    lines = [f"# {h}" for h in header]
    for p in presses:
        if not valid_moment(p["spec"]):
            raise ScriptError(f"not a moment: {p['spec']!r}")
        hold = p.get("hold", DEFAULT_HOLD)
        if not min_hold <= hold <= MAX_HOLD:
            raise ScriptError(f"{p['spec']}: hold {hold} out of range")
        lines.append(f"{p['spec']} {norm_buttons(p['button'].split('+'))},{hold}")
    return "\n".join(lines) + "\n"


def file_pairs(text):
    """[(moment, what)] of a press script's text split the way `pc_game --press-file` splits it (src/pc/runtime/pad_script.c): one line, two
    words, `#` comments and blank lines dropped. Only the shape is checked here (the program parses the words with its `--press` grammar, so
    a hold under 4 passes is the program's to accept); a line that is not two words is a ScriptError naming its number."""
    out = []
    for n, raw in enumerate(text.splitlines(), 1):
        words = raw.split("#", 1)[0].split()
        if not words:
            continue
        if len(words) != 2:
            raise ScriptError(f"line {n}: not `MOMENT BUTTON[+BUTTON...][,HOLD]`: {raw.strip()!r}")
        out.append((words[0], words[1]))
        if len(out) > MAX_PRESSES:
            raise ScriptError(f"more than {MAX_PRESSES} presses")
    return out


def script_to_presses(text):
    """redux_frame's press dicts ({spec, button, hold}) of a script's text."""
    return parse_script(text)


def script_to_pc_args(presses):
    """pc_game's arguments for the presses: `--press MOMENT BUTTON[+BUTTON...],HOLD` each."""
    return [w for p in presses for w in ("--press", p["spec"], f"{p['button']},{p['hold']}")]


def press_env(presses):
    """The probes' MML_FRAME_PRESS / MML_JEV_PRESS text: `MOMENT|BUTTON[+BUTTON...]|HOLD`, ';'-separated."""
    return ";".join(f"{p['spec']}|{p['button']}|{p['hold']}" for p in presses)


def mask_buttons(mask):
    """The set of button names of a pad mask (bit i = BUTTON_BIT; 1 = down)."""
    return {n for n, b in BUTTON_BIT.items() if mask >> b & 1 and n in BUTTONS}


def pass_masks(presses, end_pass):
    """{pass: set of buttons down} for the `pass:` presses, passes 1..end_pass (a press fired at pass P is down at the tops P..P+hold-1 and
    up at the top P+hold): the pad's wanted state as redux/frame_probe.lua's press_tops computes it. `cd:` presses are not placed."""
    down = {}
    for p in presses:
        m = PASS_RE.fullmatch(p["spec"])
        if not m:
            continue
        start = int(m.group(1))
        names = p["button"].split("+")
        for t in range(start, min(start + p["hold"], end_pass + 1)):
            down.setdefault(t, set()).update(names)
    return down


def samples_to_presses(changes, end_pass):
    """Presses from a pad recording. `changes` = [(pass, mask)] sorted by pass: from that pass on the pad shows `mask` (1 = down) until the
    next entry; the pad is up before the first. Returns (presses, notes). Each button's run of down passes becomes one press (start, hold =
    run length); buttons with the same start and length are one chord. A run shorter than MIN_REDUX_HOLD passes is stretched to it
    (replay cannot show the Redux pad a shorter tap) and listed in `notes`; a run still down at `end_pass` ends there."""
    runs = {}                       # button -> [(start, end exclusive)]
    cur = {}
    prev = 0
    for p, mask in list(changes) + [(end_pass + 1, 0)]:
        names = mask_buttons(mask)
        for b in list(cur):
            if b not in names:
                runs.setdefault(b, []).append((cur.pop(b), p))
        for b in names:
            if b not in cur:
                cur[b] = p
        prev = p
    notes = []
    groups = {}
    for b, rs in runs.items():
        for s, e in rs:
            n = e - s
            if n < MIN_REDUX_HOLD:
                notes.append(f"pass:{s} {b}: down {n} pass(es), stretched to {MIN_REDUX_HOLD}")
                n = MIN_REDUX_HOLD
            groups.setdefault((s, n), []).append(b)
    presses = [{"spec": f"pass:{s}", "button": norm_buttons(bs), "hold": n} for (s, n), bs in sorted(groups.items())]
    return presses, sorted(notes)
