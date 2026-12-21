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
unlisted form, an unknown form id, a form listed twice, a corpus entry of an unknown family, an accept/refuse table that is not a
mapping, or a declared family no form belongs to (m7-parsercorpus1fix1: never a vacuous pass).

Identity (m7-parsercorpus1fix1): a load is cached by (path, the file's text), so a corpus edited at an already-loaded path is
read anew; a missing or unreadable file is a CorpusError at every call, never an earlier cached result. The corpus itself must
hold a non-empty `forms` list of mappings and a non-empty `parsers` mapping of mappings.
"""
import math
from functools import lru_cache
from pathlib import Path

import yaml

CORPUS = Path(__file__).resolve().parent / "data" / "foreign_syntax.yaml"
FAMILIES = ("number", "duration", "revision", "git-name-status", "git-log", "git-exit", "git-tree", "git-stage", "git-remote")


class Refused(Exception):
    """A parser's own, named refusal of a form (the adapter turns the parser's error or (None, reason) into this)."""


class CorpusError(Exception):
    """The corpus file itself is malformed."""


def _load(path=CORPUS):
    """(forms, parsers) of the corpus at `path` as its text reads NOW: the cache key holds the text, never the path alone."""
    try:
        text = Path(path).read_text(encoding="utf-8")
    except (OSError, UnicodeDecodeError) as e:
        raise CorpusError(f"{path}: unreadable corpus ({type(e).__name__}: {e})") from None
    return _parse(str(path), text)


@lru_cache(maxsize=32)
def _parse(path, text):
    try:
        doc = yaml.safe_load(text)
    except yaml.YAMLError as e:
        raise CorpusError(f"{path}: not YAML ({e})"[:300]) from None
    if not isinstance(doc, dict) or doc.get("version") != 1:
        raise CorpusError(f"{path}: not a version-1 corpus")
    raw = doc.get("forms")
    if not isinstance(raw, list) or not raw:
        raise CorpusError(f"{path}: `forms` must be a non-empty list, got {type(raw).__name__}")
    forms = {}
    for f in raw:
        if not isinstance(f, dict):
            raise CorpusError(f"{path}: a form must be a mapping, got {f!r}"[:300])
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
    for name, entry in parsers.items():
        if not isinstance(entry, dict):
            raise CorpusError(f"{path}: parser {name}: entry must be a mapping, got {type(entry).__name__}")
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
    fams = entry.get("families")
    if not isinstance(fams, list) or not fams or [f for f in fams if f not in FAMILIES]:
        out.append(f"{name}: families {fams!r} (known: {FAMILIES})")
        fams = [f for f in fams if f in FAMILIES] if isinstance(fams, list) else []
    for fam in fams:
        if not any(f["family"] == fam for f in all_forms.values()):
            out.append(f"{name}: family {fam} has no form in the corpus (nothing would be checked)")
    if not isinstance(entry.get("spec"), str) or not entry["spec"]:
        out.append(f"{name}: no spec line (name the syntax's spec)")
    accept, refuse = entry.get("accept", {}), entry.get("refuse", {})
    for key, table in (("accept", accept), ("refuse", refuse)):
        if not isinstance(table, dict):
            out.append(f"{name}: `{key}` must be a mapping of form id to outcome, got {type(table).__name__}")
    accept = accept if isinstance(accept, dict) else {}
    refuse = refuse if isinstance(refuse, dict) else {}
    if not accept and not refuse:
        out.append(f"{name}: no form listed under accept or refuse (a vacuous entry)")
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
    entry = parsers(path).get(name)
    if entry is None:
        raise CorpusError(f"{path}: no corpus entry for parser {name}")
    fams = entry.get("families")
    ids = sorted(fid for fid, f in forms(path).items() if isinstance(fams, list) and f["family"] in fams)
    if not ids:
        raise CorpusError(f"{path}: parser {name}: no form of its families {fams!r} (a vacuous case list)")
    return ids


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
    accept, refuse = entry.get("accept", {}), entry.get("refuse", {})
    if not isinstance(accept, dict) or not isinstance(refuse, dict):
        raise AssertionError(f"{name}: accept/refuse must be mappings (run problems())")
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
