"""The mechanical deletion sweep over a probe log (tests/test_redux_libcd.py, docs/pc-port.md "Audit of the measurement cases"):
for every case and every kind of observation line the log has, remove all of that kind from the case's measuring steps (the `ctrl`
controls stay untouched) and ask `validate` whether the run still passes. A (case, kind) whose removal still passes is a gap unless the
test's allow-list names it with a reason. `per_step=True` removes a kind from one step at a time (every step that has it).
The functions work on log text; nothing is read from the library or the disc."""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools"))
import redux_libcd as rc  # noqa: E402

CONTROL_CASES = ("ctrl",)


def line_kinds(line):
    """The kind(s) of observation a log line is; `None` for the structure lines (case, step, done). Pairs (callback entry and end, a
    callback call and its return) are handled by `split_pairs`."""
    head, _, rest = line.partition(" ")
    if head in ("case", "step", "done"):
        return None
    if head in ("pw", "pr"):
        m = re.fullmatch(r"([0-3]) idx=([0-3?]) ([0-9a-f]{2}|\?) .*", rest)
        off, idx, val = int(m.group(1)), m.group(2), m.group(3)
        if head == "pw":
            if idx == "0" and off == 1:
                return "command"
            if idx == "0" and off == 2:
                return "parameter"
            if off == 0:
                return "index-store"
            if (off in (2, 3) and idx == "2") or (off in (1, 2, 3) and idx == "3"):
                return "volume-store"
            if off == 3 and idx == "1":
                return "interrupt-ack"
            return "port-write-other"
        if off == 3 and idx == "1" and val != "?" and int(val, 16) & 7:
            return f"int{int(val, 16) & 7}-flag"
        if off == 1 and idx == "1":
            return "response-byte"
        return "port-read-other"
    return {"cbsync": "cbsync", "cbready": "cbready", "cbend": "cbend", "take": "take", "take-hdr": "take-hdr", "mem": "mem",
            "ccall": "ccall", "cret": "cret", "ccsync": "ccsync", "call": "call", "ret": "ret", "st0": "st0", "idle": "idle"}[head]


# the kinds as the sweep removes them: single lines, whole pairs, and the `found` field of a take
PAIR_KINDS = {"cbsync-pair": ("cbsync", "cbend sync"), "cbready-pair": ("cbready", "cbend ready"), "callback-call": ("ccall", "cret"),
              "call-return": ("call", "ret")}
LAST_KINDS = {"cbsync-last-pair": "cbsync-pair", "cbready-last-pair": "cbready-pair"}     # the last whole pair of a step that has exactly two
FIELD_KINDS = ("found", "cb-result", "touched")       # fields of a line that carry evidence, blanked by `remove_kind`
LINE_KINDS = ("command", "parameter", "index-store", "volume-store", "interrupt-ack", "int1-flag", "int2-flag", "int3-flag", "int5-flag",
              "response-byte", "port-write-other", "port-read-other", "take", "take-hdr", "mem", "ccsync", "st0", "idle")


# the port lines' fields that can be unrecovered (`?`: the register index the probe could not tell, the byte it could not read back): each
# line kind has a `value:<kind>` and an `idx:<kind>` kind, which sets that field to `?` on every line of the kind (the line stays); the
# other fields of the log have no unrecovered form (a callback's interrupt number, a `mem` byte, a header field: the parser refuses a `?`
# there, `test_the_log_formats_have_no_unrecovered_form_but_port_values_and_callback_results`), a callback's result bytes (`cb-result`) and
# a take's `found` have theirs and are FIELD_KINDS
PORT_KINDS = ("command", "parameter", "index-store", "volume-store", "interrupt-ack", "port-write-other", "int1-flag", "int2-flag", "int3-flag",
              "int5-flag", "response-byte", "port-read-other")
BLANK_KINDS = tuple(f"{f}:{k}" for k in PORT_KINDS for f in ("value", "idx"))


def blank_port_field(ln, field):
    """The port line `ln` with its value (`field` 'value') or register index ('idx') unrecovered."""
    m = re.fullmatch(r"(p[wr] [0-3]) idx=(\S+) (\S+)( pc=.*)", ln)
    idx, val = ("?", m.group(3)) if field == "idx" else (m.group(2), "?")
    return f"{m.group(1)} idx={idx} {val}{m.group(4)}"


