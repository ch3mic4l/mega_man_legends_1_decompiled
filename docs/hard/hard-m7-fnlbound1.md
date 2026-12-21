# Player weapon-byte bound audit (m7-fnlbound1 r1)

Audit BASE: `18fc58e72a66087277fb1031ae16114ed0a675f1` (master merged first).
Both verdicts are **NOT PROVED**. No reachable value outside 0..7 was demonstrated.
The two shell functions stay FUNCTIONAL; this audit changes no game source, declarations or tiers.

## Identity and writer inventory

`Player_work` / `D_800B51B0` is 0x800B51B0. The weapon records begin at +0x4F4,
with sixteen eight-byte slots (`camera.c:17-47`). Thus:

| Byte | Absolute address | Slot/column | Meaning supported by existing readers |
|---|---|---|---|
| +0x51E | 0x800B56CE | slot 5, byte 2 | slot 5 range level (`Weapon_get_slot_range`); Shl05 shot scale selector |
| +0x53C | 0x800B56EC | slot 9, byte 0 | slot 9 hit level (`Weapon_get_slot_hit_value`); Shl09 attachment/contact selector |

The following table applies separately to **both** bytes. Potential indirect writers are
included rather than silently excluded on the assumption that their indices are valid.

| Writer / address evidence | Store covering +0x51E / +0x53C | Value range and result |
|---|---|---|
| Main BSS, `asm/us/main/data/88958.bss.s` target labels | initial zero storage | 0; initialization only, not a cap on later stores |
| `Pool_reset_actor_pools`, `model_tables.c:827` | with_players != 0: `Memory_range_zero(Player_work, Player_work+0xBE4)` clears both complete 0x5F4-byte records, inclusive last word | 0 for both. Slot-number stores afterward affect only +1. |
| `Player_reset_weapon_slots`, `camera.c:35-47`, called by `Actor_stage_reset` on defaults | sixteen slots: byte 0 and byte 2 each assigned 0 (other leading bytes also zeroed) | 0 for both. The halfword charge initialization at slot+6 does not overlap. |
| `Actor_stage_reset`, `actor_actions.c:158`, restore branch | `func_800176DC(save_image+0x22C, actor+0x4F4, 8)`; eight 32-byte blocks, through +0x5F3 | source save bytes +0x256 and +0x274 respectively, copied unchanged with no validation. Under the brief's game-written-save assumption, inherits all game writers' ranges, not an independent arbitrary-input counterexample. |
| `Support_roll_enhance_weapon`, `support/support_screen.c:1668`, step 8 | byte at `D_800B56A4 + (D_801DC0C8[selection]<<3) + column` incremented | unsigned byte increment modulo 256, no local clamp. Targets are selection 4/column 2 and selection 8/column 0. **Open guard**, detailed below. |
| `Moji_cmd_E4_answer_swap`, `collide_moji_hud.c:7714-7717` (INCLUDE_ASM twin comparison still required; see closure work) | exchange `Moji_scenario_list[(s8)slot->b71 + Moji_list_scroll]` with `Moji_scenario_short_list[answer byte 1]` | copied byte, locally 0..255 (signed consumers -128..127). Intended lists are 32 and 3 bytes. No local extent check; script/cursor bounds remain open. First target offsets from list4 are 0xCA/0xE8, from list0 0xCE/0xEC. These offsets are representable by the operands, not shown reachable. |
| `Moji_cmd_EC_swap_answers`, `collide_moji_hud.c:8032-8038` | exchange `Moji_scenario_list[(s8)slot->b71 + Moji_list_scroll]` with `Moji_scenario_list[Moji_answer_marked_index]` | copied byte, locally 0..255. Marked index is a byte, with 0xFF sentinel. Offsets 0xCA/0xE8 are representable non-sentinels. **Open script/cursor bound**, not an actual bad-route demonstration. |
| `Cd_state_read_chunks`, `cd_loader.c:2748,2804,2823,2846` | 0x40 blocks (0x800 bytes) to request/stream-record destinations `w[2]`, `r[-1]`, `w[4]`, `w[5]` | arbitrary copied file bytes if a destination interval covers a target. No target destination found in direct player references; a whole-program destination/length proof was not established. Shared destination-aliasing caveat for both bytes; not a target-specific verdict-moving writer proof. |

