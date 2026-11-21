"""Rename-aware three-way merge of one conflicted file (m7-renamemerge1), the last resolver step of tools/orch/mergetip.sh.

Naming lanes rename symbols at the same time; a file both sides touched then conflicts only because each side's text still has the
other side's old names. Each side's rename map comes from config/symbols.us.*.txt (merge base vs that side: an entry new or changed at
an address renames that address's base name, or its default func_/D_ name). The other side's map is applied to each side's text, both
maps to the base, and `git merge-file` merges the three normalised texts.

Names are matched per unit: main names unprefixed (an identifier not after a word character or ':') or after `main:`; overlay names
only prefixed (`st1d:old`, `st1d_old`). The `.psyq` symbol files (generated library names) are not read.

Refused (exit 1, the reason on stdout; mergetip.sh leaves the conflict open):
- a path another resolver owns (claims, naming history rows, symbols, registries, release lists, the playthrough hub);
- more than one merge base (the index base is then a virtual one the symbol maps cannot describe);
- the two maps rename one old name to different new names, or two old names to one new name (always, whether or not the file
  holds them: m7-renamemerge1fix);
- a new name of one side occurs in the other side's text (or the base's) and names another address there (the other side's or the
  base's symbols have it at another address);
- a normalised text changed anything other than whole map renames (sanity: identifier by identifier, line by line);
- the normalised merge still conflicts.

usage: renamemerge.py --ours REV --theirs REV --path PATH BASEFILE OURSFILE THEIRSFILE OUTFILE
exit 0: OUTFILE holds the merged text; 1: refused; 2: usage or a git failure."""
import argparse
import os
import re
import subprocess
import sys
import tempfile

ENT = re.compile(r"^\s*([A-Za-z_]\w*)\s*=\s*(0x[0-9A-Fa-f]+)\s*;(.*)$")
SYMFILE = re.compile(r"^config/symbols\.us\.(?:ovl\.)?([A-Za-z0-9_]+)\.txt$")
# files the earlier mergetip.sh resolvers own (union rows, registries, symbol merges, release lists, the playthrough hub)
OWNED = re.compile(r"^(docs/claims\.md|docs/naming-log\.md|docs/naming\.md|config/symbols\..*|src/pc/functest/(functest\.h|main\.c|wraps\.c)"
                   r"|config/release_milestones\.yaml|docs/commands\.md|tests/test_release_check\.py|docs/pc-playthrough\.md)$")


class Refused(Exception):
    pass


def git(*a, ok=False):
    r = subprocess.run(["git", *a], capture_output=True, text=True)
    if r.returncode:
        if ok:
            return None
        print(f"renamemerge: git {' '.join(a)} failed: {r.stderr.strip()}")
        sys.exit(2)
    return r.stdout


def syms(rev, path):
    """{address: name, ...}, {address: is a function} of one symbols file at REV (empty when the file is absent)."""
    names, isfn = {}, {}
    for line in (git("show", f"{rev}:{path}", ok=True) or "").splitlines():
        m = ENT.match(line)
        if m:
            a = int(m.group(2), 16)
            names[a], isfn[a] = m.group(1), "type:func" in m.group(3)
    return names, isfn


def tables(mb, rev):
    """{unit: (base names, side names, side rename map {old: (new, address)})} for every unit's symbols file at MB or REV."""
    files = set()
    for r in (mb, rev):
        files |= {f for f in git("ls-tree", "-r", "--name-only", r, "config/").split() if SYMFILE.match(f)}
    out = {}
    for f in sorted(files):
        unit = SYMFILE.match(f).group(1)
        (bn, bf), (sn, sf) = syms(mb, f), syms(rev, f)
        mp = {}
        for a, n in sn.items():
            old = bn.get(a) or ("func_%08X" if sf[a] else "D_%08X") % a
            if old != n:
                mp[old] = (n, a)
        out[unit] = (bn, sn, mp)
    return out


def pattern(unit, names):
    alt = "|".join(sorted(map(re.escape, names), key=len, reverse=True))
    if unit == "main":
        return re.compile(rf"(?:(?<![\w:])|(?<=(?<![\w:])main:))({alt})\b")
    return re.compile(rf"(?<=(?<![\w:]){re.escape(unit)}[:_])({alt})\b")


def apply(text, maps):
    for unit, mp in maps.items():
        if mp:
            text = pattern(unit, mp).sub(lambda m: mp[m.group(1)], text)
    return text


def occurs(text, unit, name):
    return pattern(unit, [name]).search(text) is not None


def token_ok(prev, t, t2, maps):
    """One identifier T became T2: allowed only as one map rename in its unit's form (PREV: the two tokens before T)."""
    if t2 == maps.get("main", {}).get(t) and (prev[-1] != ":" or prev == ["main", ":"]):
        return True
    for unit, mp in maps.items():
        if unit == "main":
            continue
        if t.startswith(unit + "_") and t2 == unit + "_" + mp.get(t[len(unit) + 1:], "\0"):
            return True
        if prev[-2:] == [unit, ":"] and t2 == mp.get(t):
            return True
    return False


