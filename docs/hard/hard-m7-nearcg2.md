# m7-nearcg2 r1 main FUNCTIONAL retries

The seven local searches finished in serial in job `j1660` (exit 0). Each ran
`nice tools/permute.sh FUNC --time 30m -j 8 --stop-on-zero` from its nearcg1
form. The scratch adapter preserved the PS1 macro expansions and selected
the target symbol for permuter scoring. The linked column uses
`tools/diff.py`'s nonmatching compile and linked comparison with the unit's
normal flags. For each search, up to 24 distinct restored candidates were
compared in permuter score order. Where no candidate improved the linked
score, the starting form supplies the result.

| Function and starting form | Start linked lines / score | Best permuter score | Best linked lines / score | Built/target bytes |
|---|---:|---:|---:|---:|
| `func_8002466C`, signed halfword UV locals | 6 / 145 | 145 | 6 / 145 | 1340/1344 |
| `func_8002626C`, signed halfword UV locals and post-tested triangle loop | 6 / 145 | 145 | 6 / 145 | 1340/1344 |
| `func_8002466C`, byte `v0` | 7 / 245 | 245 | 7 / 245 | 1344/1344 |
| `func_8002626C`, byte `v0` and post-tested triangle loop | 7 / 245 | 145 | 6 / 145 | 1340/1344 |
| `func_8002DEEC`, guarded unsigned depth shift | 14 / 935 | 615 | 10 / 630 | 1244/1252 |
| `func_8002D50C`, direct sprite loads | 39 / 1075 | 760 | 36 / 775 | 1156/1172 |
| `func_8002D50C`, separately advanced sprite addresses | 39 / 1560 | 1155 | 38 / 1365 | 1172/1172 |

## Grid hand trials

The same variants gave the same linked figures on both grids. The
2026-11-02 independent field-read ruling allows reordering the UV reads
where there is no intervening write, call or volatile access. The cursor
trials use the repository's scratchpad and primitive access macros. The
typed UV views read the array's object representation. The existing GTE VZ
accesses follow the [2026-11-20 ruling](hard-m7-gtevz1.md).

| Trial on both grids | Differing lines / score | Built/target bytes |
|---|---:|---:|
| Late `u1` read, typed cursor, or last-pointer allocation | 6 / 145 | 1340/1344 |
| Byte `v0` | 7 / 245 | 1344/1344 |
| Bind primitive before updating cursor | 11 / 270 | 1344/1344 |
| Unpack A corner | 13 / 770 | 1340/1344 |
| Share next cursor | 14 / 285 | 1336/1344 |
| Unpack A and B corners | 25 / 1820 | 1340/1344 |
| Early `u0` read | 31 / 715 | 1344/1344 |
| Typed UV origin or corner view | 36 / 605 | 1344/1344 |
| Early `u0` with primitive bound first | 36 / 840 | 1344/1344 |
| Typed UV origin with shared next cursor | 44 / 745 | 1340/1344 |
| Write last pointer after link | 78 / 1238 | 1348/1344 |

Both grids still schedule the first two U loads in reverse target order and
omit the register move between loading and incrementing the clipped-triangle
cursor. A follow-up would need a defined UV read form or a cursor expression
that produces the missing move. The unsigned fog search still trails the
stock 6 / 125 result and the [assembler ruling](hard-m7-nearcg1.md) still
applies. The sprite trials keep a defined zero vertex on the line path, where
RTPT uses all three components of the target's unwritten vertex. All four
functions remain FUNCTIONAL, covering 5112 target bytes.

## 2026-11-22 m7-mainretry6 r1

`Effect_draw_queued_sprites` (`func_8002D50C`, 1,172 B) remains FUNCTIONAL. R2 reproduces the V2 residue and ruling 13 permits the VZ load to omit the unused high halfword. The defined-input trial grouped typed producer words, used unsigned coordinate math and reproduced the sibling stack gap. It reached 21 changed diff lines, score 115, and the original size. The 21 linked words differ by a t0/t2 exchange between the queue index and GTE corner base. Load grouping, scopes and live-range probes left the exchange. Farm job `rm17dfc0` reached the 1,800-second limit. Its best result narrowed the scratchpad base to `char`, which loses the address.