def blocks(text):
    """[(case, tag, [lines])] one per step (the lines after its `step` line up to the next); `done` is dropped and re-added."""
    out, case, pending = [], None, None
    for ln in text.splitlines():
        if not ln.strip() or ln.strip() == "done":
            continue
        if ln.startswith("case "):
            case = ln.split()[1]
            pending = ln
        elif ln.startswith("step "):
            out.append([case, ln.split()[1], ([pending] if pending else []) + [ln]])
            pending = None
        else:
            out[-1][2].append(ln)
    return out


def join(bl):
    return "".join(ln + "\n" for _, _, lines in bl for ln in lines) + "done\n"


def callback_pairs(lines, kind):
    """[(entry index, end index)] of the callbacks of `kind` ('sync'|'ready') in `lines`, matched last-in first-out."""
    stack, out = [], []
    for i, ln in enumerate(lines):
        tok = ln.split()[0]
        if tok in ("cbsync", "cbready"):
            stack.append((tok[2:], i))
        elif tok == "cbend" and stack and stack[-1][0] == ln.split()[1]:
            kk, j = stack.pop()
            if kk == kind:
                out.append((j, i))
    return out


def present_kinds(lines):
    """The set of kinds (LINE_KINDS, PAIR_KINDS, LAST_KINDS, FIELD_KINDS, BLANK_KINDS) present in a step's lines."""
    out = set()
    for last in LAST_KINDS:
        if len(callback_pairs(lines, "sync" if last.startswith("cbsync") else "ready")) == 2:
            out.add(last)
    for ln in lines:
        k = line_kinds(ln)
        if k in LINE_KINDS:
            out.add(k)
        if k in PORT_KINDS:
            m = re.fullmatch(r"p[wr] [0-3] idx=(\S+) (\S+) .*", ln)
            if m.group(1) != "?":
                out.add(f"idx:{k}")
            if m.group(2) != "?":
                out.add(f"value:{k}")
        if k == "take" and "found=none" not in ln:
            out.add("found")
        if k == "take" and "touched=0" not in ln:
            out.add("touched")
        if k in ("cbsync", "cbready") and "-" not in ln.split()[2]:
            out.add("cb-result")
    for kind in ("cbsync-pair", "cbready-pair"):
        if callback_pairs(lines, kind[2:kind.index("-")]):
            out.add(kind)
    names = {ln.split()[0] for ln in lines}
    for kind in ("callback-call", "call-return"):
        a, b = PAIR_KINDS[kind]
        if a in names and b in names:
            out.add(kind)
    return out


def remove_kind(lines, kind):
    """`lines` (one step) with every observation of `kind` removed (blanked, for the field kinds)."""
    if kind in BLANK_KINDS:
        field, _, base = kind.partition(":")
        return [blank_port_field(ln, field) if line_kinds(ln) == base else ln for ln in lines]
    if kind == "found":
        return [re.sub(r" found=\S+", " found=none", ln) if ln.startswith("take ") else ln for ln in lines]
    if kind == "touched":
        return [re.sub(r" touched=\d+", " touched=0", ln) if ln.startswith("take ") else ln for ln in lines]
    if kind == "cb-result":
        return [re.sub(r"^(cb(?:sync|ready) \d+) [0-9a-f]+", r"\1 --------------", ln) if ln.startswith(("cbsync ", "cbready ")) else ln
                for ln in lines]
    if kind in LAST_KINDS:
        pairs = callback_pairs(lines, "sync" if kind.startswith("cbsync") else "ready")
        drop = set(pairs[-1]) if pairs else set()
        return [ln for i, ln in enumerate(lines) if i not in drop]
    if kind in PAIR_KINDS:
        a, b = PAIR_KINDS[kind]
        if kind in ("cbsync-pair", "cbready-pair"):      # last-in first-out
            drop = {i for pair in callback_pairs(lines, a[2:]) for i in pair}
            return [ln for i, ln in enumerate(lines) if i not in drop]
        return [ln for ln in lines if ln.split()[0] not in (a, b)]
    return [ln for ln in lines if line_kinds(ln) != kind]


def parse_block(case, lines):
    """The StepLog of one step's lines (the `case` line is added when the block does not start with it)."""
    text = "".join(ln + "\n" for ln in lines)
    if not lines[0].startswith("case "):
        text = f"case {case}\n" + text
    (log,) = rc.parse_log(text)
    return log


