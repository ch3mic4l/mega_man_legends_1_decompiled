#!/usr/bin/env python3
"""Forge a survey save from an existing valid card; never evidence of a playable route.

story_card.py INPUT OUTPUT --chapter N [--set-flag N ...] [--clear-flag N ...]
    [--player-byte OFFSET=VALUE ...] [--equipment PRESET [--exe ROCK_NEO.EXE]] [--mark-forged]

OUTPUT is a new file below build/. Only one BASLUS-00603 save may be present unless
--name selects it. The stage/entry/position come from pc_game's --save-* forger.
Chapter is saved at image +0x196/+0x197 (Game_work +0x52/+0x53). Continue
then copies the pending +0x53 to current +0x52 (Game_entry_state). Sce_flag occupies
image +0x380..0x47f. Flag operations model func_8001DA8C / Sce_flag_clear, including
inventory lists and dependent flags. --player-byte addresses only the explicitly
saved selector bytes, by Player_work offset; their names/meanings are not guessed.
These facts are from src/main/game_80064060.c and game_80017618.c, not an external
save format. No stage, chapter, item or equipment combination is certified valid.

--equipment PRESET forges a named loadout the way the game's own code sets it (docs/pc-ahead.md,
"Equipment fields"): buster parts owned (flags 0x500..0x51F) and equipped (Player_work +0x450),
the buster's four levels rebuilt as Buster_levels_rebuild does from the parts table read out of the
user's own ROCK_NEO.EXE (never stored here), the life-gauge item (shop item 0x23: +16 to the
maximum, Moji_cmd_BD_apply_shop_price) and the damage-cut setting (flags 0x53A..0x53C, START-screen choice 4,
Start_choice_toggle_setting) and a special weapon (flag 0x4C0 + slot, its levels and full energy from the slot
tables Weapon_slot_stat_tables in the same executable, chosen, armed and allowed). The lake preset also
owns and enables Jump Booster (flag 0x521, Player_work +0x16B bit 0); the jump-springs preset owns
and enables only that (saved at image +0x1D5), preserving the other settings, and needs no executable
table. The result is a forged card: it does not show that a live route has the loadout.
"""
import argparse
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import buildpath
import savesum_check as sums

