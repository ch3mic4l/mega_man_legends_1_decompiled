#!/usr/bin/env python3
"""Name Psy-Q library code in both EXEs using lab313ru/psx_psyq_signatures, and record what the
game uses (docs/PLAN.md 1.4 item 2; see tools/psyq_sigs.py for the signature format and matcher).

## Method, and why (see docs/psyq.md for the numbers this produces)

1. **Scan.** Every SDK version's every library is matched (`psyq_sigs.scan`) against the *whole*
   `.text` of each EXE, not just the heuristic library range `tools/exeinfo.py` guesses -- so a
   wrong guess can't hide real matches, and matches outside the true range are direct evidence the
   guess needs fixing (which is exactly what happened: see "Boundary reconciliation" below).
2. **Confident matches decide the true library range.** A lone short (<40-byte) match happens by
   chance -- common tiny idioms (`lui/lw/jr/nop`, a getter) recur in ordinary compiler-generated
   game code too, not just in the library. Measured directly on this game's two EXEs: every match
   of at least `MIN_CONFIDENT_LEN` (40 bytes = 10 words) bytes long falls inside one tight run in
   each EXE, with **zero** exceptions anywhere else in `.text` -- so that length cleanly separates
   real library object matches from coincidental short-idiom noise, and the true library `.text`
   range is exactly `[first confident match start, last confident match end)`. This isn't a tuned
   threshold with a fudge factor: 16-19 byte idioms are the shortest real Psy-Q objects there are
   (a getter, a trivial wrapper), so 40 bytes already requires 2+ real instructions of margin over
   the shortest genuine module, and the data shows that's already enough -- there is no gray zone
   to tune within.
3. **Everything inside that confirmed range is trusted**, even a single matched 16-byte module,
   because it now sits in a densely-corroborated run instead of standing alone -- this is what lets
   genuinely tiny real library functions (of which there are many) count toward coverage instead of
   being thrown out by the same length filter that screens out the noise in step 2.
4. **Overlapping/duplicate matches are resolved deterministically.** The same code is frequently
   byte-identical across several SDK versions (see `resolve_versions`), and a handful of very short,
   generic modules coincidentally match as a *prefix* of a longer, unrelated one (see
   `resolve_overlaps`) -- both are real ambiguities in the source data, not bugs, and are reported
   in docs/psyq.md rather than silently picked.

Outputs (docs/PLAN.md 1.4 item 2): `config/symbols.us.{main,logo}.psyq.txt` (splat `symbol_addrs`
style) and `docs/psyq.md`. Per docs/legal.md: only addresses, names, sizes, counts, SDK version
labels and prose -- no asm, hex dumps, game bytes or Sony SDK files (the signature JSON itself stays
in `bin/`, gitignored).
"""
import argparse
import collections
import dataclasses
import json
import sys
from pathlib import Path

import rabbitizer
import yaml

sys.path.insert(0, str(Path(__file__).resolve().parent))
import exeinfo  # noqa: E402
import mmlarc  # noqa: E402
import psyq_sigs  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]

# A match at least this many bytes long is never seen outside the true library range on either EXE
# (measured: zero exceptions across ~1.2MB of combined game .text + trailing data on both EXEs) --
# see the module docstring, point 2.
MIN_CONFIDENT_LEN = 40

EXES = {
    "main": "ROCK_NEO.EXE",
    "logo": "SLUS_006.03",
}

# vram -> caller-tally bucket, from config/overlays.us.yaml's own `kind` field.
OVERLAY_KIND_BUCKET = {"stage": "stage", "shl": "shl", "support": "support"}


# --- loading EXEs and the signature corpus -----------------------------------------------------


@dataclasses.dataclass
class ExeText:
    name: str
    path: Path
    t_addr: int
    text: bytes  # the whole .text section (game + library + any trailing rodata/sdata)


def load_exe_text(version: str, key: str) -> ExeText:
    cfg = yaml.safe_load((ROOT / "config" / f"disc.{version}.yaml").read_text())
    name = EXES[key]
    path = ROOT / cfg["extract_dir"] / name
    data = path.read_bytes()
    header = exeinfo.parse_header(data)
    text = data[exeinfo.HEADER_SIZE : exeinfo.HEADER_SIZE + header.t_size]
    return ExeText(name=name, path=path, t_addr=header.t_addr, text=text)


# --- matching, boundary reconciliation, overlap/version resolution -----------------------------


@dataclasses.dataclass
class Slot:
    start: int  # offset from ExeText.t_addr
    length: int
    candidates: list  # SigEntry, all matching (start, length) exactly


def group_slots(hits: list) -> list:
    by_key = collections.defaultdict(list)
    for h in hits:
        by_key[(h.start, h.entry.length)].append(h.entry)
    return [Slot(start=s, length=l, candidates=c) for (s, l), c in by_key.items()]


def resolve_overlaps(slots: list) -> tuple:
    """Greedy longest-first, earliest-first interval scheduling: a real Psy-Q object's bytes never
    legitimately overlap another one's, so any overlap between two *different* (start, length)
    slots is a coincidental short/generic match nested inside (or crossing) a more specific one.
    Returns (accepted slots sorted by start, rejected slots) -- rejected ones are ambiguities to
    report, never silently dropped."""
    ordered = sorted(slots, key=lambda s: (-s.length, s.start))
    accepted, intervals, rejected = [], [], []
    for s in ordered:
        end = s.start + s.length
        overlaps_accepted = any(s.start < a_end and a_start < end for a_start, a_end in intervals)
        if overlaps_accepted:
            rejected.append(s)
        else:
            accepted.append(s)
            intervals.append((s.start, end))
    accepted.sort(key=lambda s: s.start)
    return accepted, rejected


def find_confident_range(hits: list) -> tuple:
    """(start, end) offsets of the true library range: the first and last confident (>=
    MIN_CONFIDENT_LEN) match -- see the module docstring, point 2. None if there are no confident
    matches at all."""
    confident = [h for h in hits if h.entry.length >= MIN_CONFIDENT_LEN]
    if not confident:
        return None
    start = min(h.start for h in confident)
    end = max(h.start + h.entry.length for h in confident)
    return start, end


def accepted_gaps(winners: list, start: int, end: int) -> list:
    """[(gap_start, gap_end), ...]: the complete complement, within [start, end), of every *accepted*
    match's interval (`Winner.slot`) -- so covered bytes (`sum of slot lengths`) plus unmatched bytes
    (the total length of these gaps) always equals the span `end - start`, with no length floor and
    no confident-only filter. A gap computed only from confident (>= MIN_CONFIDENT_LEN) matches
    mislabels real, accepted-but-short objects as "unmatched" even though they were named --
    see psyq-r1-review.md finding 3 (e.g. main's alleged gap at a real boundary actually contained
    several short, correctly-matched functions)."""
    covered = sorted((w.slot.start, w.slot.start + w.slot.length) for w in winners)
    gaps = []
    cursor = start
    for s, e in covered:
        s, e = max(s, start), min(e, end)
        if s > cursor:
            gaps.append((cursor, s))
        cursor = max(cursor, e)
    if cursor < end:
        gaps.append((cursor, end))
    return gaps