TOK = re.compile(r"\w+|\W")


def sane(before, after, maps):
    """True when AFTER is BEFORE with whole-identifier map renames only (checked apart from the regex that made it)."""
    bl, al = before.split("\n"), after.split("\n")
    if len(bl) != len(al):
        return False
    for b, a in zip(bl, al):
        if b == a:
            continue
        bt, at = TOK.findall(b), TOK.findall(a)
        if len(bt) != len(at):
            return False
        for i, (x, y) in enumerate(zip(bt, at)):
            if x != y and not token_ok(([""] * 2 + bt[:i])[-2:], x, y, maps):
                return False
    return True


def resolve(path, base, ours, theirs, t_ours, t_theirs):
    """The merged text, or Refused. T_OURS/T_THEIRS: tables() of each side."""
    if OWNED.match(path):
        raise Refused(f"{path} belongs to another resolver")
    m_ours = {u: {o: n for o, (n, _a) in t[2].items()} for u, t in t_ours.items()}
    m_theirs = {u: {o: n for o, (n, _a) in t[2].items()} for u, t in t_theirs.items()}
    both = {}
    for u in set(m_ours) | set(m_theirs):
        mo, mt = m_ours.get(u, {}), m_theirs.get(u, {})
        # incompatible maps are refused whatever the files hold (m7-renamemerge1fix: a clash whose old spelling is gone from
        # this file still leaves two names for one address, or one name for two, in the merged tree)
        for old in set(mo) & set(mt):
            if mo[old] != mt[old]:
                raise Refused(f"{u}:{old} renamed to {mo[old]} on ours and {mt[old]} on theirs")
        both[u] = {**mo, **mt}
        olds = {}
        for old, new in both[u].items():
            olds.setdefault(new, set()).add(old)
        for new, os_ in sorted(olds.items()):
            if len(os_) > 1:
                a, b = sorted(os_)[:2]
                raise Refused(f"{u}:{a} and {u}:{b} both renamed to {new}")
    # a new name of one side that already means another address in the other side's (or the base's) text
    for side, t_side, t_other, other_text in (("ours", t_ours, t_theirs, theirs), ("theirs", t_theirs, t_ours, ours)):
        for u, (_bn, _sn, mp) in t_side.items():
            bn, on, _ = t_other.get(u, ({}, {}, {}))
            at = {}
            for table in (bn, on):
                for a, n in table.items():
                    at.setdefault(n, set()).add(a)
            for old, (new, addr) in mp.items():
                if at.get(new, set()) - {addr} and (occurs(other_text, u, new) or occurs(base, u, new)):
                    raise Refused(f"{side} renames {u}:{old} to {new}, which names 0x{min(at[new] - {addr}):08X} on the other side")
    nb, no, nt = apply(base, both), apply(ours, m_theirs), apply(theirs, m_ours)
    for what, raw, norm, mp in (("base", base, nb, both), ("ours", ours, no, m_theirs), ("theirs", theirs, nt, m_ours)):
        if not sane(raw, norm, mp):
            raise Refused(f"normalising {what} changed more than whole map renames")
    with tempfile.TemporaryDirectory() as d:
        for nm, s in (("o", no), ("b", nb), ("t", nt)):
            with open(os.path.join(d, nm), "w") as fh:
                fh.write(s)
        r = subprocess.run(["git", "merge-file", "-p", "-L", "ours", "-L", "base", "-L", "theirs",
                            os.path.join(d, "o"), os.path.join(d, "b"), os.path.join(d, "t")], capture_output=True, text=True)
    if r.returncode:
        raise Refused(f"{path}: the normalised merge still conflicts" if r.returncode > 0 else f"git merge-file failed: {r.stderr.strip()}")
    return r.stdout


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--ours", required=True)
    ap.add_argument("--theirs", required=True)
    ap.add_argument("--path", required=True)
    ap.add_argument("files", nargs=4, metavar="FILE")
    a = ap.parse_args(argv)
    try:
        if OWNED.match(a.path):
            raise Refused(f"{a.path} belongs to another resolver")
        mbs = git("merge-base", "--all", a.ours, a.theirs).split()
        if len(mbs) != 1:
            raise Refused(f"{len(mbs)} merge bases")
        try:
            base, ours, theirs = (open(f, encoding="utf-8").read() for f in a.files[:3])
        except UnicodeDecodeError:
            raise Refused(f"{a.path} is not UTF-8 text")
        out = resolve(a.path, base, ours, theirs, tables(mbs[0], a.ours), tables(mbs[0], a.theirs))
    except Refused as e:
        print(f"renamemerge: refused: {e}")
        return 1
    with open(a.files[3], "w", encoding="utf-8") as fh:
        fh.write(out)
    print(f"renamemerge: {a.path} resolved (both sides' renames applied)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
