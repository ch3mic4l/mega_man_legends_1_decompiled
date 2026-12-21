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
import gitrec  # noqa: E402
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


def _rows(fn):
    """A gitrec decoder's records as the corpus writes them: lists."""
    return _raising(lambda text: [list(row) for row in fn(text)], gitrec.GitRecordError)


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
    "gitrec.name_status": lambda tmp: _rows(gitrec.name_status),
    "gitrec.log_records": lambda tmp: _rows(lambda text: gitrec.log_records(text, 3)),
    "gitrec.ancestor": lambda tmp: _raising(lambda text: gitrec.ancestor(int(text)), gitrec.GitRecordError),
    "gitrec.tree_entries": lambda tmp: _rows(gitrec.tree_entries),
    "gitrec.stage_entries": lambda tmp: _rows(gitrec.stage_entries),
    "gitrec.remote_refs": lambda tmp: _rows(gitrec.remote_refs),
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


# --- m7-parsercorpus1fix1: identity, vacuous coverage, the forms the review named ------------------------------------------------

def test_edited_corpus_at_a_loaded_path_is_read_anew(corpus):
    """Contract row (a): the corpus text is part of the cache identity. Only the contents change, at the same path."""
    fsx.check("p", strict, "one", corpus)
    assert fsx.problems("p", corpus) == []
    corpus.write_text(CORPUS.replace("accept: {one: 1}", "accept: {one: 2}"))
    with pytest.raises(AssertionError, match="corpus says 2"):
        fsx.check("p", strict, "one", corpus)
    corpus.write_text(CORPUS.replace("refuse: {frac: \"bad\"}", "refuse: {}"))
    assert any("form frac (fraction) is not listed" in p for p in fsx.problems("p", corpus))
    corpus.write_text(CORPUS.replace("text: \"1\"", "text: \"7\""))
    assert fsx.forms(corpus)["one"]["text"] == "7"


def test_removed_corpus_fails_closed_after_a_load(corpus):
    """Contract row (b): a missing corpus is a CorpusError at every entry point, never the earlier cached load."""
    assert fsx.case_ids("p", corpus) == ["frac", "one"]
    corpus.unlink()
    for call in (lambda: fsx.forms(corpus), lambda: fsx.parsers(corpus), lambda: fsx.problems("p", corpus),
                 lambda: fsx.case_ids("p", corpus), lambda: fsx.check("p", strict, "one", corpus)):
        with pytest.raises(fsx.CorpusError, match="unreadable corpus"):
            call()


def test_unreadable_and_non_yaml_corpus_fail_closed(tmp_path):
    bad_utf8 = tmp_path / "bad.yaml"
    bad_utf8.write_bytes(b"version: 1\nforms: [\xff]\n")
    with pytest.raises(fsx.CorpusError, match="unreadable corpus"):
        fsx.forms(bad_utf8)
    not_yaml = tmp_path / "notyaml.yaml"
    not_yaml.write_text("version: 1\nforms: [\n")
    with pytest.raises(fsx.CorpusError, match="not YAML"):
        fsx.forms(not_yaml)


FORMS_BLOCK = """forms:
  - {id: one, family: number, kind: "decimal", text: "1"}
  - {id: frac, family: number, kind: "fraction", text: "1.5"}
"""


@pytest.mark.parametrize("forms_text, needle", [
    ("", "`forms` must be a non-empty list, got NoneType"),          # missing
    ("forms:\n", "`forms` must be a non-empty list, got NoneType"),  # null
    ("forms: []\n", "`forms` must be a non-empty list, got list"),   # empty
    ("forms: {}\n", "`forms` must be a non-empty list, got dict"),   # wrong container
    ("forms: [one]\n", "a form must be a mapping")])
def test_missing_null_or_empty_form_set_is_refused(tmp_path, forms_text, needle):
    """Contract rows (b)/(f): a corpus without forms never yields zero cases and zero problems."""
    path = tmp_path / "corpus.yaml"
    path.write_text(CORPUS.replace(FORMS_BLOCK, forms_text))
    for call in (lambda: fsx.problems("p", path), lambda: fsx.case_ids("p", path)):
        with pytest.raises(fsx.CorpusError, match=needle.replace("(", r"\(")):
            call()


def test_reviewers_vacuous_entry_is_a_finding(tmp_path):
    """The review's reproduction: spec + families [number], no accept/refuse, and no form of that family in the corpus."""
    path = tmp_path / "corpus.yaml"
    path.write_text(CORPUS.replace(FORMS_BLOCK, FORMS_BLOCK.replace("family: number", "family: duration"))
                    .replace("    accept: {one: 1}\n    refuse: {frac: \"bad\"}\n", ""))
    found = fsx.problems("p", path)
    assert any("family number has no form in the corpus" in p for p in found), found
    assert any("no form listed under accept or refuse" in p for p in found), found
    with pytest.raises(fsx.CorpusError, match="vacuous case list"):
        fsx.case_ids("p", path)


@pytest.mark.parametrize("edit, needle", [
    (("families: [number]", "families: [number, duration]"), "family duration has no form in the corpus"),  # populated corpus
    (("families: [number]", "families: [number, revision]"), "family revision has no form in the corpus"),
    (("families: [number]", "families: number"), "families 'number'"),
    (("families: [number]", "families: []"), "families []"),
    (("accept: {one: 1}", "accept: [one]"), "`accept` must be a mapping"),
    (("refuse: {frac: \"bad\"}", "refuse: frac"), "`refuse` must be a mapping")])
def test_declared_family_without_forms_and_bad_tables(tmp_path, edit, needle):
    path = tmp_path / "corpus.yaml"
    path.write_text(CORPUS.replace(*edit))
    assert CORPUS.replace(*edit) != CORPUS
    found = fsx.problems("p", path)
    assert any(needle in p for p in found), found


def test_parser_entry_that_is_not_a_mapping_is_refused(tmp_path):
    path = tmp_path / "corpus.yaml"
    path.write_text(CORPUS + "  q: 3\n")
    with pytest.raises(fsx.CorpusError, match="parser q: entry must be a mapping"):
        fsx.parsers(path)


def test_case_ids_of_an_unknown_parser_is_refused(corpus):
    with pytest.raises(fsx.CorpusError, match="no corpus entry for parser nope"):
        fsx.case_ids("nope", corpus)


def test_corpus_holds_the_review_forms():
    """m7-parsercorpus1 r1 review #3: YAML 1.1 binary int (and the audit's base-60 float and ~ null), each listed for every
    number parser, the YAML one with its independent value (0b10 = 2, 1:30.5 = 90.5)."""
    texts = {f["text"]: fid for fid, f in fsx.forms().items()}
    for text in ("0b10", "1:30.5", "~"):
        assert text in texts, text
    entry = fsx.parsers()["flowreport.load_config.realert_hours"]
    assert entry["accept"]["binary"] == 2 and type(entry["accept"]["binary"]) is int
    assert entry["accept"]["sexagesimal-float"] == 90.5
    assert "yaml-null" in entry["refuse"]
