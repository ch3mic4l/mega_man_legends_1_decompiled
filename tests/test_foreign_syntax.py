"""The shared foreign-syntax corpus run over the tools' number, duration, timestamp and revision parsers (m7-parsercorpus1).

Every form of a parser's families (tests/data/foreign_syntax.yaml) is one test: accepted with the corpus's value or refused with
its named error; an uncaught exception or another value fails. The helper's own negative controls follow."""
import math
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tests"))
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import flowreport as fr  # noqa: E402
import foreign_syntax as fsx  # noqa: E402
import lint_accepted  # noqa: E402
import mcd_ref  # noqa: E402
import permute  # noqa: E402


def _pair(result):
    """A (value, None) / (None, reason) parser result -> value or Refused(reason)."""
    value, why = result
    if why is not None:
        if value is not None:
            raise AssertionError(f"both a value {value!r} and a reason {why!r}")
        raise fsx.Refused(why)
    return value


def _raising(fn, *errors):
    def adapter(text):
        try:
            return fn(text)
        except errors as e:
            raise fsx.Refused(str(e)) from e
    return adapter


def _load_config_realert(tmp):
    def adapter(text):
        path = tmp / "flowreport.yaml"
        path.write_text(f"realert_hours: {text}\n", encoding="utf-8")
        try:
            return fr.load_config(path)[1]
        except fr.CollectError as e:
            raise fsx.Refused(str(e)) from e
    return adapter


ADAPTERS = {
    "flowreport.parse_ct": lambda tmp: lambda text: _pair(fr.parse_ct(text)),
    "flowreport.parse_hours": lambda tmp: lambda text: _pair(fr.parse_hours(text)),
    "flowreport.load_config.realert_hours": _load_config_realert,
    "permute.parse_time": lambda tmp: _raising(permute.parse_time, permute.PermuteError),
    "mcd_ref.parse_number": lambda tmp: _raising(mcd_ref.parse_number, ValueError),
    "lint_accepted.revision_syntax": lambda tmp: _raising(lint_accepted.revision_syntax, lint_accepted.LoadError),
}

CASES = [(name, fid) for name in sorted(fsx.parsers()) for fid in fsx.case_ids(name)]


def test_every_corpus_parser_has_an_adapter_and_back():
    assert sorted(fsx.parsers()) == sorted(ADAPTERS)


@pytest.mark.parametrize("name", sorted(ADAPTERS))
def test_corpus_lists_every_form_of_the_parsers_families(name):
    assert fsx.problems(name) == []


@pytest.mark.parametrize("name, fid", CASES, ids=[f"{n}:{f}" for n, f in CASES])
def test_parser_on_corpus_form(name, fid, tmp_path):
    fsx.check(name, ADAPTERS[name](tmp_path), fid)


def test_corpus_holds_the_retro_forms():
    """The forms retro 2026-12-20 #2 named stay in the corpus (fractions, exponents, nan/inf, 5000 digits, empty text, reflog
    selectors, ^{commit} peels)."""
    texts = {f["text"] for f in fsx.forms().values()}
    for text in ("1.5", "1e9", "nan", "inf", "9" * 5000, "", "HEAD@{0}", "HEAD^{commit}"):
        assert text in texts, text[:20]


# --- acceptance_hours end to end: a refused stated time keeps the configured default (None), never a value --------------------

@pytest.mark.parametrize("text, hours", [
    ("x ACCEPTED for 12h: overnight", 12.0), ("ACCEPTED for 1.5 hours", 1.5),
    ("ACCEPTED for " + "9" * 5000 + "h", None),        # float() made this inf: muted for ever
    ("ACCEPTED for ١٢h", None), ("ACCEPTED for １２ hours", None),  # \d took these as 12
    ("ACCEPTED for 1e9h", None), ("ACCEPTED for nan hours", None), ("ACCEPTED for inf h", None),
    ("for each hour, ACCEPTED for 12h", 12.0),            # prose without a digit is no stated time
    ("ACCEPTED until changed for 12h", math.inf)])
def test_acceptance_hours_refused_time_is_the_default(text, hours):
    assert fr.acceptance_hours(text) == hours


# --- negative controls of the helper itself (synthetic corpus) ---------------------------------------------------------------

CORPUS = """version: 1
forms:
  - {id: one, family: number, kind: "decimal", text: "1"}
  - {id: frac, family: number, kind: "fraction", text: "1.5"}
parsers:
  p:
    spec: "test"
    families: [number]
    accept: {one: 1}
    refuse: {frac: "bad"}
"""


@pytest.fixture
def corpus(tmp_path):
    path = tmp_path / "corpus.yaml"
    path.write_text(CORPUS)
    return path


def strict(text):
    if text != "1":
        raise fsx.Refused(f"bad {text}")
    return 1


def test_helper_passes_a_correct_parser(corpus):
    assert fsx.problems("p", corpus) == []
    for fid in ("one", "frac"):
        fsx.check("p", strict, fid, corpus)


@pytest.mark.parametrize("adapter, fid, needle", [
    (lambda t: int(t), "frac", "uncaught ValueError"),                 # an exception that is not a named refusal
    (lambda t: float(t), "frac", "accepted as 1.5"),                   # a silent accept of a refused form
    (lambda t: 1.0, "one", "returned 1.0 (float)"),                    # the right number of the wrong type
    (lambda t: 2, "one", "returned 2"),                                # a wrong value
    (lambda t: (_ for _ in ()).throw(fsx.Refused("no")), "one", "refused (no)"),
    (lambda t: (_ for _ in ()).throw(fsx.Refused("other")), "frac", "lacks the named error 'bad'")])
def test_helper_fails_a_wrong_parser(corpus, adapter, fid, needle):
    with pytest.raises(AssertionError, match=needle.replace("(", r"\(").replace(")", r"\)").replace(".", r"\.")):
        fsx.check("p", adapter, fid, corpus)


@pytest.mark.parametrize("edit, needle", [
    (("refuse: {frac: \"bad\"}", "refuse: {}"), "form frac (fraction) is not listed"),
    (("accept: {one: 1}", "accept: {one: 1, two: 2}"), "unknown form two"),
    (("accept: {one: 1}", "accept: {one: 1, frac: 1.5}"), "both accepted and refused"),
    (("families: [number]", "families: [numbers]"), "families"),
    (("spec: \"test\"", "spec: \"\""), "no spec line"),
    (("refuse: {frac: \"bad\"}", "refuse: {frac: \"\"}"), "names no error text")])
def test_helper_reports_corpus_gaps(tmp_path, edit, needle):
    path = tmp_path / "corpus.yaml"
    path.write_text(CORPUS.replace(*edit))
    assert any(needle in p for p in fsx.problems("p", path)), fsx.problems("p", path)


@pytest.mark.parametrize("edit", [
    ("version: 1", "version: 2"), ("text: \"1\"", "text: 1"), ("text: \"1\"", "repeat: [\"1\", 0]"),
    ("family: number, kind: \"decimal\"", "family: nums, kind: \"decimal\""), ("id: frac", "id: one")])
def test_helper_refuses_a_malformed_corpus(tmp_path, edit):
    path = tmp_path / "corpus.yaml"
    path.write_text(CORPUS.replace(*edit))
    with pytest.raises(fsx.CorpusError):
        fsx.forms(path)
