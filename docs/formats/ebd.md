# EBD: the enemy/event data block (US)

Offsets, sizes, counts and prose only (`docs/legal.md`). Walked by `tools/pc/datawalk.py` (`--walks ebd`). **Measured**
unless marked *inferred*. The header is decoded; the interior nodes are only known as a pointer closure.

## Where it lives

A type-0 chunk, path `..\EMBIN\...EBD`, 136 instances, 111 distinct payloads, 4,444 to 162,332 bytes. Load address
**0x8016C000** (104 payloads), **0x80190000** (6) or **0x801F2000** (1, the SUPPORT archives). 8 stage archives carry two
EBD chunks, at 0x8016C000 and 0x80190000 together. A main function at 0x8002FA38 (callers at 0x8002F9D0, 0x8002F9EC and
0x8002FA10) reads the records with those three bases (measured addresses; one caller per window).

## Header

| Offset | Size | Field | Notes |
|---|---|---|---|
| +0x0 | u32 | `n` | record count, 1 to 76 (3,856 records in all 111 payloads) |
| +0x4 + 16r | u32 | `head` | low byte = `kind`, bits 8-31 an id (the top byte is 0 in all 3,856 records) |
| +0x8 + 16r | u32 | `p0` | slot into the body (always non-null; a pointer by position, confirmed only when it equals the end of the header) |
| +0xC + 16r | u32 | `p1` | slot or 0 |
| +0x10 + 16r | u32 | `p2` | slot or 0 |
| +0x4 + 16n | body | | up to `size` |

Kinds and how many slots they fill: 16 (399 records) and 96 (207), 128 (1,597), 224 (849): `p0` only; 32: `p0..p2`
(722) or `p0`, `p1` (4); 64: all three (78). Every non-null slot is 4-aligned, inside the chunk and at or above the end of
the header; the lowest of all slots is exactly the end of the header (111 of 111 payloads). The meaning of the kinds is
not decoded (*inferred*: 224, 128 and 96 are the common enemy/event record kinds).

**Header slots: only the one with its own test is confirmed.** The slot is at a fixed position of a count-prefixed 16-byte
record, and the walk tests, each a finding on failure (and demoting every slot of the chunk to `cand-typed`): the head's top byte
is 0; `p0` is non-null; `p1` and `p2` are null for kinds 16, 96, 128 and 224; every slot is 4-aligned at or after the end of the
header; the lowest slot of the chunk is exactly the end of the header. Only the last is a test of a slot's *target*: an
exact-value test (chance about one in the chunk's word count for a random aligned value), and a slot is `conf-intra` only if its
own value is exactly the end of the header: **111 slots in the unique payloads (136 per instance), one per chunk**. The other
**5,349 slots (6,421 per instance) are `cand-typed`**: the first four tests are shape rules that reject an out-of-range,
unaligned or wrong-slot value but not an in-body address planted in a valid header (`tests/test_datawalk.py` plants 100 random
aligned addresses in `p1`/`p2` of a valid header over a zero body: never confirmed). The interior is not decoded, so no slot
target is parsed; a target-layout test (the slot names a record start of a decoded node format) or a consumer that reads the
slot as an address would promote them.

## Body: reachability and candidates

The interior formats are not decoded. For the walk and the census the body is treated as a graph of **nodes**:

- T is the set of all distinct 4-aligned values of the chunk's words that fall in the body (at or after the end of the
  header, before the chunk's end).
- A node is the interval from one element of T to the next (the last one runs to `size`).
- The walk visits the nodes the header slots name and, from each visited node, every node named by a word of it that is in T.

Shapes: `leaf` (no in-T word), `ptrtab` (only in-T words and zeros), `mixed` (in-T words and other words). Per payload
set: 127,435 leaves, 5,177 pointer tables and 12,235 mixed nodes are reached (3,856 header records besides).

**This is reachability, not validation.** The walk reaches every 4-aligned in-body address-like word of the chunk (0 unreached
in 111 payloads), which is a measured property of the data, but the walk would also reach any planted value: a control with a
valid header over a zero body accepted 100 of 100 random aligned in-chunk values (`tests/test_datawalk.py` plants values and
asserts they are candidates, never confirmed). The extra tests the walk can apply reject nothing today: the target is
4-aligned in the body (T holds only such values; 0 words rejected by the body lower bound) and the word is in a reached node.
So the words the walk reaches are **candidates** (`cand-closure-table`, `cand-closure-mixed`): **152,694 in the unique
payloads (182,748 per instance)**, 83,481 (100,047) in `ptrtab` nodes (the node holds nothing but in-body words and zeros: a
shape that random data rarely has) and 69,213 (82,701) in `mixed` nodes. The 18 in-chunk words not reached are unaligned
values in leaf data (21 per instance, `unres-intra`). What would confirm them: decoded node formats with a consumer that reads
the field as an address (task: decompile the loader at 0x8002FA38 and its callees), or a Redux trace of which chunk words are
dereferenced.

## Unresolved words (value outside the chunk)

The address-like words that do **not** land in the chunk, **unresolved** (`unres-*`, not claimed as non-pointers): 5,466 in the unique payloads (3,974 below 0x80010000, 644 in the
resident image's range, 15 in another chunk's range, 833 above 0x800D9000 outside any chunk). **All 5,466 lie in `leaf`
nodes** (none in a pointer table or a mixed node: the leaf shape is only that the walk finds no in-body target in them); 3,391
are not 4-aligned. The words equal to a main function entry
(0x80080000 x3) or an overlay function entry (12: 0x80111170 x7, 0x8012800C x4, 0x80116F08 x1) are all in leaves,
repeated constants by appearance. The leaves look like blobs of 16-bit data (colour pairs and similar); no consumer was read.

`datawalk` EBD walk: node types `ebd-rec` (the 16-byte records), `ebd-leaf`, `ebd-ptrtab`, `ebd-mixed`. Findings: a count that
overruns the chunk, a slot outside the body, and the header tests above.
