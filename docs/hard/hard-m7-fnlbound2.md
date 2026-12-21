# Player weapon-byte bound audit (m7-fnlbound2 r1)

Audit BASE is `1bf1f805f093da198ac75f2fa238b1005bfd69b4`. This follows the
[fnlbound1 writer inventory](hard-m7-fnlbound1.md). The audit used static code,
assembly and extracted US records. No gameplay or synthetic state injection was run.

| Player_work byte | Enhancement selection | Shell lookup | Verdict |
|---|---|---|---|
| +0x51E, 0x800B56CE (slot 5, byte 2) | bank 4, column 2 | `Shl05_initialize_shot` (616 B) | NOT PROVED. Need guard ownership in support and the shared answer-swap predecessor bounds below. |
| +0x53C, 0x800B56EC (slot 9, byte 0) | bank 8, column 0 | `Shl09_update_attachment_matrix` (732 B) | NOT PROVED. Same two obligations, with the bank-8 price row and its own target offsets. |

There is no demonstrated in-game result outside 0..7. Both functions stay FUNCTIONAL.

## Enhancement purchase

The support menu mapping at `D_801DC0C8`
(`asm/us/ovl/support/data/data.data.s:235–254`) maps positions 4 and 8
to weapon slots 5 and 9. The cursor loads the selected position into the text
bank (`src/ovl/support/support_screen.c:807–849`, `src/main/collide_moji_hud.c:8703–8705`).
For nonzero bank, D4 reads the signed value at `0x800B56AC + 8*bank + column`
and the unsigned halfword at `0x8008D8EC + 40*bank + 8*column + 2*level`.
Both the first and current halfword must be nonzero for D4 to set
`D_80098A58 & 0x20000` (`collide_moji_hud.c:7136–7167`). The separate
selected columns have prices `14, 50, 0, 0` (bank 4/column 2 at
0x8008D99C) and `40, 80, 0, 0` (bank 8/column 0 at 0x8008DA2C), before
multiplication by ten. Thus both authorize an increment at levels 0 and 1,
and both clear the bit at level 2, provided that the accept uses this D4.

`SUPPORT.BIN` and `SUPPORT2.BIN` contain identical type-0
`STFF_FD.MSG` payloads (chunk header at file +0x4A000, destination 0x801E4000).
Offsets below are from the message payload, using its little-endian u16 entry
table. Column 2 uses entry 0x9C, which calls D4 at +0x414A with column 2 and
branches to 0xA6/0xA5/0xA9 (no offer, maxed, payable). Column 0 uses entry
0x99, which calls D4 at +0x40C0 with column 0 and branches to 0xA6/0xA5/0xA4.
Those four labels return via opcode 0x91 at +0x42E2, +0x42CC, +0x436E and
+0x42BF respectively. The arms contain text and formatting, with a D3 price
placeholder in the payable arms. The start-of-purchase entry 0x86 at +0x3C32
opens a two-option choice whose 97 is at +0x3C6B. The ordinary simultaneous
entries 0x84 (slot 1, +0x3BC8) and 2 (slot 3, +0x0282) contain no D4, D9
or E2. The 0xE2 byte in slot 1's earlier entry 0x82 at +0x3B08 is a 9C
scene-flag operand. That 9C can branch to entry 0x6B, so the local entry
inspection alone does not certify all earlier slot-1 execution.

The game runs pad handling, the thread slots, then `Moji_run_windows`
(`src/main/game.c:165–184`). Step 4 enters step 5 with column 0 and a forced
refresh. On a movement or forced refresh, step 5 calls `Moji_stop_slot(0)`
before opening the new column and before testing buy input
(`support/support_screen.c:875–943,1590–1649`). The stop clears the shared bit with
mask `0xBFC1FFFF`. The start initializes the cursor and sets the open flags,
without setting bit 17 (`collide_moji_hud.c:4714–4777,4803–4814`). This
excludes reuse of a previous column's bit on the movement frame, including a
failed start. On normal later frames the parser's mask preserves bit 17
(`collide_moji_hud.c:4858–4862`).

On sufficient funds, step 5 stops slot 0, opens 0x86, latches the price,
selects answer 3 and proceeds to step 7, stopping slot 1. Step 7 requires
the slot-0 open bit to clear with answer byte zero, then advances to step 8.
Steps 7 and 8 run the list frame without calling the selection/column input
routines. Step 8 increments the target once and advances to step 9. A
rejected confirmation or return to step 5 requests another forced refresh
(`support/support_screen.c:927–949,1625–1690`). Affordability
(`src/main/weapon_attacks.c:378`) alone does not reject a zero price.

