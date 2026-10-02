# MDT: the stage's tile map (US)

Offsets, sizes, counts and prose only (`docs/legal.md`). Walked by `tools/pc/datawalk.py` (`--walks mdt`). **Measured**
unless marked *inferred*.

## Where it lives

A type-0 chunk of a stage archive, path `..\MAP\DATA\STxx_MAP.MDT`, load address **0x80164000** in all 31 distinct payloads
(37 instances), 164 to 16,082 bytes.

## Layout

| Offset | Size | Field | Notes |
|---|---|---|---|
| +0x0 | u32 | `n` | number of entries, 1 to 17 (173 in all 31 payloads) |
| +0x4 + 8i | u32 | `info` | four packed bytes (small values and coordinates-like bytes); never an address; not decoded |
| +0x8 + 8i | u32 | `run` | **pointer** to a run of cell data in this chunk |
| +0x4 + 8n | cell data | | up to `size` |

The first entry's `run` is the end of the header (`load address + 4 + 8 n`) in 31 of 31 payloads. The other `run` values
are in the chunk but neither sorted (23 of 31 payloads ascend; 8 do not) nor distinct (two entries may share a run), and
need only 2-byte alignment (halfword offsets such as +0x722 occur). *Inferred*: the cell data is a sequence of 16-bit tile
words, drawn as a map layer per entry; the loader/consumer is not traced here.

## Pointers and non-pointers (evidence levels)

The `run` fields, 203 words per instance (173 unique). **Confirmed: the first entry's `run`** (37 per instance, 31 unique), an
exact-value test: it must be the end of the header (`load address + 4 + 8 n`; a mismatch is a finding and the field is
demoted). **Candidates: the other entries' `run`** (166 per instance, 142 unique, `cand-typed`): the position is decoded
(count-prefixed 8-byte entries) but the only tests are that the target lies in the chunk at or after the end of the header
(a failure is a finding); the runs' lengths and the cell format are not decoded, so nothing validates where a run starts.

Everything else that looks like an address is cell data and **unresolved** (`unres-*`): **20,387 words per instance**
(15,558 - 173 = 15,385 in unique payloads): 6,992 (4,270 unique) fall in the resident image's range, 9,362 (7,181) below
0x80010000, 3,852 (3,763) inside the stage code chunk's range (it shares the 0x80100000 window) and 181 (171) elsewhere.
14,653 of the 15,385 unique words have a neighbour that is also an out-of-range address-like word: they come in runs of one
repeated value (0x800C800C, 0x80008000, ...: two 16-bit words with bit 15 set, i.e. a tile word with a flag in the top bit,
read as one u32). That is how they look, not a decode: no consumer was read and the cell format is *inferred*. Only 10 of
them sit next to the header's pointer words. A load-time scan for "addresses" would corrupt them if they are constants.

13 words of the cell data equal an overlay function entry (`datawalk --callbacks`, aligned form: 5 distinct values, e.g.
0x80108008 x6), all in runs of constants, none in a pointer field. A decoy scan (bit 18 of every target flipped) finds more
(51 words, 9 values), so the hits are at chance level for a constant-run blob: no evidence of callbacks, not a proof.

`datawalk` MDT walk: node types `mdt-hdr` (the load address) and `mdt-run` (distinct `run` addresses). Findings: a `run` outside the
chunk or before the end of the header, a header that overruns the chunk, a first `run` that is not the end of the header.