ROOT = Path(__file__).resolve().parents[2]
MAIN_EXE = ROOT / "extract/us/disc/ROCK_NEO.EXE"
PARTS_TABLE = 0x8008FE60   # 32 rows of 8 bytes, row = part flag - 0x500; bytes +4..+7 the four levels (Buster_levels_rebuild)
EQUIPPED = 0x208           # image offset of Player_work +0x450: the equipped parts (part flag - 0x4FF; 0 = empty)
BUSTER_LEVELS = 0x234      # image offset of Player_work +0x4FC..+0x4FF: slot 1 (the buster) of the 16 eight-byte slots at +0x4F4
LIFE, LIFE_MAX = 0x1CC, 0x1CE   # image offsets of Player_work +0x6E / +0xB0; the load sets both from +0x1CE (Actor_stage_reset)
DAMAGE_CUT = 0x1D6         # image offset of Player_work +0x16C: Player_hit_react cuts damage by damage * n / 4
THIRD_SLOT = 0x526         # Buster_levels_rebuild sums three equipped parts when this flag is set, else two
LIFE_ITEM = 0x523          # shop item 0x23 (Moji_cmd_BD_apply_shop_price): the life maximum +16, then flag 0x500 | item
SLOT_TABLES = 0x80089EAC   # 16 words: slot k's table of 8 four-halfword rows (Player_reset_weapon_slots .. Weapon_get_attack_frame_offset)
SLOTS = 0x22C              # image offset of Player_work +0x4F4: 16 slots of 8 bytes (four levels, pad, s16 energy at +6)
SPECIAL_SLOT, SPECIAL_ON, SPECIAL_ARMED, SPECIAL_ALLOWED = 0x1DA, 0x1D8, 0x1DF, 0x1DE   # Player_work +0x172, +0x170, +0x44F, +0x44E
# Named loadouts: game facts only (flag numbers, slot order), no table values. Each is forged, not a route's measured state.
EQUIPMENT = {
    # m7-segroute10: Roll development (SUPPORT, STFF_FD.MSG entry 0x33) grants
    # 0x521 through Moji_cmd_9A_sce_flag_set; Start_choice_toggle_setting enables the setting.
    # Actor_action_jump / func_8003DC5C use bit 0 for the stronger jump.
    "jump-springs": {"parts": (), "jump_booster": True},
    # m7-segroute6: a late loadout for the Main Gate fight (st1a arena 15): attack parts 0x502 and 0x505 plus 0x514 in the
    # third slot, the life-gauge item, the damage cut on with all three of its flags, and special weapon slot 13 (shl_0d) at
    # levels 3/3/3/0, armed.
    "maingate": {"parts": (0x502, 0x505, 0x514), "third_slot": True, "life_item": True, "damage_cut": (0x53A, 0x53B, 0x53C),
                 "special": (13, (3, 3, 3, 0))},
    # m7-pcplay15: the uptown attack's boss (st05 area 1, life 4096) from the attack card: maingate's three parts, the life-gauge
    # item and the damage cut, with no special weapon (none is armed on the New Game route). The New Game loadout reaches the
    # boss with 24 of 80 and dies there (docs/pc-playthrough.md, P18).
    "uptown": {"parts": (0x502, 0x505, 0x514), "third_slot": True, "life_item": True, "damage_cut": (0x53A, 0x53B, 0x53C)},
    # m7-pcplay18: the cheapest shop-priced candidate of P22 (2,300 zenny at list price): parts 0x502 and 0x505 in two slots, the
    # life-gauge item and the damage cut's first flag only (cut 1/4). Forged to try it on the uptown boss, not an earned state.
    "earned2300": {"parts": (0x502, 0x505), "life_item": True, "damage_cut": (0x53A,)},
}
# m7-segroute11: the same forged loadout plus owned and enabled Jump Booster.
# START-screen equipment choice 3 (Start_choice_toggle_setting) toggles Player_work +0x16B bit 0;
# Actor_action_jump uses that bit to select the higher jump. No story flags are added.
EQUIPMENT["lake"] = {**EQUIPMENT["maingate"], "jump_booster": True}
# m7-segroute11: trade part 0x502 for 0x512 to sustain fire in both Lake boat
# encounters. Levels still come from the user's executable, not a forged table.
EQUIPMENT["lake_boat"] = {**EQUIPMENT["maingate"], "parts": (0x505, 0x512, 0x514)}
# m7-segroute16: both boat encounters, then the sub-gate's raised platforms.
EQUIPMENT["lake_boat_jump"] = {**EQUIPMENT["lake_boat"], "jump_booster": True}
# m7-pcplay31: lake_boat_jump without the life item 0x523 (max life 80). Lane1's connected inputs still reach
# chapter 6 with it (end HP 34); dropping the parts, the damage cut, the special weapon or the Springs loses the route.
EQUIPMENT["lake_boat_jump_nolife"] = {k: v for k, v in EQUIPMENT["lake_boat_jump"].items() if k != "life_item"}
# m7-pcplay50: the Shining Laser at 3/3/2, the highest levels Roll sells (RNG 3 is past the priced steps); the join card's
# whole release-check subtree (29 entries, to the stage-8 ending) passes with it, not with 0/0/0 (the air battle) or Splash Mine.
EQUIPMENT["lake_boat_jump_nolife"]["special"] = (13, (3, 3, 2, 0))
# m7-pcplay49: uptown without the life item 0x523, which card-forest-entrance now buys by inputs (Downtown chest 5's 0x55E sold
# at the Junk Shop for 1,280z, the Life Gauge bought for 500z at max life 80): the parts, the third slot and the damage cut stay forged.
EQUIPMENT["uptown_nolife"] = {k: v for k, v in EQUIPMENT["uptown"].items() if k != "life_item"}
PLAYER_BYTES = {0x16A: 0x1D4, 0x16B: 0x1D5, 0x16C: 0x1D6,
                0x170: 0x1D8, 0x171: 0x1D9, 0x172: 0x1DA, 0x173: 0x1DB,
                0x44C: 0x1DC, 0x44E: 0x1DE, 0x44F: 0x1DF}


def number(s):
    return int(s, 0)


def flag_value(image, n):
    return bool(image[0x380 + (n >> 3)] & (0x80 >> (n & 7)))


def clear_flag(image, n):
    image[0x380 + (n >> 3)] &= ~(0x80 >> (n & 7))
    if 0x500 <= n < 0x520:
        for start, size in ((0x20C, 32), (0x208, 3)):
            for i in range(start, start + size):
                if image[i] == n - 0x4FF:
                    image[i] = 0
                    break


def set_flag(image, n):
    image[0x380 + (n >> 3)] |= 0x80 >> (n & 7)
    if 0x500 <= n < 0x520:
        for i in range(0x20C, 0x22C):
            if image[i] == 0:
                image[i] = (n + 1) & 255
                break
    if image[0x1D6] and 0x53A <= n <= 0x53C:
        image[0x1D6] = sum(flag_value(image, f) for f in range(0x53A, 0x53D))
    if 0x500 <= n < 0x520 or 0x540 <= n < 0x544 or 0x558 <= n < 0x580:
        set_flag(image, n + 0x80)
    elif 0x520 <= n < 0x540:
        if n == 0x528:
            for f in (*range(0x582, 0x588), 0x5C1, 0x5C2):
                set_flag(image, f)
        if n in (0x53A, 0x53B, 0x53C):
            clear_flag(image, n + 0x80)
            if n != 0x53C:
                set_flag(image, n + 0x81)
        return
    for f in {0x2A: (0x580, 0x581, 0x5C3), 0x51: (0x5BA, 0x588, 0x589)}.get(n, ()):
        set_flag(image, f)


