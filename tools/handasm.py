"""The "hand-written assembly" tier: the one fixed list the tools read (docs/lane-rules-promotion.md, FM8-R R4).

The game_80017618 block (0x80017618-0x8001785C) is hand-written assembly (FM8-R R4, user 2026-11-30; restored as a tier of its
own by TAIL-Q2 (a) and TAIL-Q2b, user 2026-12-15, m7-hasmtier1). Its nine functions keep `INCLUDE_ASM` in the `#else` arm on the
PS1 and their PC C under `#ifdef NON_MATCHING` with a functest; they are outside every promotion pool and trial:
  - tools/functriage.py   never compiles a trial for them (`excluded FM8-R R4`)
  - tools/fnlcensus.py    counts their census rows as excluded `R4`
  - tools/progress.py     counts them as tier `handasm`, not `functional`
Only these nine: the rest of src/main/game_80017618.c follows the usual tiers.
"""

UNIT = "main/game_80017618"                 # tools/fnlcensus.py's `<scope>/<file stem>` key prefix
SOURCE = "src/main/game_80017618.c"
NAMES = frozenset({
    "Stack_switch_high", "Stack_restore_high", "Memory_copy_blocks16", "func_800176DC",
    "Cd_flush_marked_image_pages", "Memory_range_zero", "Memory_range_clear",
    "Memory_range_is_clear", "Memory_clear_mask_bits",
})


def is_source(source):
    """Whether `source` (a path, repository-relative or ending in it) is the block's C file."""
    s = str(source).replace("\\", "/")
    return s == SOURCE or s.endswith("/" + SOURCE)


def in_source(source, name):
    """Whether function `name` of C file `source` is in the hand-written assembly tier."""
    return name in NAMES and is_source(source)


def census_key(key):
    """Whether a fnlcensus key `<scope>/<stem>:<function>` names one of the nine."""
    unit, _, name = key.partition(":")
    return unit == UNIT and name in NAMES