@dataclasses.dataclass
class Winner:
    slot: Slot
    entry: psyq_sigs.SigEntry  # representative candidate: the library/module this slot resolved to
    name_ambiguous: bool  # other candidates at this slot have a different real function name
    version_set: frozenset  # every SDK version whose signature matches this slot's exact bytes,
                            # restricted to candidates that share `entry`'s own (library, module) --
                            # never a foreign library's candidates (psyq-r2-review.md finding 1)
    attribution_ambiguous: bool  # this slot's raw candidates span more than one distinct
                                 # (library, module) pair -- the same bytes are a real object in
                                 # more than one library's signature snapshot
    attribution_resolved: bool  # True if unambiguous, or ambiguous but uniquely resolved against
                                # this EXE's other (unambiguous) evidence for the candidate
                                # libraries -- see `resolve_versions`. False means genuinely
                                # unresolved: this slot then contributes to no library's
                                # version/object/function stats (`resolve_library_versions`), only
                                # to the symbol table (a name is still needed for it)
    attribution_alternatives: list  # [(library, module, version_set), ...] every candidate
                                    # attribution for this slot, sorted; empty when unambiguous
    version_ambiguous: bool = False  # True when even this slot's own (library, module) attribution
                                     # could not be narrowed to one definitive SDK version -- `entry`
                                     # is then a deterministic (lowest-version) but genuinely
                                     # arbitrary pick, reported explicitly in docs/psyq.md rather
                                     # than presented as resolved (psyq-r3-review.md's finding)


def _slot_attribution_groups(slot: Slot) -> dict:
    """{(library, module): frozenset(versions)} -- a slot's raw candidates grouped by which real
    object they claim to be. Almost always a single group: candidates normally only disagree on
    *which SDK snapshot* happened to contain this exact byte-identical object. psyq-r2-review.md
    finding 1 found real counterexamples where the same bytes are also a genuine, differently-named
    object in a *different* library's signature set (a tiny generic stub shared between, e.g.,
    LIBAPI.LIB and LIBCARD.LIB) -- those must not be intersected together as if they were the same
    object's version evidence."""
    groups = collections.defaultdict(set)
    for c in slot.candidates:
        groups[(c.library, c.module)].add(c.version)
    return {k: frozenset(v) for k, v in groups.items()}


def _pick_group_entry(slot: Slot, library: str, module: str) -> psyq_sigs.SigEntry:
    """Deterministic *placeholder* representative candidate within one (library, module) attribution,
    used only while attribution/library-version resolution is still in progress (`resolve_versions`'s
    first pass) -- every candidate in a group shares the same `.library`/`.module`, which is all this
    placeholder is read for; its `.version`/`.labels` are never used for naming and get replaced by
    `_finalize_entry` once the library's real resolved version is known (psyq-r3-review.md's finding:
    picking the final name/labels this early, before that resolution exists, is exactly the bug)."""
    cands = [c for c in slot.candidates if c.library == library and c.module == module]
    return min(cands, key=lambda e: (e.labels[0].name if e.labels else "", e.version))


def _version_sort_key(version: str) -> tuple:
    """Numeric sort key for a squashed SDK version directory name (see `psyq_sigs.version_label`) --
    used only as a deterministic tie-break when more than one version remains eligible for a slot's
    final representative entry."""
    return (version[0], version[1], int(version[2:]))


def _pick_entry_for_version(slot: Slot, library: str, module: str, version: str) -> psyq_sigs.SigEntry:
    """The one candidate at this slot claiming to be (library, module) at exactly `version` -- signature
    entries are unique per (library, module, version) in the pinned corpus, so this is never itself
    ambiguous; `[0]` is a defensive tie-break, not a real choice."""
    cands = [c for c in slot.candidates if c.library == library and c.module == module and c.version == version]
    return cands[0]


def _eligible_versions(slot: Slot, library: str, module: str, attribution_resolved: bool,
                        library_stats: dict) -> frozenset:
    """The SDK version(s) this slot's (library, module) representative entry may be chosen from:
    every version this exact attribution's own candidates support (`own_vset`), restricted to the
    library's finally resolved version(s) whenever that's a real, non-empty answer (an unresolved
    attribution has no library to consult; a mixed library's `resolved` is empty by definition and
    has nothing to restrict with). `resolve_library_versions`'s `resolved` is itself derived by
    intersecting this same slot's `own_vset` together with every other winner's, so restricting can
    never leave an empty set -- the `or frozenset(own_vset)` fallback is defensive, not load-bearing."""
    own_vset = _slot_attribution_groups(slot)[(library, module)]
    stats = library_stats.get(library)
    if attribution_resolved and stats is not None and stats.resolved:
        restricted = own_vset & stats.resolved
        if restricted:
            return frozenset(restricted)
    return frozenset(own_vset)


def _finalize_entry(winner: "Winner", library_stats: dict) -> "Winner":
    """Re-pick `winner`'s representative entry -- and therefore its whole label table, not just its
    first label's name -- restricted to the SDK version(s) its own library actually resolved to. Must
    run after `resolve_library_versions` has computed that answer (psyq-r3-review.md's single finding:
    the pre-fix code chose its representative entry, alphabetically by first-label name across every
    version, before that resolution existed -- e.g. LIBCARD resolving to 4.0.0 didn't stop its slots
    from emitting the SDK-3.0.0 names `InitCARD`/`StartCARD`/`StopCARD` instead of the 4.0.0 names
    `InitCARD2`/`StartCARD2`/`StopCARD2`). When more than one version remains eligible even after
    restricting to the library's resolved set (an unresolved-attribution slot, or a library that is
    itself unresolved-to-multiple or mixed), the pick is still deterministic -- the numerically lowest
    eligible version -- but is flagged `version_ambiguous` so docs/psyq.md reports the alternatives
    explicitly instead of presenting an arbitrary pick as a definitive answer."""
    library, module = winner.entry.library, winner.entry.module
    eligible = _eligible_versions(winner.slot, library, module, winner.attribution_resolved, library_stats)
    version_ambiguous = len(eligible) > 1
    target_version = min(eligible, key=_version_sort_key)
    entry = _pick_entry_for_version(winner.slot, library, module, target_version)
    return dataclasses.replace(winner, entry=entry, version_ambiguous=version_ambiguous)