def exe_bytes(exe, addr, n):
    """`n` bytes at RAM address `addr` of the user's main executable (read at run time, never stored)."""
    sys.path.insert(0, str(ROOT / "tools"))
    import psxexe
    h = psxexe.parse_header(exe)
    off = addr - h["t_addr"]
    if off < 0 or off + n > h["t_size"]:
        raise ValueError(f"{addr:#x}..+{n:#x} is not inside this executable's text segment")
    return bytes(exe[psxexe.HEADER_SIZE + off:psxexe.HEADER_SIZE + off + n])


def parts_table(exe):
    """The 32 parts rows (8 bytes each) at PARTS_TABLE."""
    return exe_bytes(exe, PARTS_TABLE, 256)


def slot_energy(exe, slot, level):
    """Weapon_get_slot_max_charge: halfword 1 of row `level` of slot `slot`'s table (the energy the slot holds when full)."""
    table = int.from_bytes(exe_bytes(exe, SLOT_TABLES + 4 * slot, 4), "little")
    return int.from_bytes(exe_bytes(exe, table + 8 * level + 2, 2), "little", signed=True)


def rebuild_levels(image, table):
    """Buster_levels_rebuild: clear the buster's four levels, add the bytes +4..+7 of each equipped part's row (two slots, three with
    flag 0x526), and cap each signed level at 7."""
    levels = [0, 0, 0, 0]
    for n in range(3 if flag_value(image, THIRD_SLOT) else 2):
        entry = image[EQUIPPED + n]
        if entry:
            row = table[(entry - 1) * 8:(entry - 1) * 8 + 8]
            levels = [(v + (b - 256 if b > 127 else b) + 128) % 256 - 128 for v, b in zip(levels, row[4:8])]
    for k, v in enumerate(levels):
        image[BUSTER_LEVELS + k] = (7 if v >= 8 else v) & 255


def equip(image, preset, table, energy=None):
    """Apply one EQUIPMENT preset to a save image in place (`energy(slot, level)`: slot_energy on the user's executable)."""
    parts = preset["parts"]
    if not 0 <= len(parts) <= (3 if preset.get("third_slot") else 2) or any(not 0x500 <= f < 0x520 for f in parts):
        raise ValueError("a preset equips zero to two parts (three with the third slot), flags 0x500..0x51F")
    if preset.get("third_slot"):
        set_flag(image, THIRD_SLOT)
    for f in parts:
        if not flag_value(image, f):
            set_flag(image, f)      # owned: the inventory list entry and flag f + 0x80, as func_8001DA8C
    if parts:
        image[EQUIPPED:EQUIPPED + 3] = bytes(f - 0x4FF for f in parts) + bytes(3 - len(parts))
        rebuild_levels(image, table)
    if preset.get("jump_booster"):
        set_flag(image, 0x521)
        image[PLAYER_BYTES[0x16B]] |= 1
    if preset.get("life_item") and not flag_value(image, LIFE_ITEM):
        top = int.from_bytes(image[LIFE_MAX:LIFE_MAX + 2], "little") + 0x10
        image[LIFE:LIFE + 2] = image[LIFE_MAX:LIFE_MAX + 2] = top.to_bytes(2, "little")
        set_flag(image, LIFE_ITEM)
    cut = preset.get("damage_cut", ())
    if cut:
        if cut[0] != 0x53A or any(not 0x53A <= f <= 0x53C for f in cut):
            raise ValueError("the damage cut needs its owning flag 0x53A and flags only from 0x53A..0x53C")
        for f in cut:
            if not flag_value(image, f):
                set_flag(image, f)
        image[DAMAGE_CUT] = sum(flag_value(image, f) for f in range(0x53A, 0x53D))   # the setting turned on (Start_choice_toggle_setting)
    if preset.get("special"):
        slot, levels = preset["special"]
        if slot not in range(2, 14) or len(levels) != 4 or any(not 0 <= v <= 7 for v in levels) or energy is None:
            raise ValueError("a special weapon is a slot 2..13 with four levels 0..7 and needs the executable's slot tables")
        set_flag(image, 0x4C0 + slot)                            # owned: the START screen's list test (Start_down_menu_step step 3)
        row = SLOTS + 8 * slot
        image[row:row + 4] = bytes(levels)
        image[row + 6:row + 8] = (energy(slot, levels[1]) & 0xFFFF).to_bytes(2, "little")   # full, as Player_reset_weapon_slots fills it
        image[SPECIAL_SLOT] = image[SPECIAL_ON] = slot           # chosen and active (Stage_enter_selected_area copies +0x172 to +0x170 when armed)
        image[SPECIAL_ARMED] = 1                                 # armed (START screen choice 1)
        image[SPECIAL_ALLOWED] = 1                               # allowed here (each stage's entry set-up sets it again)


