# IDX: the stage's map index (US)

Per `docs/legal.md` this file holds offsets, sizes, counts and prose only. Walked by `tools/pc/datawalk.py` (`--walks idx`);
numbers are from `.venv/bin/python tools/pc/datawalk.py --all --census` over the 205 archives of the US disc. Words:
**measured** unless a line says *inferred*.

## Where it lives

A type-0 chunk of a stage archive (`ST00.BIN` ... `ST1E.BIN` and their `_NN`/B/C variants), original path
`..\MAP\DATA\STxx_MAP.IDX`, load address **0x8015C000** in all 31 distinct payloads (37 instances: 31 + the archives that
repeat a payload). The size (chunk header +4) is 12 to 20,268 bytes. The same archive carries the STG chunk the records
point into (`stg.md`) and usually an MDT (`mdt.md`) at 0x80164000 for the same map.

## Layout

An array of 12-byte records, `size / 12` of them (the size is a multiple of 12 in all 31 payloads; 1 to 1,689 records, 18,397
in total).

| Offset | Size | Field | Notes |
|---|---|---|---|
| +0x0 | u16 | a | *inferred*: world x, signed (m7-segroute114, below) |
| +0x2 | u16 | b | not decoded |
| +0x4 | u16 | c | *inferred*: world z, signed (m7-segroute114, below) |
| +0x6 | u16 | d | read by the consumer (below) |
| +0x8 | u32 | `node` | **pointer** to an STG node (`stg.md`), or 0 |

Record 0 is null in every payload (the 31 `node == 0` records are all record 0). Every other record's `node` points
into the archive's STG chunk and on its 0x30-byte node grid (`(node - STG load address) % 0x30 == 0`, node index below
the STG node count): 18,366 pointers, 0 off-grid, 0 outside. A record's target is never node 0 (the STG root).
m7-segroute114 (*inferred*, one stage): on st05's uptown map (window group 0) a and c read as a record's world x and z on a 256-unit
grid, b 0: the 31 pieces the save can clear lie around the boss's arena (record 79 at (-1024, 5632), 82 at (-2560, 6144)), and the
kind-1 shots that leave the pool on a sample where a piece's d drops lie near those points: for 79, 27 of 31 at x -974..-281,
z 3958..6510; for 82, 17 of 19 at x -2622..-1977, z 5860..8165 (segroute113's `w150`/`w250` runs; pc_game `--jev-recs`, `pieces=`).
Otherwise the meaning of a, b, c, d is not decoded (they are not addresses: no halfword pair of any record reads as an
address-like word).

## How it is found and walked

The game finds the chunk by its fixed load address: main code addresses the table at 0x8015C000 directly (C5 will name
it in `memmap.h`). The consumer family starting at 0x8003777C reads a record's halfword at +6 and the pointer at +8 and
follows the pointer to the STG node (**measured** from the disassembly: the access pattern, not what d means). Main code
at 0x8001F2B0 clears a region that starts at 0x8015C000 (the map windows are reset together on a stage change).
*Inferred*: the record index is a map-cell or object id looked up per frame; not verified.

## Pointers

One typed pointer field per record. **Confirmed** (evidence level in `docs/pc-data-model.md`, "Data model"): the field is at a fixed
position of the 12-byte record, and its target must be on the 0x30 node grid of the archive's STG chunk and below that
chunk's decoded node count; a pointer failing either is a finding. Chance that a random 4-aligned value inside the STG
chunk passes: 0.1% to 1.1% per STG chunk (node count over word count). 18,366 of 18,366 pass in the unique payloads
(`conf-inter`: 23,081 words per instance). The node's six sublist pointers the walk follows must be sublists the STG decoder
tiled: a node that names an untiled sublist is a finding, the walk does not follow that sublist (it is not in the checksum
set) and the IDX pointer is a candidate (`cand-typed`), not confirmed. The STG chunk's own findings are reported by the IDX walk too (an invalid STG pointer reached from an IDX record
makes the default `--all` run exit 1). No word of an IDX chunk points into main, an overlay's code or a gap; the 12-byte
records contain no other address-like word.

`datawalk` IDX walk: node types `idx-rec` (a record with a non-null `node`, by address), `stg-node` (its target),
`stg-sublist` (the six sublist pointers of that node, `stg.md`). Findings: pointer outside an STG chunk, off the node grid,
a sublist the STG decoder did not tile, any finding of the STG chunk, or size not a multiple of 12.