`Save_image_build` (`memcard_save.c:699`) copies player +0x4F4..+0x5F3
to image +0x22C..+0x32B. It writes the image, not Player_work. Both save offsets
above follow from 0x22C + (target_offset - 0x4F4); the restore therefore does
not strengthen an induction whose increment or script writers are still open.

## Enhancement guard: useful evidence, insufficient closure

The extracted support mapping at `D_801DC0C8` has sixteen signed-halfword figures:
0, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 0.
`Support_roll_enhance_choice` wraps column into 0..4; list movement wraps selection
into 0..12. The two selected price rows, read from byte-identical linked main data,
are:

| Target | Price halfwords (before x10) | Address | Gauge widths at corresponding four entries |
|---|---|---|---|
| +0x51E, bank 4 / column 2 | 14, 50, 0, 0 | 0x8008D99C | 24, 32, 40, 0 at 0x8008D840 |
| +0x53C, bank 8 / column 0 | 40, 80, 0, 0 | 0x8008DA2C | 40, 56, 72, 0 at 0x8008D888 |

`Moji_cmd_D4_call_by_weapon_row` (`collide_moji_hud.c:7136-7167`) clears
`D_80098A58 & 0x20000` when the current price halfword is zero, otherwise sets it.
Its bank-nonzero pick base is `D_800B56AC + bank*8 + entry`, agreeing with slot
5/9 at banks 4/8. Starting at zero, **if each accepted enhancement uses this
guard for the same bank/column/current level**, levels 0 and 1 can increment;
level 2 cannot. This would prove 0..2, hence 0..7.

That conditional is not a proof of the actual state machine. Choice step 5 reads a
shared bit and changes text asynchronously; answer 3 advances to step 7, then
step 8 increments after text completion. `Moji_cmd_D9_choice_answer`
(`collide_moji_hud.c:7291-7295`) also sets/clears that same bit from bit 27, without
checking a weapon price. Closure needs the actual SUPPORT_TEXT entry/call paths
(including 0x99/0x9C, 0x86 and 0x84), per-frame parser/support ordering, bit lifetime
across column changes and all windows, and stable bank/column through step 8.
No complete script control-flow or frame-order argument was obtained here.
Neither the price-zero rows nor an isolated fixture with an injected step-8 state
proves reachability or safety. In particular, do not infer DISPROVED by injecting
level 7 and observing an increment to 8.

The two list-swap writers additionally require real-script bounds:
`0 <= (s8)b71 + Moji_list_scroll < 32`, marked index <32, and E4's answer index <3.
Showing those inequalities for every activating message would exclude their
overlap with both targets. This audit does not substitute their intended list
sizes for that argument.

## Other candidate stores and exclusions

`Buster_levels_rebuild` (`start_menu.c:1273`) caps +0x4FC..+0x4FF at 7;
it never writes these slot-5/9 bytes. Its cap cannot be borrowed for them.
`Player_refill_selected_weapon`, `Player_start_hit_effect` and charge refills
store halfwords at slot+6/+7; for integral eight-byte slot indices those lanes
cannot overlap byte 0 or 2, even without a slot-bound assumption.

Sce flag set/clear accesses the bitmap at 0x800BE378, above both targets, using
unsigned flag>>3; these are not player weapon stores. Flag list maintenance
uses bounded scans (32 entries at 0x800B5604, 3 at 0x800B5600). Their generic Moji
list exchanges are accounted for separately above. Scene camera opcodes in
`scene_script.c:549-669` write fixed camera/scene offsets; `Scene_step_script_record`
updates selector counters and its script cursor, not player-tail data.

Moji AC variable-set and AD toggle store through `Moji_variable_addresses`. Conservatively
reading **all 256 byte-addressable table words**, beyond its declared logical
extent, found zero pointers to either target and zero into weapon slots
0x800B56A4..0x800B5723. Thus those two opcode families do not directly select a
target from the extracted table. This does not bound E4/EC or prove immutable
data under arbitrary memory corruption.