def forge(card, *, name=None, chapter=None, sets=(), clears=(), player=(), equipment=None, table=None, energy=None,
          mark_forged=False):
    """Return a new card; reject corrupt inputs and ambiguous entry selection."""
    rows = sums.check_card(card, name)
    if len(rows) != 1:
        raise ValueError("select exactly one game save with --name")
    if rows[0][1]:
        raise ValueError("input save has invalid checksums")
    if chapter is not None and not 0 <= chapter <= 127:
        raise ValueError("chapter must be 0..127 (table validity is the caller's responsibility)")
    if any(not 0 <= f < 2048 for f in (*sets, *clears)):
        raise ValueError("scene flags must be 0..2047, the saved 256-byte region")
    if set(sets) & set(clears):
        raise ValueError("a flag cannot be both set and cleared")
    for off, val in player:
        if off not in PLAYER_BYTES or not 0 <= val <= 255:
            raise ValueError("--player-byte requires an explicitly saved selector offset and a byte")
    start = next(k for n, k in sums.entries(card) if n == rows[0][0]) * sums.BLOCK
    image = bytearray(card[start:start + sums.IMAGE])
    if mark_forged:
        # Save_header_build: the 64-byte Shift-JIS card title begins at +4.
        title = "ＦＯＲＧＥＤ　ＳＵＲＶＥＹ".encode("shift_jis")
        image[4:0x44] = title.ljust(64, b"\0")
    if equipment is not None:
        if equipment not in EQUIPMENT:
            raise ValueError(f"unknown equipment preset {equipment!r} (known: {', '.join(sorted(EQUIPMENT))})")
        if EQUIPMENT[equipment]["parts"] and (table is None or len(table) != 256):
            raise ValueError("--equipment needs the 256-byte parts table")
    if chapter is not None:
        image[0x196] = image[0x197] = chapter
    if equipment is not None:
        equip(image, EQUIPMENT[equipment], table, energy)
    for off, val in player:
        image[PLAYER_BYTES[off]] = val
    for f in clears:
        clear_flag(image, f)
    for f in sets:
        set_flag(image, f)
    out = bytearray(card)
    out[start:start + sums.IMAGE] = sums.seal(image)
    return bytes(out)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("input", type=Path)
    ap.add_argument("output", type=Path)
    ap.add_argument("--name")
    ap.add_argument("--mark-forged", action="store_true", help="replace the card title with FORGED SURVEY")
    ap.add_argument("--chapter", type=number)
    ap.add_argument("--set-flag", type=number, action="append", default=[])
    ap.add_argument("--clear-flag", type=number, action="append", default=[])
    ap.add_argument("--player-byte", action="append", default=[], metavar="OFFSET=VALUE")
    ap.add_argument("--equipment", choices=sorted(EQUIPMENT), help="a named, forged loadout (docs/pc-ahead.md)")
    ap.add_argument("--exe", type=Path, default=MAIN_EXE, help="the main executable the parts table is read from")
    a = ap.parse_args(argv)
    try:
        output = buildpath.under_build(a.output, "the survey card", build=ROOT / "build")
        if output.exists():
            raise ValueError("output already exists; use a new survey card name")
        player = [tuple(map(number, x.split("="))) for x in a.player_byte]
        if any(len(p) != 2 for p in player):
            raise ValueError("--player-byte requires OFFSET=VALUE")
        preset = EQUIPMENT.get(a.equipment, {})
        exe = a.exe.read_bytes() if preset.get("parts") or preset.get("special") else None
        table = parts_table(exe) if exe else None
        data = forge(a.input.read_bytes(), name=a.name, chapter=a.chapter, sets=a.set_flag, clears=a.clear_flag, player=player,
                     equipment=a.equipment, table=table, energy=(lambda slot, level: slot_energy(exe, slot, level)) if exe else None,
                     mark_forged=a.mark_forged)
        output.parent.mkdir(parents=True, exist_ok=True)
        buildpath.publish_confined(output, data, "the survey card", build=ROOT / "build")
        print(f"story-card: valid survey card {output.relative_to(ROOT)} (not a route"
              + (f"; equipment {a.equipment} forged)" if a.equipment else ")"))
        return 0
    except (OSError, ValueError, KeyError, buildpath.BuildPathError) as e:
        print(f"story-card: {e}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
