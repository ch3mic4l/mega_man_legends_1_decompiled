# Resolve the append-at-the-end conflicts lanes cause in the release files (orchestrator, 2026-11-12), during an open merge.
# usage: relmerge.py FILE   (config/release_milestones.yaml | docs/commands.md | tests/test_release_check.py)
# Refuses (exit 1) anything but the plain pattern: new milestone ids appended, the commands row's entry count bumped, new ids in the test's id list.
import re, subprocess, sys, yaml
f = sys.argv[1]
def show(stage): return subprocess.run(['git', 'show', f':{stage}:{f}'], capture_output=True, text=True, check=True).stdout
base, ours, theirs = show(1), show(2), show(3)
def count():
    return len(yaml.safe_load(open('config/release_milestones.yaml'))['milestones'])
if f == 'config/release_milestones.yaml':
    r = subprocess.run([sys.executable, str(__import__('pathlib').Path(__file__).with_name('yamlunion.py'))])
    if r.returncode: sys.exit(1)
    g = lambda t: {e['id']: e for e in yaml.safe_load(t)['milestones']}
    m, t, h = g(open(f).read()), g(theirs), g(ours)
    if not all(m[i] == t[i] for i in t if i not in h) or not all(m[i] == h[i] or m[i] == t.get(i) for i in h):
        print('relmerge: merged entries differ from their side'); sys.exit(1)
elif f == 'docs/commands.md':
    # theirs may change only the number in "(N entries"
    strip = lambda t: re.sub(r'(release_milestones.yaml` \()[0-9]+ entries', r'\1N entries', t)
    if strip(base) != strip(theirs): print('relmerge: lane changed commands.md beyond the count'); sys.exit(1)
    out = re.sub(r'(release_milestones.yaml` \()[0-9]+ entries', lambda mm: f'{mm.group(1)}{count()} entries', ours)
    open(f, 'w').write(out)
elif f == 'tests/test_release_check.py':
    q = lambda t: re.findall(r"'([A-Za-z0-9_\-]+)'", t)
    bl, tl = base.split('\n'), theirs.split('\n')
    import difflib
    new = []
    for op, a1, a2, b1, b2 in difflib.SequenceMatcher(None, bl, tl).get_opcodes():
        if op == 'equal': continue
        old, add = q('\n'.join(bl[a1:a2])), q('\n'.join(tl[b1:b2]))
        if op == 'delete' or old != add[:len(old)] and not set(old) <= set(add):
            print('relmerge: lane test change is not an id-list append'); sys.exit(1)
        for i in add:
            if i not in old: new.append(i)
        # every changed line must be a quoted-id list line
        for ln in tl[b1:b2] + bl[a1:a2]:
            if ln.strip() and not re.fullmatch(r"\s*('[A-Za-z0-9_\-]+',\s*)+('[A-Za-z0-9_\-]+',?)?\s*", ln):
                print('relmerge: non-id line changed:', ln[:80]); sys.exit(1)
    out = ours
    for i in new:
        if f"'{i}'" in out: continue
        prev = tl[[k for k, ln in enumerate(tl) if f"'{i}'" in ln][0]]
        ids = q(prev); j = ids.index(i)
        anchor = ids[j - 1] if j else None
        if anchor and re.search(rf"'{anchor}',", out):
            out = re.sub(rf"'{anchor}',", f"'{anchor}', '{i}',", out, count=1)
        else: print('relmerge: no anchor for', i); sys.exit(1)
    open(f, 'w').write(out)
else:
    sys.exit(1)
print(f'relmerge: {f} resolved')