The asm sweep includes all units, not just remaining INCLUDE_ASM functions.
Direct target loads were in Shl05/Shl09. Candidate stores to player aliases
were outside the target bytes. Large constant-offset stores included
`Player_start_hit_effect` +0x4FA (charge lane), `Shl04_update_follow` +0x51A
(shell record), and `St05_step_dash_to_point_face_player` +0x508/+0x50A/+0x50C/
+0x52F (stage record). None directly covers +0x51E/+0x53C of Player_work.
This text search is **not** a computed-pointer alias proof: adjusted bases,
copy destinations and script-derived subscripts need provenance. The open
families in the writer table are not certified absent merely because a literal
offset search found no direct `sb` to the target symbol.

Other bulk-copy candidates have fixed destinations in palette RAM, stage/model
work, scratchpad, save images or actor/effect subrecords. Pool resets enumerate
their own extents; the only reset extent containing Player_work is listed above.
General CD record destinations remain explicitly open rather than assumed safe.

`Stage_copy_halfwords` (`stage_sounds.c:267`) is another table-driven copy,
not a weapon-level store for the extracted stage table: all 31 records at
0x80089248 (`STAGE_COUNT = 0x1F`) have positive counts and zero target overlaps.
Their destination starts lie in 0x800981A0..0x80098324 or at 0x80099B58;
copy lengths range from 4 to 36 bytes. This exclusion assumes the real stage
index remains within those 31 records; it does not certify an arbitrary injected index.

## Indexing readers

| Byte | Reader | Index use |
|---|---|---|
| +0x51E | `Shl05_initialize_shot`, `shl_05/landing_shot.c:109-111` | signed index into eight `D_80089C6C` rows; scale used on all three velocity axes |
| +0x51E | `Weapon_get_slot_range`, `camera.c:78` | slot 5: signed level selects halfword 2 of eight-byte rows in `Weapon_slot_stat_tables[5]`; Shl05 calls this helper too |
| +0x53C | `Shl09_update_attachment_matrix`, `shl_09/attached_effect.c:345` | signed index into eight attachment offset, scale and radius rows |
| +0x53C | `Shl09_register_forward_span`, `shl_09/attached_effect.c:417` | signed index into `Shl09_forward_radii`; also calls hit-value helper with slot 9 |
| +0x53C | `Shl09_register_flying_collision`, `shl_09/attached_effect.c:441-443` | unsigned load explicitly reinterpreted as s8 for `Shl09_flying_contact_values` |
| +0x53C | `Weapon_get_slot_hit_value`, `camera.c:66` | slot 9: signed level selects halfword 0 of eight-byte rows in `Weapon_slot_stat_tables[9]` |
| both | `Start_load_bar_targets`, `start_menu.c:1420-1444` | selected slot's byte 2/0 indexes four-entry gauge columns |
| both | `Support_draw_weapon_list`, `support/support_screen.c:1115,1163` | current and next-level gauge columns, signed current read / unsigned preview read |
| both | `Support_roll_enhance_choice`, `support/support_screen.c:900-901` | unsigned current byte selects price halfword |
| +0x53C | `Support_roll_enhance_weapon_cursor`, `support/support_screen.c:844` | slot 9/menu position 8: unsigned byte 0 selects initial price |
| both | `Moji_cmd_D1_patch_weapon_text`, `collide_moji_hud.c:7105-7131` | signed current byte selects price halfword and level glyph |
| both | `Moji_cmd_D4_call_by_weapon_row`, `collide_moji_hud.c:7136-7167` | signed current byte selects price halfword and script branch |

The E4/EC exchanges also read the targets if their indices escape the intended
lists; they are open alias cases in the writer table, not established gameplay
readers. Wider save copies read the bytes without using them as indices.
The table above inventories identified direct and slot/table-mediated indexing
readers; unresolved computed aliases prevent a claim of whole-program completeness.

## Reproduction and census

