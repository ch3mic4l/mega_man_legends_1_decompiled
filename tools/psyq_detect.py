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
5. **Then the gaps, one function at a time** (`analyze_gaps`). A relocation-tolerant sliding search
   places every snapshot entry, every version, at every word offset in the gaps (`slide_search`), to
   find objects that are a different build of a snapshot object, or single functions that match
   although their object doesn't. The gaps are split into functions, each classified with its own
   evidence: library code missing from the snapshot, a different build, game code the linker put
   inside the library range, padding, or unexplained (`classify_functions`). Game code leaves the
   coverage denominator.
6. **Positional names, kept apart** (`positional_names`). Where exact function matches pin an
   object's alignment, a still-unnamed gap function that starts exactly at another of its labels,
   with both ends pinned, takes that label's name. This is evidence of position, not of bytes, and
   docs/psyq.md and the symbol files mark every such name as "positional".

Outputs (docs/PLAN.md 1.4 item 2): `config/symbols.us.{main,logo}.psyq.txt` (splat `symbol_addrs`
style) and `docs/psyq.md`. Per docs/legal.md: only addresses, names, sizes, counts, SDK version
labels and prose -- no asm, hex dumps, game bytes or Sony SDK files (the signature JSON itself stays
in `bin/`, gitignored).
"""
import argparse
import bisect
import collections
import dataclasses
import json
import struct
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
    """The strict (masked, whole-object) signature matches and the gaps between them. Everything
    about what the gaps hold -- sliding near-matches, game code, padding -- is `analyze_gaps`'s job,
    which needs every unit's call graph and so runs after this, not inside it."""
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
    return ExeMatchResult(exe=exe, library_start=exe.t_addr + lo, library_end=exe.t_addr + hi,
                           winners=winners, rejected_overlaps=rejected, gaps=gaps,
                           object_matched_bytes=object_matched_bytes, library_stats=library_stats)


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
    evidence: str = "bytes"  # "bytes": a signature match; "positional": `positional_names`, not a byte match
    note: str = ""  # for a positional name: its anchors and similarity, emitted as a comment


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
        "// Psy-Q library symbols, matched from lab313ru/psx_psyq_signatures (docs/PLAN.md 1.4 item 2).",
        "// Generated by tools/psyq_detect.py -- do not hand-edit; rerun the tool instead.",
        "// See docs/psyq.md for coverage, versions and ambiguities.",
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
        if f.evidence == "positional":
            lines.append(f"// positional, not a byte match: {f.note}")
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


MEMORY_OPS = frozenset({"lw", "sw", "lh", "sh", "lb", "sb", "lbu", "lhu"})


def find_resolved_loads(code: bytes, base_vaddr: int, *, address_math: bool = False) -> list:
    """[(vaddr, addr), ...]: every load/store in this stream whose base register was just resolved
    to an absolute constant by a `lui`/`addiu`-or-`ori` sequence -- `find_calls`'s own join/delay-
    slot-safe constant tracking (see its docstring for why both are needed for soundness), applied
    to a memory operand's base register instead of a jump/call target. `addr` is that resolved base
    plus the instruction's own immediate offset: the effective address of a non-gp, non-stack
    absolute memory access. With `address_math`, every `addiu`/`ori` that completes a constant is
    reported too, as (vaddr, value): the address of a table the code is about to index. Evidence-
    gathering only (`ExeFacts.game_globals`, `pointer_table`, `analyze_gaps`), not part of the call
    graph proper."""
    hits = []
    known = {}
    words = list(exeinfo.decode_words(code, base_vaddr))
    joins = _direct_transfer_targets(words)
    pending_clear = False
    for vaddr, instr in words:
        if not instr.isValid():
            continue
        if vaddr in joins:
            known.clear()

        op = instr.getOpcodeName()
        rs, rt = _reg(instr, "rs"), _reg(instr, "rt")
        if op in MEMORY_OPS and rs is not None and rs in known and rs != GP_REG:
            hits.append((vaddr, (known[rs] + instr.getProcessedImmediate()) & 0xFFFFFFFF))

        if op == "lui" and rt is not None:
            known[rt] = instr.getImmediate() << 16
        elif op in ("addiu", "ori") and rt is not None and rs is not None and rs in known:
            delta = instr.getProcessedImmediate() if op == "addiu" else instr.getImmediate()
            known[rt] = ((known[rs] + delta) if op == "addiu" else (known[rs] | delta)) & 0xFFFFFFFF
            if address_math:
                hits.append((vaddr, known[rt]))
        elif rt is not None and op not in ("lui",):
            known.pop(rt, None)
        rd = _reg(instr, "rd")
        if rd is not None:
            known.pop(rd, None)

        if pending_clear:
            known.clear()
            pending_clear = False
        if instr.hasDelaySlot():
            pending_clear = True
    return hits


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


# --- gap analysis: sliding search, per-function split, classification (psyq-cov r1/r2) --------


@dataclasses.dataclass(frozen=True)
class ExeFacts:
    """Facts about one EXE's own memory map that count as *game-code* evidence inside its library
    envelope (psyq-cov-r1-review.md finding 6). They are ROCK_NEO facts (CLAUDE.md "Key facts"): LOGO
    is a separate program with its own memory map, where the same addresses may be ordinary data or
    heap, so it gets none."""
    game_globals: dict  # name -> (addr, size): code that loads or stores inside one is game code
    overlay_floor: int | None  # a statically encoded call target at or above this is overlay dispatch


EXE_FACTS = {
    # Player_work/Game_work are the two globals CLAUDE.md gives a size for; a size-less guess for the
    # others would risk matching unrelated data. 0x800D8800 is the lowest of the three fixed overlay
    # load addresses (SHL 0x800D8800, stage 0x80100000, SUPPORT 0x801D8000). None of ROCK_NEO's own
    # code lives that high, so a call there can only be the game jumping into a loaded overlay.
    "main": ExeFacts(game_globals={"Player_work": (0x800B51B0, 0x5F4), "Game_work": (0x800C1B10, 0x210)},
                     overlay_floor=0x800D8800),
    "logo": ExeFacts(game_globals={}, overlay_floor=None),
}


# Relocation-tolerant word comparison (psyq-cov-r1-review.md finding 7). Between two links of the
# same object only these fields can legitimately differ: a `j`/`jal` target, a `lui` upper half and
# a load/store offset (%hi/%lo/gp relocations) -- RELOC -- and an `addiu`/`ori` immediate, which can
# carry a %lo relocation but is just as often a stack-frame size or a loop constant -- IMM, counted
# separately because it is weaker evidence. Register fields must always be identical, and `andi`
# never carries a relocation.
OP_J, OP_JAL, OP_ADDIU, OP_ORI, OP_LUI = 0x02, 0x03, 0x09, 0x0D, 0x0F
MEMORY_OPCODES = frozenset({0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26,  # lb lh lwl lw lbu lhu lwr
                            0x28, 0x29, 0x2A, 0x2B, 0x2E,              # sb sh swl sw swr
                            0x32, 0x3A})                               # lwc2 swc2
IMM_OPCODES = frozenset({OP_ADDIU, OP_ORI})
UPPER_HALF_OPCODES = MEMORY_OPCODES | IMM_OPCODES | {OP_LUI}

EQ, RELOC, IMM, DIFF = "eq", "reloc", "imm", "diff"


def word_shape(word: int) -> int:
    """`word` with every field a relocation may change zeroed: all of a `j`/`jal` target, the 16-bit
    immediate of a `lui`, load/store, `addiu` or `ori`. Opcode and register fields are kept."""
    op = word >> 26
    if op in (OP_J, OP_JAL):
        return op << 26
    if op in UPPER_HALF_OPCODES:
        return word & 0xFFFF0000
    return word


def pattern_word_shape(word: int, mask: int):
    """`word_shape` of a signature word (`mask` has 0xFF per concrete byte, `??` bytes are 0 in both),
    or None when a wildcard hides part of what the shape keeps."""
    if mask == 0xFFFFFFFF:
        return word_shape(word)
    if mask & 0xFF000000 != 0xFF000000:
        return None
    op = word >> 26
    if op in (OP_J, OP_JAL):
        return op << 26
    if op in UPPER_HALF_OPCODES and mask & 0xFFFF0000 == 0xFFFF0000:
        return word & 0xFFFF0000
    return None


def compare_word(have: int, want: int, mask: int = 0xFFFFFFFF) -> str:
    """EQ (equal on every concrete byte of `want`), RELOC or IMM (differs only in a relocatable
    field, see above), else DIFF."""
    if have & mask == want & mask:
        return EQ
    shape = pattern_word_shape(want, mask)
    if shape is None or word_shape(have) != shape:
        return DIFF
    return IMM if have >> 26 in IMM_OPCODES else RELOC


@dataclasses.dataclass
class CodeComparison:
    words: int
    eq: int = 0
    reloc: int = 0
    imm: int = 0
    diff: int = 0

    @property
    def similarity(self) -> float:
        """Share of words that are equal up to relocation (EQ, RELOC or IMM)."""
        return (self.words - self.diff) / self.words if self.words else 0.0


def code_words(code: bytes) -> list:
    n = len(code) // 4
    return list(struct.unpack(f"<{n}I", code[: n * 4]))


def entry_mask_words(entry: psyq_sigs.SigEntry) -> list:
    """Per pattern word, 0xFF for each concrete byte and 0x00 for each `??`."""
    mask = bytearray(entry.length)
    for off, run in entry.runs:
        mask[off : off + len(run)] = b"\xff" * len(run)
    return code_words(bytes(mask))