def resolve_versions(accepted_slots: list) -> list:
    """Resolve each accepted slot to one (library, module) attribution and the SDK version(s) its
    exact bytes are consistent with *within that attribution only* -- library identity must stay
    attached to its own evidence (psyq-r2-review.md finding 1). The prior version of this function
    picked a representative library/module deterministically but then unioned *every* raw
    candidate's version into `version_set` regardless of which library it claimed to be, so a
    foreign library's version range could leak into another library's intersection
    (`resolve_library_versions`) as if it were real evidence for it -- confirmed on real data:
    `_card_info` at 0x8007fc10 was attributed to LIBAPI.LIB/C171.OBJ (whose own candidates support
    only SDK 260) while its `version_set` also carried a 400 candidate that actually belongs to
    LIBCARD.LIB, manufacturing false "LIBAPI is 4.0.0" evidence.

    Two passes to resolve attribution and each winner's library-scoped `version_set`, then a third to
    pick each winner's actual representative entry once that resolution is known (see `_finalize_entry`):

    1. Every slot whose raw candidates agree on (library, module) is unambiguous -- use it as-is,
       and also fold it into each library's *preliminary* version evidence (built from unambiguous
       slots only).
    2. A slot whose candidates span more than one (library, module) is genuinely ambiguous about
       which real object it is. Resolve it against that preliminary evidence: if exactly one of its
       candidate attributions is compatible with what's already known about its own library (or
       that library has no other evidence at all to compare against), that attribution wins and its
       (library-scoped) version evidence is used normally. Otherwise the slot stays unresolved: a
       deterministic attribution is still picked so the symbol table has a name for it, but it
       contributes to no library's version/object/function stats. Naively intersecting a foreign
       candidate's version set into the wrong library is exactly what manufactured false "mixed
       build" verdicts before this fix (an empty intersection from evidence that was never really
       that library's own); an honestly-unresolved slot must not corrupt either candidate library's
       evidence either -- see psyq-r2-review.md finding 1's explicit "don't jump to mixed".
    3. Once every winner's attribution and library-scoped `version_set` are known, a preliminary
       `resolve_library_versions` call over this pass's own winners gives each library's real
       resolved version -- `_finalize_entry` then re-picks every winner's representative entry (and
       its whole label table) restricted to that answer, replacing the placeholder `_pick_group_entry`
       pick above (psyq-r3-review.md's finding: choosing the final name/labels *before* this
       resolution existed let a slot keep an SDK version's name its own library's other evidence had
       already ruled out -- e.g. LIBCARD resolving to 4.0.0 didn't stop its slots emitting the
       SDK-3.0.0 names `InitCARD`/`StartCARD`/`StopCARD` in place of `InitCARD2`/`StartCARD2`/
       `StopCARD2`)."""
    groups_by_slot = [(slot, _slot_attribution_groups(slot)) for slot in accepted_slots]

    prelim_sets = collections.defaultdict(list)
    for slot, groups in groups_by_slot:
        if len(groups) == 1:
            (library, _module), vset = next(iter(groups.items()))
            prelim_sets[library].append(vset)
    prelim = {lib: sets[0].intersection(*sets[1:]) for lib, sets in prelim_sets.items()}

    winners = []
    for slot, groups in groups_by_slot:
        names = {e.labels[0].name if e.labels else "" for e in slot.candidates}
        name_ambiguous = len(names) > 1

        if len(groups) == 1:
            (library, module), vset = next(iter(groups.items()))
            entry = _pick_group_entry(slot, library, module)
            winners.append(Winner(slot=slot, entry=entry, name_ambiguous=name_ambiguous,
                                   version_set=vset, attribution_ambiguous=False,
                                   attribution_resolved=True, attribution_alternatives=[]))
            continue

        alternatives = sorted((lib, mod, vset) for (lib, mod), vset in groups.items())
        compatible = [(lib, mod, vset) for lib, mod, vset in alternatives
                      if lib not in prelim or (vset & prelim[lib])]
        if len(compatible) == 1:
            library, module, vset = compatible[0]
            if library in prelim:
                vset = vset & prelim[library]
            entry = _pick_group_entry(slot, library, module)
            winners.append(Winner(slot=slot, entry=entry, name_ambiguous=name_ambiguous,
                                   version_set=frozenset(vset), attribution_ambiguous=True,
                                   attribution_resolved=True, attribution_alternatives=alternatives))
        else:
            library, module, _vset = alternatives[0]  # deterministic pick, naming only
            entry = _pick_group_entry(slot, library, module)
            winners.append(Winner(slot=slot, entry=entry, name_ambiguous=name_ambiguous,
                                   version_set=frozenset(), attribution_ambiguous=True,
                                   attribution_resolved=False, attribution_alternatives=alternatives))

    library_stats = resolve_library_versions(winners)  # preliminary: entry/labels not final yet, but
                                                        # library/module/version_set already are
    return [_finalize_entry(w, library_stats) for w in winners]


@dataclasses.dataclass
class LibraryVersion:
    resolved: frozenset  # SDK versions consistent with EVERY matched object of this library.
                          # len == 1: definitive. len > 1: unresolved -- no object in the pinned
                          # signature snapshot happened to differ between these versions, so they
                          # can't be told apart from the matched bytes alone.
    mixed: bool  # True only when that intersection is empty: some objects' compatible-version sets
                 # don't overlap at all, so the evidence is genuinely incompatible with a single
                 # SDK version -- not merely "different candidates were picked by a vote".
    forced: frozenset  # when mixed, the versions required by at least one *fully distinguishing*
                       # object (one whose own version_set is a singleton) -- concrete, not inferred
                       # by elimination. Empty if no single object narrows things that far.
    distinguishing: int  # matched objects whose own version_set is a strict subset of every version
                         # seen anywhere in this library -- i.e. objects that actually narrow the
                         # answer, as opposed to ones that match unchanged in every SDK snapshot.
    objects: int
    functions: int


def resolve_library_versions(winners: list) -> dict:
    """Per library: the SDK version(s) consistent with every one of its matched objects -- the
    intersection of each object's own candidate-version set (`Winner.version_set`), constrained by
    whichever objects actually distinguish between versions -- not a vote among arbitrarily-picked
    single candidates (psyq-r1-review.md finding 2). A library is only ever asserted to be a mixed
    build when that intersection is empty, i.e. the evidence is actually incompatible; an
    intersection left with more than one version is reported as unresolved, not mixed.

    A slot whose library/module attribution is itself genuinely unresolved
    (`Winner.attribution_resolved is False`) is skipped here entirely -- it contributes to no
    library's objects/functions/version stats, since we don't actually know which library it
    belongs to (psyq-r2-review.md finding 1; see `resolve_versions`)."""
    by_library = collections.defaultdict(list)
    for w in winners:
        if not w.attribution_resolved:
            continue
        by_library[w.entry.library].append(w)

    out = {}
    for library, lib_winners in by_library.items():
        sets = [w.version_set for w in lib_winners]
        overall = set().union(*sets)
        intersection = sets[0].intersection(*sets[1:])
        distinguishing = sum(1 for s in sets if s != overall)
        forced = set().union(*(s for s in sets if len(s) == 1)) if not intersection else set()
        objects = len({w.entry.module for w in lib_winners})
        functions = sum(len(w.entry.labels) for w in lib_winners)
        out[library] = LibraryVersion(resolved=frozenset(intersection), mixed=not intersection,
                                       forced=frozenset(forced), distinguishing=distinguishing,
                                       objects=objects, functions=functions)
    return out


@dataclasses.dataclass
class ExeMatchResult:
    exe: ExeText
    library_start: int  # absolute vaddr
    library_end: int
    winners: list  # Winner, sorted by address
    rejected_overlaps: list  # Slot
    gaps: list  # (start, end) absolute vaddrs -- complete complement of accepted matches, see accepted_gaps
    object_matched_bytes: int  # sum of whole matched-object (slot) lengths -- "matched to some
                               # signature object", regardless of whether every byte in it has a
                               # real function name. See `named_matched_bytes`/`unnamed_prefixes`
                               # for the separate, smaller function-named metric (r2 finding 4).
    library_stats: dict  # library name -> LibraryVersion