**Missing for both targets.** Before every accept, show that the only writer
which can set bit 17 since the last refresh is the D4 for that selection
and column. D9 copies bit 27 into bit 17 and E2 ORs `0x28000`
(`collide_moji_hud.c:7283–7305,7640–7674`). The ordinary active messages
checked above exclude those competing writes along the decoded path. The
remaining edge to check is which earlier or background text can still run
when a start is refused (start returns 0 on bit 22 or `Frame_skip_scene_draw[0]`)
or a co-active window branches. This is an ownership gap, with no demonstrated
buy at a zero-price level.

## Answer-list swaps

The logical lists start at 0x800B5600 (3 bytes) and 0x800B5604 (32 bytes).
For +0x51E the offsets are 206 and 202, respectively. For +0x53C they are
236 and 232. E4 and EC can copy a full byte to either operand; the store
itself adds no value bound.

| E4 operation | INCLUDE_ASM evidence (`asm/us/main/nonmatchings/collide_moji_hud/Moji_cmd_E4_answer_swap.s`) | C evidence (`src/main/collide_moji_hud.c`) |
|---|---|---|
| Preliminary pad word | Lines 30–49, 0x8005992C–0x80059978. Signed `lb` of slot 1 and slot 2 cursors; unsigned `lbu` of scroll and list values; the second list value is shifted eight bits. | 7702–7704, `Moji_scenario_short_list[slot1.b71]` and `Moji_scenario_list[scroll + slot2.b71]`. |
| Confirm addresses and order | Lines 75–93, 0x800599DC–0x80059A24. Sign-extend current cursor with `lb`, add unsigned scroll and list-4 base. Read answer byte 1 via `lbu` at 0x80098B2D; load old list-4 byte and replacement list-0 byte. `sb` replacement to list 4, reload answer byte 1, then `sb` old byte to list 0 and call `Buster_levels_rebuild`. | 7714–7718, same arithmetic, byte widths, order and second answer-byte read. |

E4 waits or cancels without storing a list byte. The main window pass clears
the answer word and packs the signed cursor of slots 0 through 3 in order,
even for inactive slots (`collide_moji_hud.c:4858–4862,4963–4965`;
`Moji_run_windows.s:451–458`, 0x800541F4–0x80054210). When E4 runs in
slot 2, byte 1 reflects slot 1 if slot 0's cursor is nonnegative. A negative
slot-0 cursor sign-fills byte 1 with 0xFF. For a target alias through E4's
list-0 store, slot 0 must therefore have been nonnegative and slot 1 must
have contributed 206 (signed -50) or 236 (signed -20). The earlier signed
slot-1 read alone cannot use these positive offsets.

EC initializes the mark to 0xFF and loads its cursor from the remembered
cursor byte. First confirm saves the low eight bits of signed cursor plus
unsigned scroll. Second confirm writes both the current sum's list position and
the saved mark's list position. Cancel clears the mark without a list store
(`collide_moji_hud.c:8009–8048`). Both confirms need the bound, including the
conversion on the first. There is no extent check on the second.

`SUB_KEY.BIN` and `SUB_WPN.BIN` contain identical type-0
`STFF_FE.MSG` payloads (header +0x8800, destination 0x801F2000;
`src/main/start_menu.c:708–720,855–870`). The relevant decoded route:

- Entry 0x1D (+0x0742) uses AC to zero scroll and the remembered cursor bytes
  of slots 1 and 2, then branches to 0x1E. The AC variable map is
  `asm/us/main/data/data.data.s:22087–22125`: 0x0F is scroll, 0x11 and 0x1E
  are the two saved cursors, and 0x1A is the scroll limit.
- Entry 0x22 (+0x0830) requests slot 1/entry 0x23 and slot 2/entry 0x26.
  On 0x23's fallthrough past the 9C test of flag 0x0526, three D7 entries
  precede E2 at +0x0881, which can request slot 2/entry 0x24. The other
  9C edge goes to entry 7. Entry 0x24 reaches E4 at +0x0948. Entry
  0x28 starts slot 2/entry 0x26 and can request slot 2/entry 0x27,
  which reaches EC at +0x0AB4.
- Entries 0x24 and 0x27 set limit 0x12 (18). Each has fourteen DD items,
  with encoded directional destinations within 0..13. DD moves vertical
  scroll in steps of two at the edges, subtracting only when nonzero and
  adding only below the limit (`collide_moji_hud.c:7414–7514`). Starting
  at zero and using only these updates gives even scroll 0..18. With a
  valid saved cursor on entry and only these transitions, cursor 0..13
  gives current sum 0..31, including the EC mark. The three-item slot-1
  choice gives the intended E4 answer index 0..2 if the remembered value
  is in range and slot 0 contributes without sign-fill.