def compare_code(have: bytes, want: bytes, want_mask: list = None):
    """Word-by-word `compare_word` of `have` against `want` (`want_mask`: per-word byte masks, e.g.
    `entry_mask_words`; default all concrete). None unless both are the same whole number of words."""
    if len(have) != len(want) or len(have) % 4:
        return None
    hw, ww = code_words(have), code_words(want)
    mw = want_mask if want_mask is not None else [0xFFFFFFFF] * len(ww)
    c = CodeComparison(words=len(hw))
    for h, w, m in zip(hw, ww, mw):
        kind = compare_word(h, w, m)
        setattr(c, kind, getattr(c, kind) + 1)
    return c


def relocation_compatible(a: bytes, b: bytes) -> bool:
    """True if `a` and `b` could be the same object linked at two places: same length, and every
    differing word differs only in a relocatable field with identical registers (`compare_word`).
    Use `compare_code` to see how many differences are strong (RELOC) versus weak (IMM)."""
    c = compare_code(a, b)
    return c is not None and c.diff == 0


# The sliding search (psyq-cov-r1-review.md finding 1). `psyq_sigs.scan` already slides every
# pattern over every offset, but only accepts whole objects whose concrete bytes all match. These
# find what it can't: a whole object whose build differs from the snapshot's by a few words (class
# (b)), and one function whose bytes are identical even though a sibling function in its object
# differs (so the whole object never matched).
SLIDE_SEED_WORDS = 4  # consecutive words of identical shape that propose an alignment
B_MIN_SIMILARITY = 0.80  # an object aligned at least this well is "a different build" of it, class (b)
NAME_MIN_SIMILARITY = 0.90  # a function this similar to a snapshot function takes its name


@dataclasses.dataclass
class SlideClaim:
    """One snapshot function placed onto gap bytes by the sliding search."""
    addr: int
    size: int
    label_offset: int
    entries: list  # SigEntry: every version/module whose pattern is byte-identical to the one aligned
    function: CodeComparison  # this function's own words
    object_start: int  # vaddr where the whole object would start
    object_similarity: float | None  # None if the whole object doesn't fit in .text
    clipped: bool = False  # trimmed to the gap it lies in (never named)
    chosen: psyq_sigs.SigEntry = None  # set by `select_claims`
    context: int = 0  # claims from the same alignment of the same object, this one included
    alt_names: tuple = ()  # other names an equally good claim gave this address (`select_claims`)

    def names(self) -> list:
        """Every name the aligned entries give this function, sorted."""
        out = set()
        for e in self.entries:
            for label in e.labels:
                if label.offset == self.label_offset:
                    out.add(label.name)
        return sorted(out)

    @property
    def entry(self) -> psyq_sigs.SigEntry:
        return self.chosen or self.entries[0]

    @property
    def name(self) -> str:
        return next(l.name for l in self.entry.labels if l.offset == self.label_offset)

    @property
    def named(self) -> bool:
        """A function takes its name when its own words are at least NAME_MIN_SIMILARITY equal up to
        relocation and it is long enough to be evidence alone (MIN_CONFIDENT_LEN), or its whole
        object -- itself long enough -- aligns that well too. A clipped claim never does (its size
        no longer matches the snapshot's), nor one that an equally good rival claim gives a
        different name (`alt_names`): picking one of those would be a guess. Nor one with any
        differing `addiu`/`ori` immediate: `similarity` counts those as equal, but a different
        constant can be a different sibling function (psyq-cov-r2-review.md note 1)."""
        if (self.clipped or self.alt_names or self.function.imm
                or self.function.similarity < NAME_MIN_SIMILARITY):
            return False
        if self.size >= MIN_CONFIDENT_LEN:
            return True
        obj_len = self.entry.length
        return (self.object_similarity is not None and obj_len >= MIN_CONFIDENT_LEN
                and self.object_similarity >= NAME_MIN_SIMILARITY)


@dataclasses.dataclass
class SlideResult:
    claims: list  # SlideClaim, every candidate, overlapping (see `select_claims`)
    best_by_library: dict  # tracked library -> (object similarity, object start, SigEntry)
    alignments: int  # seed-proposed (object, position) pairs examined


def _compare_at(hay: list, hay_shape: list, start: int, pw: list, pm: list, ps: list, lo: int, hi: int,
                budget):
    """`compare_word` over pattern words [lo, hi) placed at haystack word `start` -- inlined for
    speed. None once more than `budget` words differ (no limit if `budget` is None)."""
    c = CodeComparison(words=hi - lo)
    for k in range(lo, hi):
        h = hay[start + k]
        m = pm[k]
        if h & m == pw[k] & m:
            c.eq += 1
            continue
        shape = ps[k]
        if shape is None or hay_shape[start + k] != shape:
            c.diff += 1
            if budget is not None and c.diff > budget:
                return None
        elif h >> 26 in IMM_OPCODES:
            c.imm += 1
        else:
            c.reloc += 1
    return c