def match_exe(exe: ExeText, index: psyq_sigs.AnchorIndex) -> ExeMatchResult:
    hits = psyq_sigs.scan(exe.text, index)
    rng = find_confident_range(hits)
    if rng is None:
        return ExeMatchResult(exe=exe, library_start=0, library_end=0, winners=[], rejected_overlaps=[],
                               gaps=[], object_matched_bytes=0, library_stats={})
    lo, hi = rng
    in_range = [h for h in hits if lo <= h.start and h.start + h.entry.length <= hi]
    slots = group_slots(in_range)
    accepted, rejected = resolve_overlaps(slots)
    winners = resolve_versions(accepted)
    winners.sort(key=lambda w: w.slot.start)

    gaps = [(exe.t_addr + s, exe.t_addr + e) for s, e in accepted_gaps(winners, lo, hi)]
    object_matched_bytes = sum(w.slot.length for w in winners)
    library_stats = resolve_library_versions(winners)

    return ExeMatchResult(exe=exe, library_start=exe.t_addr + lo, library_end=exe.t_addr + hi, winners=winners,
                           rejected_overlaps=rejected, gaps=gaps, object_matched_bytes=object_matched_bytes,
                           library_stats=library_stats)


def unnamed_prefixes(result: ExeMatchResult) -> list:
    """[(addr, size, library, module), ...] for every matched object's leading bytes that come
    before its first real (non-generated) label -- MipsDis's own generated label at offset 0 was
    filtered as non-evidence (r1 finding 4: `loc_0`/`text_0` is not proof of an exported function),
    so those bytes are matched to a real object but named by no function at all
    (psyq-r2-review.md finding 4). A module with no real labels whatsoever (fully generated)
    contributes its entire length here and nothing to `named_functions`. Sorted by address."""
    out = []
    for w in result.winners:
        base = result.exe.t_addr + w.slot.start
        prefix = w.entry.labels[0].offset if w.entry.labels else w.slot.length
        if prefix > 0:
            out.append((base, prefix, w.entry.library, w.entry.module))
    out.sort()
    return out


def named_matched_bytes(result: ExeMatchResult) -> int:
    """Bytes covered by the union of emitted function intervals -- a separate, smaller metric than
    `ExeMatchResult.object_matched_bytes` (whole matched-object lengths): the two differ by exactly
    the total size of `unnamed_prefixes` (psyq-r2-review.md finding 4). Real (non-generated) labels
    within one object never overlap (`psyq_sigs._build_labels` gives each one a disjoint
    [offset, next-label-or-module-end) interval), and accepted objects never overlap each other
    (`resolve_overlaps`), so this is a plain sum, not a true interval-union computation."""
    return result.object_matched_bytes - sum(size for _addr, size, _lib, _mod in unnamed_prefixes(result))


# --- symbol table (name -> address, size) for a matched result ---------------------------------


@dataclasses.dataclass
class NamedFunction:
    name: str
    addr: int
    size: int
    library: str
    module: str
    version: str


def named_functions(result: ExeMatchResult) -> list:
    out = []
    for w in result.winners:
        base = result.exe.t_addr + w.slot.start
        for label in w.entry.labels:
            out.append(NamedFunction(name=label.name, addr=base + label.offset, size=label.size,
                                      library=w.entry.library, module=w.entry.module, version=w.entry.version))
    out.sort(key=lambda f: (f.addr, f.name))
    return out


def audit_symbol_versions(result: ExeMatchResult) -> int:
    """Self-audit (psyq-r4-task.md): every emitted symbol's source entry must actually be a member of
    its library's finally resolved version set -- a regression here would mean `_finalize_entry`'s
    restriction was somehow bypassed. Skips winners whose attribution was never resolved (there is no
    library to check against -- these are already reported in "Library attribution ambiguities") and
    libraries left `mixed` (`resolved` is empty by definition, so there is nothing to check
    membership against; these are reported as `mixed` in the "Libraries linked" table). Returns the
    violation count, which must always be 0."""
    violations = 0
    for w in result.winners:
        if not w.attribution_resolved:
            continue
        stats = result.library_stats.get(w.entry.library)
        if stats is None or not stats.resolved:
            continue
        if w.entry.version not in stats.resolved:
            violations += 1
    return violations


def render_symbol_file(funcs: list) -> str:
    lines = [
        "# Psy-Q library symbols, matched from lab313ru/psx_psyq_signatures (docs/PLAN.md 1.4 item 2).",
        "# Generated by tools/psyq_detect.py -- do not hand-edit; rerun the tool instead.",
        "# See docs/psyq.md for coverage, versions and ambiguities.",
    ]
    seen_addrs = {}
    seen_names = set()
    for f in funcs:
        if f.addr in seen_addrs:
            continue  # duplicate label at the same address from an earlier pass; keep the first
        seen_addrs[f.addr] = f
        name = f.name
        if name in seen_names:
            name = f"{f.name}_{f.addr:08x}"  # name reused at a different address: disambiguate
        seen_names.add(name)
        lines.append(f"{name} = {f.addr:#010x}; // type:func size:{f.size:#x}")
    return "\n".join(lines) + "\n"


# --- call-target extraction (game .text + overlays) ---------------------------------------------


RA_REG = rabbitizer.RegGprO32.ra.value
GP_REG = rabbitizer.RegGprO32.gp.value


def _reg(instr, attr):
    try:
        r = getattr(instr, attr)
    except RuntimeError:
        return None
    return r.value if r is not None else None


@dataclasses.dataclass
class Call:
    caller: int
    target: int
    kind: str  # "jal", "j", "jalr_indirect", "jr_indirect"


def _direct_transfer_targets(words: list) -> set:
    """Every absolute vaddr a direct branch or jump in this instruction stream can transfer control
    to -- `jr`/`jalr` are excluded, since a register jump's target isn't statically known here.
    These are join points (psyq-r2-review.md finding 2): more than one predecessor can reach one of
    these addresses (the branch, if taken, and whatever falls through to it otherwise), and a
    linear byte-order scan can't tell which path actually got taken, so `find_calls` must drop all
    tracked state on reaching one, regardless of what a same-stream predecessor appeared to
    establish immediately before it in byte order."""
    targets = set()
    for _vaddr, instr in words:
        if not instr.isValid():
            continue
        if instr.isBranch():
            targets.add(instr.getBranchVramGeneric())
        elif instr.isJumpWithAddress():  # j/jal (not jr/jalr, which have no static address)
            targets.add(instr.getInstrIndexAsVram())
    return targets


