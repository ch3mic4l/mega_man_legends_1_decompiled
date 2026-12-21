"""The "hand-written assembly" tier: the one fixed list the tools read (docs/lane-rules-promotion.md, FM8-R R4).

Members, per C file (`MEMBERS`):
  - the cd_loader block (0x80017618-0x8001785C), hand-written assembly (FM8-R R4, user 2026-11-30; restored as a tier of its
    own by TAIL-Q2 (a) and TAIL-Q2b, user 2026-12-15, m7-hasmtier1): its nine functions;
  - Stack_switch_scratchpad and Stack_restore_scratchpad of game_states (TAILPLAN-Q2c, user 2026-12-17, m7-hasmtier2): they
    save and load `$sp` to and from a fixed address with no compiler frame; no C compiler writes `$sp` from a constant.
Each keeps `INCLUDE_ASM` in the `#else` arm on the PS1 and its PC C under `#ifdef NON_MATCHING` with a functest; they are outside
every promotion pool and trial:
  - tools/functriage.py   never compiles a trial for them (`excluded FM8-R R4`)
  - tools/fnlcensus.py    counts their census rows as excluded `R4`
  - tools/progress.py     counts them as tier `handasm`, not `functional`
Only these eleven: the rest of each file follows the usual tiers.
"""

# C file -> (tools/fnlcensus.py's `<scope>/<file stem>` key prefix, the tier's functions in it)
MEMBERS = {
    "src/main/cd_loader.c": ("main/cd_loader", frozenset({
        "Stack_switch_high", "Stack_restore_high", "Memory_copy_blocks16", "Memory_copy_blocks32",
        "Cd_flush_marked_image_pages", "Memory_range_zero", "Memory_range_clear",
        "Memory_range_is_clear", "Memory_clear_mask_bits",
    })),
    "src/main/game_states.c": ("main/game_states", frozenset({
        "Stack_switch_scratchpad", "Stack_restore_scratchpad",
    })),
}
SOURCES = tuple(MEMBERS)
UNITS = {unit: names for unit, names in MEMBERS.values()}
NAMES = frozenset().union(*UNITS.values())
# The census key prefixes of these files before m7-filenames1 (2026-12-21) renamed them: a census of an older revision (the pinned
# fnlcensus counts) keys the same functions by the old file stem. Old prefix -> its current prefix in UNITS.
FORMER_UNITS = {"main/game_80017618": "main/cd_loader", "main/game_800155A4": "main/game_states"}


def _member_source(source):
    s = str(source).replace("\\", "/")
    for src in SOURCES:
        if s == src or s.endswith("/" + src):
            return src
    return None


def is_source(source):
    """Whether `source` (a path, repository-relative or ending in it) is a C file holding tier members."""
    return _member_source(source) is not None


def names_in(source):
    """The tier's functions in C file `source` (empty for any other file)."""
    src = _member_source(source)
    return MEMBERS[src][1] if src else frozenset()


def in_source(source, name):
    """Whether function `name` of C file `source` is in the hand-written assembly tier."""
    return name in names_in(source)


def census_key(key):
    """Whether a fnlcensus key `<scope>/<stem>:<function>` names a tier member."""
    # Pinned pre-namefin1 censuses use the old symbol in this unit only.
    unit, _, name = key.partition(":")
    unit = FORMER_UNITS.get(unit, unit)
    if (unit, name) == ("main/cd_loader", "func_800176DC"):
        return True
    return name in UNITS.get(unit, ())