def slide_search(text: bytes, t_addr: int, regions: list, entries: list,
                 track: frozenset = frozenset({"LIBGS.LIB"})) -> SlideResult:
    """Place every snapshot entry (every version, every library) at every word offset where it
    overlaps one of `regions` ([(start, end)] vaddrs) -- including offsets where it runs past a
    region's edge into a neighbouring matched object -- and compare it word by word, tolerating
    relocations (`compare_word`), without its mask's all-or-nothing verdict. Alignments are proposed
    by SLIDE_SEED_WORDS consecutive words of identical `word_shape` (a seed must start inside a
    region), so any alignment sharing at least one such run with the gap bytes is examined.

    Returns one SlideClaim per (alignment, real label) where either the whole object is at least
    B_MIN_SIMILARITY equal up to relocation (every label in it becomes a claim, however similar each
    one is), or that one label is at least MIN_CONFIDENT_LEN long and identical up to relocation. For
    every library in `track`, it also reports the best whole-object similarity of any alignment at
    all, so a "not found" can say how close the nearest candidate came."""
    n = len(text) // 4
    hay = code_words(text)
    hay_shape = [word_shape(w) for w in hay]
    in_region = bytearray(n)
    for lo, hi in regions:
        for i in range((lo - t_addr) // 4, (hi - t_addr) // 4):
            in_region[i] = 1

    seeds = collections.defaultdict(list)
    for i in range(n - SLIDE_SEED_WORDS + 1):
        if in_region[i]:
            seeds[tuple(hay_shape[i : i + SLIDE_SEED_WORDS])].append(i)

    groups = {}
    for e in entries:
        key = (e.pattern, tuple((off, len(run)) for off, run in e.runs))
        groups.setdefault(key, []).append(e)

    claims, best, examined = [], {}, 0
    for group in groups.values():
        e = group[0]
        pw = code_words(e.pattern)
        pm = entry_mask_words(e)
        ps = [pattern_word_shape(w, m) for w, m in zip(pw, pm)]
        m = len(pw)
        starts = set()
        for j in range(m - SLIDE_SEED_WORDS + 1):
            window = ps[j : j + SLIDE_SEED_WORDS]
            if None in window:
                continue
            for i in seeds.get(tuple(window), ()):
                starts.add(i - j)
        tracked = [lib for lib in {x.library for x in group} if lib in track]
        for s in sorted(starts):
            examined += 1
            obj = None
            if s >= 0 and s + m <= n:
                budget = None if tracked else int(m * (1 - B_MIN_SIMILARITY))
                obj = _compare_at(hay, hay_shape, s, pw, pm, ps, 0, m, budget)
                if obj is not None:
                    for lib in tracked:
                        if lib not in best or obj.similarity > best[lib][0]:
                            best[lib] = (obj.similarity, t_addr + 4 * s, e)
            whole = (obj is not None and obj.similarity >= B_MIN_SIMILARITY
                     and e.length >= MIN_CONFIDENT_LEN)
            for label in e.labels:
                lo_w, hi_w = label.offset // 4, (label.offset + label.size) // 4
                if s + lo_w < 0 or s + hi_w > n or not any(in_region[s + lo_w : s + hi_w]):
                    continue
                if whole:
                    fn = _compare_at(hay, hay_shape, s, pw, pm, ps, lo_w, hi_w, None)
                elif label.size >= MIN_CONFIDENT_LEN:
                    fn = _compare_at(hay, hay_shape, s, pw, pm, ps, lo_w, hi_w, 0)
                    if fn is None:
                        continue
                else:
                    continue
                claims.append(SlideClaim(
                    addr=t_addr + 4 * (s + lo_w), size=label.size, label_offset=label.offset,
                    entries=group, function=fn, object_start=t_addr + 4 * s,
                    object_similarity=obj.similarity if obj is not None else None))
    return SlideResult(claims=claims, best_by_library=best, alignments=examined)


def _preferred_entry(entries: list, library_stats: dict) -> psyq_sigs.SigEntry:
    """Among byte-identical entries, one from a version its library already resolved to in this EXE
    (strict matches), else the numerically lowest version -- deterministic, as `resolve_versions`."""
    def key(e):
        st = library_stats.get(e.library)
        return (not (st and e.version in st.resolved), _version_sort_key(e.version), e.library, e.module)
    return min(entries, key=key)


def select_claims(claims: list, regions: list, library_stats: dict) -> list:
    """Non-overlapping claims, each inside one region. Ranked: named first; then fewest differing
    words (as a share); then fewest differing `addiu`/`ori` immediates (a constant such as a mode
    number is one, and it is what tells apart sibling functions that differ only in it); then an
    entry from the SDK version its library resolved to in this EXE; then most claims from the same
    alignment of the same object (`context`: two byte-identical functions in one object, such as a
    left/right pair, each match both places, and only the alignment their neighbours agree with is
    right); then longest; then lowest address. A claim that runs over its region's edge is clipped
    to it, and then can never be named. Byte-identical entries are resolved with `_preferred_entry`.
    An accepted claim records, in `alt_names`, every other name an equally ranked rival claim gave
    the same bytes; it then stays unnamed (`SlideClaim.named`)."""
    def region_of(addr):
        return next(((lo, hi) for lo, hi in regions if lo <= addr < hi), None)

    context = collections.Counter((id(c.entries), c.object_start) for c in claims)
    prepared = []
    for c in claims:
        c = dataclasses.replace(c, chosen=_preferred_entry(c.entries, library_stats),
                                context=context[(id(c.entries), c.object_start)])
        region = region_of(c.addr) or region_of(c.addr + c.size - 4)
        if region is None:
            continue
        lo, hi = region
        if not (lo <= c.addr and c.addr + c.size <= hi):
            new_lo, new_hi = max(lo, c.addr), min(hi, c.addr + c.size)
            c = dataclasses.replace(c, addr=new_lo, size=new_hi - new_lo, clipped=True)
        if c.function.similarity < B_MIN_SIMILARITY and not c.named:
            if c.object_similarity is None or c.object_similarity < B_MIN_SIMILARITY:
                continue
        prepared.append(c)

    def rank(c):
        f = c.function
        st = library_stats.get(c.entry.library)
        off_version = not (st and c.entry.version in st.resolved)
        return (not c.named, f.diff / f.words, f.imm / f.words, off_version, -c.context, -c.size, c.addr)

    prepared.sort(key=lambda c: rank(c) + (_version_sort_key(c.entry.version),))
    taken, accepted = [], []
    for c in prepared:
        if any(c.addr < e and s < c.addr + c.size for s, e in taken):
            continue
        rivals = {n for r in prepared if r.named and r.addr == c.addr and r.size == c.size
                  and rank(r)[:5] == rank(c)[:5] for n in r.names()}
        c.alt_names = tuple(sorted(rivals - {c.name}))
        taken.append((c.addr, c.addr + c.size))
        accepted.append(c)
    accepted.sort(key=lambda c: c.addr)
    return accepted


def _is_unconditional_end(instr) -> bool:
    op = instr.getOpcodeName()
    if op in ("jr", "j"):
        return True
    return op == "beq" and _reg(instr, "rs") == 0 and _reg(instr, "rt") == 0


def falls_through(code: bytes, base_vaddr: int) -> bool:
    """True if control can run off the end of `code`: its last non-zero words are not an
    unconditional `jr`/`j`/`b` followed by its delay slot. Trailing zero words (alignment padding)
    are skipped. A short signature match right after code that falls through into it sits in the
    middle of a function -- a coincidental collision, not a real object start."""
    words = list(exeinfo.decode_words(code, base_vaddr))
    raw = code_words(code)
    k = len(raw)
    while k > 0 and raw[k - 1] == 0:
        k -= 1
    if k < 2:
        return False
    if k < len(raw):
        return False  # ends in padding after something; that something ended the function
    instr = words[k - 2][1]
    return not (instr.isValid() and _is_unconditional_end(instr))


def split_functions(code: bytes, base_vaddr: int, entry_points: set) -> list:
    """[(start, end), ...] covering `code`: a new function starts at the region start, at every
    known entry point (a call target) inside it, and after every `jr $ra` + delay slot that no
    forward branch or `j` of the same function jumps past. A run of zero words at the region start
    or right after such a return is alignment padding and becomes a piece of its own."""
    hi = base_vaddr + len(code)
    raw = code_words(code)
    cuts = {base_vaddr, hi} | {a for a in entry_points if base_vaddr < a < hi}

    def cut_after_padding(at):
        k = (at - base_vaddr) // 4
        while k < len(raw) and raw[k] == 0:
            k += 1
        if base_vaddr + 4 * k not in (at, hi):
            cuts.add(base_vaddr + 4 * k)

    cut_after_padding(base_vaddr)
    reach = base_vaddr
    for vaddr, instr in exeinfo.decode_words(code, base_vaddr):
        if vaddr in cuts:
            reach = vaddr
        if not instr.isValid():
            continue
        target = None
        if instr.isBranch():
            target = instr.getBranchVramGeneric()
        elif instr.getOpcodeName() == "j":
            target = instr.getInstrIndexAsVram()
        if target is not None and vaddr < target < hi:
            reach = max(reach, target)
        if instr.getOpcodeName() == "jr" and _reg(instr, "rs") == RA_REG and reach <= vaddr:
            end = vaddr + 8
            if end < hi:
                cuts.add(end)
                cut_after_padding(end)
    ordered = sorted(cuts)
    return list(zip(ordered, ordered[1:]))


@dataclasses.dataclass
class GapFunction:
    start: int
    end: int
    cls: str = ""  # "a" library code missing from the snapshot, "b" a different build of a snapshot
                   # object (sliding match), "c" game code, "d" padding, "?" no evidence either way
    reason: str = ""
    claim: SlideClaim = None
    calls_named: int = 0  # own calls into a named library function
    calls_game: list = dataclasses.field(default_factory=list)  # [(caller, target)] into game .text
    calls_overlay: list = dataclasses.field(default_factory=list)  # [(caller, target)] into overlays
    global_touches: list = dataclasses.field(default_factory=list)  # [(vaddr, addr, global name)]
    game_callers: list = dataclasses.field(default_factory=list)  # [(unit, caller)] from game units
    lib_callers: list = dataclasses.field(default_factory=list)  # [caller] in matched library objects
    gap_callers: list = dataclasses.field(default_factory=list)  # [(caller, calling GapFunction.start)]
                                                                  # -- a direct call or a table reference
    table_refs: list = dataclasses.field(default_factory=list)  # [(referencing vaddr, table addr)]: it
                                                                # is an entry of a pointer table that
                                                                # code in a gap indexes (`pointer_table`)
    cross: tuple = None  # (other EXE's function start, end, CodeComparison), see `pair_across_exes`
    positional: "PositionalName" = None  # named by position, not by bytes (`positional_names`)

    @property
    def size(self) -> int:
        return self.end - self.start

    @property
    def name(self):
        if self.claim is not None and self.claim.named:
            return self.claim.name
        return self.positional.name if self.positional is not None else None


def _decisive_reason(f: GapFunction) -> str:
    parts = [f"calls overlay space (`{t:#010x}` from `{c:#010x}`)" for c, t in f.calls_overlay[:2]]
    parts += [f"touches `{name}` (`{a:#010x}` at `{v:#010x}`)" for v, a, name in f.global_touches[:2]]
    return "decisive: " + "; ".join(parts)


def classify_functions(functions: list, lib_ranges: list) -> None:
    """Fill in every function's `cls`/`reason`, one function at a time (psyq-cov-r1-review.md
    finding 2). `lib_ranges`: [(start, end)] of the matched library objects around the gaps.

    1. All zero words: (d) padding. A sliding claim: (b).
    2. Game code needs evidence of its own: a call into overlay space or a touch of a known game
       global (decisive), or a call into game `.text` below the library envelope (library code
       never calls the game by address).
    3. Call graph, to a fixpoint: called from matched library code or from an (a)/(b) function:
       (a). Called only by (c) functions, never from anywhere else, and next to (c) code: (c).
    4. Link order, for what is left: between library code on both sides (matched objects, (a), (b);
       padding is skipped): (a). Otherwise "?": nothing says which it is."""
    by_start = {f.start: f for f in functions}
    for f in functions:
        if f.cls:
            continue
        if f.claim is not None:
            f.cls = "b"
            c = f.claim
            what = "object" if c.function.similarity < B_MIN_SIMILARITY else "function"
            sim = c.function.similarity if what == "function" else c.object_similarity
            f.reason = (f"sliding match: {100 * sim:.0f}% of the {what}'s words equal up to relocation"
                        + ("" if c.named else
                           ", name ambiguous: " + ", ".join(f"`{n}`" for n in (c.name,) + c.alt_names)
                           if c.alt_names else ", below the naming threshold")
                        + (", clipped at the gap edge" if c.clipped else ""))
        elif f.calls_overlay or f.global_touches:
            f.cls, f.reason = "c", _decisive_reason(f)
        elif f.calls_game:
            f.cls, f.reason = "c", f"calls game `.text` ({len(f.calls_game)} call(s))"

    items = sorted([(s, e, None) for s, e in lib_ranges] + [(f.start, f.end, f) for f in functions],
                   key=lambda t: t[0])
    pos = {id(f): i for i, (_s, _e, f) in enumerate(items) if f is not None}

    def side(f, step):
        """Class of the nearest non-padding neighbour that touches `f` ("lib" for a matched
        object), or None if there is none."""
        i, edge = pos[id(f)], (f.start if step < 0 else f.end)
        while 0 <= i + step < len(items):
            i += step
            s, e, g = items[i]
            if (e if step < 0 else s) != edge:
                return None
            if g is None:
                return "lib"
            if g.cls != "d":
                return g.cls or None
            edge = s if step < 0 else e
        return None

    changed = True
    while changed:
        changed = False
        for f in functions:
            if f.cls:
                continue
            gap_classes = [by_start[s].cls for _c, s in f.gap_callers if s != f.start]
            if f.lib_callers or any(c in ("a", "b") for c in gap_classes):
                f.cls, f.reason = "a", "called from library code"
                changed = True
            elif (gap_classes and all(c == "c" for c in gap_classes) and not f.game_callers
                  and "c" in (side(f, -1), side(f, 1))):
                f.cls, f.reason = "c", ("only reached from the game code next to it"
                                        + (" (through the pointer table at " + ", ".join(
                                            sorted({f"`{a:#010x}`" for _v, a in f.table_refs})) + ")"
                                           if f.table_refs else ""))
                changed = True

    # Link order: a maximal run of still-unclassified functions (padding inside it is skipped over)
    # is library code if what bounds the run on both sides is.
    runs, current = [], []
    for f in functions:
        contiguous = current and current[-1].end == f.start
        if not f.cls or (f.cls == "d" and contiguous):
            if current and not contiguous:
                runs.append(current)
                current = []
            current.append(f)
        else:
            if current:
                runs.append(current)
            current = []
    if current:
        runs.append(current)
    for run in runs:
        todo = [f for f in run if not f.cls]
        if not todo:
            continue
        sides = (side(run[0], -1), side(run[-1], 1))
        if all(x in ("lib", "a", "b") for x in sides):
            cls, reason = "a", ("no library caller and no game-code evidence of its own; the run of "
                                "unexplained code it is in sits between library code")
        else:
            cls, reason = "?", ("no evidence either way: no library caller, no game-code evidence of its own, "
                                "and the code next to it is " + " / ".join(
                                    {"c": "game code", None: "unexplained"}.get(x, "library") for x in sides))
        for f in todo:
            f.cls, f.reason = cls, reason


@dataclasses.dataclass
class GapAnalysis:
    result: ExeMatchResult  # the strict result with `dropped` winners removed and their bytes
                            # merged into `gaps`
    functions: list  # GapFunction, sorted by address: every byte of every gap
    claims: list  # accepted SlideClaim, named or not
    slide: SlideResult
    dropped: list  # [(Winner, reason)]: short strict matches that are really mid-function/game code
    named: list  # NamedFunction: strict (minus dropped), sliding-search and positional names, sorted
    positional: list = dataclasses.field(default_factory=list)  # PositionalName (`positional_names`)
    positional_rejected: list = dataclasses.field(default_factory=list)  # [(name, vaddr, reason)]

    @property
    def game_code_bytes(self) -> int:
        return sum(f.size for f in self.functions if f.cls == "c")

    @property
    def library_code_bytes(self) -> int:
        """The coverage denominator: the envelope minus every (c) function."""
        return self.result.library_end - self.result.library_start - self.game_code_bytes

    @property
    def slide_named_bytes(self) -> int:
        return sum(c.size for c in self.claims if c.named)

    @property
    def object_matched_bytes(self) -> int:
        """Strict whole-object bytes plus every function the sliding search named."""
        return self.result.object_matched_bytes + self.slide_named_bytes

    @property
    def positional_bytes(self) -> int:
        return sum(p.end - p.start for p in self.positional)

    @property
    def byte_named_bytes(self) -> int:
        """Bytes named by a signature match: strict objects plus the sliding search."""
        return named_matched_bytes(self.result) + self.slide_named_bytes

    @property
    def named_bytes(self) -> int:
        """Every byte an emitted symbol covers: `byte_named_bytes` plus positional names."""
        return self.byte_named_bytes + self.positional_bytes

    def game_code_ranges(self) -> list:
        """Contiguous (c) ranges, [(start, end)]; padding between two (c) functions is bridged."""
        out, bridging, prev_end = [], False, None
        for f in self.functions:
            contiguous = prev_end == f.start
            if f.cls == "c":
                if out and contiguous and bridging:
                    out[-1] = (out[-1][0], f.end)
                else:
                    out.append((f.start, f.end))
                bridging = True
            elif not (f.cls == "d" and contiguous and bridging):
                bridging = False
            prev_end = f.end
        return out

    def function_at(self, addr: int):
        return next((f for f in self.functions if f.start <= addr < f.end), None)


def pointer_table(exe: ExeText, addr: int, targets: set):
    """The run of pointers to `targets` at `addr` (or one word after it: code often forms the base
    as "table minus one entry" and indexes from 1), with a stride of 4 or 8 bytes -- whichever run is
    longest. Returns (table start, stride, [pointers]) for a run of at least two, else None. A gap
    function that forms such an address is dispatching through the table, which is how the game
    calls a family of handlers no `jal` ever names."""
    best = None
    for first in (addr, addr + 4):
        for stride in (4, 8):
            found, a = [], first
            while exe.t_addr <= a and a + 4 <= exe.t_addr + len(exe.text):
                w = struct.unpack_from("<I", exe.text, a - exe.t_addr)[0]
                if w not in targets:
                    break
                found.append(w)
                a += stride
            if len(found) >= 2 and (best is None or len(found) > len(best[2])):
                best = (first, stride, found)
    return best


def _merge_ranges(ranges: list) -> list:
    out = []
    for s, e in sorted(ranges):
        if out and s <= out[-1][1]:
            out[-1] = (out[-1][0], max(out[-1][1], e))
        else:
            out.append((s, e))
    return out


def _build_functions(exe: ExeText, regions: list, claims: list, entry_points: set) -> list:
    """Split every region into functions (`split_functions`), cut again at every claim's edges, and
    merge the pieces a claim covers back into one function carrying that claim."""
    functions = []
    for lo, hi in regions:
        code = exe.text[lo - exe.t_addr : hi - exe.t_addr]
        mine = [c for c in claims if lo <= c.addr < hi]
        bounds = {p for piece in split_functions(code, lo, entry_points) for p in piece}
        bounds |= {c.addr for c in mine} | {c.addr + c.size for c in mine}
        ordered = sorted(bounds)
        for s, e in zip(ordered, ordered[1:]):
            claim = next((c for c in mine if c.addr <= s < c.addr + c.size), None)
            if claim is not None and functions and functions[-1].claim is claim:
                functions[-1].end = e
                continue
            functions.append(GapFunction(start=s, end=e, claim=claim))
    return functions


@dataclasses.dataclass
class PositionalName:
    """A gap function named by where it sits, not by its bytes (psyq-cov-r3-task.md item 2)."""
    name: str
    start: int
    end: int
    entry: psyq_sigs.SigEntry  # the anchored alignment's entry
    label_offset: int
    object_start: int
    anchors: tuple  # (name, addr) of the exact, named claims that pin the alignment
    end_evidence: str
    similarity: CodeComparison  # its words against the label's, over the label's size (may be low)
    anchor_calls: tuple = ()  # names of anchors that call it (supporting, not required)

    @property
    def note(self) -> str:
        return (f"{self.entry.library}/{self.entry.module} {psyq_sigs.version_label(self.entry.version)} "
                f"+{self.label_offset:#x}, alignment pinned by exact "
                + ", ".join(n for n, _a in self.anchors)
                + f"; {100 * self.similarity.similarity:.0f}% of the label's words equal up to relocation")


def positional_names(exe: ExeText, functions: list, claims: list, candidates: list) -> tuple:
    """Name gap functions by position (psyq-cov-r3-task.md item 2). An object alignment is anchored
    when an accepted claim of it is named and exact (no differing word, no differing immediate). A
    still-unnamed (a)/(b) gap function takes another label of that alignment only if all of these
    hold: no other exact match puts the same object somewhere else; the function starts exactly at
    the label; it ends at the label's end, or exactly where the alignment's next label (or the
    object's end) starts, so both ends are pinned even if the body's length changed; no byte-identical
    entry, no sliding-search candidate (`candidates`) and no other anchored alignment gives it a
    different name; and the call graph doesn't contradict it (it is reached from somewhere other
    than game code, or, reached only from game code, its name is a public one without a leading
    underscore). Its similarity to the label is reported, never required: this is not a byte match.

    Returns (accepted [PositionalName], rejected [(label name, label vaddr, reason)])."""
    t = exe.t_addr
    by_start = {f.start: f for f in functions}
    starts = [f.start for f in functions]

    def owner(addr):
        i = bisect.bisect_right(starts, addr) - 1
        return functions[i] if i >= 0 and functions[i].start <= addr < functions[i].end else None

    groups = collections.defaultdict(list)
    for c in claims:
        if c.named and c.function.diff == 0 and c.function.imm == 0:
            groups[(id(c.entries), c.object_start)].append(c)
    placements = collections.defaultdict(set)
    for anchors in groups.values():
        placements[(anchors[0].entry.library, anchors[0].entry.module)].add(anchors[0].object_start)

    proposed, rejected = [], []
    for anchors in sorted(groups.values(), key=lambda cs: cs[0].object_start):
        entry, ostart = anchors[0].entry, anchors[0].object_start
        taken = {c.label_offset for c in anchors}
        labels = sorted(entry.labels, key=lambda l: l.offset)
        conflict = len(placements[(entry.library, entry.module)]) > 1
        pw, pm = code_words(entry.pattern), entry_mask_words(entry)
        for i, label in enumerate(labels):
            if label.offset in taken:
                continue
            start, label_end = ostart + label.offset, ostart + label.offset + label.size
            f = by_start.get(start)

            def reject(reason):
                rejected.append((label.name, start, reason))

            if conflict:
                reject("exact matches place this object at more than one address")
                continue
            if f is None:
                host = owner(start)
                reject(f"no gap function starts there: it falls {start - host.start:#x} bytes into the "
                       f"one at `{host.start:#010x}`" if host is not None else
                       "no gap function starts there: it falls inside a strict match")
                continue
            if f.name is not None:
                if f.name != label.name:
                    reject(f"already named `{f.name}` by its bytes")
                continue
            if f.cls not in ("a", "b"):
                reject(f"the function there is class ({f.cls})")
                continue
            next_start = ostart + (labels[i + 1].offset if i + 1 < len(labels) else entry.length)
            next_what = f"`{labels[i + 1].name}`" if i + 1 < len(labels) else "the object's end"
            if f.end == label_end:
                end_evidence = "ends at the label's end"
            elif f.end == next_start:
                end_evidence = f"ends where the next label ({next_what}) starts"
            else:
                reject(f"it ends at `{f.end:#010x}`, but the label ends at `{label_end:#010x}` and the "
                       f"next label ({next_what}) starts at `{next_start:#010x}`")
                continue
            names = {l.name for e in anchors[0].entries for l in e.labels if l.offset == label.offset}
            rivals = {n for c in candidates if c.addr == start for n in c.names()}
            if f.claim is not None:
                rivals |= set(f.claim.names()) | set(f.claim.alt_names)
            others = sorted((names | rivals) - {label.name})
            if others:
                reject("also named " + ", ".join(f"`{n}`" for n in others) + " by another entry or alignment")
                continue
            lib_side = f.lib_callers or any(by_start[s].cls in ("a", "b") for _c, s in f.gap_callers)
            if not lib_side and (f.game_callers or f.gap_callers) and label.name.startswith("_"):
                reject("an internal (leading-underscore) name, but only game code reaches it")
                continue
            lo_w, hi_w = label.offset // 4, (label.offset + label.size) // 4
            have = exe.text[start - t : label_end - t]
            sim = compare_code(have, entry.pattern[label.offset : label.offset + label.size], pm[lo_w:hi_w])
            anchor_at = {c.addr: c.name for c in anchors}
            calls = tuple(sorted({anchor_at[s] for _c, s in f.gap_callers if s in anchor_at}))
            proposed.append(PositionalName(
                name=label.name, start=f.start, end=f.end, entry=entry, label_offset=label.offset,
                object_start=ostart, anchors=tuple((c.name, c.addr) for c in sorted(anchors, key=lambda c: c.addr)),
                end_evidence=end_evidence, similarity=sim, anchor_calls=calls))

    by_addr = collections.defaultdict(set)
    for p in proposed:
        by_addr[p.start].add(p.name)
    accepted = []
    for p in proposed:
        if len(by_addr[p.start]) > 1:
            others = sorted(by_addr[p.start] - {p.name})
            rejected.append((p.name, p.start, "another anchored alignment names it "
                             + ", ".join(f"`{n}`" for n in others)))
        else:
            accepted.append(p)
    rejected.sort(key=lambda r: (r[1], r[0]))
    return accepted, rejected


def analyze_gaps(result: ExeMatchResult, key: str, calls_by_unit: dict, units: set, entries: list,
                 slide: SlideResult = None) -> GapAnalysis:
    """Everything about the bytes the strict matches leave unexplained (psyq-cov-r1-review.md
    findings 1, 2, 6): run the sliding search over the gaps, split them into functions, gather each
    function's own evidence and classify it (`classify_functions`).

    A short (< MIN_CONFIDENT_LEN) strict match that touches a gap is re-examined, because inside the
    envelope it is trusted only for its neighbours' sake (module docstring, point 3): it is dropped
    as a coincidental collision if the gap code before it falls through into it (it would sit in the
    middle of a function), or if the nearest code on both sides of it is game code. Its bytes then
    join the gap and everything is recomputed."""
    exe, t = result.exe, result.exe.t_addr
    facts = EXE_FACTS[key]
    if slide is None:
        slide = slide_search(exe.text, t, result.gaps, entries)
    envelope = exe.text[result.library_start - t : result.library_end - t]
    envelope_calls = find_calls(envelope, result.library_start)
    unit_calls = [(u, c) for u, cs in sorted(calls_by_unit.items()) if u in units for c in cs]

    dropped = {}  # Winner.slot.start -> reason
    while True:
        kept_winners = [w for w in result.winners if w.slot.start not in dropped]
        spans = [(t + w.slot.start, t + w.slot.start + w.slot.length) for w in result.winners
                 if w.slot.start in dropped]
        regions = _merge_ranges(list(result.gaps) + spans)
        claims = select_claims(slide.claims, regions, result.library_stats)
        named_claims = [c for c in claims if c.named]
        kept = dataclasses.replace(
            result, winners=kept_winners, gaps=regions,
            object_matched_bytes=sum(w.slot.length for w in kept_winners),
            library_stats=resolve_library_versions(kept_winners))

        def region_of(addr):
            return next((r for r in regions if r[0] <= addr < r[1]), None)

        entry_points = {c.target for _u, c in unit_calls}
        entry_points |= {c.target for c in envelope_calls
                         if c.kind in ("jal", "jalr_indirect") or region_of(c.caller) != region_of(c.target)}
        functions = _build_functions(exe, regions, claims, entry_points)
        by_start = {f.start: f for f in functions}
        starts = [f.start for f in functions]
        named_addrs = {f.addr for f in named_functions(kept)} | {c.addr for c in named_claims}
        lib_ranges = [(t + w.slot.start, t + w.slot.start + w.slot.length) for w in kept_winners]

        def owner(addr):
            i = bisect.bisect_right(starts, addr) - 1
            return functions[i] if i >= 0 and functions[i].start <= addr < functions[i].end else None

        for f in functions:
            code = exe.text[f.start - t : f.end - t]
            if not any(code):
                f.cls, f.reason = "d", "all zero words: alignment padding"
                continue
            for c in find_calls(code, f.start):
                if c.target in named_addrs:
                    f.calls_named += 1
                elif c.target < result.library_start:
                    f.calls_game.append((c.caller, c.target))
                if facts.overlay_floor is not None and c.target >= facts.overlay_floor:
                    f.calls_overlay.append((c.caller, c.target))
            for vaddr, addr in find_resolved_loads(code, f.start):
                for name, (gaddr, gsize) in facts.game_globals.items():
                    if gaddr <= addr < gaddr + gsize:
                        f.global_touches.append((vaddr, addr, name))
        for f in functions:
            if f.cls == "d":
                continue
            code = exe.text[f.start - t : f.end - t]
            seen = set()
            for vaddr, value in find_resolved_loads(code, f.start, address_math=True):
                table = pointer_table(exe, value, by_start.keys())
                if table is None or table[0] in seen:
                    continue
                seen.add(table[0])
                for target in table[2]:
                    g = by_start[target]
                    g.table_refs.append((vaddr, table[0]))
                    if g is not f:
                        g.gap_callers.append((vaddr, f.start))
        for unit, c in unit_calls:
            if c.target in by_start:
                by_start[c.target].game_callers.append((unit, c.caller))
        for c in envelope_calls:
            f = by_start.get(c.target)
            if f is None:
                continue
            src = owner(c.caller)
            if src is None:
                f.lib_callers.append(c.caller)
            elif src is not f:
                f.gap_callers.append((c.caller, src.start))

        classify_functions(functions, lib_ranges)

        new = {}
        items = sorted([(s, e, None) for s, e in lib_ranges] + [(f.start, f.end, f) for f in functions],
                       key=lambda it: it[0])
        for i, w in enumerate(kept_winners):
            if w.slot.length >= MIN_CONFIDENT_LEN:
                continue
            ws, we = t + w.slot.start, t + w.slot.start + w.slot.length
            before = owner(ws - 4)
            after = owner(we)
            if before is not None and before.cls != "d" and falls_through(
                    exe.text[before.start - t : before.end - t], before.start):
                new[w.slot.start] = (f"the gap code at `{before.start:#010x}` runs straight into it: "
                                     "it sits in the middle of a function")
                continue
            prev_cls = _neighbour_class(items, ws, -1)
            next_cls = _neighbour_class(items, we, 1)
            if prev_cls == "c" and next_cls == "c":
                new[w.slot.start] = "game code on both sides of it"
        if not new:
            break
        dropped.update(new)

    positional, positional_rejected = positional_names(exe, functions, claims, slide.claims)
    for p in positional:
        by_start[p.start].positional = p
        by_start[p.start].reason += "; named by position (not a byte match)"
    named = named_functions(kept) + [
        NamedFunction(name=c.name, addr=c.addr, size=c.size, library=c.entry.library,
                      module=c.entry.module, version=c.entry.version) for c in named_claims]
    named += [NamedFunction(name=p.name, addr=p.start, size=p.end - p.start, library=p.entry.library,
                            module=p.entry.module, version=p.entry.version, evidence="positional",
                            note=p.note) for p in positional]
    named.sort(key=lambda f: (f.addr, f.name))
    dropped_list = [(w, dropped[w.slot.start]) for w in result.winners if w.slot.start in dropped]
    return GapAnalysis(result=kept, functions=functions, claims=claims, slide=slide,
                       dropped=dropped_list, named=named, positional=positional,
                       positional_rejected=positional_rejected)


def _neighbour_class(items: list, edge: int, step: int):
    """Class of the nearest non-padding item touching `edge` on one side ("lib" for a matched
    object); None if nothing touches it. `items`: sorted (start, end, GapFunction or None)."""
    while True:
        if step < 0:
            item = next((it for it in items if it[1] == edge), None)
        else:
            item = next((it for it in items if it[0] == edge), None)
        if item is None:
            return None
        s, e, f = item
        if f is None:
            return "lib"
        if f.cls != "d":
            return f.cls
        edge = s if step < 0 else e


def pair_across_exes(a: GapAnalysis, b: GapAnalysis) -> None:
    """Fill `cross` on every non-padding gap function that has a same-size gap function in the
    other EXE it is `relocation_compatible` with: the same object, linked into both EXEs and missed
    in both (psyq-cov-r1-task.md). The comparison's RELOC/IMM counts are kept for the docs, since an
    IMM difference is weaker evidence than a RELOC one (psyq-cov-r1-review.md finding 7)."""
    by_size = collections.defaultdict(list)
    for g in b.functions:
        if g.cls != "d":
            by_size[g.size].append(g)
    ta, tb = a.result.exe.t_addr, b.result.exe.t_addr
    for f in a.functions:
        if f.cls == "d":
            continue
        code = a.result.exe.text[f.start - ta : f.end - ta]
        for g in by_size.get(f.size, ()):
            cmp = compare_code(code, b.result.exe.text[g.start - tb : g.end - tb])
            if cmp is not None and cmp.diff == 0:
                f.cross = (g.start, g.end, cmp)
                g.cross = (f.start, f.end, cmp)
                break


# --- docs/psyq.md --------------------------------------------------------------------------------


def library_call_sites(result: ExeMatchResult, calls_by_unit: dict, units: set) -> dict:
    """{target: [(unit, caller), ...]} for every call from `units` that lands inside this EXE's
    library envelope. The targets no strict match names are what `library_callers` cannot attribute
    (psyq-r1-review.md finding 7); docs/psyq.md lists each with its call sites and what the gap
    analysis made of it."""
    out = collections.defaultdict(list)
    for unit, calls in sorted(calls_by_unit.items()):
        if unit not in units:
            continue
        for c in calls:
            if result.library_start <= c.target < result.library_end:
                out[c.target].append((unit, c.caller))
    return dict(out)


def _addrs(values, limit=4) -> str:
    values = sorted(set(values))
    shown = ", ".join(f"`{v:#010x}`" for v in values[:limit])
    return shown + (f" (+{len(values) - limit} more)" if len(values) > limit else "")


def _callers_cell(f: GapFunction) -> str:
    parts = []
    by_unit = collections.defaultdict(list)
    for unit, caller in f.game_callers:
        by_unit[unit].append(caller)
    parts += [f"{unit} {len(cs)}" for unit, cs in sorted(by_unit.items())]
    if f.lib_callers:
        parts.append(f"library {len(f.lib_callers)}")
    table_sites = {v for v, _t in f.table_refs}
    direct = [c for c, _s in f.gap_callers if c not in table_sites]
    if direct:
        parts.append(f"gap {len(direct)}")
    if f.table_refs:
        parts.append("table " + _addrs([t for _v, t in f.table_refs], 1))
    return ", ".join(parts)


def _pct(part: int, whole: int) -> str:
    return f"{100 * part / whole:.1f}%" if whole else "n/a"


def render_docs(main_an: GapAnalysis, logo_an: GapAnalysis, calls_by_unit: dict, main_calls: list,
                logo_calls: list, sig_meta: dict, call_sites: dict) -> str:
    out = []
    out.append("# Psy-Q library identification (US)\n")
    out.append(
        "Generated by `tools/psyq_detect.py` (docs/PLAN.md 1.4 item 2), from "
        f"[lab313ru/psx_psyq_signatures]({sig_meta['repo_url']}) pinned at commit `{sig_meta['commit']}` "
        "(`tools/tools.lock`, installed into `bin/psyq-sigs/` by `make tools-census`, gitignored). Per "
        "`docs/legal.md`, this file holds only addresses, names, sizes, counts, SDK version labels "
        "and prose -- no asm, hex dumps, game bytes or Sony SDK files. See `tools/psyq_sigs.py` and "
        "`tools/psyq_detect.py`'s module docstrings for the signature format and the matching "
        "method (confident-match boundary, then trust everything inside it; deterministic overlap "
        "and SDK-version resolution; then a relocation-tolerant sliding search and a per-function "
        "classification of everything left over).\n"
    )

    for key, an in (("main", main_an), ("logo", logo_an)):
        result, funcs = an.result, an.named
        other = logo_an if key == "main" else main_an
        exe = result.exe
        out.append(f"## {exe.name}\n")
        span = result.library_end - result.library_start
        denom = an.library_code_bytes
        prefixes = unnamed_prefixes(result)
        strict_named = named_matched_bytes(result)
        b_unnamed = sum(c.size for c in an.claims if not c.named)
        out.append(
            f"Library `.text` envelope: `{result.library_start:#010x}`..`{result.library_end:#010x}` "
            f"(`{span:#x}` bytes) -- the first and last byte covered by a confident "
            f"(>= {MIN_CONFIDENT_LEN}-byte) signature match; see the module docstring in "
            "`tools/psyq_detect.py` for why that length cleanly separates real matches from "
            "coincidental short-idiom noise (measured: zero confident matches anywhere outside this "
            "range). Not every byte inside it is library code: every function in the gaps is "
            "classified below, and the "
            f"`{an.game_code_bytes:#x}` bytes of class (c) game code are left out of the coverage "
            f"denominator, which is therefore `{denom:#x}` bytes.\n"
        )
        if exe.name == "SLUS_006.03":
            out.append(
                "The confident-match envelope ends at `0x8001d2c8`, but the real library `.text` runs to "
                "`0x8001d3b4`: two small SPU functions, at `0x8001d2c8` and `0x8001d2e4`, are code that "
                "this detector did not match (splat found them when building LOGO; they are named by "
                "hand in `config/symbols.us.logo.txt` as copies of main's `SpuGetVoiceEnvelope` and "
                "`_SsVmKeyOffNow` (the same masked asm), `Logo_SpuGetVoiceEnvelope` and "
                "`Logo_SsVmKeyOffNow`, and sit inside the `psyq_text` segment of "
                "`config/splat.us.logo.yaml`). Treat `0x8001d3b4` as the library `.text` end.\n"
            )
        out.append(
            f"**Object-matched coverage: {_pct(an.object_matched_bytes, denom)}** "
            f"({an.object_matched_bytes:#x} of {denom:#x} bytes) -- **function-named coverage: "
            f"{_pct(an.named_bytes, denom)}** ({an.named_bytes:#x} bytes covered by an emitted "
            "function symbol). Both count the strict whole-object matches plus every function the "
            "sliding search named (see \"Sliding search\" below); the function-named figure also "
            f"counts the `{an.positional_bytes:#x}` bytes of {len(an.positional)} function(s) named by "
            "position alone (see \"Positional names\" below), which are not byte matches: by byte "
            f"evidence alone it is {_pct(an.byte_named_bytes, denom)}. The strict matches alone give "
            f"{_pct(result.object_matched_bytes, denom)} object-matched and {_pct(strict_named, denom)} "
            f"function-named. A further `{b_unnamed:#x}` bytes align with a snapshot object well enough "
            f"to be class (b) but not to take its name. {len(prefixes)} matched object(s) have an "
            "unnamed leading prefix (an offset-0 generated label filtered as non-evidence, or a "
            f"module with no real label), `{sum(p[1] for p in prefixes):#x}` bytes in all; see "
            "\"Unnamed matched prefixes\" below. `docs/PLAN.md`'s M1 exit criterion (every byte "
            f"classified, named where the evidence allows) reports the function-named figure. {len(funcs)} functions: "
            f"{len(funcs) - len([c for c in an.claims if c.named]) - len(an.positional)} from "
            f"{len(result.winners)} strict object matches, {len([c for c in an.claims if c.named])} "
            f"from the sliding search, {len(an.positional)} positional.\n"
        )

        game_ranges = an.game_code_ranges()
        if game_ranges:
            out.append(f"### Game code inside the envelope ({len(game_ranges)} range(s))\n")
            out.append(
                "Contiguous runs of class (c) functions from the table below. Each function carries its "
                "own evidence there; this is the summary. Any short strict match that turned out to sit "
                "in one is listed under \"Dropped short matches\". \"overlay calls\" are statically "
                "encoded call targets at or above this EXE's overlay floor; \"game-global touches\" are "
                "loads/stores that resolve inside a known game global (both are ROCK_NEO facts from "
                "CLAUDE.md and are not applied to LOGO).\n"
            )
            out.append("| Range | Size | Functions | game-.text calls | overlay calls (site -> target) | game-global touches (site -> address) |")
            out.append("|---|---|---|---|---|---|")
            for lo, hi in game_ranges:
                inside = [f for f in an.functions if lo <= f.start < hi and f.cls == "c"]
                ovl = "; ".join(f"`{c:#010x}` -> `{t:#010x}`" for f in inside for c, t in f.calls_overlay)
                glob = "; ".join(f"`{v:#010x}` -> `{a:#010x}` ({n})" for f in inside for v, a, n in f.global_touches)
                game_calls = sum(len(f.calls_game) for f in inside)
                out.append(f"| `{lo:#010x}`..`{hi:#010x}` | `{hi - lo:#x}` | {len(inside)} | {game_calls} | "
                           f"{ovl or 'none'} | {glob or 'none'} |")
            out.append("")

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

        if an.functions:
            counts = collections.Counter(f.cls for f in an.functions)
            sizes = collections.Counter()
            for f in an.functions:
                sizes[f.cls] += f.size
            summary = ", ".join(f"({c}) {counts[c]} function(s) / `{sizes[c]:#x}` bytes"
                                for c in ("a", "b", "c", "d", "?") if counts[c])
            out.append(f"### Gap functions ({len(an.functions)})\n")
            out.append(
                "Every byte the strict matches leave unexplained, split into functions (region start, "
                "every call target, and the end of every `jr $ra` + delay slot that no branch of the "
                "same function jumps past; zero-word runs are their own piece) and classified one "
                "function at a time (`classify_functions`): **(a)** library code missing from the "
                "pinned snapshot -- called from library code, or failing any caller, part of a run "
                "of unexplained code with library code on both sides; **(b)** a different build of "
                "a snapshot object, found by the sliding search (named when at least "
                f"{NAME_MIN_SIMILARITY:.0%} of its words equal the snapshot's up to relocation); "
                "**(c)** game code -- decisive evidence of its own (a call into overlay space, a "
                "touch of a known game global), a call into game `.text`, or reached only from the "
                "game code next to it (by `jal`, or as an entry of a pointer table that code "
                "indexes); **(d)** alignment padding; **?** nothing decides it. "
                f"Totals: {summary}.\n"
            )
            out.append(
                "\"library calls out\": the function's own calls into a named library function. "
                "\"game-.text calls out\": its own calls below the library envelope -- nonzero on "
                "anything but (c) would be a red flag (library code never calls the game by "
                "address). \"callers\": game-unit call sites by unit, calls from matched library "
                "objects, calls from other gap functions, and pointer tables it is an entry of. "
                "\"cross-EXE\": a same-size gap function in the other EXE that is identical up to "
                "relocation (`relocation_compatible`), with its count of differing `lui`/`j`/`jal`/"
                "load-store-offset words (reloc) and `addiu`/`ori` immediates (imm) -- the latter is "
                "weaker evidence, so it is counted separately. For a sliding match, \"equal\" is "
                "on the snapshot's concrete bytes (its relocated fields are already wildcards, so a "
                "reloc count would always be 0); \"imm\" counts differing `addiu`/`ori` immediates, "
                "which the match tolerates but which may be real constants rather than relocations.\n"
            )
            out.append("| Address | Size | Class | Name | library calls out | game-.text calls out | callers | cross-EXE | evidence |")
            out.append("|---|---|---|---|---|---|---|---|---|")
            for f in an.functions:
                name = f"`{f.name}`" if f.name else ""
                if f.positional is not None:
                    name += " (positional)"
                if f.claim is not None:
                    c = f.claim
                    vers = ", ".join(psyq_sigs.version_label(v) for v in sorted(
                        {e.version for e in c.entries if e.library == c.entry.library
                         and e.module == c.entry.module}, key=_version_sort_key))
                    obj = (f"; whole object {100 * c.object_similarity:.0f}%" if c.object_similarity is not None
                           else "; whole object does not align")
                    evidence = (f"{f.reason} ({c.function.words} words: {c.function.eq} equal, "
                                f"{c.function.imm} imm, {c.function.diff} differ{obj}); "
                                f"closest: {c.entry.library}/{c.entry.module} `{c.name}` [{vers}]")
                else:
                    evidence = f.reason
                cross = ""
                if f.cross is not None:
                    o_lo, _o_hi, cmp = f.cross
                    cross = f"`{o_lo:#010x}` ({cmp.reloc} reloc, {cmp.imm} imm)"
                game_out = str(len(f.calls_game)) if f.cls == "c" or not f.calls_game else f"**{len(f.calls_game)}**"
                out.append(f"| `{f.start:#010x}` | `{f.size:#x}` | {f.cls} | {name} | {f.calls_named} | "
                           f"{game_out} | {_callers_cell(f)} | {cross} | {evidence} |")
            out.append("")

        if an.dropped:
            out.append(f"### Dropped short matches ({len(an.dropped)})\n")
            out.append(
                f"Strict matches shorter than {MIN_CONFIDENT_LEN} bytes are trusted only because "
                "confident matches surround them (module docstring, point 3). These touch a gap and "
                "failed a structural check, so they are treated as coincidental collisions: their "
                "bytes rejoin the gap, their names are not emitted, and they count nowhere above.\n"
            )
            out.append("| Address | Size | Matched as | Why dropped |")
            out.append("|---|---|---|---|")
            for w, reason in an.dropped:
                names = ", ".join(f"`{l.name}`" for l in w.entry.labels) or "(no real label)"
                out.append(f"| `{exe.t_addr + w.slot.start:#010x}` | `{w.slot.length:#x}` | "
                           f"{w.entry.library}/{w.entry.module} {names} | {reason} |")
            out.append("")

        out.append("### Sliding search\n")
        slide = an.slide
        by_lib = collections.defaultdict(lambda: [0, 0])
        for c in an.claims:
            vers = sorted({e.version for e in c.entries if e.library == c.entry.library
                           and e.module == c.entry.module}, key=_version_sort_key)
            label = ", ".join(psyq_sigs.version_label(v) for v in vers)
            by_lib[(c.entry.library, label)][0 if c.named else 1] += 1
        out.append(
            "Every snapshot entry (every SDK version, every library) placed at every word offset "
            f"where {SLIDE_SEED_WORDS} consecutive words have the same shape as gap bytes (a "
            "relocatable field masked), including placements that run over a gap's edge into a "
            "matched neighbour, then compared word by word tolerating relocations (`slide_search`). "
            f"{slide.alignments} placements examined, {len(slide.claims)} candidate claims, "
            f"{len(an.claims)} accepted after overlap resolution (`select_claims`), "
            f"{len([c for c in an.claims if c.named])} of them named. A whole object at least "
            f"{B_MIN_SIMILARITY:.0%} equal up to relocation makes each of its functions a claim; a "
            f"single function of at least {MIN_CONFIDENT_LEN} bytes identical up to relocation is a "
            "claim on its own even when the rest of its object differs. Versions are every SDK "
            "snapshot whose entry has the aligned bytes. Every accepted claim is an object the "
            "strict matcher missed, so this build's object differs from every snapshot's somewhere; "
            "where only SDKs later than the library's resolved version have these bytes, the "
            "function itself differs from that version too.\n"
        )
        if by_lib:
            out.append("| Library | Versions with these bytes | Named | Class (b), not named |")
            out.append("|---|---|---|---|")
            for (lib, label), (named, unnamed) in sorted(by_lib.items()):
                out.append(f"| {lib} | {label} | {named} | {unnamed} |")
            out.append("")
        else:
            out.append("Nothing aligned.\n")

        out.append(f"### Positional names ({len(an.positional)})\n")
        out.append(
            "**Not byte matches.** Where an object's alignment is pinned by exact function matches "
            "(named sliding-search claims with no differing word and no differing immediate), a "
            "still-unnamed gap function takes another label of that alignment by position alone "
            "(`positional_names`): it must start exactly at the label, end at the label's end or "
            "exactly where the next label (or the object's end) starts, get no other name from any "
            "byte-identical entry, sliding-search candidate or other alignment, and have a call graph "
            "that doesn't contradict it. \"Similarity\" is its words against the label's, over the "
            "label's size, and is shown, not required: a patched body can score low. The symbol "
            "files mark each one with a `// positional` comment line.\n"
        )
        if an.positional:
            out.append("| Address | Size | Name | Object [version] | Anchors (exact) | End | Similarity | Callers |")
            out.append("|---|---|---|---|---|---|---|---|")
            for p in an.positional:
                f = an.function_at(p.start)
                sim = p.similarity
                anchors = ", ".join(f"`{n}` `{a:#010x}`" for n, a in p.anchors)
                callers = _callers_cell(f) or "none"
                if p.anchor_calls:
                    callers += "; called by anchor " + ", ".join(f"`{n}`" for n in p.anchor_calls)
                out.append(
                    f"| `{p.start:#010x}` | `{p.end - p.start:#x}` | `{p.name}` | {p.entry.library}/"
                    f"{p.entry.module} +`{p.label_offset:#x}` [{psyq_sigs.version_label(p.entry.version)}] | "
                    f"{anchors} | {p.end_evidence} | {100 * sim.similarity:.0f}% ({sim.words} words: "
                    f"{sim.eq} equal, {sim.imm} imm, {sim.diff} differ) | {callers} |")
            out.append("")
        elif not an.positional_rejected:
            out.append("No alignment here is pinned by an exact, named function match.\n")
        if an.positional_rejected:
            out.append("Labels of anchored alignments not named by position:\n")
            out.append("| Label | Would start at | Why not |")
            out.append("|---|---|---|")
            for name, addr, reason in an.positional_rejected:
                out.append(f"| `{name}` | `{addr:#010x}` | {reason} |")
            out.append("")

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
    out.append(
        f"Identification coverage (function-named share of library code, game code excluded): "
        f"ROCK_NEO.EXE {_pct(main_an.named_bytes, main_an.library_code_bytes)}, SLUS_006.03 "
        f"{_pct(logo_an.named_bytes, logo_an.library_code_bytes)}. A \"not detected\" result below "
        "means no *named* call was found for that library; with coverage below 100% that alone is "
        "not proof the library is unused (psyq-r1-review.md finding 7), so the unnamed bytes are "
        "checked directly:\n"
    )
    libgs_claims = [(k, c) for k, an in (("ROCK_NEO.EXE", main_an), ("SLUS_006.03", logo_an))
                    for c in an.claims if c.entry.library == "LIBGS.LIB"]
    best_parts = []
    for name, an in (("ROCK_NEO.EXE", main_an), ("SLUS_006.03", logo_an)):
        best = an.slide.best_by_library.get("LIBGS.LIB")
        if best is None:
            best_parts.append(f"in {name} no LIBGS placement shares a {SLIDE_SEED_WORDS}-word run with any gap at all")
        else:
            sim, at, e = best
            f = an.function_at(at)
            where = f" (class ({f.cls}) function `{f.start:#010x}`)" if f is not None else ""
            best_parts.append(
                f"in {name} the closest is {e.module} ({psyq_sigs.version_label(e.version)}, "
                f"`{e.length:#x}` bytes) at `{at:#010x}`{where}, {100 * sim:.0f}% equal up to relocation")
    unexplained = [(k, f) for k, an in (("ROCK_NEO.EXE", main_an), ("SLUS_006.03", logo_an))
                   for f in an.functions if f.cls == "?"]
    if libgs_claims:
        out.append(
            "- **The sliding search placed LIBGS.LIB code in a gap**: " + "; ".join(
                f"{k} `{c.addr:#010x}` {c.entry.module}" for k, c in libgs_claims)
            + ". The libgs verdict below is therefore not firm.")
    else:
        out.append(
            f"- The sliding search placed no LIBGS.LIB entry (any version) in any gap of either EXE at "
            f"the {B_MIN_SIMILARITY:.0%} class-(b) threshold: " + "; ".join(best_parts) + ".")
    out.append(
        f"- Unexplained (class ?) functions left: {len(unexplained)}"
        + (" -- " + ", ".join(f"{k} `{f.start:#010x}`" for k, f in unexplained) if unexplained else "")
        + ".")
    for exe_name, an, units in (("ROCK_NEO.EXE", main_an, "main/stage/shl/support"), ("SLUS_006.03", logo_an, "logo")):
        strict_addrs = {f.addr for f in named_functions(an.result)}
        named_now = {f.addr: f.name for f in an.named}
        targets = {t: cs for t, cs in call_sites[exe_name].items() if t not in strict_addrs}
        if not targets:
            out.append(f"- {exe_name}: every call from {units} into the library envelope lands on a "
                       "strictly matched function.")
            continue
        now = []
        for t in sorted(targets):
            f = an.function_at(t)
            now.append(named_now.get(t) or (f"class ({f.cls})" if f is not None else "?"))
        out.append(f"- {exe_name}: {len(targets)} call target(s) from {units} land in the library "
                   "envelope on no strictly matched function (table below); now: "
                   + ", ".join(f"`{t:#010x}` {n}" for t, n in zip(sorted(targets), now)) + ".")
    if not libgs_claims and not unexplained:
        verdict = ("firmer than name-matching alone: no LIBGS object is in the unnamed bytes either, "
                   "and every gap function has a class. The limit: the sliding search only examines "
                   f"placements that share a {SLIDE_SEED_WORDS}-word run of identical shape with a gap, "
                   "so a LIBGS object built very differently from every snapshot would not show up.")
    elif not libgs_claims:
        verdict = ("firmer than name-matching alone for the classified bytes, but the unexplained "
                   "functions listed above could still hide it.")
    else:
        verdict = "not firm: see the LIBGS placement above."
    out.append(f"\nlibgs verdict: {verdict}\n")

    rows = []
    for exe_name, an in (("ROCK_NEO.EXE", main_an), ("SLUS_006.03", logo_an)):
        strict_addrs = {f.addr for f in named_functions(an.result)}
        named_now = {f.addr: f for f in an.named}
        for t, cs in sorted(call_sites[exe_name].items()):
            if t in strict_addrs:
                continue
            f = an.function_at(t)
            now = (f"`{named_now[t].name}` ("
                   + ("positional" if named_now[t].evidence == "positional" else "sliding search") + ")"
                   if t in named_now
                   else f"class ({f.cls}) function `{f.start:#010x}`" if f is not None else "outside every gap")
            by_unit = collections.defaultdict(list)
            for unit, caller in cs:
                by_unit[unit].append(caller)
            callers = "; ".join(f"{unit}: {_addrs(v)}" for unit, v in sorted(by_unit.items()))
            rows.append(f"| {exe_name} | `{t:#010x}` | {callers} | {now} |")
    if rows:
        out.append("### Call targets the strict matches don't name\n")
        out.append("| EXE | Target | Callers (unit: call sites) | Now |")
        out.append("|---|---|---|---|")
        out.extend(rows)
        out.append("")

    for libname, key in (("LIBGS.LIB", "libgs"), ("LIBPRESS.LIB", "libpress")):
        main_hits = [(f, per_unit) for f, per_unit in main_calls if f.library == libname]
        logo_hits = [(f, per_unit) for f, per_unit in logo_calls if f.library == libname]
        out.append(f"### {key}\n")
        if not main_hits and not logo_hits:
            in_main = libname in main_an.result.library_stats
            in_logo = libname in logo_an.result.library_stats
            where = (f"linked into ROCK_NEO.EXE ({main_an.result.library_stats[libname].functions} functions matched) but no named call found" if in_main else "")
            where_logo = (f"linked into SLUS_006.03 ({logo_an.result.library_stats[libname].functions} functions matched) but no named call found" if in_logo else "")
            parts = [p for p in (where, where_logo) if p]
            detail = "; ".join(parts) if parts else f"no {libname} functions were matched in either EXE at all"
            out.append(f"**Not detected** by name in resident game code: {detail}. See the "
                       "coverage and sliding-search notes above before treating this as proof of "
                       "non-use.\n")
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


MAIN_UNITS = frozenset({"main", "stage", "shl", "support"})
LOGO_UNITS = frozenset({"logo"})


def check_exeinfo_game_code(main_an: GapAnalysis) -> list:
    """Drift check (psyq-cov-r1-review.md finding 8): tools/exeinfo.py states ROCK_NEO's game-code
    ranges inside the library envelope by hand; they must equal what this analysis finds. Returns
    the problems, empty when they agree."""
    expected = exeinfo.EXPECTED["ROCK_NEO.EXE"].get("embedded_game_code", [])
    found = main_an.game_code_ranges()
    if list(expected) == found:
        return []
    return [f"tools/exeinfo.py EXPECTED['ROCK_NEO.EXE']['embedded_game_code'] is "
            f"{[(hex(a), hex(b)) for a, b in expected]}, but the gap analysis finds "
            f"{[(hex(a), hex(b)) for a, b in found]}"]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--version", default="us")
    ap.add_argument("--sigs-dir", type=Path, default=psyq_sigs.SIGS_DIR)
    args = ap.parse_args()

    if not args.sigs_dir.is_dir():
        print(f"psyq_detect: {args.sigs_dir} not found (run `make tools-census`)", file=sys.stderr)
        return 1

    entries = psyq_sigs.load_entries(sigs_dir=args.sigs_dir)
    index = psyq_sigs.build_index(entries)

    main_result = match_exe(load_exe_text(args.version, "main"), index)
    logo_result = match_exe(load_exe_text(args.version, "logo"), index)
    calls_by_unit = gather_calls(main_result, logo_result)
    main_an = analyze_gaps(main_result, "main", calls_by_unit, MAIN_UNITS, entries)
    logo_an = analyze_gaps(logo_result, "logo", calls_by_unit, LOGO_UNITS, entries)
    pair_across_exes(main_an, logo_an)

    main_calls = library_callers(main_an.named, calls_by_unit, units=MAIN_UNITS)
    logo_calls = library_callers(logo_an.named, calls_by_unit, units=LOGO_UNITS)
    call_sites = {
        "ROCK_NEO.EXE": library_call_sites(main_an.result, calls_by_unit, MAIN_UNITS),
        "SLUS_006.03": library_call_sites(logo_an.result, calls_by_unit, LOGO_UNITS),
    }

    lock = json.loads((ROOT / "tools" / "tools.lock").read_text())
    sig_url = next(t["url"] for t in lock["tools"] if t["name"] == "psyq-sigs")
    sig_meta = {
        "repo_url": "https://github.com/lab313ru/psx_psyq_signatures",
        "commit": sig_url.rsplit("/", 1)[1].removesuffix(".tar.gz"),
    }

    (ROOT / "config" / "symbols.us.main.psyq.txt").write_text(render_symbol_file(main_an.named))
    (ROOT / "config" / "symbols.us.logo.psyq.txt").write_text(render_symbol_file(logo_an.named))
    print(f"wrote config/symbols.{args.version}.main.psyq.txt ({len(main_an.named)} functions)")
    print(f"wrote config/symbols.{args.version}.logo.psyq.txt ({len(logo_an.named)} functions)")

    docs = render_docs(main_an, logo_an, calls_by_unit, main_calls, logo_calls, sig_meta, call_sites)
    (ROOT / "docs" / "psyq.md").write_text(docs)
    print("wrote docs/psyq.md")

    status = 0
    for key, an in (("main", main_an), ("logo", logo_an)):
        result, denom = an.result, an.library_code_bytes
        classes = collections.Counter(f.cls for f in an.functions)
        print(f"{key}: library {result.library_start:#010x}..{result.library_end:#010x} "
              f"object-matched {_pct(an.object_matched_bytes, denom)} named {_pct(an.named_bytes, denom)} "
              f"(strict only {_pct(result.object_matched_bytes, denom)} / "
              f"{_pct(named_matched_bytes(result), denom)}); game code {an.game_code_bytes:#x} bytes; "
              f"gap functions {dict(sorted(classes.items()))}; {len(an.dropped)} short match(es) dropped")
        violations = audit_symbol_versions(result)
        print(f"{key}: symbol-version audit -- {violations} violation(s)")
        if violations:
            print(f"psyq_detect: {key} has emitted symbols whose entry.version is outside its "
                  "library's resolved set (see audit_symbol_versions)", file=sys.stderr)
            status = 1
        red = [f for f in an.functions if f.cls != "c" and f.calls_game]
        if red:
            print(f"psyq_detect: {key}: non-game gap functions call game .text: "
                  f"{[hex(f.start) for f in red]}", file=sys.stderr)
            status = 1
    for problem in check_exeinfo_game_code(main_an):
        print(f"psyq_detect: {problem}", file=sys.stderr)
        status = 1
    return status


if __name__ == "__main__":
    sys.exit(main())