def find_calls(code: bytes, base_vaddr: int) -> list:
    """Direct `jal`/`j` targets, plus a register-indirect `jalr`/`jr` whose target was just resolved
    by a `lui`/`addiu`-or-`ori` sequence (a computed call, or non-return tail-jump, through a
    function-pointer constant -- docs/PLAN.md 1.4 item 2). `jalr` through `$ra`-less register or
    `jr` through anything but `$ra` counts (a `jr $reg` with a resolved constant target is a tail
    call, not a return); bare `jr $ra` never counts, since it's always a return.

    Constant tracking (psyq-r1-review.md finding 5):
    - `lui $rt, hi` starts a new constant in `$rt`; `addiu`/`ori $rt, $rs, imm` extends the constant
      from `$rs` (which may differ from `$rt` -- e.g. `lui $t1,hi(x); addiu $t0,$t1,lo(x)` -- not
      only the self-referential `addiu $t0,$t0,imm` case) into `$rt`, *if* `$rs` currently holds a
      tracked constant; any other write to a register (not modeled here) drops that register's
      tracked value, so a stale constant already invalidated this way can't survive coincidentally.

    This is deliberately conservative rather than a real per-function dataflow analysis (no
    cross-branch path merging is attempted), but it is sound for that scope, via two rules fixed in
    psyq-r2-review.md findings 2 and 3 (both were incomplete after r1):

    - **Joins (finding 2).** Every address any direct branch or jump can transfer control to
      (`_direct_transfer_targets`) is a join: state is unconditionally cleared on reaching one,
      before that instruction's own call-detection or definitions run. A linear scan otherwise
      cannot tell that a constant which appears "established" immediately before a join in byte
      order was actually only established on *one* of the paths that reach it (e.g. a branch skips
      over the `lui`/`addiu` that defines it) -- clearing at every join is sound without needing to
      track which path was actually taken, at the cost of also dropping same-path knowledge that
      would in fact have survived; conservative-but-sound is the explicit scope here, not
      path-sensitive precision.
    - **Delay slots (finding 3).** A transfer's own delay slot (the next instruction after it,
      always executed) still runs with the state from *before* the transfer -- that's correct, and
      its own call-detection and definitions are processed normally. But nothing may survive past
      the delay slot itself: state is cleared immediately after it finishes, before the instruction
      after *that* is read. Clearing at the transfer instruction itself (one instruction too early,
      the r1 approach) let the delay slot repopulate `known` with a value that then leaked into
      whatever comes next in the byte stream -- the caller's post-call continuation (which the
      callee may have clobbered) or, after a `jr $ra`, the unrelated next function entirely.
      MIPS forbids a second control-transfer instruction from ever appearing in another one's delay
      slot, so this single pending-clear flag can never need to stack.

    Conditional branches only ever contribute join-clearing (finding 2) and delay-slot clearing
    (finding 3) here; they are never themselves treated as calls, matching docs/PLAN.md 1.4 item 2's
    scope (only `jal`/`j`/`jalr`/`jr` targets)."""
    calls = []
    known = {}  # reg -> value
    words = list(exeinfo.decode_words(code, base_vaddr))
    joins = _direct_transfer_targets(words)
    pending_clear = False
    for vaddr, instr in words:
        if not instr.isValid():
            continue
        if vaddr in joins:
            known.clear()  # a join: some predecessor reaching here never established this state

        op = instr.getOpcodeName()
        rs, rt = _reg(instr, "rs"), _reg(instr, "rt")
        if op == "jal":
            calls.append(Call(vaddr, instr.getInstrIndexAsVram(), "jal"))
        elif op == "j":
            calls.append(Call(vaddr, instr.getInstrIndexAsVram(), "j"))
        elif op == "jalr" and rs is not None and rs in known and rs != GP_REG:
            calls.append(Call(vaddr, known[rs], "jalr_indirect"))
        elif op == "jr" and rs is not None and rs != RA_REG and rs in known and rs != GP_REG:
            calls.append(Call(vaddr, known[rs], "jr_indirect"))

        if op == "lui" and rt is not None:
            known[rt] = instr.getImmediate() << 16
        elif op in ("addiu", "ori") and rt is not None and rs is not None and rs in known:
            delta = instr.getProcessedImmediate() if op == "addiu" else instr.getImmediate()
            known[rt] = ((known[rs] + delta) if op == "addiu" else (known[rs] | delta)) & 0xFFFFFFFF
        elif rt is not None and op not in ("lui",):
            known.pop(rt, None)
        rd = _reg(instr, "rd")
        if rd is not None:
            known.pop(rd, None)

        if pending_clear:
            known.clear()  # this instruction was the previous transfer's delay slot, and it has
                            # now been fully processed (finding 3): nothing survives past it
            pending_clear = False
        if instr.hasDelaySlot():  # any jal/j/jr/jalr/branch -- MIPS I always pairs one with a
                                  # delay slot, which itself can never be another transfer
            pending_clear = True
    return calls


def overlay_payload_bytes(unit: dict) -> bytes:
    occ = unit["archives"][0]
    data = (ROOT / "extract" / "us" / "disc" / "CDDATA" / "DAT" / occ["archive"]).read_bytes()
    chunks = mmlarc.walk_archive(data)
    return chunks[occ["chunk"]].payload


def gather_calls(main_result: ExeMatchResult, logo_result: ExeMatchResult) -> dict:
    """Every call site in game .text (main, logo) and every overlay payload, tagged by which unit
    made the call. Returns {unit_type: [Call, ...]} with unit_type in "main"/"logo"/"stage"/"shl"/
    "support"."""
    by_unit = collections.defaultdict(list)

    main_game_end = main_result.exe.t_addr + (
        min(w.slot.start for w in main_result.winners) if main_result.winners else 0)
    main_game = main_result.exe.text[: main_game_end - main_result.exe.t_addr]
    by_unit["main"] = find_calls(main_game, main_result.exe.t_addr)

    logo_game_end = logo_result.exe.t_addr + (
        min(w.slot.start for w in logo_result.winners) if logo_result.winners else 0)
    logo_game = logo_result.exe.text[: logo_game_end - logo_result.exe.t_addr]
    by_unit["logo"] = find_calls(logo_game, logo_result.exe.t_addr)

    overlays_path = ROOT / "config" / "overlays.us.yaml"
    overlays = yaml.safe_load(overlays_path.read_text())
    for unit in overlays["units"]:
        bucket = OVERLAY_KIND_BUCKET[unit["kind"]]
        vram = int(unit["vram"], 16)
        payload = overlay_payload_bytes(unit)
        by_unit[bucket].extend(find_calls(payload, vram))

    return by_unit


def library_callers(functions: list, calls_by_unit: dict, units: set) -> list:
    """For every named function in `functions`, how many call sites in each of `units` target it.
    A function's own EXE's address space only makes sense against callers from EXEs that are
    actually resident at the same time as it: main's library is checked against main's own game
    code and the 44 overlay payloads (they run memory-resident alongside it); logo's library is
    checked only against logo's own game code (logo is a separate, non-resident EXE swapped out
    before ROCK_NEO ever loads, so nothing else can call into it)."""
    by_addr = {f.addr: f for f in functions}
    counts = collections.defaultdict(lambda: collections.Counter())
    for unit, calls in calls_by_unit.items():
        if unit not in units:
            continue
        for call in calls:
            if call.target in by_addr:
                counts[call.target][unit] += 1
    out = [(by_addr[addr], dict(per_unit)) for addr, per_unit in counts.items()]
    out.sort(key=lambda t: t[0].addr)
    return out


def unresolved_library_calls(result: ExeMatchResult, named_addrs: set, calls_by_unit: dict, units: set) -> int:
    """How many distinct call targets, from the given `units`, land inside this EXE's identified
    library range but match no named function at all -- exactly what `library_callers` silently
    drops. A nonzero count means a "not detected" library-usage claim isn't proof of absence: the
    call could be hiding among these unresolved targets, in the part of the library range this
    signature snapshot didn't identify (psyq-r1-review.md finding 7)."""
    targets = set()
    for unit, calls in calls_by_unit.items():
        if unit not in units:
            continue
        for call in calls:
            if result.library_start <= call.target < result.library_end and call.target not in named_addrs:
                targets.add(call.target)
    return len(targets)


# --- docs/psyq.md --------------------------------------------------------------------------------


