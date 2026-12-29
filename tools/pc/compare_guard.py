"""One guard for tools that compare two runs: a comparison that did not look at everything cannot say PASS (retro 2026-12-24 #3).

    guard = Guard('my_tool', 'passes')
    began = Started(trace)                      # before the run that writes `trace`
    guard.pair('route', Side('off', rows_off, program=P, how=(), log=text, output=trace, began=began), Side('on', ...))
    ...                                         # the tool's own comparison
    print(guard.done(every_name_there_should_be))

It raises Refused, a sentence that names the side. It does not judge whether two sides are equal: that stays the tool's.
What it cannot know, the caller has to say: `expect` (how many items a whole side has) or `end` (where the run got to, where it had to),
from somewhere else than the compared data, or two sides that lost the same part look whole."""
from dataclasses import dataclass
import hashlib
import os
from pathlib import Path
import re
import tempfile
import time

# What the game prints when it goes on with less than it was asked for; tests/test_compare_guard.py holds this list against src/pc.
FALLBACK = (
    r'using the original renderer',                     # renderer_opt.c, gpu_select.c: Vulkan cannot start, or stopped (a lost device)
    r'using the standard renderer',                     # video.c: the same of the window's presenter
    r'no renderer after Vulkan stopped',                # video.c
    r'gpu_select: renderer=.* fallbacks=(?!0\b)',       # gpu_select.c, the summary
    r'FSR 1 unavailable at',                            # present.c
    r'does not fit this graphics device; using scale',  # render_scale.c
    r'--option \S+ has no effect',                      # pc_main.c
    r'cannot (open|start) the audio device',            # audio.c
    r'the device refused frames',                       # audio.c
)


class Refused(Exception):
    pass


class Started:
    """Taken before a run: the time by the clock of the folder its outputs are written to, later than any output already there."""

    def __init__(self, *outputs):
        self.began = {}
        for path in map(Path, outputs):
            old, late = _written(path), time.monotonic() + 2
            folder = path.parent
            while not folder.is_dir():
                folder = folder.parent
            while True:
                with tempfile.NamedTemporaryFile(dir=folder) as mark:
                    began = os.stat(mark.name).st_mtime_ns
                if old is None or began > old:
                    break
                if time.monotonic() > late:
                    raise Refused(f'{path.name} has a time in the future: nobody could tell it from the output of this run')
            self.began[path.absolute()] = began

    def fresh(self, name, path):
        path = Path(path).absolute()
        if path not in self.began:
            raise Refused(f'the {name} side: nobody looked at {path.name} before the run')
        written = _written(path)
        if written is not None and (not path.is_file() or not path.stat().st_size):
            raise Refused(f"{path.name} is not a nonempty file")
        if written is None:
            raise Refused(f'the {name} side: {path.name} is missing')
        if written < self.began[path]:
            raise Refused(f'the {name} side: {path.name} is older than the run that should have written it')


def _written(path):
    try:
        return os.stat(path).st_mtime_ns
    except FileNotFoundError:
        return None


@dataclass
class Side:
    name: str
    data: object                # what is compared: bytes or a list
    program: object = None      # the file that ran
    how: tuple = ()             # the arguments that make this run another one than the other side's
    log: str = None             # all it printed, stdout and stderr
    output: object = None       # the file `data` was read from
    began: Started = None
    given: str = ''             # instead of the five above: why this side is no run of this tool (a recorded reference)
    size: tuple = None          # a picture's width and height
    expect: int = None          # len(data) of a whole side
    end: tuple = None           # (where the run got to, where it had to)
    renderer: str = None        # the one that was asked for: the log must name it


