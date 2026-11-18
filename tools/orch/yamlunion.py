"""Merge the release manifest by milestone ID during an open merge."""
import sys
from pathlib import Path

import yaml

from msmerge import MANIFEST, MergeError, git, show, split


def entries(text):
    milestones = yaml.safe_load(text)["milestones"] or []
    by_id = {}
    for entry in milestones:
        entry_id = entry["id"]
        if entry_id in by_id:
            raise MergeError(f"duplicate milestone {entry_id}")
        by_id[entry_id] = entry
    return by_id


def merge_entries(base, ours, theirs):
    """Compare parsed entries. An absent entry participates as a deletion."""
    merged = {}
    for entry_id in sorted(base.keys() | ours.keys() | theirs.keys()):
        before, left, right = base.get(entry_id), ours.get(entry_id), theirs.get(entry_id)
        if left == right or right == before:
            chosen = left
        elif left == before:
            chosen = right
        else:
            raise MergeError(f"conflicting changes to milestone {entry_id}")
        if chosen is not None:
            merged[entry_id] = chosen
    return merged


def resolve(base, ours, theirs):
    """Splice the chosen blocks and check their parsed values before writing."""
    base_entries, our_entries, their_entries = map(entries, (base, ours, theirs))
    expected = merge_entries(base_entries, our_entries, their_entries)
    header, our_blocks = split(ours)
    their_header, their_blocks = split(theirs)
    if header != their_header:
        raise MergeError("manifest headers differ")
    our_blocks, their_blocks = dict(our_blocks), dict(their_blocks)

    order = [entry_id for entry_id in our_blocks if entry_id in expected]
    # Insert theirs-only additions before their next surviving neighbour, or at the end.
    next_id = None
    for entry_id in reversed(their_blocks):
        if entry_id not in expected:
            continue
        if entry_id not in our_blocks:
            index = len(order) if next_id is None else order.index(next_id)
            order.insert(index, entry_id)
        next_id = entry_id

    blocks = [
        our_blocks[entry_id] if our_entries.get(entry_id) == expected[entry_id]
        else their_blocks[entry_id]
        for entry_id in order
    ]
    merged = header + "".join(block if block.endswith("\n") else block + "\n" for block in blocks)
    actual = entries(merged)
    if actual != expected or list(actual) != order:
        raise MergeError("merged entries differ from the three-way result")
    return merged


def main():
    root = Path.cwd()
    try:
        base = git(root, "merge-base", "HEAD", "MERGE_HEAD").stdout.strip()
        merged = resolve(*(show(root, rev, MANIFEST) for rev in (base, "HEAD", "MERGE_HEAD")))
    except (MergeError, yaml.YAMLError) as error:
        print(f"yamlunion: {error}", file=sys.stderr)
        return 1
    Path(MANIFEST).write_text(merged)
    print(f"yamlunion: {MANIFEST} resolved")
    return 0


if __name__ == "__main__":
    sys.exit(main())