def render_docs(main_result: ExeMatchResult, logo_result: ExeMatchResult, main_functions: list,
                 logo_functions: list, calls_by_unit: dict, main_calls: list, logo_calls: list,
                 sig_meta: dict) -> str:
    out = []
    out.append("# Psy-Q library identification (US)\n")
    out.append(
        "Generated by `tools/psyq_detect.py` (docs/PLAN.md 1.4 item 2), from "
        f"[lab313ru/psx_psyq_signatures]({sig_meta['repo_url']}) pinned at commit `{sig_meta['commit']}` "
        "(`tools/tools.lock`, installed into `bin/psyq-sigs/` by `make tools`, gitignored). Per "
        "`docs/legal.md`, this file holds only addresses, names, sizes, counts, SDK version labels "
        "and prose -- no asm, hex dumps, game bytes or Sony SDK files. See `tools/psyq_sigs.py` and "
        "`tools/psyq_detect.py`'s module docstrings for the signature format and the matching "
        "method (confident-match boundary, then trust everything inside it; deterministic overlap "
        "and SDK-version resolution).\n"
    )

    for key, result, funcs in (("main", main_result, main_functions), ("logo", logo_result, logo_functions)):
        exe = result.exe
        out.append(f"## {exe.name}\n")
        span = result.library_end - result.library_start
        object_bytes = result.object_matched_bytes
        object_pct = 100 * object_bytes / span if span else 0.0
        prefixes = unnamed_prefixes(result)
        named_bytes = named_matched_bytes(result)
        named_pct = 100 * named_bytes / span if span else 0.0
        out.append(
            f"Library `.text`: `{result.library_start:#010x}`..`{result.library_end:#010x}` "
            f"(`{span:#x}` bytes) -- the first and last byte covered by a confident "
            f"(>= {MIN_CONFIDENT_LEN}-byte) signature match; see the module docstring in "
            "`tools/psyq_detect.py` for why that length cleanly separates real matches from "
            "coincidental short-idiom noise (measured: zero confident matches anywhere outside this "
            "range).\n"
        )
        out.append(
            f"**Object-matched coverage: {object_pct:.1f}%** ({object_bytes:#x} of {span:#x} bytes "
            "matched to some signature object) -- **function-named coverage: "
            f"{named_pct:.1f}%** ({named_bytes:#x} of {span:#x} bytes covered by the union of "
            "emitted function intervals). These are two separate metrics, not two ways of saying "
            f"the same thing (psyq-r2-review.md finding 4): {len(prefixes)} matched object(s) have "
            "an unnamed leading prefix -- an offset-0 generated label filtered as non-evidence (r1 "
            "finding 4), or (rarer) a module with no real label at all -- totaling "
            f"{sum(p[1] for p in prefixes):#x} bytes; see \"Unnamed matched prefixes\" below. "
            "`docs/PLAN.md`'s M1 exit criterion reads \"at least 95% of library code named\", so it "
            "is the function-named figure that criterion means; reaching either target is out of "
            f"scope for this round. {len(funcs)} functions across {len(result.winners)} matched "
            "objects.\n"
        )

        out.append("### Libraries linked\n")
        out.append(
            "SDK version is the *intersection* of every matched object's own compatible-version set "
            "(`tools/psyq_detect.py`'s `resolve_library_versions`), not a vote among arbitrarily-picked "
            "candidates -- see psyq-r1-review.md finding 2. \"unresolved\" means every matched object "
            "is consistent with more than one version and none of them narrows it further (no object "
            "in this signature snapshot happens to differ between those versions); \"mixed\" means the "
            "evidence is actually incompatible -- some object's bytes only exist in a version another "
            "object's bytes rule out.\n"
        )
        out.append("| Library | SDK version | Objects matched | Functions named | Notes |")
        out.append("|---|---|---|---|---|")
        for lib in sorted(result.library_stats):
            st = result.library_stats[lib]
            if st.mixed:
                version_str = "mixed"
                forced = ", ".join(sorted(psyq_sigs.version_label(v) for v in st.forced))
                note = f"{st.distinguishing} distinguishing object(s)" + (f"; at least {forced} present" if forced else "")
            elif len(st.resolved) == 1:
                version_str = psyq_sigs.version_label(next(iter(st.resolved)))
                note = ""
            else:
                version_str = "unresolved"
                note = "compatible with " + ", ".join(sorted(psyq_sigs.version_label(v) for v in st.resolved))
            out.append(f"| {lib} | {version_str} | {st.objects} | {st.functions} | {note} |")
        out.append("")

        disproving, ambiguous = [], []
        for lib in sorted(result.library_stats):
            st = result.library_stats[lib]
            if st.mixed:
                disproving.append(f"{lib} (mixed, {st.distinguishing} distinguishing object(s))")
            elif "400" not in st.resolved:
                disproving.append(f"{lib} ({', '.join(sorted(psyq_sigs.version_label(v) for v in st.resolved))})")
            elif len(st.resolved) > 1:
                ambiguous.append(lib)
        if disproving:
            verdict = ("this DISPROVES a blanket 4.0: " + "; ".join(disproving) +
                       " cannot be (only) 4.0.0.")
        elif ambiguous:
            verb = "remains" if len(ambiguous) == 1 else "remain"
            verdict = ("consistent with the 4.0 claim for every library, though " +
                       ", ".join(ambiguous) +
                       f" {verb} ambiguously compatible with an earlier version too -- no matched "
                       "object distinguishes them.")
        elif result.library_stats:
            verdict = "consistent with the 4.0 claim (every library's resolved version is exactly 4.0.0)."
        else:
            verdict = "no libraries matched."
        out.append(
            f"CLAUDE.md's \"Key facts\" claims every library stamp reads **4.0**. Measured here: "
            f"{verdict}\n"
        )

        attribution_ambiguous = [w for w in result.winners if w.attribution_ambiguous]
        if attribution_ambiguous:
            resolved_count = sum(1 for w in attribution_ambiguous if w.attribution_resolved)
            unresolved = [w for w in attribution_ambiguous if not w.attribution_resolved]
            out.append(f"### Library attribution ambiguities ({len(attribution_ambiguous)})\n")
            out.append(
                "The exact same bytes are a real, named object in more than one library's signature "
                "snapshot at these addresses -- not merely the same object matched under different "
                "SDK versions (that's a version ambiguity, not this). "
                f"{resolved_count} of these were resolved against this EXE's other, unambiguous "
                "evidence for the candidate libraries (exactly one candidate library's own evidence "
                "was compatible) and are counted normally above; "
                f"{len(unresolved)} could not be resolved this way and are excluded from every "
                "library's version/object/function stats in the table above -- their symbol table "
                "entry (a name is still needed) uses a deterministic but otherwise arbitrary pick "
                "among the alternatives listed here (psyq-r2-review.md finding 1).\n"
            )
            out.append("| Address | Resolved to | Alternatives |")
            out.append("|---|---|---|")
            for w in attribution_ambiguous[:50]:
                resolved_str = (f"{w.entry.library}/{w.entry.module}" if w.attribution_resolved
                                 else "**unresolved**")
                alts = ", ".join(
                    f"{lib}/{mod} ({', '.join(sorted(psyq_sigs.version_label(v) for v in vset)) or 'none'})"
                    for lib, mod, vset in w.attribution_alternatives)
                out.append(f"| `{result.exe.t_addr + w.slot.start:#010x}` | {resolved_str} | {alts} |")
            if len(attribution_ambiguous) > 50:
                out.append(f"| ... | {len(attribution_ambiguous) - 50} more | |")
            out.append("")

        if result.gaps:
            out.append(f"### Unmatched gaps inside the library range ({len(result.gaps)})\n")
            out.append("| Range | Size |")
            out.append("|---|---|")
            for s, e in result.gaps:
                out.append(f"| `{s:#010x}`..`{e:#010x}` | `{e-s:#x}` |")
            out.append(
                "The complete complement of every accepted match in the library range (covered bytes "
                f"+ these {sum(e - s for s, e in result.gaps):#x} unmatched bytes = the full "
                f"{span:#x}-byte span) -- not just gaps between *confident* (>= {MIN_CONFIDENT_LEN}-byte) "
                "matches, so a real but short accepted object is never mislabeled as unmatched. Not "
                "matched by any signature in the pinned snapshot -- could be a library object this "
                "snapshot doesn't cover, a different/patched build of one it does, or (for a short "
                "gap) padding/alignment between objects.\n"
            )

        if prefixes:
            out.append(f"### Unnamed matched prefixes ({len(prefixes)})\n")
            out.append(
                "Leading bytes of a matched object that come before its first real label -- these "
                "bytes belong to a known signature object (they count toward object-matched "
                "coverage) but are covered by no emitted function symbol at all (they don't count "
                "toward function-named coverage): almost always an offset-0 `loc_0`/`text_0` label "
                "MipsDis generated and this tool correctly excludes as evidence of a real function "
                "(r1 finding 4), occasionally a module with no real label anywhere in it. Not the "
                "same thing as an unmatched gap above -- the object here *was* identified, just not "
                "by a real symbol at its very start (psyq-r2-review.md finding 4).\n"
            )
            out.append("| Address | Size | Object |")
            out.append("|---|---|---|")
            for addr, size, lib, mod in prefixes[:50]:
                out.append(f"| `{addr:#010x}` | `{size:#x}` | {lib}/{mod} |")
            if len(prefixes) > 50:
                out.append(f"| ... | {len(prefixes) - 50} more | |")
            out.append("")

        if result.rejected_overlaps:
            out.append(f"### Overlap ambiguities ({len(result.rejected_overlaps)})\n")
            out.append(
                "Matches rejected because they overlap a longer, more specific accepted match at "
                "the same position -- almost always a short, generic module (a trivial getter/"
                "wrapper) that also happens to match as a byte-for-byte prefix of an unrelated, "
                "longer one. Resolved deterministically (longest match wins, ties broken by lowest "
                "start address); listed here rather than silently dropped.\n"
            )
            out.append("| Address | Rejected as | Size | Lost to (accepted) |")
            out.append("|---|---|---|---|")
            accepted_by_start = {w.slot.start: w for w in result.winners}
            for s in sorted(result.rejected_overlaps, key=lambda s: s.start)[:50]:
                cand = min(s.candidates, key=lambda e: (e.library, e.module))
                covering = next((w for w in result.winners
                                  if w.slot.start <= s.start < w.slot.start + w.slot.length), None)
                lost_to = (f"{covering.entry.library}/{covering.entry.module}"
                           f" @ {result.exe.t_addr + covering.slot.start:#010x}") if covering else "?"
                out.append(f"| `{result.exe.t_addr + s.start:#010x}` | {cand.library}/{cand.module} |"
                           f" `{s.length:#x}` | {lost_to} |")
            if len(result.rejected_overlaps) > 50:
                out.append(f"| ... | {len(result.rejected_overlaps) - 50} more | | |")
            out.append("")

        version_ambiguous = [w for w in result.winners if w.version_ambiguous]
        if version_ambiguous:
            out.append(f"### Version-ambiguous symbols ({len(version_ambiguous)})\n")
            out.append(
                "This slot's own (library, module) attribution could not be narrowed to one "
                "definitive SDK version (its library is itself unresolved-to-multiple or mixed, or "
                "the slot's attribution was never resolved at all -- see the sections above), so its "
                "representative entry -- and the whole label table used for it -- is a deterministic "
                "but genuinely arbitrary pick (the numerically lowest version still eligible), not a "
                "definitive answer. Listed explicitly here, with every still-eligible version's own "
                "name, rather than silently presenting one pick as resolved "
                "(psyq-r3-review.md's finding).\n"
            )
            out.append("| Address | Chosen (version) | Alternatives (version: name) |")
            out.append("|---|---|---|")
            for w in version_ambiguous[:50]:
                library, module = w.entry.library, w.entry.module
                eligible = _eligible_versions(w.slot, library, module, w.attribution_resolved,
                                               result.library_stats)
                chosen = w.entry.labels[0].name if w.entry.labels else "?"
                alt_parts = []
                for v in sorted(eligible, key=_version_sort_key):
                    if v == w.entry.version:
                        continue
                    alt_entry = _pick_entry_for_version(w.slot, library, module, v)
                    alt_name = alt_entry.labels[0].name if alt_entry.labels else "?"
                    alt_parts.append(f"{psyq_sigs.version_label(v)}: `{alt_name}`")
                out.append(f"| `{result.exe.t_addr + w.slot.start:#010x}` | "
                           f"{psyq_sigs.version_label(w.entry.version)} `{chosen}` | "
                           f"{', '.join(alt_parts)} |")
            if len(version_ambiguous) > 50:
                out.append(f"| ... | {len(version_ambiguous) - 50} more | |")
            out.append("")

        name_ambiguous = [w for w in result.winners if w.name_ambiguous]
        if name_ambiguous:
            out.append(f"### Name ambiguities ({len(name_ambiguous)})\n")
            out.append(
                "Byte-identical code exists under more than one real Psy-Q symbol name across this "
                "slot's raw candidates (distinct small modules that happen to compile to the same "
                "bytes across SDK versions -- e.g. a function that was renamed, or numbered stub "
                "variants) -- the name below is the one `resolve_versions` finally selected for this "
                "slot (its own library's resolved SDK version, when that's known; see \"Version-"
                "ambiguous symbols\" above if it isn't), the others are real alternatives from a "
                "different version or a different (library, module) attribution, not rejected as "
                "wrong.\n"
            )
            out.append("| Address | Chosen name | Alternatives |")
            out.append("|---|---|---|")
            for w in name_ambiguous[:50]:
                names = sorted({e.labels[0].name for e in w.slot.candidates if e.labels})
                chosen = w.entry.labels[0].name if w.entry.labels else "?"
                alts = [n for n in names if n != chosen]
                out.append(f"| `{result.exe.t_addr + w.slot.start:#010x}` | `{chosen}` | {', '.join(alts)} |")
            if len(name_ambiguous) > 50:
                out.append(f"| ... | {len(name_ambiguous) - 50} more | |")
            out.append("")

    # --- libgs / libpress usage -------------------------------------------------------------
    out.append("## libgs / libpress usage\n")

    main_named_addrs = {f.addr for f in main_functions}
    logo_named_addrs = {f.addr for f in logo_functions}
    main_unresolved = unresolved_library_calls(main_result, main_named_addrs, calls_by_unit,
                                                units={"main", "stage", "shl", "support"})
    logo_unresolved = unresolved_library_calls(logo_result, logo_named_addrs, calls_by_unit, units={"logo"})
    main_span = main_result.library_end - main_result.library_start
    logo_span = logo_result.library_end - logo_result.library_start
    main_pct = 100 * main_result.object_matched_bytes / main_span if main_span else 0.0
    logo_pct = 100 * logo_result.object_matched_bytes / logo_span if logo_span else 0.0
    out.append(
        "Identification coverage (object-matched share of each EXE's library `.text` -- not a "
        f"guarantee that every remaining byte is inert): ROCK_NEO.EXE {main_pct:.1f}%, "
        f"SLUS_006.03 {logo_pct:.1f}%. Unresolved call targets (distinct addresses landing inside the "
        "library range that no matched signature claims, so `library_callers` can't attribute them to "
        f"any name): {main_unresolved} from ROCK_NEO.EXE's own units, {logo_unresolved} from LOGO's. A "
        '"not detected" result below means no *named* call was found for that library -- with coverage '
        "below 100% and unresolved targets present, that is not proof the library is unused, only that "
        "no confirmed call was found (psyq-r1-review.md finding 7).\n"
    )

    for libname, key in (("LIBGS.LIB", "libgs"), ("LIBPRESS.LIB", "libpress")):
        main_hits = [(f, per_unit) for f, per_unit in main_calls if f.library == libname]
        logo_hits = [(f, per_unit) for f, per_unit in logo_calls if f.library == libname]
        out.append(f"### {key}\n")
        if not main_hits and not logo_hits:
            in_main = libname in main_result.library_stats
            in_logo = libname in logo_result.library_stats
            where = (f"linked into ROCK_NEO.EXE ({main_result.library_stats[libname].functions} functions matched) but no named call found" if in_main else "")
            where_logo = (f"linked into SLUS_006.03 ({logo_result.library_stats[libname].functions} functions matched) but no named call found" if in_logo else "")
            parts = [p for p in (where, where_logo) if p]
            detail = "; ".join(parts) if parts else f"no {libname} functions were matched in either EXE at all"
            out.append(f"**Not detected** by name in resident game code: {detail}. See the "
                       "identification-coverage and unresolved-call-target note above before treating "
                       "this as proof of non-use.\n")
            continue
        out.append(f"**Used** (confirmed by a named call). {len(main_hits)} function(s) called from "
                   f"ROCK_NEO.EXE (main/stage/shl/support), {len(logo_hits)} from SLUS_006.03 (logo, "
                   "its own separate resident image):\n")
        if main_hits:
            out.append("| Function (main EXE) | Address | Callers (by unit type) |")
            out.append("|---|---|---|")
            for f, per_unit in main_hits:
                callers_str = ", ".join(f"{n} {u}" for u, n in sorted(per_unit.items()))
                out.append(f"| `{f.name}` | `{f.addr:#010x}` | {callers_str} |")
            out.append("")
        if logo_hits:
            out.append("| Function (LOGO EXE) | Address | Callers |")
            out.append("|---|---|---|")
            for f, per_unit in logo_hits:
                callers_str = ", ".join(f"{n} {u}" for u, n in sorted(per_unit.items()))
                out.append(f"| `{f.name}` | `{f.addr:#010x}` | {callers_str} |")
            out.append("")

    # --- every library function game code calls ---------------------------------------------
    out.append("## Every library function called from game code\n")
    out.append(
        "Direct `jal`/`j` targets, plus `jalr` through a register set by a `lui`/`addiu`-or-`ori` "
        "constant a few instructions earlier (a computed call through a function pointer). Main's "
        "library is checked against main's own game `.text` and all 44 overlay payloads (`stage`/"
        "`shl`/`support`) -- they run memory-resident alongside it, and overlays have no Psy-Q "
        "library code of their own to be the target of (docs/PLAN.md 1.4 item 4). LOGO is a "
        "separate, non-resident EXE, so its library is checked only against its own game code.\n"
    )
    out.append("### ROCK_NEO.EXE\n")
    if main_calls:
        out.append("| Function | Address | main | stage | shl | support |")
        out.append("|---|---|---|---|---|---|")
        for f, per_unit in main_calls:
            out.append(f"| `{f.name}` | `{f.addr:#010x}` | {per_unit.get('main', 0)} |"
                       f" {per_unit.get('stage', 0)} | {per_unit.get('shl', 0)} | {per_unit.get('support', 0)} |")
    else:
        out.append("No calls into any named library function were found.\n")
    out.append("")
    out.append("### SLUS_006.03 (LOGO)\n")
    if logo_calls:
        out.append("| Function | Address | Callers |")
        out.append("|---|---|---|")
        for f, per_unit in logo_calls:
            out.append(f"| `{f.name}` | `{f.addr:#010x}` | {per_unit.get('logo', 0)} |")
    else:
        out.append("No calls into any named library function were found.\n")
    out.append("")

    return "\n".join(out) + "\n"