I scanned the 55 distinct type-0 DAT message payloads for E4/EC bytes
followed by plausible window operands. The candidates outside
`STFF_FE.MSG` were operand hits: the low flag bytes of 9C and 9A in entry
0xF3 (ST03_06 and STFF_FD) and entry 2 (STFF_FF). The resident script
area at 0x8008AF48..0x8008CACC has one EC byte, the 97 choice operand at
0x8008C95E (`asm/us/main/data/data.data.s:20993`), and no E4. This is
candidate triage by raw bytes and operand shape. It supplies no proof of
the full live-slot or entry-predecessor invariants.

**Missing for both targets.** Trace all predecessors of 0x24/0x27 to show
the previous owner of the shared scroll and the retained cursor bytes
cannot supply values outside the decoded route's bounds. Window start
resets the active cursor (+0x71) and retains +0x79
(`collide_moji_hud.c:4714–4777`); E4, EC and choice handlers can restore
the retained value. Also account for the live or inactive slot-0 cursor
and slot-1 packing on E4's frame. A target-specific exclusion is enough
if it excludes 202/232 for both list-4 stores, including EC's low-byte
mark, and 206/236 for E4 list 0.

## CD chunk destinations

I walked all 205 extracted US `extract/us/disc/CDDATA/DAT/*.BIN` files
with `tools/mmlarc.py:132–157`: 3,737 records and 205 sentinels. I checked
the following half-open CPU write intervals against **both** target addresses.
All tested intervals were in PS1 main RAM and had zero overlaps. The
bounding envelopes in the table include gaps between individual copies.

| Header type and CPU-copy case | Copies considered | CPU destination envelope |
|---|---:|---|
| 0, raw data | 568 | [0x800D8800, 0x801F6EF4) |
| 1, palette branch | 1,819 | [0x800AD168, 0x800B1168) |
| 4, palette branch | 9 | [0x800AF188, 0x800B0D88) |
| 5, VAB header | 182 | [0x8014B000, 0x801528A0) |
| 8, sequence | 75 | [0x8013B000, 0x8014AE94) |
| 9, palette branch | 953 | [0x800AD168, 0x800B1068) |
| 3 and 10 | 0 | Observed GPU image paths |
| 2, 6 and 7 | 0 | No extracted records of these types |

To reproduce, take word 3 as `header.param` and words 4–6 as
`header.unknown_fields[:3]`. In `Cd_state_read_chunks`
(`src/main/cd_loader.c:2607–2860`), type 0 copies `header.size`
at word 3, including the byte tail. Type 5 copies word 6 bytes to
`VAB_AREA + word3 * 0x1820`, when enabled. Here `r = w + 7` and
`r[-2]` is loaded from word 6. All 182 lengths were positive multiples of
four within the payload, with slots 0..4. The remaining body goes to the
SPU. Sequence types 7/8 copy `header.size` bytes to `SEQ_AREA + word5/6`
respectively when enabled. Type-8 slots were 0 or 3. Include all optional
copies for an upper bound. The bases are in `include/memmap.h:165–166`.

For type 1 take the CPU branch for unsigned word 3 below 0x140. For types
4/9/10 take it below 0x100. With `x = word3`, `y = word4` and
`k = y + ((y & 0x100) >> 4) - 0xF0 - (y & 0x100)`, the CPU destination
starts at `0x800AD168 + 2*(x + 256*k)`. The copy length is
`16 * max(1, 2*((word5 * word6) >> 4))` (the block routine copies at least
one block). The other image paths copy to VRAM. Record state, VAB/sequence
slot bookkeeping and the ring buffer use other addresses
(`cd_loader.c:2596–2739`). These results exclude aliases from loaded
records in the extracted US DAT set. They cover the existing payloads and
lengths, within the game's normal chunk-loader use.

## Initialization and save induction

`Pool_reset_actor_pools` clears both bytes when it resets player work
(`src/main/model_tables.c:823–833`). The defaults branch of
`Actor_stage_reset` calls `Player_reset_weapon_slots`, which explicitly
zeros each weapon slot's bytes 0 and 2
(`src/main/actor_actions.c:127–142`, `src/main/camera.c:35–47`).
The restore branch copies eight 32-byte blocks from image +0x22C to
actor +0x4F4. `Save_image_build` copies that same range in reverse
(`actor_actions.c:156–159`, `src/main/memcard_save.c:696–699`).
Thus the two save bytes are +0x256 and +0x274 and carry their values
unchanged. The charge refill writes at slot +6/+7
(`camera.c:55–61`).

Given guard ownership and the swap exclusions above, the induction for
game-written saves starts at 0. Enhancement changes 0 to 1 or 1 to 2.
At 2 the guard prevents an increment. Save creation copies that range to
the image, and restore copies it back. The inspected DAT records and the
other writers excluded in fnlbound1 preserve the invariant. The remaining
guard and swap gaps leave this argument conditional for both bytes.