class Guard:
    def __init__(self, tool, unit):
        self.tool, self.unit, self.count = tool, unit, {}

    def pair(self, label, a, b, *, same_program='', same_output='', acted='', blank=''):
        """Refuse, or note len(data) as compared. The words say why a thing is meant: `same_program`, `same_output` (equal is a right answer),
        `blank` (one value throughout is). `acted`: a pattern only b's log has, needed when both are the same program and may give the same."""
        if label in self.count:
            raise Refused(f'{label}: compared twice')
        for side in (a, b):
            self.whole(side, blank)
        if len(a.data) != len(b.data):
            raise Refused(f'the {a.name} side has {len(a.data)} {self.unit}, the {b.name} side {len(b.data)}')
        if a.size != b.size:
            raise Refused(f'the {a.name} side is {a.size}, the {b.name} side {b.size}')
        ran = not a.given and not b.given
        if ran and os.path.samefile(a.output, b.output):
            raise Refused(f'the {b.name} side wrote the same file as the {a.name} side: {Path(b.output).name}')
        if ran and _digest(a) == _digest(b):
            if not same_program:
                raise Refused(f'the {b.name} side ran the same program as the {a.name} side')
            if tuple(a.how) == tuple(b.how):
                raise Refused(f'the {b.name} side is the same run as the {a.name} side: {" ".join(map(str, a.how)) or "no argument differs"}')
            if same_output and not acted:
                raise Refused(f'the {b.name} side: nothing shows that {" ".join(map(str, b.how))} did anything')
        if acted and (re.search(acted, a.log or '') or not re.search(acted, b.log or '')):
            raise Refused(f'"{acted}" has to be in the log of the {b.name} side and not of the {a.name} side')
        if not same_output and a.data == b.data:
            raise Refused(f'the {b.name} side is the same as the {a.name} side')
        self.count[label] = len(a.data)

    def only(self, label, count):
        """The tool looked at `count` of them, not at all."""
        if isinstance(count, bool) or not isinstance(count, int) or count < 0:
            raise Refused(f'{label}: count must be a non-negative integer, got {count!r}')
        if label not in self.count:
            raise Refused(f'{label}: was not compared')
        self.count[label] = min(count, self.count[label])

    def done(self, labels):
        """How much was compared, for the last line; refuses when a pair of `labels` was not, or nothing of it."""
        labels = list(labels)
        nothing = [label for label in labels if not (isinstance(self.count.get(label), int)
                                                     and not isinstance(self.count.get(label), bool)
                                                     and self.count[label] > 0)]
        if nothing or not labels:
            raise Refused(f'{self.tool}: nothing was compared: ' + (', '.join(nothing) or 'no pair was asked for'))
        if len(set(labels)) != len(labels):
            raise Refused("duplicate pair requested")
        if set(self.count) != set(labels):
            raise Refused("unrequested pair")
        return f'{self.tool}: compared {sum(self.count[label] for label in labels)} {self.unit} in {len(labels)} pairs'

    def whole(self, s, blank=''):
        """Refuse one side for what is wrong with it alone."""
        what = f'the {s.name} side'
        if s.data is None or len(s.data) == 0:
            raise Refused(f'{what} is missing or empty')
        if s.expect is None and s.end is None:
            raise Refused(f'{what}: nothing says how long a whole one is')
        if s.expect is not None and len(s.data) != s.expect:
            raise Refused(f'{what} has {len(s.data)} {self.unit} of {s.expect}')
        if s.end is not None and s.end[0] != s.end[1]:
            raise Refused(f'{what} ended at {s.end[0]}, not at {s.end[1]}')
        step = 1
        if s.size is not None:
            step, rest = divmod(len(s.data), max(1, s.size[0] * s.size[1]))
            if rest or not step:
                raise Refused(f'{what}: {len(s.data)} bytes are no picture of {s.size[0]}x{s.size[1]}')
        if not blank and len(s.data) > step and s.data[step:] == s.data[:-step]:
            raise Refused(f'{what} is one value throughout')
        if s.given:
            return
        if s.program is None or not Path(s.program).is_file():
            raise Refused(f'{what}: no program {s.program or "was named"}')
        if s.output is None or s.began is None:
            raise Refused(f'{what}: no output file was named, or no time its run began')
        s.began.fresh(s.name, s.output)
        if not s.log:
            raise Refused(f'{what}: no log')
        for line in s.log.splitlines():
            if any(re.search(f, line) for f in FALLBACK):
                raise Refused(f'{what} fell back: {line.strip()[:200]}')
        if s.renderer and not re.search(rf'\brenderer={re.escape(s.renderer)}\b', s.log):
            raise Refused(f'{what}: the log does not name the renderer {s.renderer}')


def _digest(side):
    with open(side.program, 'rb') as f:
        return hashlib.file_digest(f, 'sha256').digest()


def _exact(kind, requested, observed):
    """Ordered pairs keep duplicates visible. A negative control may expect a nonzero exit."""
    want, got = list(requested), list(observed)
    for rows in (want, got):
        seen = set()
        for name, value in rows:
            if not isinstance(name, str) or not name.strip():
                raise Refused(f"missing {kind} name")
            if name in seen:
                raise Refused(f"duplicate {kind} {name}")
            seen.add(name)
            if type(value) is not int or value < (1 if kind == "row" else 0):
                raise Refused(f"{kind} {name}: invalid value {value!r}")
    expected = dict(want)
    for name, value in got:
        if name not in expected:
            raise Refused(f"unrequested {kind} {name}")
        if value != expected[name]:
            raise Refused(f"{kind} {name}: got {value}, expected {expected[name]}")
    for name in expected:
        if name not in seen:
            raise Refused(f"missing {kind} {name}")
    if list(expected) != list(dict(got)):
        raise Refused("children out of order" if kind == "child" else "rows out of order")
    return len(want)


def verdict(tool, requested, observed, *, children, exits, summary, began):
    """Call after semantic checks. Supply ordered (name, whole count) and (child, exit)
    pairs from the plan and the run separately. Pass Started(*paths) from before launch
    for file outputs, or began=None explicitly when there are no output files.
    """
    _exact("child", children, exits)
    if not _exact("row", requested, observed):
        raise Refused("no rows requested")
    if began is not None:
        if not began.began:
            raise Refused("no outputs named")
        for path in began.began:
            began.fresh(tool, path)
    print(f"{tool}: PASS {summary}")