# --- main -----------------------------------------------------------------------------------


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--version", default="us")
    ap.add_argument("--sigs-dir", type=Path, default=psyq_sigs.SIGS_DIR)
    args = ap.parse_args()

    if not args.sigs_dir.exists():
        print(f"psyq_detect: {args.sigs_dir} not found (run `make tools`)", file=sys.stderr)
        return 1

    entries = psyq_sigs.load_entries(sigs_dir=args.sigs_dir)
    index = psyq_sigs.build_index(entries)

    main_exe = load_exe_text(args.version, "main")
    logo_exe = load_exe_text(args.version, "logo")
    main_result = match_exe(main_exe, index)
    logo_result = match_exe(logo_exe, index)
    main_functions = named_functions(main_result)
    logo_functions = named_functions(logo_result)

    calls_by_unit = gather_calls(main_result, logo_result)
    main_calls = library_callers(main_functions, calls_by_unit, units={"main", "stage", "shl", "support"})
    logo_calls = library_callers(logo_functions, calls_by_unit, units={"logo"})

    lock = json.loads((ROOT / "tools" / "tools.lock").read_text())
    sig_url = next(t["url"] for t in lock["tools"] if t["name"] == "psyq-sigs")
    sig_meta = {
        "repo_url": "https://github.com/lab313ru/psx_psyq_signatures",
        "commit": sig_url.rsplit("/", 1)[1].removesuffix(".tar.gz"),
    }

    (ROOT / "config" / "symbols.us.main.psyq.txt").write_text(render_symbol_file(main_functions))
    (ROOT / "config" / "symbols.us.logo.psyq.txt").write_text(render_symbol_file(logo_functions))
    print(f"wrote config/symbols.{args.version}.main.psyq.txt ({len(main_functions)} functions)")
    print(f"wrote config/symbols.{args.version}.logo.psyq.txt ({len(logo_functions)} functions)")

    docs = render_docs(main_result, logo_result, main_functions, logo_functions, calls_by_unit,
                       main_calls, logo_calls, sig_meta)
    (ROOT / "docs" / "psyq.md").write_text(docs)
    print("wrote docs/psyq.md")

    for key, result in (("main", main_result), ("logo", logo_result)):
        span = result.library_end - result.library_start
        object_pct = 100 * result.object_matched_bytes / span if span else 0.0
        named_pct = 100 * named_matched_bytes(result) / span if span else 0.0
        print(f"{key}: library {result.library_start:#010x}..{result.library_end:#010x} "
              f"object-matched {object_pct:.1f}% named {named_pct:.1f}%")

    for key, result in (("main", main_result), ("logo", logo_result)):
        violations = audit_symbol_versions(result)
        print(f"{key}: symbol-version audit -- {violations} violation(s)")
        if violations:
            print(f"psyq_detect: {key} has emitted symbols whose entry.version is outside its "
                  "library's resolved set (see audit_symbol_versions)", file=sys.stderr)
            return 1

    return 0


if __name__ == "__main__":
    sys.exit(main())
