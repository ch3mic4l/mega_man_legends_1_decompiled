"""tools/mjs/verdicts.py: the content-addressed, write-once publication of the verdict files config/lint_accepted.yaml names, and the
job-side lookup in tools/lint_accepted.py (m7-mjsenv1). The rule is unchanged: an entry still needs its real verdict file, checked."""
import hashlib
import json
import os
from pathlib import Path
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
sys.path.insert(0, str(ROOT / 'tools' / 'mjs'))
import lint_accepted  # noqa: E402
import verdicts  # noqa: E402


def entry(review):
    return (f'- id: "e1"\n  tool: "devicelint"\n  rule: "D7 early-address"\n  file: "src/x.c"\n  function: "f"\n  text: "t"\n'
            f'  body_sha256: "{"0" * 64}"\n  review: "{review}"\n  ruling: "r"\n')


@pytest.fixture
def setup(tmp_path, monkeypatch):
    monkeypatch.delenv('MML_VERDICTS', raising=False)
    local = tmp_path / 'team' / 'm7-x-r1-review.md'
    local.parent.mkdir()
    local.write_bytes(b'APPROVE\n')
    other = tmp_path / 'team' / 'm7-other-r1-report.md'
    other.write_bytes(b'not named\n')
    return tmp_path, local, tmp_path / 'store'


def test_publish_names_exactly_the_listed_files_by_hash(setup):
    tmp, local, store = setup
    manifest, missing = verdicts.publish(entry(local), store=store)
    assert missing == []
    digest = hashlib.sha256(b'APPROVE\n').hexdigest()
    files = json.loads(manifest.read_bytes())['files']
    assert files == {str(local): digest}
    assert manifest.name == hashlib.sha256(manifest.read_bytes()).hexdigest() + '.json'
    assert sorted(p.name for p in (store / 'objects').iterdir()) == [digest]      # the other .team file is not published
    assert (store / 'objects' / digest).read_bytes() == b'APPROVE\n'
    assert not os.stat(store / 'objects' / digest).st_mode & 0o222 and not os.stat(manifest).st_mode & 0o222
    assert verdicts.publish(entry(local), store=store)[0] == manifest          # write-once: a second publication reuses it


def test_an_existing_object_that_differs_is_refused(setup):
    tmp, local, store = setup
    digest = hashlib.sha256(b'APPROVE\n').hexdigest()
    (store / 'objects').mkdir(parents=True)
    (store / 'objects' / digest).write_bytes(b'tampered\n')
    with pytest.raises(verdicts.VerdictError, match='differs'):
        verdicts.publish(entry(local), store=store)


def test_a_missing_local_file_is_not_published(setup):
    tmp, local, store = setup
    manifest, missing = verdicts.publish(entry(tmp / 'team' / 'absent.md'), store=store)
    assert missing == [str(tmp / 'team' / 'absent.md')] and json.loads(manifest.read_bytes())['files'] == {}


def job_validate(text, manifest, monkeypatch):
    if manifest is None:
        monkeypatch.delenv('MML_VERDICTS', raising=False)
    else:
        monkeypatch.setenv('MML_VERDICTS', str(manifest))
    return lint_accepted.validate(lint_accepted.parse(text))


def test_the_job_accepts_the_published_copy_only_when_its_hash_holds(setup, monkeypatch):
    tmp, local, store = setup
    manifest, _ = verdicts.publish(entry(local), store=store)
    local.unlink()                                                 # as in the job's clone: the local path does not exist
    assert job_validate(entry(local), manifest, monkeypatch)       # published and verified
    with pytest.raises(lint_accepted.LoadError, match='no reviewer verdict file'):
        job_validate(entry(local), None, monkeypatch)              # outside a job the rule is unchanged
    with pytest.raises(lint_accepted.LoadError, match='no reviewer verdict file'):
        job_validate(entry(tmp / 'team' / 'unnamed.md'), manifest, monkeypatch)   # a file the manifest does not name
    obj = store / 'objects' / hashlib.sha256(b'APPROVE\n').hexdigest()
    obj.chmod(0o644)
    obj.write_bytes(b'CHANGES REQUESTED\n')
    with pytest.raises(lint_accepted.LoadError, match='does not match its address'):
        job_validate(entry(local), manifest, monkeypatch)          # a changed object is refused


