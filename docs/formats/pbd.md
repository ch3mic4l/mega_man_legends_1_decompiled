# PBD: player body-part (model) data (US)

Offsets, sizes, counts and prose only (`docs/legal.md`). Walked by `tools/pc/datawalk.py` (`--walks pbd`). **Measured**
unless marked *inferred*. Only the pointer structure is decoded, not what the nodes mean.

## Where it lives

A type-0 chunk, path `..\PLBIN\...PBD` (swappable body-part data of the player: `docs/memory-map.md`, "Overlaps and gaps"),
94 instances, 72 distinct payloads, 176 to 49,084 bytes, at 19 distinct load addresses from **0x800D9D00** to **0x800FF400**
(the SHL slot and the stage window below the stage overlay's end; the address is per body part, 0x800DBA00 (13 payloads),
0x800E9600 (13), 0x800FB500 (11) and 0x800EF600 (10) are the most common). 32 archives carry two or more PBD chunks (up to
12 in one archive); their extents do not overlap within an archive (no archive of the 205 has two type-0 chunks that overlap in RAM:
`datawalk` loads each archive's type-0 chunks into one image and reports an overlap as a finding).

## Structure

- **Header**: the words before the first in-chunk 4-aligned target of the chunk. 1 to 56 words per payload (1 word in 17
  payloads, 2 in 4, 3 in 6, 4 in 10, 5 in 9, 6 in 10, ...; the two largest, 55 and 56 words, are pointer tables of the
  `INIT_DAT` and one other payload). The header is defined by the first target, so its definition is circular and there is no
  independent test of it: every in-chunk word of it is a **candidate** at a typed position (`cand-typed`, 509 words per
  instance, 432 unique).
- **Body**: the same reachability walk as EBD (`ebd.md`, "Body: reachability and candidates"): nodes are the intervals between
  targets; from the header words, visit nodes and follow every in-T word. Reached: 3,208 leaves and 145 pointer tables (no
  `mixed` node) in the 72 payloads.

The walk reaches every in-chunk 4-aligned address-like word: 3,353 of 3,353 in the unique payloads (2,921 in nodes, 432 in
the header), 3,820 per instance (3,311 in nodes, 509 in the header). All of them are **candidates** (reachable, not
validated: the same planted-value argument as `ebd.md`); the 2,921 node words are all in pointer-table nodes
(`cand-closure-table`). No PBD word is confirmed.

## Unresolved words (value outside the chunk)

120 address-like words of the unique payloads do not land in their chunk: 74 below 0x80010000, 17 in the resident image's
range, 28 above 0x800D9000 outside any chunk and 1 inside another chunk's range. They are **unresolved** (`unres-*`); all 120 lie
in `leaf` nodes (the walk finds no in-chunk target in them). None equals a function entry of main or an overlay in the aligned
form (`docs/pc-data-model.md`, "Callbacks and resident targets").

`datawalk` PBD walk: node types `pbd-hdr` (the load address), `pbd-leaf`, `pbd-ptrtab`, `pbd-mixed`. Findings: no in-chunk
pointer, an empty header.
