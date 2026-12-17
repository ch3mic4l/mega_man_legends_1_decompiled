# m7-maincg2 r1: main FUNCTIONAL retries

Lane4 started from `dd2ea32f80db86a653887b60ba0c444d74b6b4ee` without a master merge. All 14 pool rows received linked hand measurements. One 1,104-byte function went to MATCHING. The other 13 rows, covering 16,692 target bytes, stay FUNCTIONAL.

Figures are differing lines / score, followed by current/target bytes. Best is by score unless a separate minimum line count is shown. Every permuter job in the table ended with “not run: farm queue” after the 1,800-second queue cutoff. The submissions requested `--where any`, 8 cores, 2G and 1,200 seconds of search time, with a 1,800-second run deadline.

| Function | Linked start | Measured form and result | Farm job | Outcome |
|---|---|---|---|---|
| `func_8002C0C4` | 279 / 7960, 1656/1744 | Share the colour word between the GTE and packet and reorder local declarations => 282 / 6326, 1672/1744. Typed vertex table tied the start. | `p2ck03ks` | FUNCTIONAL. Stock has the fewest differing lines. |
| `func_80021B14` | 427 / 39153, 1384/1740 | KUSEG tile cursor, stack vertices and explicit primitive-pointer store => 413 / 36784, 1356/1740. Packed variant => 411 / 38098, 1456/1740. | `p2cjkvql` | FUNCTIONAL. Both forms still have a large instruction deficit. |
| `func_80020BB4` | 110 / 1932, 1708/1700 | Store the map column before walking the rows => 103 / 1447, 1708/1700. Named bound locals => 102 / 1792, 1704/1700. | `p2d71zj6` | FUNCTIONAL. `Map_cell_cull` writes `pos.vy` on both tile-sign paths before the GTE load. The linked allocation and schedule still differ. |
| `func_80018BB8` | 132 / 2225, 1620/1624 | Separate countdown decrement and test => 132 / 2225, 1620/1624. Typed quad cursor, trig-record reads and post-tested loop also measured. | `p2bxuvlh` | FUNCTIONAL. Stock score held. |
| `func_80034EB8` | 167 / 7361, 1420/1444 | Set the player cursor in the loop => 156 / 7198, 1376/1444. Indexed walker with hoisted prefix => 150 / 9170, 1284/1444. | `p2bwrkxf` | FUNCTIONAL. The reduced line count comes with a larger size deficit. |
| `func_800203A8` | 119 / 3770, 1048/1104 | Q35 two-symbol absolute addressing, repeat-first branches, unsigned high X byte, `setlen` and direct OT field address => linked MATCH, 1104/1104. | `p2by5osk` | MATCHING. `236d259c9`, named `Debug_draw_text` in `0905f5a89`. |
| `func_8006430C` | 114 / 3158, 1056/1040 | Post-tested grid loop => 114 / 3158, 1056/1040. Unsigned grid traversal => 109 / 3178, 1052/1040. | `p2bxe5cv` | FUNCTIONAL. Packet and dispatch rewrites left the frame and register gap. |
| `func_800477A0` | 72 / 3220, 1064/1064 | Handle the default selector before the switch => 51 / 2855, 1084/1064. Case-local motion update forms also measured. | `p2bwoifr` | FUNCTIONAL. The PS1 word write covers MATRIX padding. Keep the existing PC-safe member writes. |
| `func_8002EA50` | 64 / 2225, 1096/1088 | Common vector store and counted spawn cursor each => 64 / 2225, 1096/1088. | `p2by8o72` | FUNCTIONAL. Absolute addressing for `Pool_player_in_use` is outside Q35. That lever stops at the D1 decision gate. |
| `func_800289A0` | 133 / 6233, 1076/1088 | Scaled depth bound with named scratchpad slots => 134 / 5833, 1076/1088. | `p2bybwsy` | FUNCTIONAL. Stock has the fewest differing lines. |
| `func_80029608` | 147 / 4417, 1052/1072 | Post-tested triangle and quad loops => 146 / 4397, 1052/1072. Guard the projection loop and name the CLUT word => 142 / 5232, 1048/1072. Typed triplet destinations and typed texture records tied the start. | `p2cjzkft` | FUNCTIONAL. The link constants and face loops still differ. |
| `func_8003AD14` | 50 / 1002, 1088/1068 | Read the two request bytes early => 35 / 682, 1080/1068. The OR condition tied it. Typed index-record writes, cursor and shifted-selector forms also measured. | `p2by2wu0` | FUNCTIONAL. One target halfword read spans the distinct `Stage_downtown_setup_request` and `Stage_city_hall_setup_request` byte objects. Q34 keeps them distinct. |
| `func_8001AEF0` | 19 / 235, 1028/1024 | Read the reverb address once => 13 / 110, 1024/1024, with remaining differences in the voice loop. Bounded slot and byte-cursor forms also measured. | `p2bxx54m` | FUNCTIONAL. Keep voice access within the 32-byte owner. |
| `func_8002AEE4` | 151 / 3201, 996/996 | Single-triangle face loop => 123 / 2781, 988/996. Named constant packet lengths in that loop => 120 / 3036, 992/996. | `p2by91lg` | FUNCTIONAL. Face-loop allocation and packet stores still differ. |

## Promotion and remaining leads

The debug-text drawer reaches its cursor and queue end with absolute addressing in the original. The Q35 amendment in [the compiler log](../compiler.md) changes those two symbols in this unit only. The normal linked comparison matches before and after naming. The full PS1 disc check covers the neighbouring functions and data. The PC fixture passed 718 checks at the naming commit.

The mixer's original voice walk puts one cursor at byte 4 of the 32-byte slot table, reads mode at offset -2 and sequence at offset 0, then advances it by 8. The last advance would leave a C pointer at byte 36. A guarded byte cursor and bounded byte indexes were measured. Exploratory integer-address cursor variants gave 11 / 105 and 7 / 445, both 1024/1024, but use a pointer–address round trip to steer allocation. The reverb snapshot is the starting point for a future bounded voice-loop form.

The follow-up indexed mixer walk started the slot byte index at 4 and used an interior sequence view. Its best linked result was 16 / 395 at 1020/1024. The stage follow-up measured 80 combinations of separate request-byte reads, table initialization, and record walks. The best tied the earlier separate-byte result at 35 / 682 and 1080/1068. Keeping the request bytes distinct and changing the ordering of their reads did not reproduce the original halfword read.

The later mixer follow-up measured 72 combinations of access, mode and sequence representations. The best score was 17 / 510 at 1032/1024. The 35 map clamp and column forms and 23 slope, quadrant and tile-walk forms both stopped at 110 / 1932 and 1708/1700. The column-store form in the table is still the closest by score. The single-call angle trials were diagnostic because the existing `ABS` macro may evaluate the trig call twice.

Packet-tag diagnostics isolated part of the two renderers' allocation gap. Expanding the tag operation with a parked link mask gave 246 / 5274 at 1684/1744 for `func_8002C0C4` and 83 / 1191 at 996/996 for `func_8002AEE4`. The diagnostics write the tag words directly, which falls outside C6. The table reports the measurements through the packet helpers.

The stage request halfword across two separately declared objects and the MATRIX pad write each need a ruling or a supported representation before a byte match could be promoted. The ring and render rows retain instruction scheduling and allocation differences. Unsuccessful scratch variants were restored.