def test_a_manifest_that_does_not_match_its_name_is_refused(setup, monkeypatch):
    tmp, local, store = setup
    manifest, _ = verdicts.publish(entry(local), store=store)
    manifest.chmod(0o644)
    manifest.write_bytes(manifest.read_bytes().replace(b'"version":1', b'"version":2'))
    local.unlink()
    with pytest.raises(lint_accepted.LoadError, match='does not match its name'):
        job_validate(entry(local), manifest, monkeypatch)
    renamed = manifest.with_name('notahash.json')
    manifest.rename(renamed)
    with pytest.raises(lint_accepted.LoadError, match='not a content-addressed manifest'):
        job_validate(entry(local), renamed, monkeypatch)


def test_the_real_list_names_only_team_verdict_files():
    names = verdicts.named_reviews((ROOT / 'config/lint_accepted.yaml').read_text())
    assert names and all(n.endswith('-review.md') and '/.team/' in n for n in names)


# --- m7-lintverdict1 (carried verdictport1 review P3): run.py gives a code-portable job MML_VERDICTS relative to the command's
# cwd (`../../verdicts-<h>/manifests/<h>.json`); a tool that loads lint_accepted in a subprocess with another cwd lost it ---

def relative_manifest(setup, monkeypatch):
    tmp, local, store = setup
    manifest, _ = verdicts.publish(entry(local), store=store)
    local.unlink()
    cwd = tmp / 'job' / 'code-work' / 'repo'
    cwd.mkdir(parents=True)
    monkeypatch.chdir(cwd)
    monkeypatch.setenv('MML_VERDICTS', os.path.relpath(manifest, cwd))
    return local, manifest, cwd


def test_a_relative_manifest_becomes_absolute_against_the_cwd(setup, monkeypatch):
    local, manifest, cwd = relative_manifest(setup, monkeypatch)
    assert verdicts.resolve(str(local)) is not None
    assert os.environ['MML_VERDICTS'] == str(manifest)              # written back absolute: children with any cwd inherit it
    monkeypatch.chdir(cwd.parent.parent.parent)
    assert verdicts.resolve(str(local)) is not None


def test_a_subprocess_with_another_cwd_still_finds_the_manifest(setup, monkeypatch):
    import subprocess
    local, manifest, cwd = relative_manifest(setup, monkeypatch)
    verdicts.absolute_env()
    code = (f'import sys; sys.path.insert(0, {str(ROOT / "tools" / "mjs")!r}); import verdicts; '
            f'print(verdicts.resolve({str(local)!r}) is not None)')
    r = subprocess.run([sys.executable, '-c', code], cwd=cwd.parent.parent, capture_output=True, text=True)
    assert r.stdout.strip() == 'True', r.stderr


def test_the_portable_entry_hands_the_command_an_absolute_manifest(setup, monkeypatch):
    import portable_code_entry
    local, manifest, cwd = relative_manifest(setup, monkeypatch)
    monkeypatch.chdir(cwd.parent.parent.parent)                     # the entry's own cwd is not the command's
    portable_code_entry.absolute_verdicts(cwd)
    assert os.environ['MML_VERDICTS'] == str(manifest)
    monkeypatch.setenv('MML_VERDICTS', '/abs/x.json')
    portable_code_entry.absolute_verdicts(cwd)
    assert os.environ['MML_VERDICTS'] == '/abs/x.json'
    monkeypatch.delenv('MML_VERDICTS')
    portable_code_entry.absolute_verdicts(cwd)
    assert 'MML_VERDICTS' not in os.environ