def check(plan, logs, picks):
    """True if `validate` accepts the steps at positions `picks` (a step, its neighbours that may be the other half of a pair, and the
    controls: the run-wide checks need their events)."""
    sub_plan, sub_logs = [plan[i] for i in picks], [logs[i] for i in picks]
    return not rc.validate(sub_plan, sub_logs, "done\n", f"PASS steps={len(picks)}")


def resolve(plan, logs):
    """The plan resolved the way the runner does, but taking each step's function and arguments from the log (the identity check is
    tested elsewhere; here only the evidence matters)."""
    assert [(s.case, s.tag) for s in logs] == [(p["case"], p["tag"]) for p in plan]
    return [dict(p, fn=s.fn, args=list(s.args)) for p, s in zip(plan, logs)]


def sweep(plan, text, per_step=False, only_kinds=None):
    """[(case, kind, tags)] whose removal from the measuring steps leaves the run passing. With `per_step`, each step on its own (tags
    names that step); otherwise every step of the case at once. The controls (`ctrl`) are never touched."""
    bl = blocks(text)
    logs = rc.parse_log(text)
    plan = resolve(plan, logs)
    ctrl = [i for i, b in enumerate(bl) if b[0] in CONTROL_CASES]
    assert check(plan, logs, list(range(len(bl)))), "the baseline log does not validate"
    cases = []
    for c, _, _ in bl:
        if c not in cases and c not in CONTROL_CASES:
            cases.append(c)
    gaps = []
    for case in cases:
        idxs = [i for i, b in enumerate(bl) if b[0] == case]
        kinds = sorted(set().union(*(present_kinds(bl[i][2]) for i in idxs)))
        for kind in kinds:
            if only_kinds and kind not in only_kinds:
                continue
            have = [i for i in idxs if kind in present_kinds(bl[i][2])]
            if per_step:
                done = set()
                for i in have:
                    # a SeekP/Init and the CdSync(0) that waits for it are one measurement (`pair`): the kind goes from both
                    group = [k for k in idxs if (plan[k].get("expect") or {}).get("pair") == (plan[i].get("expect") or {}).get("pair")] \
                        if (plan[i].get("expect") or {}).get("pair") else [i]
                    if i in done:
                        continue
                    done |= set(group)
                    new = list(logs)
                    try:
                        for k in group:
                            if kind in present_kinds(bl[k][2]):
                                new[k] = parse_block(case, remove_kind(bl[k][2], kind))
                    except ValueError:
                        continue            # the log no longer parses: the run fails
                    picks = sorted({j for k in group for j in (k - 1, k, k + 1) if 0 <= j < len(bl) and bl[j][0] == case} | set(ctrl))
                    if check(plan, new, picks):
                        gaps.append((case, kind, [bl[k][1] for k in group if kind in present_kinds(bl[k][2])]))
            else:
                new = list(logs)
                try:
                    for i in have:
                        new[i] = parse_block(case, remove_kind(bl[i][2], kind))
                except ValueError:
                    continue
                if check(plan, new, sorted(set(idxs) | set(ctrl))):
                    gaps.append((case, kind, [bl[i][1] for i in have]))
    return gaps


# --- what the plan does not require, and why -----------------------------------------------------------------------------
# (cases, kind, steps, reason): a removal of `kind` from a step of one of these cases (a regex fullmatch on the case name and on the step's
# tag) may leave the run passing. Every other (case, kind) removal must fail `validate`. docs/pc-port.md, "Audit of the measurement cases",
# lists the same rows; a test compares the two.
BOOKKEEPING = ("register-index selects and port reads/writes outside the interrupt flag, the response FIFO, the command, the parameters and "
               "the volume registers, and the acknowledge's value (its register index is required: it ends the response read): the library's "
               "protocol bookkeeping; no fact rests on them and the `ctrl` control checks that the instrumentation sees such accesses")
SYNC_Q6 = ("Q6's sync-callback facts (intr 2 for every command that ended well) rest on `ack` and `lib`; here the callback is a by-product "
           "of a command whose state or timing is what is measured")
TAKE_INCIDENTAL = ("the sector take is on from the case's set-up; this case's facts are INT times or states, no sector identity is read "
                   "from the take")