Scratch scripts/candidate outputs lived at `~/.cache/mml-tmp/fnlbound1` and are
removed on task completion. Repeat from BASE or this task's tip (game sources
unchanged). `audit.py` traversed `src/main/*.c` and `src/ovl/**/*.c`: **226 C files,
5,335 candidate lines**. Line predicate (Python raw regex):

```text
D_800B5[1-7][0-9A-Fa-f]{2}|\bPlayer_work\b|f4F4|f53C|0x(?:4[Ff][4-9A-Fa-f]|5[0-6][0-9A-Fa-f]|57[0-4])\b|PlayerSlot|memcpy|memmove|bzero|Memory_.*(?:copy|clear|zero)|func_800176DC|func_800176B4|Moji_variable_addresses
```

For each `asm/us/**/*.s` except paths containing `/data/`, match instruction rows
with `\*/\s+(\w+)\s+(.*)`: **380 files, 86,048 instructions**;
**28,272** opcodes in `lb lbu lh lhu lw sb sh sw swl swr`.
Select operands containing `D_800B5[1-7][0-9A-Fa-f]{2}`, or those memory opcodes
with `\b0x(?:4[Ff][4-9A-Fa-f]|5[0-6][0-9A-Fa-f]|57[0-4])\(`:
**545 asm candidate lines**. Inspect function context and base provenance,
not file-offset comments. Include `swl/swr` and wider covering stores, not just `sb`.
Supplement with these searches (and follow callees / typed views):

```sh
rg -n 'D_800B56|f53C|f51E|w4F4|PlayerSlot' src/main src/ovl
rg -n 'D_800B51B0|Player_work|PL_WORK' src/main src/ovl
rg -n 'memcpy|memmove|memset|bzero|Memory_|func_800176DC|Stage_copy_halfwords' src/main src/ovl
rg -n 'Moji_variable_addresses|D_800B560[04]|20000|FFFDFFFF' src/main/collide_moji_hud.c
```

Extract figures with pyelftools from `build/us/main.elf` and
`build/us/ovl/support.elf`, section-relative address slices (exclude SHT_NOBITS).
Use little-endian `struct.unpack('<4H', slice(addr,8))` for prices at
`0x8008D8EC + bank*40 + column*8`; gauge four bytes at
`0x8008D7E8 + bank*20 + column*4`; support map `<16h` at 0x801DC0C8.
For the Moji exclusion read `<256I` at 0x8008D0D4 and compare each value against
the targets and the slot interval. `make check` confirms these linked data
match expected game data. Only figures and analysis are committed, no extracted
binary, script byte dump or game assets.
For stage-copy exclusions, decode 31 `<iII` records at 0x80089248 and test each
positive-count interval `[dst, dst + 2*count)` against both target addresses.

## Verdict and closure work

| Byte | Verdict | Exact work needed to change verdict |
|---|---|---|
| +0x51E | NOT PROVED | Close the step-8 enhancement bank-4/column-2 guard lifetime and E4/EC list bounds. CD destination aliasing remains a shared caveat. Then initialization/save induction can establish the conditional 0..2 range. |
| +0x53C | NOT PROVED | Same step-8 guard-lifetime and E4/EC bounds obligations, enhancement bank-8/column-0; same shared CD destination-aliasing caveat. Neither the unrelated Buster cap nor the zero-price entries alone establishes a bound. |

The `Moji_cmd_E4_answer_swap.s` INCLUDE_ASM twin has not been compared in this
wording-only follow-up. Compare its address arithmetic, access widths and swap
order against the C before closing the E4 bounds obligation.

No runtime route was run: optional sampled maxima would not close these static
writer and control-flow gaps. No evidence justifies DISPROVED or a promotion.

## Follow-up in m7-fnlbound2 r1

The [follow-up audit](hard-m7-fnlbound2.md) compared the E4 assembly and C
and found zero target overlaps in the extracted US DAT records. It ruled out
same-frame reuse of the prior enhancement column's guard. Both bytes remain
**NOT PROVED**. The follow-up records the outstanding shared-window guard
ownership and answer-list predecessor bounds for each target.
