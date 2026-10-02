# HED and HD2: the stage's script header tables (US)

Offsets, sizes, counts and prose only (`docs/legal.md`). Walked by `tools/pc/datawalk.py` (`--walks hed,hd2`). **Measured**
unless marked.

## Where they live

Type-0 chunks of a stage archive, paths `..\SCR\DATA\STxx.HED` and `...HD2`. HED: load address **0x8013A000** in all 30
distinct payloads (37 instances), 16 to 2,144 bytes. HD2: **0x80139F00** in 6 distinct payloads (8 instances), 24 to 112
bytes: it sits 0x100 bytes below HED. Both are small, so the loader's sector-rounded copy (0x800) of the HD2 payload
would overwrite the start of HED: **the loader copies only the header's true `size` bytes** (the archive walker's
payload is sector-rounded; `datawalk` loads `size` bytes, an image that rounded up would zero the first HED records).
Main functions at 0x800219C4 and 0x80022278 read the HD2 pointer at 0x80139F04 (0x4 above its start: the first record's
`node`) together with the STG base 0x80194000; the functions at 0x8003A67C and 0x8003AC28 read the `node` field of HED
records (measured access addresses; what the callers do with the node is not traced here).

## Layout

Both are the same format: an array of 8-byte records `{u32 key, u32 node}` ended by a `{0, 0}` record.

| Offset | Size | Field | Notes |
|---|---|---|---|
| +0x0 | u32 | `key` | an id (0x000A0000, 0x000F0000, 0x000F0100, 0x00040000, ...; some with bit 31 set); **equal to the key word of the node `node` points at** in all 3,973 records (3,891 HED, 82 HD2) |
| +0x4 | u32 | `node` | **pointer** to an STG node (`stg.md`), on its 0x30 grid, never node 0 |

HED holds 1 to 267 records (3,229 in all 30 payloads), HD2 2 to 13 (67 in all 6). Every pointer is on the STG node grid,
node index 1 or more: 3,296 pointers, 0 findings. Where both tables exist they partition the nodes 1..N-1 of the STG:
the union of both tables' targets is exactly the set of nodes of the grid except node 0 (31 of the 32 distinct STG
payloads; the 32nd, in `SUPPORT.BIN`, has 2 nodes and no HED or HD2). *Inferred*: HED is the stage's script
table by id and HD2 a second, shorter table (the loader reads each at a fixed address); the key's structure is not decoded.

## Pointers and non-pointers

One typed pointer per record. **Confirmed**: the field is at a fixed position of the 8-byte record, the target is on the STG
node grid (node 1 or more, below the decoded node count; chance 0.1% to 1.1% per STG chunk for a random aligned value) and
the record's `key` equals the key word of the node it names (a 32-bit equality; 3,973 of 3,973 records pass). A failure of any
test is a finding. The HED/HD2 walk follows only the node (not its sublists), so it does not depend on the sublist tiling. `conf-inter`: 3,891 words in HED and 82 in HD2 (per instance; 3,229 and 67 in unique payloads).

Some keys look like addresses: 30 key words of the unique HED payloads fall in 0x80000000-0x801FFFFF (22 in the resident
image's range, e.g. 0x800B0000, 0x800B0001, 0x800B0100: bit 31 set, a counter-like low half; 4 inside another chunk's range,
4 above 0x800D9000 outside any chunk). These are the one place the survey calls words **not pointers** (`np-key`) on decoded
evidence: each is the key field of a record whose key is the same word as the key of the STG node it selects, so the field's
meaning is an id, not an address (the same words in the STG nodes are `np-key` too, `stg.md`). The STG node key is counted
`np-key` only for nodes some HED/HD2 record names with an equal key.

`datawalk` HED/HD2 walk: node types `hed-rec`/`hd2-rec` (record addresses) and `stg-node` (targets). Findings: target not in
an STG chunk, off the grid or node 0, a key that differs from the node's, any finding of the STG chunk, or no `{0, 0}`
terminator.