# the kinds of a flag read or a port line also come as `idx:<kind>` and `value:<kind>` (the register index or the byte unrecovered)
FIELDS = r"(?:(?:idx|value):)?"
ALLOW = [
    (r".*", FIELDS + "(?:index-store|port-read-other|port-write-other)|value:interrupt-ack", r".*", BOOKKEEPING),
    (r"fresh|getlocp|pause|read|readpos|reset|resetstate|resume|seek|seekthr|setloc|stall|xa", "cbsync-pair", r".*", SYNC_Q6),
    (r"cbctl", "cbsync-pair", r"Setmode-a0|wait-172|Setloc-.*|Getstat-after-.*|ReadS-resume-.*|Pause-(CdControl.*|end)", SYNC_Q6),
    (r"resbuf", "cbsync-pair", r"Setmode-a0|to-172|Setloc-172|ReadS", SYNC_Q6),
    (r"ack|getlocp|pause|read|resbuf|stall", "take|take-hdr|found", r".*", TAKE_INCIDENTAL),
    (r"cbctl", "take-hdr|found", r"ReadS-Pause-in-ready-.*|ReadS-GetlocP-in-ready",
     "the ready callback's take in the Pause/GetlocP-from-a-callback steps feeds the callback count (`takes`); Q12's sector-identity facts "
     "come from the resumed ReadS of each pair (located, header read)"),
    (r"fresh", "cbsync-last-pair", r"ReadS-no-Setloc",
     "Q8 states the INT5 and the ready callback called with interrupt 5 (both required: `int5`, `ready5`); it does not state the sync callback "
     "the library also makes for that INT5"),
    (r"setloc", FIELDS + "int2-flag|cbsync-last-pair", r"ReadS-after-bad",
     "a read after a bad SeekP: no fact of Q7 (the Setloc steps' INT3 and stat) rests on whether an earlier command's INT2 or sync callback "
     "still comes; it is an outcome, not planned"),
]


def split_alternatives(rx):
    """The top-level alternatives of a regex (`a|(b|c)|d` -> `a`, `(b|c)`, `d`)."""
    out, depth, cur = [], 0, ""
    for ch in rx:
        if ch == "|" and depth == 0:
            out.append(cur)
            cur = ""
            continue
        depth += (ch == "(") - (ch == ")")
        cur += ch
    return out + [cur]


def stale(gaps):
    """[(row index, field, alternative)] of the allow-list's alternatives (of the cases, kinds and steps) that no gap in `gaps` needs: a row
    that no longer covers a deletion that passes is a requirement somebody added (or a step somebody renamed) and the row must lose it."""
    out = []
    for n, (cases, kinds, steps, _) in enumerate(ALLOW):
        covered = [(c, k, t) for c, k, tags in gaps for t in tags
                   if re.fullmatch(cases, c) and re.fullmatch(kinds, k) and re.fullmatch(steps, t)]
        for field, rx in (("cases", cases), ("kinds", kinds), ("steps", steps)):
            for alt in split_alternatives(rx):
                if alt == ".*" or alt == FIELDS:
                    continue
                pos = {"cases": 0, "kinds": 1, "steps": 2}[field]
                if not any(re.fullmatch(alt, g[pos]) for g in covered):
                    out.append((n, field, alt))
    return out


def allowed(case, kind, tag):
    """The reason (str) the removal of `kind` from step `tag` of `case` may pass, or None."""
    for cases, kinds, steps, reason in ALLOW:
        if re.fullmatch(cases, case) and re.fullmatch(kinds, kind) and re.fullmatch(steps, tag):
            return reason
    return None


def unexpected(gaps):
    """[(case, kind, tags)] of `gaps` (from `sweep`) that the allow-list does not cover: the tags it does not cover, per (case, kind)."""
    out = []
    for case, kind, tags in gaps:
        left = [t for t in tags if allowed(case, kind, t) is None]
        if left:
            out.append((case, kind, left))
    return out


def doc_rows():
    """The allow-list as the rows of the doc's table (docs/pc-port.md): `| cases | kind | steps | reason |`, a regex in backticks with `|`
    escaped as `\\|`."""
    esc = lambda rx: "`" + rx.replace("|", "\\|") + "`"      # noqa: E731
    return [f"| {esc(c)} | {esc(k)} | {esc(s)} | {r} |" for c, k, s, r in ALLOW]


if __name__ == "__main__":
    print("\n".join(doc_rows()))
