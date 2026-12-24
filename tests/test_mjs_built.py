"""tools/mjs/run.py --built (m7-buildonce20a): the trial jobs of one revision share one stored build. The job side runs for real
(git, ninja, tar, zstd) on a tiny invented repository; the host side runs against a fake `mjs` program. No MJS, no game data."""
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import threading
import time

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools' / 'mjs'))
import built  # noqa: E402
import built_entry  # noqa: E402
import run as runner  # noqa: E402

GIT = {**os.environ, 'GIT_AUTHOR_NAME': 't', 'GIT_AUTHOR_EMAIL': 't@t', 'GIT_COMMITTER_NAME': 't', 'GIT_COMMITTER_EMAIL': 't@t'}
FILE = ('-c', 'protocol.file.allow=always')
NINJA = """builddir = build
rule cc
  command = echo $out >> build/ran.txt; echo "$$PWD" > $out; cat $in >> $out
build build/a.o: cc src/a.c
build build/b.o: cc src/b.c | lib/.git
build build/game: cc build/a.o build/b.o | objdiff.json
"""


def git(repo, *args):
    return subprocess.check_output(['git', '-c', 'core.hooksPath=/dev/null', *args], cwd=repo, env=GIT, text=True).strip()


@pytest.fixture
def world(tmp_path):
    """A job host: `clone()` gives a fresh checkout as the game entry makes it, `job()` runs the entry in one."""
    src = tmp_path / 'src'
    src.mkdir()
    git(src, 'init', '-q')
    for name, text in {'src/a.c': 'one\n', 'src/b.c': 'two\n', 'src/spare.c': 'bad\n', 'gen.py': '', 'build.ninja': NINJA,
                       'Makefile': 'all:\n\techo units > objdiff.json\n\tninja\n', '.gitignore': '/build/\n/objdiff.json\n'}.items():
        (src / name).parent.mkdir(exist_ok=True)
        (src / name).write_text(text)
    lib = tmp_path / 'lib'
    lib.mkdir()
    git(lib, 'init', '-q')
    git(lib, 'commit', '-qm', 'x', '--allow-empty')
    git(src, *FILE, 'submodule', '--quiet', 'add', str(lib), 'lib')
    git(src, 'add', '.')
    git(src, 'commit', '-qm', 'x')

    class World:
        rev, count = git(src, 'rev-parse', 'HEAD'), 0
        path = src

        def what(self, **change):
            return {**dict(format=built_entry.FORMAT, kind='ps1', rev=self.rev, recipe=['make']), **change}

        def job(self, *args, tree=None, setup=None, work=None, patch=''):
            """(exit, output, job folder) of `built_entry.py ARGS` in a fresh checkout; PATCH runs before it, in its process."""
            self.count += 1
            work = work or tmp_path / f'work{self.count}'
            work.mkdir(exist_ok=True)
            repo, tmp = tmp_path / f'job{self.count}' / 'repo', tmp_path / f'tmp{self.count}'
            tmp.mkdir()
            git(tmp_path, 'clone', '-q', str(src), str(repo))
            git(repo, *FILE, 'submodule', '--quiet', 'update', '--init')
            (repo / 'bin').symlink_to('/usr/bin')
            (repo.parent / 'extract').mkdir()
            (repo.parent / 'extract/disc').write_text('data')
            (repo / 'extract').symlink_to(repo.parent / 'extract')
            if setup:
                setup(repo, work)
            # one fixed path as in the image, freed after each job as a container is
            self.tree = tree or tmp_path / 'tree'
            if not tree:
                shutil.rmtree(self.tree, ignore_errors=True)
            code = ('import sys, pathlib; sys.path.insert(0, sys.argv[1]); import built_entry as b; b.NEED_KB = 0; '
                    'b.TREE = pathlib.Path(sys.argv[2]); ' + patch + 'sys.exit(b.main(sys.argv[3:]))')
            done = subprocess.run([sys.executable, '-c', code, str(ROOT / 'tools/mjs'), str(self.tree), *args], cwd=repo, text=True,
                                  env={**GIT, 'GAME_WORK': str(work), 'TMPDIR': str(tmp), 'MJS_JOB_ID': 'J1'},
                                  stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
            return done.returncode, done.stdout, work

        def pack(self, **change):
            what = self.what(**change)
            name = built_entry.name_of(what)
            code, out, work = self.job('pack', name, json.dumps(what))
            return code, out, work / 'built' / name, name

        def use(self, made, name, *command, kind='ps1', rev=None, **kw):
            def setup(repo, work):
                if made is not None:
                    shutil.copytree(made, work / name)
            return self.job('use', name, kind, rev or self.rev, '--', *command, setup=setup, **kw)
    return World()


SHOW = ('bash', '-c', 'rm -f build/ran.txt; make >/dev/null; echo "ran: $(cat build/ran.txt 2>/dev/null | tr "\\n" " ")"; '
        'echo "game: $(tr "\\n" " " < build/game)"; echo "env: ${MML_BUILT:-none}"')


def test_a_stored_build_is_used_and_changed_sources_are_built_again(world):
    code, out, made, name = world.pack()
    assert code == 0, out
    code, out, _ = world.use(made, name, *SHOW)
    assert code == 0 and f'built: using {name} rev={world.rev} kind=ps1 made by job J1' in out
    assert 'ran: \n' in out and f'env: {name}' in out
    assert f'game: {world.tree}/repo {world.tree}/repo one {world.tree}/repo two' in out     # the path compiled in is the one it runs at
    # a planted fault in a source reaches the program: only what depends on it is made again
    code, out, _ = world.use(made, name, 'bash', '-c', 'echo bad > src/a.c; ' + SHOW[2])
    assert code == 0 and 'ran: build/a.o build/game \n' in out and 'bad' in out and 'one' not in out.split('game: ')[1]


def test_a_generated_file_with_the_same_bytes_and_a_submodules_link_build_nothing(world):
    """Trial 261223-221319-fb81e3: `make pc` on a stored build made libchdr and the closure again, for their new file times."""
    _, _, made, name = world.pack()
    ran = 'echo "ran$N: $(cat build/ran.txt 2>/dev/null | tr "\\n" " ")"; rm -f build/ran.txt; '
    code, out, _ = world.use(made, name, 'bash', '-ec', 'cat lib/.git >/dev/null; rm build/ran.txt; make; N=1; ' + ran +
                             'echo other > objdiff.json; ninja; N=2; ' + ran + 'make; N=3; ' + ran + 'make; N=4; ' + ran)
    assert code == 0, out
    # another content is built, and so is the way back from it
    assert [line for line in out.split('\n') if line.startswith('ran')][:3] == ['ran1: ', 'ran2: build/game ', 'ran3: build/game ']


PUT = {
    'an editor': 'sed -i s/one/bad/ src/a.c',
    'cp -p of an old file': 'echo bad > new; touch -d 2010-01-01 new; cp -p new src/a.c',
    "a tar of yesterday's file": 'mkdir -p d/src; echo bad > d/src/a.c; touch -d yesterday d/src/a.c; '
                                 'tar -C d -cf t.tar src/a.c; tar xf t.tar',
    'mv of a file of the revision': 'mv src/spare.c src/a.c',
    'another commit': 'echo bad > src/a.c; git -c user.name=t -c user.email=t@t commit -qam y; touch -d 2010-01-01 src/a.c',
    'after a first make': 'make >/dev/null; echo bad > new; touch -d 2010-01-01 new; mv new src/a.c',
}


@pytest.mark.parametrize('how', PUT)
def test_a_changed_source_is_built_whatever_its_time(world, how):
    """The twin: the same command on the stored build and in an empty tree gives the same program, however the source came."""
    _, _, made, name = world.pack()
    script = PUT[how] + '; make > log; make > log2; grep -c "no work to do" log2; cat build/game'
    code, out, _ = world.use(made, name, 'bash', '-ec', script)
    assert code == 0 and 'built: using' in out and out.split('ready after')[1].split('\n')[1] == '1'
    assert 'bad' in out and 'one' not in out.split('ready after')[1]


@pytest.mark.parametrize('change, text', [('echo >> gen.py', 'gen.py differs'), ('echo >> Makefile', 'Makefile differs'),
                                          ('rm gen.py', 'gen.py differs'), ('echo x > src/new.h', 'src/new.h is a new source')])
def test_a_change_ninja_may_not_see_ends_the_build(world, change, text):
    _, _, made, name = world.pack()
    code, out, _ = world.use(made, name, 'bash', '-ec', change + '; make')
    assert code == 2 and f'MJS GAP: built: {text}' in out and 'no work to do' not in out


def test_a_tree_git_cannot_compare_is_not_built(world):
    _, _, made, name = world.pack()
    code, out, _ = world.use(made, name, 'bash', '-c', 'echo x > .git/HEAD; rm -r .git/objects; ninja; echo "exit $?"')
    assert 'MJS GAP: built: git cannot compare' in out and 'exit 2' in out


def test_the_links_are_not_packed_and_extract_moves_with_the_checkout(world):
    _, _, made, name = world.pack()
    listed = subprocess.check_output(f'zstd -dc {made / built_entry.PACK} | tar -t', shell=True, text=True).split()
    assert sorted(f for f in listed if '.ninja' not in f) == ['repo/build/' + f for f in ('a.o', 'b.o', 'game', 'ran.txt')] + ['repo/objdiff.json']
    code, out, _ = world.use(made, name, 'bash', '-c', 'pwd; readlink extract bin; cat extract/disc; find . extract/ -name a.c -newermt 2002-01-01')
    assert code == 0 and out.split('ready after')[1].split('\n')[1:] == [f'{world.tree}/repo', f'{world.tree}/extract', '/usr/bin', 'data']


CP = """#!/bin/bash
case " $* " in *' -a '*|*preserve=all*|*preserve=*mode*) /usr/bin/cp "$@"; echo 'cp: preserving permissions: Operation not supported' >&2; exit 1;; esac
[ -z "$CP_FAILS" ] || exit 1
exec /usr/bin/cp "$@"
"""


OTHER_DISK = 'import errno; b.Path.rename = lambda *a: (_ for _ in ()).throw(OSError(errno.EXDEV, "Invalid cross-device link")); '


@pytest.mark.parametrize('fails', ['', '1'])
def test_a_checkout_on_another_disk_is_copied_without_its_access_list(world, tmp_path, monkeypatch, fails):
    """Trial 261223-204229-377634: the entry's folder lay on the share, `cp -a` could not keep its access list and failed."""
    _, _, made, name = world.pack()
    (tmp_path / 'path').mkdir()
    (tmp_path / 'path/cp').write_text(CP)
    (tmp_path / 'path/cp').chmod(0o755)
    monkeypatch.setitem(GIT, 'PATH', f'{tmp_path}/path:{os.environ["PATH"]}')
    monkeypatch.setitem(GIT, 'CP_FAILS', fails)
    code, out, _ = world.use(made, name, 'bash', '-c', 'cat extract/disc; ' + SHOW[2], patch=OTHER_DISK)
    if fails:
        assert code == 1 and 'MJS GAP: built: cannot copy' in out and 'ran:' not in out
    else:
        assert code == 0 and 'data' in out and 'built: using' in out and 'ran: \n' in out


def test_a_disk_that_runs_no_programs_ends_the_job(world):
    """Tests 261223-222638-a2be88: on a noexec disk PATH skips the watching `ninja`, and the real one trusts the file times."""
    _, _, made, name = world.pack()
    code, out, _ = world.use(made, name, *SHOW, patch='b.Path.chmod = lambda *a: None; ')
    assert code == 1 and 'MJS GAP: built: no program can run in' in out and 'ran:' not in out


def test_the_job_ends_with_the_exit_of_its_command(world):
    _, _, made, name = world.pack()
    assert world.use(made, name, 'bash', '-c', 'exit 7')[0] == 7
    assert world.use(None, name, 'bash', '-c', 'exit 7')[0] == 7


def edit(path, change):
    data = json.loads(path.read_text())
    change(data)
    path.write_text(json.dumps(data))


def flip(made):
    raw = bytearray((made / built_entry.PACK).read_bytes())
    raw[len(raw) // 2] ^= 1
    (made / built_entry.PACK).write_bytes(raw)


DAMAGE = {
    'no manifest': lambda m: (m / 'manifest.json').unlink(),
    'half a manifest': lambda m: (m / 'manifest.json').write_text((m / 'manifest.json').read_text()[:40]),
    'manifest is a list': lambda m: (m / 'manifest.json').write_text('[]'),
    'no hash': lambda m: edit(m / 'manifest.json', lambda d: d.pop('sha256')),
    'another revision': lambda m: edit(m / 'manifest.json', lambda d: d['fields'].update(rev='0' * 40)),
    'other flags': lambda m: edit(m / 'manifest.json', lambda d: d['fields'].update(flags=['MML_VK=1'])),
    'another format': lambda m: edit(m / 'manifest.json', lambda d: d['fields'].update(format=0)),
    'no pack': lambda m: (m / built_entry.PACK).unlink(),
    'half a pack': lambda m: os.truncate(m / built_entry.PACK, (m / built_entry.PACK).stat().st_size // 2),
    'one bit': flip,
}


@pytest.mark.parametrize('what', DAMAGE)
def test_a_wrong_or_damaged_copy_is_refused_and_the_job_builds_from_nothing(world, what):
    _, _, made, name = world.pack()
    built_entry.check(made, name, 'ps1', world.rev)
    DAMAGE[what](made)
    with pytest.raises(built_entry.Refused):
        built_entry.check(made, name, 'ps1', world.rev)
    code, out, _ = world.use(made, name, *SHOW)
    assert code == 0 and f'built: REFUSED {name}' in out and 'built: using' not in out
    assert 'ran: build/a.o build/b.o build/game \n' in out.replace('build/b.o build/a.o', 'build/a.o build/b.o') and 'env: none' in out


def test_a_whole_build_of_another_kind_or_revision_is_refused(world):
    _, _, made, name = world.pack()
    assert 'REFUSED' in world.use(made, name, *SHOW, kind='pc')[1]
    code, out, _ = world.use(made, name, *SHOW, rev='1' * 40)
    assert 'REFUSED' in out and 'env: none' in out
    # the same bytes under the name of another build, and a name that is none
    other = built_entry.name_of(world.what(flags=['X=1']))
    assert 'REFUSED' in world.use(made, other, *SHOW)[1]
    with pytest.raises(built_entry.Refused):
        built_entry.check(made, '../' + name)


def test_no_place_for_the_tree(world, tmp_path):
    _, _, made, name = world.pack()
    taken = tmp_path / 'taken'
    taken.mkdir()
    code, out, _ = world.use(made, name, *SHOW, tree=taken)
    assert code == 0 and 'REFUSED' in out and 'env: none' in out and not list(taken.iterdir())
    code, out, _ = world.job('pack', name, json.dumps(world.what()), tree=taken)
    assert code != 0 and 'MJS GAP' in out


def test_a_pack_that_does_not_unpack_ends_the_job(world):
    """Right hash, no archive: the job stops, its command never sees the half tree."""
    _, _, made, name = world.pack()
    (made / built_entry.PACK).write_bytes(b'not an archive')
    edit(made / 'manifest.json', lambda d: d.update(size=14, sha256=built_entry.sha256(made / built_entry.PACK)))
    code, out, _ = world.use(made, name, *SHOW)
    assert code == 2 and 'MJS GAP: built:' in out and 'ran:' not in out


@pytest.mark.parametrize('recipe, text', [(['make', 'exit 3'], 'the build failed (exit 3): exit 3'),
                                          (['false | cat'], 'the build failed (exit 1)'),
                                          (['true'], 'the build made no files'),
                                          (['make', 'echo x >> src/a.c'], 'changed a tracked file')])
def test_a_build_that_fails_leaves_no_pack(world, recipe, text):
    code, out, made, _ = world.pack(recipe=recipe)
    assert code != 0 and text in out and not made.exists()


def test_a_build_of_another_checkout_or_name_is_not_packed(world):
    code, out, made, _ = world.pack(rev='0' * 40)
    assert code != 0 and 'the checkout is' in out and not made.exists()
    code, out, _ = world.job('pack', built_entry.name_of(world.what()), json.dumps(world.what(kind='pc')))
    assert code != 0 and 'do not make' in out


def test_a_builder_whose_archiver_fails_writes_no_manifest(world, tmp_path, monkeypatch):
    fake = tmp_path / 'path'
    fake.mkdir()
    for tool in ('zstd', 'tar'):
        (fake / tool).write_text('#!/bin/sh\ncat >/dev/null 2>&1\nexit 1\n')
        (fake / tool).chmod(0o755)
        monkeypatch.setitem(GIT, 'PATH', f'{fake}:{os.environ["PATH"]}')
        code, out, made, _ = world.pack()
        assert code != 0 and not (made / 'manifest.json').exists(), tool
        (fake / tool).unlink()


def test_the_entry_wants_whole_arguments():
    assert built_entry.main([]) == built_entry.main(['pack', 'x']) == built_entry.main(['use', 'n', 'pc', 'r', '--']) == 2


# ---- the host side

SHA = 'a' * 40
FAKE = r'''#!{python}
import fcntl, json, os, sys
from pathlib import Path
base = Path({base!r}); args = sys.argv[1:]
sys.path.insert(0, {tools!r}); import built_entry
plan = json.loads((base / 'plan.json').read_text())
with open(base / 'lock', 'w') as h:
    fcntl.flock(h, fcntl.LOCK_EX)
    db = json.loads((base / 'db.json').read_text()) if (base / 'db.json').exists() else {{}}
    if args[0] == 'run':
        if plan.get('run'): sys.exit(plan['run'])
        key = args[args.index('--key') + 1]; argv = args[args.index('--') + 1:]
        if key not in db:
            n = len(db); how = plan['jobs'][min(n, len(plan['jobs']) - 1)]
            db[key] = dict(id='261223-000000-%06x' % n, state=how[0], exit=how[1], argv=argv, args=args)
            if how[2]:
                name, fields = argv[-2:]
                out = base / 'jobs' / db[key]['id'] / 'work/built' / name; out.mkdir(parents=True)
                (out / built_entry.PACK).write_bytes(b'p' * plan.get('size', 9))
                (out / 'manifest.json').write_text(json.dumps(dict(fields=json.loads(fields), size=plan.get('size', 9),
                    sha256=built_entry.sha256(out / built_entry.PACK) if how[2] == 'good' else '0' * 64, job=db[key]['id'], seconds=1)))
            (base / 'db.json').write_text(json.dumps(db))
        print(db[key]['id'])
    elif args[0] == 'wait': sys.exit(plan.get('wait', 0 if [j for j in db.values() if j['id'] == args[1]][0]['state'] == 'done' else 1))
    elif args[0] == 'status':
        if plan.get('status'): sys.exit(plan['status'])
        print(json.dumps([j for j in db.values() if j['id'] == args[1]][0]))
    elif args[0] == 'ls':
        if plan.get('ls'): sys.exit(plan['ls'])
        print(json.dumps([dict(argv=a) for a in plan.get('live', [])]))
'''
DONE, BAD, EMPTY = ['done', 0, 'good'], ['done', 0, 'bad'], ['done', 0, '']


@pytest.fixture
def host(tmp_path, monkeypatch):
    base = tmp_path / 'mjs'
    (base / 'jobs').mkdir(parents=True)
    fake = tmp_path / 'fakebin'
    fake.mkdir()
    (fake / 'mjs').write_text(FAKE.format(python=sys.executable, base=str(base), tools=str(ROOT / 'tools/mjs')))
    (fake / 'mjs').chmod(0o755)
    monkeypatch.setenv('PATH', f'{fake}:{os.environ["PATH"]}')
    monkeypatch.setattr(built, 'STORE', tmp_path / 'store')
    monkeypatch.setattr(built, 'JOBS', base / 'jobs')

    class Host:
        store = tmp_path / 'store'

        def plan(self, *jobs, **more):
            (base / 'plan.json').write_text(json.dumps(dict(jobs=jobs or [DONE], **more)))

        def jobs(self):
            return list(json.loads((base / 'db.json').read_text()).values()) if (base / 'db.json').exists() else []

        def submit(self, options, command):
            done = subprocess.run(['mjs', 'run', *options, '--', *command], capture_output=True, text=True)
            if done.returncode:
                raise built.Gap('the build job was not submitted')
            return done.stdout.strip()

        def prepare(self, kind='pc', sha=SHA, options=(), image='img', entry='entry-1', inputs='abcd'):
            return built.prepare(kind, sha, list(options), image, [Path(f'/x/{i}') for i in inputs], entry, self.submit)

        def names(self):
            return {p.name for p in self.store.iterdir() if p.name.startswith('build-')}
    h = Host()
    h.plan()
    return h


def test_the_second_trial_takes_the_first_ones_build(host):
    extra, name = host.prepare()
    assert extra[-1] == str(host.store / name) and len(host.jobs()) == 1
    assert host.prepare() == (extra, name) and len(host.jobs()) == 1
    built_entry.check(host.store / name, name, 'pc', SHA)


CHANGES = {'kind': dict(kind='vk'), 'revision': dict(sha='b' * 40), 'flag': dict(options=['-e', 'MML_FSR=1']), 'image': dict(image='img2'),
           'game entry': dict(entry='entry-2'), 'disc': dict(inputs='xbcd'), 'extract': dict(inputs='axcd'), 'tools (compilers)': dict(inputs='abxd'),
           'expected': dict(inputs='abcx')}


@pytest.mark.parametrize('what', CHANGES)
def test_each_input_makes_another_build(host, what):
    _, first = host.prepare()
    _, second = host.prepare(**CHANGES[what])
    assert first != second and len(host.jobs()) == 2 and host.names() == {first, second}


@pytest.mark.parametrize('what', ['recipe', 'script', 'format', 'tree'])
def test_each_part_of_the_tool_makes_another_build(host, monkeypatch, tmp_path, what):
    _, first = host.prepare()
    if what == 'recipe':
        monkeypatch.setitem(built.RECIPES, 'pc', ('make', 'make pc', 'true'))
    elif what == 'script':
        monkeypatch.setattr(built, 'SCRIPT', built.SCRIPT + b'#\n')
    elif what == 'tree':
        monkeypatch.setattr(built_entry, 'TREE', Path('/elsewhere'))
    else:
        new = built.fields('pc', SHA, [], 'img', [Path(i) for i in 'abcd'], 'entry-1')
        assert built_entry.name_of(new) == first != built_entry.name_of({**new, 'format': 99})
        return
    assert host.prepare()[1] != first and len(host.jobs()) == 2


def test_flags_are_read_in_every_spelling_or_refused():
    assert built.flags(['-d', '-e', 'B=2', '--env', 'A=1', '--env=C=3', '-eD=4', '-n', 'x']) == ['A=1', 'B=2', 'C=3', 'D=4']
    for bad in (['-e'], ['--en', 'A=1'], ['-e', 'A=1', '-e', 'A=2']):
        with pytest.raises(ValueError):
            built.flags(bad)


@pytest.mark.parametrize('jobs, count, text', [
    ([['failed', 2, '']], 1, 'failed (exit 2)'), ([BAD], 5, 'gave no build'), ([EMPTY], 5, 'gave no build'),
    ([['lost', None, '']], 5, 'gave no build'), ([['cancelled', None, '']], 5, 'gave no build'), ([['unheard-of', 0, 'good']], 5, 'gave no build'),
    ([['failed', None, 'good']], 5, 'gave no build')])
def test_only_a_done_job_with_good_files_gives_a_build(host, jobs, count, text):
    host.plan(*jobs)
    with pytest.raises(built.Gap, match=text.replace('(', r'\(').replace(')', r'\)')):
        host.prepare()
    assert len(host.jobs()) == count and host.names() == set()


def test_a_lost_job_and_a_job_without_files_are_made_again(host):
    host.plan(['lost', None, ''], EMPTY, BAD, DONE)
    _, name = host.prepare()
    assert len(host.jobs()) == 4 and host.names() == {name}


@pytest.mark.parametrize('broken, text', [(dict(run=3), 'not submitted'), (dict(wait=124), 'has not ended'), (dict(status=1), 'no status')])
def test_each_mjs_call_that_fails_is_a_gap(host, broken, text):
    host.plan(**broken)
    with pytest.raises(built.Gap, match=text):
        host.prepare()
    assert host.names() == set()


@pytest.mark.parametrize('what', DAMAGE)
def test_a_damaged_build_in_the_store_is_removed_and_made_anew(host, what, capfd):
    _, name = host.prepare()
    DAMAGE[what](host.store / name)
    shutil.rmtree(built.JOBS / host.jobs()[0]['id'])             # the builder's own files are long gone
    host.prepare()
    assert f'REFUSED {name} in the store' in capfd.readouterr().err
    built_entry.check(host.store / name, name)
    assert len(host.jobs()) == 2


def test_a_half_copied_build_never_has_a_name(host, monkeypatch):
    real = shutil.copyfile

    def half(src, dst):
        real(src, dst)
        if str(src).endswith(built_entry.PACK):
            assert host.names() == set()
            os.truncate(dst, 4)
    monkeypatch.setattr(built.shutil, 'copyfile', half)
    with pytest.raises(built.Gap):
        host.prepare()
    assert host.names() == set() and not list(host.store.glob('.part-*'))


def test_what_a_killed_submitter_left_is_removed(host):
    for left in ('.part-1', '.gone-2'):
        (host.store / left).mkdir(parents=True)
        (host.store / left / built_entry.PACK).write_bytes(b'x')
    _, name = host.prepare()
    assert {p.name for p in host.store.iterdir() if p.is_dir() and not p.name.startswith('built-script')} == {name}


def aged(host, sha, hours):
    _, name = host.prepare(sha=sha)
    os.utime(host.store / name, (time.time() - 3600 * hours,) * 2)
    return name


def test_a_full_store_removes_the_longest_unused_only(host, monkeypatch):
    host.plan(size=1000)
    old, older, live = aged(host, '1' * 40, 5), aged(host, '2' * 40, 9), aged(host, '3' * 40, 20)
    size = sum(p.stat().st_size for p in (host.store / old).iterdir())
    monkeypatch.setattr(built, 'MAX_BYTES', 3 * size + 500)
    host.plan(size=1000, live=[['bash', '-c', 'x', live]])
    _, new = host.prepare(sha='4' * 40)
    assert host.names() == {old, live, new}                       # older went; live is older still, but a job names it


@pytest.mark.parametrize('case', ['live', 'recent', 'no list'])
def test_a_store_that_cannot_be_emptied_is_a_gap(host, monkeypatch, case):
    host.plan(size=1000)
    name = aged(host, '1' * 40, 0 if case == 'recent' else 5)
    monkeypatch.setattr(built, 'MAX_BYTES', 1500)
    host.plan(size=1000, **{'live': dict(live=[[name]]), 'recent': {}, 'no list': dict(ls=1)}[case])
    with pytest.raises(built.Gap, match='not readable' if case == 'no list' else 'store is full'):
        host.prepare(sha='4' * 40)
    assert host.names() == {name}


def test_six_submitters_at_once_make_one_build(host):
    got, bad = [], []

    def one():
        try:
            got.append(host.prepare())
        except Exception as error:  # noqa: BLE001
            bad.append(error)
    threads = [threading.Thread(target=one) for _ in range(6)]
    [t.start() for t in threads]
    [t.join() for t in threads]
    assert not bad and len(got) == 6 and len({n for _, n in got}) == 1 and len(host.jobs()) == 1 and len(host.names()) == 1


# ---- run.py

@pytest.mark.parametrize('command', ['make check', 'make && make -j4 check 2>&1 | tail', 'make JOBS=4 check', 'make mergetests-range BASE=x',
                                     'make pc-test', 'make pc-san-test', 'make dist-linux', "echo 'gate: plan 1'", 'bash tools/orch/mjs_checks.sh',
                                     '.venv/bin/python tools/mjs/tip_test.py launch x'])
def test_a_proof_is_refused(command, capsys):
    with pytest.raises(ValueError, match='proves a build'):
        runner.main([SHA, '--built', 'pc', '-d', '--', 'bash', '-ec', command])


@pytest.mark.parametrize('command', ['make', 'make pc', 'make pc-check', 'make pc-vk-scaleplay-test VK_SWDRIVER=1', 'make; python tools/pc/game_check.py',
                                     'make pc-options-test', 'make && sh x.sh check'])
def test_a_trial_is_not(command):
    built.refuse_proof(['bash', '-ec', command])


def test_the_makefile_refuses_a_check_on_a_stored_build():
    done = subprocess.run(['make', '-o', 'disc', 'check'], cwd=ROOT, env={**os.environ, 'MML_BUILT': 'build-x'}, capture_output=True, text=True)
    assert done.returncode and 'stored build build-x' in done.stdout and 'byte-identical' not in done.stdout


@pytest.mark.parametrize('extra', [['--home-only'], ['--code-only'], ['--code-portable'], ['--kind', 'pc-gte-unit'], ['--servbot-snapshot'],
                                   ['--tip-submit'], ['--built', 'vk']])
def test_other_routes_refuse_it(extra):
    with pytest.raises(ValueError):
        runner.main([SHA, '--built', 'pc', *extra, '-d', '--', 'true'])


@pytest.mark.parametrize('options', [['--built'], ['--built', 'windows'], ['--built=pc']])
def test_a_kind_must_be_known(options):
    with pytest.raises((ValueError, SystemExit)):
        code = runner.main([SHA, *options, '-d', '--dry-run', '--', 'true'])
        raise SystemExit(code)


def test_map_refuses_it():
    with pytest.raises(ValueError):
        runner.main(['--map', SHA, '--built', 'pc', '--', 'true', '{}', ':::', 'a'])


def submitted(monkeypatch, prepare, options=('--key', 'K')):
    sent = []
    monkeypatch.setattr(runner, 'git', lambda *a, **k: SHA)
    monkeypatch.setattr(runner.farmfirst, 'classify', lambda *a, **k: ([], []))
    monkeypatch.setattr(runner, 'image_tag', lambda: 'img')
    monkeypatch.setattr(runner, 'game_paths', lambda sha: [Path('/x/' + i) for i in 'abcd'])
    monkeypatch.setattr(runner, 'game_scripts', lambda sha: (Path('/s/entry-1/game'), Path('/s/entry-1/game_data.py')))
    monkeypatch.setattr(runner, 'submit_image', lambda sha, opts, cmd, **k: sent.append((sha, opts, cmd)) or 0)
    monkeypatch.setattr(built, 'prepare', prepare)
    assert runner.main([SHA, '--built', 'pc', '-d', *options, '--', 'bash', '-c', 'make; x']) == 0
    return sent


def test_the_trial_job_is_told_which_build_to_take(monkeypatch):
    seen = []
    (sha, options, command), = submitted(monkeypatch, lambda *a: seen.append(a) or (['--input', '/st/N'], 'N'))
    assert seen[0][0:2] == ('pc', SHA) and seen[0][3] == 'img' and seen[0][5] == 'entry-1'
    assert options[-2:] == ['--input', '/st/N'] and options[options.index('--key') + 1] == 'K-built'
    assert command[3:] == ['built-use', 'use', 'N', 'pc', SHA, '--', 'bash', '-c', 'set -o pipefail\nmake; x']


def test_a_checkout_that_moves_on_during_the_wait_changes_no_job(host, monkeypatch, tmp_path):
    """The script file changes while the build job runs (jobs 261223-202249-f1d773 and 261223-202029-409ae0): the trial still
    names the script that was staged for it."""
    copy = tmp_path / 'built_entry.py'
    copy.write_bytes(built.SCRIPT)
    monkeypatch.setattr(built_entry, '__file__', str(copy))
    real = host.submit
    monkeypatch.setattr(host, 'submit', lambda *a: (copy.write_text('# newer'), real(*a))[1])
    extra, _ = host.prepare()
    assert copy.read_text() == '# newer' and f'/{Path(extra[1]).name}/' in built.job_command('use', 'x')[2]
    assert (Path(extra[1]) / 'built_entry.py').read_bytes() == built.SCRIPT


@pytest.mark.parametrize('what', ['nothing', 'image', 'inputs', 'entry'])
@pytest.mark.parametrize('when', ['build job', 'trial'])
def test_a_trial_never_gets_another_image_or_input_than_its_build(monkeypatch, capsys, what, when):
    """One of them changes just before the build job or the trial goes out: the plain job goes out instead."""
    now, sent = dict(image='img', inputs='abcd', entry='entry-1'), []
    head = subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=ROOT, text=True).strip()
    monkeypatch.setattr(runner, 'image_tag', lambda: now['image'])
    monkeypatch.setattr(runner, 'game_paths', lambda sha: [Path('/x/' + i) for i in now['inputs']])
    monkeypatch.setattr(runner, 'game_scripts', lambda sha: (Path(f'/s/{now["entry"]}/game'), Path(f'/s/{now["entry"]}/game_data.py')))
    monkeypatch.setattr(runner, 'game_options', lambda sha: ['--portable'])
    monkeypatch.setattr(runner, 'submodules', lambda *a: [])
    monkeypatch.setattr(runner, 'publish_all', lambda *a, **k: None)
    monkeypatch.setattr(runner.verdicts, 'publish_rev', lambda *a: (None, []))
    monkeypatch.setattr(runner, 'record_submission', lambda *a: None)
    monkeypatch.setattr(runner, 'timed_submit', lambda args, *a, **k: (sent.append(args), (0, '261223-000000-abcdef\n', 0))[1])

    def change():
        if what != 'nothing':
            now[what] = {'image': 'img2', 'inputs': 'abce', 'entry': 'entry-2'}[what]

    def prepare(kind, sha, options, image, inputs, entry, submit):
        if when == 'build job':
            change()
        submit(['-d', '--key', 'B'], ['the build'])
        change()
        return ['--input', '/st/N'], 'N'
    monkeypatch.setattr(built, 'prepare', prepare)
    assert runner.built_submit('pc', head, ['-d', '--key', 'K'], ['x']) == 0
    kinds = ['build' if a[-1] == 'the build' else 'trial' if 'built-use' in a else 'plain' for a in sent]
    assert kinds == (['build', 'trial'] if what == 'nothing' else ['plain'] if when == 'build job' else ['build', 'plain'])
    assert ('MJS GAP: --built: the job image or a published input changed' in capsys.readouterr().err) == (what != 'nothing')
    assert sent[-1][sent[-1].index('--key') + 1] == ('K-built' if what == 'nothing' else 'K')


def test_without_a_build_the_plain_job_goes_out(monkeypatch, capsys):
    def gap(*a):
        raise built.Gap('why')
    (sha, options, command), = submitted(monkeypatch, gap)
    assert command == ['bash', '-c', 'set -o pipefail\nmake; x'] and options[options.index('--key') + 1] == 'K' and '--input' not in options
    assert 'MJS GAP: --built: why; the job builds from nothing' in capsys.readouterr().err


def test_the_job_script_is_the_staged_one_and_the_builder_gets_its_folder(host, tmp_path):
    """The argv `job_command` makes runs the staged script; game/entry.sh gives the builder (and no other job) its output folder."""
    host.prepare()
    folder = built.stage_script()
    work = tmp_path / 'w'
    shutil.copytree(folder, work / folder.name)
    done = subprocess.run(built.job_command('use', 'x'), env={**os.environ, 'GAME_WORK': str(work)}, capture_output=True, text=True)
    assert done.returncode == 2 and 'built_entry.py pack NAME' in done.stderr
    condition = re.search(r'if (\[\[.*built-pack \]\]); then', (ROOT / 'tools/mjs/game/entry.sh').read_text())[1]
    test = condition + ' && echo yes || echo no'
    for mode, want in (('pack', 'yes'), ('use', 'no')):
        assert subprocess.run(['bash', '-c', test, 'entry', SHA, *built.job_command(mode, 'x')], capture_output=True, text=True).stdout == want + '\n'
