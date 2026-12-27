# Reading a PBP disc

Choose the PBP in the launcher or pass its path with `--play --chd` or `--play --cue`.
The same US executable check applies to every format. Use an unencrypted image
with one disc and one data track. Keep the original disc backup. The reader never
writes to the image. Stored data has no required integrity checksum, so damage
inside a stored sector can be indistinguishable from valid data.

## Format used by cd_pbp.c

The layout source is [psx-spx, CDROM Disk Images PBP](https://psx-spx.consoledev.net/cdromfileformats/#cdrom-disk-images-pbp-sony)
(PBP Format, TOC List and Sector List). Offsets below are hexadecimal. Integers
are little endian. P denotes the last section's file offset.

| Location | Meaning and source |
| --- | --- |
| 0, 8 through 24 | PBP Format gives a zero byte and PBP, then eight 32-bit section offsets after the version. Equal offsets allow empty sections. The version is unused. |
| P | PBP Format identifies PSISOIMG0000. PSTITLEIMG identifies a multi-disc collection (task format specification). The retail encryption note identifies PGD. We refuse a zero byte followed by PGD at the section, disc information or TOC start. |
| P + 800 | TOC List gives ten-byte lead-in entries. Point at +2 selects A0, A1, A2 and 01 in order. +7 holds first and last track numbers, then the three-byte lead-out and track start times. Data track control is 41. The start time 00:02:00 corresponds to LBA zero. |
| P + 4000 | Sector List gives 32-byte rows. Each starts with a 32-bit relative offset and 16-bit length. The reader requires consecutive blocks and zero offset and length in unused rows. Other fields are ignored. |
| P + 100000 | Sector List and Data Compression give raw deflate and groups of 16 raw 2352-byte sectors. A length of 9300 means stored. |

The A2 lead-out is unreliable. The psx-spx TOC List example questions
27:19:22, the same fixed time that [popstationr](https://github.com/mkasick/popstationr/tree/ef89ca8147c856972cb139218e5885da52c4f4ed)
uses without a supplied contents table. Count the consecutive nonempty index
rows from the first row. Require at least one and reject any gap. A valid BCD
duration trims padding only if it ends within the final block. An earlier
time, including zero or the start of that block, exposes all 16 sectors of
the block. For this game that can expose one extra padding sector.

We reject a duration beyond indexed capacity to catch missing tail rows.
This also rejects an image whose converter supplied a fixed time longer
than the disc. With a short placeholder, losing trailing index rows can
still look like a shorter disc. The format gives us no reliable way to
distinguish that case or to recover the exact padding length.

The index has room for 32,256 rows. The reader checks each span against the
file length in 64 bits before exposing any sector. One decoded block and one
bounded input buffer serve all reads. The raw inflater is miniz 3.1.1 from
[the pinned libchdr dependencies](legal.md#third-party-tools). No additional
library is linked. CD timing and read-ahead remain in the existing drive layer.

A local conversion with [PSXPackager 1.8.0](https://github.com/RupertAvery/PSXPackager/releases/tag/v1.8.0)
at compression level 5 confirmed the base at 10000 hex, track start,
and consecutive relative offsets for 13,931 blocks. A2 was BCD 49:31:70,
exactly 222,895 sectors at 75 per second. It describes the duration here,
so we do not subtract the two-second track bias. The converter's reverse
BIN contains 222,896 sectors including the last block's padding.
