# STG: the stage script graph (US)

Offsets, sizes, counts and prose only (`docs/legal.md`). Walked by `tools/pc/datawalk.py` (`--walks stg`, and through the
IDX and HED/HD2 walks). **Measured** unless marked *inferred*.

## Where it lives

A type-0 chunk, path `..\SCR\DATA\STxx.STG`: load address **0x80194000** in 31 distinct payloads (38 instances), 812 to
134,696 bytes; one more at **0x801F6000** in `SUPPORT.BIN`/`SUPPORT2.BIN` (3,828 bytes).
Main code addresses the node array at 0x80194000 directly (functions at 0x800219C4 and 0x80022278).

## Layout

Five regions, in this order:

1. **Nodes**: N nodes of 0x30 bytes from the load address (N = 2 to 268; 3,330 in all 32 payloads). N is found from
   node 0: the lowest of its six sublist pointers is the end of the node array, `N = (that - load address) / 0x30`
   (an exact division in 32 of 32 payloads).
2. **Sublists**, tiling from the end of the nodes (below).
3. **Pair-target region**: what the packed pointers of the sublists name; it starts exactly at the end of the sublists (the
   lowest packed target equals that end in 32 of 32 payloads) and ends at the first record array. Not decoded.
4. **Record arrays**: from the lowest `pA`/`pB` target on; 16-byte records (*inferred*, below). Not decoded.
5. The rest of the chunk (more data); nothing after `size`.

### Node (0x30 bytes)

| Offset | Size | Field | Notes |
|---|---|---|---|
| +0x00 | u32 | `key` | node 0: 0xFFFFFFFF; node i: the id the HED/HD2 record for it carries (`hed.md`); 30 distinct key values look like addresses (bit 31 set) |
| +0x04 | u32 | `pA` | **pointer** to a record array in this chunk, or 0 (confirmed, below) |
| +0x08 | u32 | `pB` | **pointer** to a record array in this chunk, or 0; for the 1,174 nodes (unique payloads) that have both, `pA - pB` is a multiple of 0x10 (`pB` below `pA` in 1,103 of them); *inferred*: 16-byte records |
| +0x0C | u32 x3 | `d0 d1 d2` | data words (small counts, flags, halfword pairs); not decoded |
| +0x18 | u32 x6 | `sub[0..5]` | **pointers** to sublists in this chunk, or 0; the six values of a node are mostly one or two distinct addresses |

All nodes' `sub[]` targets lie at or above the end of the node array and 4-aligned; every `pA`/`pB` is a 4-aligned
address inside the chunk, at or after the end of the sublists, and **all `pA`/`pB` targets of one chunk share one 16-byte
phase** (32 of 32 payloads, 1,906 distinct targets: a random 4-aligned value fits the phase with probability 1/4).

### Sublist

| Offset | Size | Field | Notes |
|---|---|---|---|
| +0x0 | u32 | `h0` | bits 0-7 = `type` (1 to 13), bits 8-12 = `n` (pairs, 0 to 19) |
| +0x4 | u32 x `type` | header words | `type` more words: structured values (fixed-point/flag-like); not addresses |
| after | `n` x 8 | pairs | two **packed pointers** each |

A sublist is `4 * (1 + type) + 8 * n` bytes. The distinct sublist addresses of a chunk, sorted, tile the span after the
nodes exactly (32 of 32 payloads; an earlier reading of `n` as 4 bits wide broke the tiling of `ST05`; 5 bits fix it).
8,647 sublists: type 1 4,196, type 2 3,867, type 3 465, type 4 23, type 5 34, type 6 26, type 7 19, type 8 12, type 9 3,
type 13 2; 18,017 pairs. *Inferred*: the type is the number of header words and also a kind selector for the consumer;
nothing here depends on its meaning.

### Packed pointer

A word of a pair is `tag << 24 | (address & 0xFFFFFF)`: an **8-bit tag and the low 24 bits of a 0x80xxxxxx address**.
Every non-zero pair word of all 8,647 sublists decodes (with the 0x80000000 base) to an address inside this chunk (35,836
non-null words in the 18,017 pairs; the other 198 are null entries); zero words are null pair entries. The form is specific to STG: in all other kinds a word with a
top byte other than 0x80 or 0 whose low 24 bits fall in the chunk is chance, tested by shifting the 24-bit window of each
chunk (STG: 36,240 aligned hits, expected by chance about 139; every other kind: within chance). A tag of 0x80 gives an
ordinary-looking address word. The first word of a pair carries a tag from 0x20 to 0x51 (30 distinct values; 0x40 and 0x41
are most of them, 16,092), the second a tag from 0x01 to 0x60-odd (96 distinct values, 0x01 to 0x04 the most frequent); their
meaning (*inferred*: a kind and a count or index) is not decoded.

## Pointers and non-pointers (evidence levels)

Evidence levels are those of `docs/pc-data-model.md`, "Data model". Per instance among the 0x80xxxxxx words (41,489; 34,360 in the
unique payloads):

