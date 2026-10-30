# Hard functions from m7-families15

## The 224 B quad emitter (5 overlays, relocation-only family)
`st19:func_80109A38`, `st10:func_8010A584`, `st0b:func_8010F3B8`, `st17:func_801105F8`, `st06:func_8011C0CC`: four iterations of a textured-quad
packet (packet from `func_8002D464`; two bytes per iteration from `D_...44/45 + 2*i`; two words from `obj + 0xD4/0xD8 + 8*i`). They are one family
now that `tools/dupes.py` masks the `lo` half after `lui $at; addu $at,$at,$idx` (each shows 4 copies).

Not converted (`INCLUDE_ASM` stays). Best plain form (explicit `j += 2` index, `arg0 += 8`, `u8` tables as `[]` externs): 228 B, 20 differing lines (score 953).
cc1 builds a second pointer `arg0 + 0xD8` (`lw -4(s2)`, `lw 0(s2)`) and loads the packet words in another order; the target keeps `lw 0xD4(s3)` on the
stepped `arg0`, with the loads after the call. Forms tried: `i*2` index (1563), `arg0 + 0xD4 + i*8` and `u32` index forms (1381), a two-word struct table
indexed by `i` (1576) or stepped (961), a `u32 *` stepped by 2 (953). The farm permuter (job `oyljv6z8`, 1,200 s on 8 cores, 205,942 iterations, from the 953 form)
ended at score 465, no hit. No device-free plain form found.
