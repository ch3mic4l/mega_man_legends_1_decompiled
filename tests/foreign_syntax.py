"""Shared foreign-syntax corpus runner (m7-parsercorpus1, retro 2026-12-20 #2; contract matrix row (e)).

The corpus `tests/data/foreign_syntax.yaml` holds input forms (numbers, durations, git revisions: fractions, exponents, nan/inf,
signs, non-ASCII digits, 5000-digit strings, empty text, reflog selectors, `^{commit}` peels, ...) and, per wired parser, the
exact outcome of every form of its families: accepted with a value, or refused with a named error. A tool test or brief cites
this helper instead of listing forms by hand:

    import foreign_syntax as fsx
    def adapter(text):            # value, or raise fsx.Refused(message) for the parser's own refusal
        ...
    fsx.check("tool.parser", adapter, form_id)

`check` fails on an uncaught exception (anything but Refused), on a value other than the listed one (type included), on an
accept of a refused form, on a refusal of an accepted form or one whose message lacks the listed text. `problems()` fails on an
unlisted form, an unknown form id, a form listed twice, or a corpus entry of an unknown family.
"""
import math
from functools import lru_cache
from pathlib import Path

import yaml

CORPUS = Path(__file__).resolve().parent / "data" / "foreign_syntax.yaml"
FAMILIES = ("number", "duration", "revision")


class Refused(Exception):
    """A parser's own, named refusal of a form (the adapter turns the parser's error or (None, reason) into this)."""


class CorpusError(Exception):
    """The corpus file itself is malformed."""


@lru_cache(maxsize=None)
def _load(path=CORPUS):
    doc = yaml.safe_load(Path(path).read_text(encoding="utf-8"))
    if not isinstance(doc, dict) or doc.get("version") != 1:
        raise CorpusError(f"{path}: not a version-1 corpus")
    forms = {}
    for f in doc.get("forms") or []:
        fid = f.get("id")
        if not isinstance(fid, str) or fid in forms:
            raise CorpusError(f"{path}: form id {fid!r} missing or repeated")
        if f.get("family") not in FAMILIES or not isinstance(f.get("kind"), str) or not f["kind"]:
            raise CorpusError(f"{path}: form {fid}: family must be one of {FAMILIES} and kind a non-empty text")
        if ("text" in f) == ("repeat" in f):
            raise CorpusError(f"{path}: form {fid}: exactly one of text / repeat")
        if "repeat" in f:
            unit, count = f["repeat"]
            if not isinstance(unit, str) or not unit or type(count) is not int or count < 1:
                raise CorpusError(f"{path}: form {fid}: repeat must be [non-empty text, count >= 1]")
            text = unit * count
        else:
            text = f["text"]
            if not isinstance(text, str):
                raise CorpusError(f"{path}: form {fid}: text must be a string (quote it), got {text!r}")
        forms[fid] = dict(f, text=text)
    parsers = doc.get("parsers")
    if not isinstance(parsers, dict) or not parsers:
        raise CorpusError(f"{path}: no parsers")
    return forms, parsers


def forms(path=CORPUS):
    return _load(path)[0]


def parsers(path=CORPUS):
    return _load(path)[1]


def problems(name, path=CORPUS):
    """Coverage findings for parser `name`: every form of its families listed exactly once, no unknown id, known families."""
    all_forms, all_parsers = _load(path)
    entry = all_parsers.get(name)
    if not isinstance(entry, dict):
        return [f"{name}: no corpus entry"]
    out = []
    fams = entry.get("families") or []
    bad = [f for f in fams if f not in FAMILIES]
    if bad or not fams:
        out.append(f"{name}: families {fams!r} (known: {FAMILIES})")
    if not isinstance(entry.get("spec"), str) or not entry["spec"]:
        out.append(f"{name}: no spec line (name the syntax's spec)")
    accept, refuse = entry.get("accept") or {}, entry.get("refuse") or {}
    for fid in sorted(set(accept) & set(refuse)):
        out.append(f"{name}: form {fid} is both accepted and refused")
    for fid in sorted(set(accept) | set(refuse)):
        if fid not in all_forms:
            out.append(f"{name}: unknown form {fid}")
        elif all_forms[fid]["family"] not in fams:
            out.append(f"{name}: form {fid} is of family {all_forms[fid]['family']}, not one of {fams}")
    for fid, msg in refuse.items():
        if not isinstance(msg, str) or not msg:
            out.append(f"{name}: refusal of {fid} names no error text")
    for fid, f in all_forms.items():
        if f["family"] in fams and fid not in accept and fid not in refuse:
            out.append(f"{name}: form {fid} ({f['kind']}) is not listed: accept it with a value or refuse it with an error")
    return out


def case_ids(name, path=CORPUS):
    """The form ids parser `name` is checked on (every form of its families), sorted."""
    fams = parsers(path).get(name, {}).get("families") or []
    return sorted(fid for fid, f in forms(path).items() if f["family"] in fams)


def _same(got, want):
    if type(got) is not type(want):
        return False
    if isinstance(want, float) and math.isnan(want):
        return math.isnan(got)
    return got == want


def outcome(adapter, text):
    """('accept', value) or ('refuse', message); any other exception propagates as a finding (AssertionError)."""
    try:
        return "accept", adapter(text)
    except Refused as e:
        return "refuse", str(e)
    except Exception as e:  # noqa: BLE001 - the point: an uncaught parser exception is a finding, never a refusal
        raise AssertionError(f"uncaught {type(e).__name__}: {e}"[:300]) from e


def check(name, adapter, fid, path=CORPUS):
    """Assert parser `name` (through `adapter`) gives form `fid` exactly its listed outcome."""
    entry, form = parsers(path)[name], forms(path)[fid]
    accept, refuse = entry.get("accept") or {}, entry.get("refuse") or {}
    label = f"{name} on {fid} ({form['kind']}; {form['text'][:40]!r})"
    try:
        kind, value = outcome(adapter, form["text"])
    except AssertionError as e:
        raise AssertionError(f"{label}: {e}") from None
    if fid in accept:
        want = accept[fid]
        assert kind == "accept", f"{label}: refused ({value[:200]}), corpus accepts it as {want!r}"
        assert _same(value, want), f"{label}: returned {value!r} ({type(value).__name__}), corpus says {want!r} ({type(want).__name__})"
    elif fid in refuse:
        assert kind == "refuse", f"{label}: accepted as {value!r}, corpus refuses it ({refuse[fid]!r})"
        assert refuse[fid] in value, f"{label}: refusal {value[:200]!r} lacks the named error {refuse[fid]!r}"
    else:
        raise AssertionError(f"{label}: not listed in the corpus")