- **Confirmed, 29,181** (24,387 unique): the node `pA`, `pB` and `sub[]` fields. `sub[]`: at a fixed position of a node (the
  node count divides exactly) and the targets are the sublists, which tile the span exactly (the test: each sublist ends
  where the next starts, and none runs past the chunk). `pA`/`pB`: 4-aligned, at or after the end of the sublists, one
  16-byte phase per chunk (above). A field is published as confirmed only after the checks it rests on succeeded; the decoder
  separates *proposed* targets from parsed and tiled ones. A sublist is tiled when it parses inside the chunk, its start is
  validated (the first is the end of the node array, each later one the end of the previous sublist) and it ends where the next
  starts; the first failure ends the chain, so every later sublist is untiled. A `sub[]` word is confirmed only if its target is
  tiled (otherwise a finding and `cand-typed`). Everything that needs the whole span is withdrawn when any sublist is untiled:
  `pA`/`pB` become `cand-typed` (no `stg-recarr` node, and the before-the-end-of-the-sublists test is not run on an
  unreliable bound), the packed words become `packed-candidate`, and there are no `cand-record` words. A phase failure
  demotes `pA`/`pB`, the packed words and the record words in the same way (the pair-target region's upper bound is the first
  `pA`/`pB` target), and so does a non-null `pA`/`pB` that is unaligned or leaves the chunk (a finding; the failed word stays
  `cand-typed` at its position, and every other `pA`/`pB` is demoted with it, since the bounds are unvalidated). Controls in
  `tests/test_datawalk.py`: a malformed sublist length, broken tiling and a partial tiling (the tiled sublist stays confirmed,
  everything else is demoted, IDX follows only the tiled one), and an unaligned or out-of-chunk `pA`/`pB` with a surviving valid
  one and with the packed word at +0x68 retargeted to +0x90 (it stays `packed-candidate`).
- **Confirmed packed pointers, 35,836** (unique; 43,230 per instance; not address-like by value, so outside the 41,489):
  the pair words of the tiled sublists. Tests: the target is in the chunk, at or after the end of the sublists, before the
  first `pA`/`pB` target and on an 8-byte step counted from the end of the sublists (35,836 of 35,836 pass). They stay
  confirmed only while their source tiling and the `pA`/`pB` tests pass and their own region and 8-byte-grid test passes; else
  `packed-candidate` (0 today, outside the address-like totals; a word with a 0x80 tag becomes `cand-typed`). Per-field power:
  a random in-chunk aligned value passes with probability 0.27 to 0.48 (the region's share of the chunk's 8-byte steps), so one
  field is weak evidence; the class is confirmed by the decoded sublist structure (exact tiling) plus all 35,836 words
  passing, and the tag meaning is not decoded. Words with a 0x80 tag (an ordinary-looking address word) are counted in the
  address-like total as `conf-intra`.
- **Candidates, 10,540** (8,496 unique, `cand-record`): in-chunk 4-aligned words of the record-array region that pass the stride
  test: at offset 8 of a 16-byte record counted from the first `pA`/`pB` target, pointing 4-aligned at or after that first
  target. All 8,496 pass (a random aligned word passes the offset test with probability 1/4; 4,559 of them point at a
  record start, the others into the middle of a record). The stride itself is inferred (from `pA - pB` being a multiple of
  16), the records are not decoded and no consumer was read: candidates, not confirmed. Words that fail the test
  are `unres-*` (none do today). The pointers sit in the second half of the 16-byte records, e.g.
  `<two 0x0101FEFF-like words> <pointer> <small count>`.
- **Not a pointer (decoded key), 30 per instance and unique** (`np-key`): node key fields that the archive's HED/HD2 records
  carry for the same node (`hed.md`: 22 in the resident image's range, 4 inside another chunk's range, 4 above 0x800D9000).
- **Unresolved, 1,738** (1,447 unique): the other address-like words, in the data region beyond the typed structures: 16
  inside another chunk's range (12 unique), 369 in the resident image's range (296), 1,113 below 0x80010000 (932), 240 in the
  overlay windows outside any chunk (207). Constants, ids and colour pairs by appearance; no decoded field or consumer says so.
  Only 30 of the 1,477 lie within two words of an in-chunk pointer (ids of the form 0x800B00xx and the constants
  0x80100000/0x80100100 in records that also hold pointers). The callback scan (`docs/pc-data-model.md`, "Callbacks and resident
  targets") finds no 4-aligned 0x80xxxxxx word equal to a function entry or a main data symbol.

`datawalk` STG walk: node types `stg-node`, `stg-sublist` (the tiled sublists; the proposed ones are kept apart),
`stg-recarr` (every distinct non-null pA/pB, when the tests behind it passed). Findings: a
pointer outside the chunk or sublist span, a sublist that runs past the chunk or does not end where the next starts, a
packed pointer that leaves the chunk, leaves the pair-target region or is off its 8-byte step, a `pA`/`pB` that is unaligned or leaves the chunk, a `pA`/`pB` target before the
end of the sublists or off the chunk's 16-byte phase.
