#!/usr/bin/env python3
"""Content-addressed, write-once publication of the reviewer verdict files that `config/lint_accepted.yaml` names (docs/mjs.md).

The accepted-findings list names each entry's verdict file by its local path (`/home/chris/MML1/.team/...`, local and gitignored), and
`tools/lint_accepted.py` refuses an entry whose file does not exist. An MJS job runs in a scratch clone where those paths do not exist.
The submit helper (`tools/mjs/run.py`) therefore publishes, for the submitted revision's list, exactly the named files:

  STORE/objects/<sha256>          the verdict file's bytes, unchanged, read-only (written once; an existing object is re-hashed)
  STORE/manifests/<sha256>.json   {"version": 1, "files": {<path as the yaml names it>: <sha256>}}, canonical JSON, read-only

and gives the job `MML_VERDICTS=STORE/manifests/<sha256>.json`; a `--code-portable` job instead gets its own `verdicts-<hash>/`
input and a path relative to the command's working folder (`../../verdicts-<hash>/manifests/<hash>.json`, docs/mjs.md), made
absolute against that folder by the job's entry and again by `resolve` (absolute_env), so a subprocess with another cwd still finds it. In the job, `lint_accepted.validate` resolves a review path that is not a
local file through that manifest, only after checking the manifest's own hash and the object's hash (`resolve` below). No other `.team/`
file, no game data and no asm is published. A named file missing locally is left out of the manifest, so the job fails the rule as a local
run would: the rule is not relaxed.
"""
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

STORE = Path(os.environ.get('MML_VERDICT_STORE', '/mjs/data/mml-verdicts'))
LIST = 'config/lint_accepted.yaml'
REVIEW_DIR = Path('/home/chris/MML1/.team')
HEX = re.compile(r'[0-9a-f]{64}')


class VerdictError(Exception):
    pass


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def write_once(path, data):
    """Write `data` at `path` atomically and read-only; an existing file must hash the same (never replaced)."""
    want = sha256(data)
    if path.exists():
        if sha256(path.read_bytes()) != want:
            raise VerdictError(f'{path}: existing object differs from its content address')
        return
    path.parent.mkdir(parents=True, exist_ok=True)
    fd, tmp = tempfile.mkstemp(dir=path.parent, prefix='.stage.')
    try:
        with os.fdopen(fd, 'wb') as fh:
            fh.write(data)
        os.chmod(tmp, 0o444)
        os.replace(tmp, path)
    except BaseException:
        if os.path.exists(tmp):
            os.unlink(tmp)
        raise


def publish_blob(data, kind, store=None):
    """Publish DATA (bytes, unchanged) write-once at STORE/KIND/<sha256>.json and return that path (m7-evidsnap1: the Servbot
    snapshots tools/mjs/run.py --servbot-snapshot captures; the reader checks the name against the content)."""
    path = (store or STORE) / kind / (sha256(data) + '.json')
    write_once(path, data)
    return path


def named_reviews(list_text):
    """The review paths the list names, in order, once each."""
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
    import lint_accepted
    import filenames
    seen = []
    try:
        entries = lint_accepted.parse(list_text)
    except lint_accepted.LoadError as error:
        raise VerdictError(str(error)) from None
    for e in entries:
        r = e.get('review')
        if r and r not in seen:
            filenames.check(r)
            seen.append(r)
    return seen


def publish(list_text, root='.', store=STORE, *, portable=False):
    """Publish the files `list_text` names; return (manifest path, [missing paths])."""
    files, missing, objects = {}, [], {}
    for review in named_reviews(list_text):
        p = Path(review if os.path.isabs(review) else os.path.join(root, review))
        if portable and (p.parent != REVIEW_DIR or not p.name.endswith('-review.md') or p.is_symlink()):
            raise VerdictError(f'not a portable reviewer verdict: {review}')
        if not p.is_file():
            missing.append(review)
            continue
        data = p.read_bytes()
        digest = sha256(data)
        objects[digest] = data
        files[review] = digest
    manifest = json.dumps({'version': 1, 'files': files}, sort_keys=True, separators=(',', ':')).encode() + b'\n'
    if portable:
        # Only this revision's named reviews may travel, even on a retry after a local file disappeared.
        store = store / ('verdicts-' + sha256(manifest))
    for digest, data in objects.items():
        write_once(store / 'objects' / digest, data)
    path = store / 'manifests' / (sha256(manifest) + '.json')
    write_once(path, manifest)
    return path, missing


def check_review_names(rev, root):
    """Reject overlong verdict paths before even the portable preparation job."""
    p = subprocess.run(["git", "show", f"{rev}:{LIST}"], cwd=root, capture_output=True, text=True)
    if p.returncode == 0:
        named_reviews(p.stdout)


def publish_rev(rev, root, *, portable_dir=None):
    """Publish for the list at a committed revision (none: no manifest)."""
    p = subprocess.run(['git', 'show', f'{rev}:{LIST}'], cwd=root, capture_output=True, text=True)
    if p.returncode != 0:
        return None, []
    if portable_dir is not None:
        return publish(p.stdout, root, portable_dir, portable=True)
    return publish(p.stdout, root)


def absolute_env(cwd=None):
    """Make a relative `MML_VERDICTS` absolute (against CWD, default the current folder) in os.environ, so a child process
    started with another cwd inherits a path that still names the manifest (m7-lintverdict1). -> the value, or None when unset."""
    value = os.environ.get('MML_VERDICTS')
    if value and not os.path.isabs(value):
        value = os.environ['MML_VERDICTS'] = os.path.normpath(os.path.join(cwd or os.getcwd(), value))
    return value or None


def resolve(review, manifest=None):
    """The local path holding `review`'s verified bytes via the job's manifest, or None when no manifest names it.

    VerdictError when the manifest or the object does not match its content address."""
    manifest = manifest if manifest is not None else absolute_env()
    if not manifest:
        return None
    m = Path(manifest)
    if not HEX.fullmatch(m.name.removesuffix('.json')) or m.suffix != '.json':
        raise VerdictError(f'MML_VERDICTS {manifest}: not a content-addressed manifest')
    try:
        raw = m.read_bytes()
    except OSError as e:
        raise VerdictError(f'MML_VERDICTS {manifest}: {e.strerror}') from None
    if sha256(raw) != m.name.removesuffix('.json'):
        raise VerdictError(f'MML_VERDICTS {manifest}: content does not match its name')
    digest = json.loads(raw).get('files', {}).get(review)
    if digest is None:
        return None
    if not HEX.fullmatch(digest):
        raise VerdictError(f'MML_VERDICTS {manifest}: bad digest for {review}')
    obj = m.parent.parent / 'objects' / digest
    try:
        if sha256(obj.read_bytes()) != digest:
            raise VerdictError(f'verdict object {obj} for {review}: content does not match its address')
    except OSError as e:
        raise VerdictError(f'verdict object {obj} for {review}: {e.strerror}') from None
    return obj


def main(argv):
    if len(argv) == 2 and argv[0] == '--publish':
        path, missing = publish_rev(argv[1], Path(__file__).resolve().parents[2])
        for r in missing:
            print(f'mjs-verdicts: missing locally (not published): {r}', file=sys.stderr)
        print(path or 'mjs-verdicts: no list at that revision')
        return 0
    print('usage: verdicts.py --publish REV', file=sys.stderr)
    return 2


if __name__ == '__main__':
    try:
        sys.exit(main(sys.argv[1:]))
    except (OSError, VerdictError) as error:
        print(f'mjs-verdicts: {error}', file=sys.stderr)
        sys.exit(2)
