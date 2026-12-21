# Key facts (US)

Moved from `CLAUDE.md` (2026-10-10). These come from exploration. M1 scripts must re-derive them; fix this list when one is disproved.
- `SLUS_006.03` is `LOGO.EXE`: plays `CAPCOM20.STR`, then `LoadExec("cdrom:\ROCK_NEO.EXE;1")`. crt0 sets
  gp = 0x80059B14, but LOGO's game code makes no gp-relative accesses (suggests `-G0`).
- `ROCK_NEO.EXE` (main game): loads at 0x80010000; crt0 entry 0x80068000; **gp = 0x80097864 = start
  of `.sdata`** (all gp accesses are positive offsets). Library `.text` envelope 0x80067FF8–0x800806C8,
  but 0x800680bc–0x80069038 inside it is game code the linker placed between two library objects (each
  function classified with its own evidence; `docs/psyq.md`, "Game code inside the envelope"); every
  library whose version resolves is Psy-Q 4.0 (a few stay ambiguous; several LIBSND objects are a
  different build from the 4.0 snapshot; `docs/psyq.md`). LOGO links its own
  library `.text` 0x80012624–0x8001D3B4 (`psyq_detect` matches only to 0x8001D2C8; two SPU functions at
  0x8001D2C8 and 0x8001D2E4 are code it missed), including LIBPRESS for `.STR` playback. LOGO's layout is
  `.rodata` 0x80010000, game `.text` 0x800107E8, library `.text` 0x80012624, `.data` 0x8001D3B4, `.sdata`
  0x80059B14, then a zero tail to 0x8005A000 (`docs/exe-layout.md`). LIBGS is not detected
  in either EXE (identification is incomplete; see `docs/psyq.md`).
- 44 unique overlay code payloads live inside `CDDATA/DAT/*.BIN` archives: 31 stage (0x80100000),
  12 arm-weapon "SHL" (0x800D8800), 1 SUPPORT (0x801D8000).
- Archive chunk header (0x800 bytes): +0x0 type, +0x4 size, **+0x8 sector count including the header
  (step by this)**, +0xC load address, +0x40 original path.
- File table: 248 × `{lba, size, first4}` at 0x80082CD0. The game reads files by LBA, so a rebuilt disc
  must keep every LBA.
- Globals: `Player_work` 0x800B51B0 (0x5F4), `Game_work` 0x800C1B10 (0x210), `Sce_flag` 0x800BE378,
  `Moji_work` 0x800BB6B8, `Scene_work` 0x800C4C48 (0xA8 B, `SceneRec` in `include/scene.h`; main's label is `D_800C4C48`, and
  `Scene_work` is the overlays' second link name for it, `config/link_aliases.us.txt`, m7-sceneal1).

- Map visit record: `Map_visit_words` (0xA00, saved at image +0x1280..+0x1C7F; loaded back from the image's copy `Save_image_map_visit` =
  `Cd_sector_ring` +0x1280 by `func_8005DBB4` mode 1, filled with -1 at mode 0, new game) is the sub-ruin maps' visited-cell
  bitmaps, one bit per 0x200-unit cell, rows of `width` bits. The stage table `Map_stage_rows` (12-byte rows: stage, area, width,
  height, bitmap pointer, origin x/z) points each ruin area's map into it (39 populated rows, indices 0..38, then the 0xFF sentinel at index 39; areas of stages 0x00, 0x09, 0x0E, 0x13, 0x14, 0x1A).
  Only `Map_clear_near_bits` writes it (each frame: clears the 3x3 cells around the player = visited); only `Map_view_draw_cells` (the
  SELECT screen's map) reads it, drawing the visited cells. Cosmetic: no enemy, pickup, door or event code reads it (m7-pcplay69fix).
- Save image +0x380..+0x47F is the `Sce_flag` copy (`D_800B6130`, restored by `func_8001D8C0` mode 1) and +0x480..+0x127F the stage
  window records' 2-bit states `Stage_choice_words` (copy `D_800B6230`, restored by `func_8003B278`: `Memory_copy_blocks32` count 0x70, units of 0x20
  bytes; read per record by `Stage_choice_get`). Not cosmetic: two Uptown fights that leave bytes +0x605..+0x610 of it in other
  states make the next leg's replay differ for a while (m7-uptown1). The records are the stage's destructible pieces: record n's live
  halfword d (stage index `0x8015C000` + n * 12 + 6, low 12 bits) is its strength, worn by shots; `Stage_idx_save_choices` (callers not traced; one
  write each in the two Uptown fights) writes state 3 for a piece whose flag word's top nibble is 0 and clears the state of one whose d reached 0. Of the
  Uptown fight's changed group-3 records, record 59 (byte +0x60E bits 6-7; d 80 at the fight's start) is the one that matters to sub-city 1's
  replay: on resealed cards, restoring record 59's state alone recovered all 6,510 of sub-city 1's state lines among the tested changes (`sub-only9` loses 44 matches, `sub-fix9` restores all 6,510); the captures do not count reads of the other group-3 records; restoring records 20, 22, 36, 44 or 65 changed nothing there (m7-uptown2; pc_game `--jev-wrec`). Record 59 stands near (-1500, z 1200..1700),
  by the boss: its d is worn by the boss's own lobbed kind-2 shots (16 or 20 a landing), aimed by where the player stands; it is at 20 by
  pass 20424 on every route from m7-pcplay58's presses.
- m7-segroute113: the window records' 2-bit states are cleared only when `Stage_idx_save_choices` walks the stage index (callers not traced; observed: not
  while a fight wears pieces down, `wr0_79` read 3 through pass 33400 after its d reached 0 at 32117, and the card saved at 38201 has it
  cleared). On st05's uptown boss, a
  no-hit win whose dodging let the boss's kind-1 shot stream wear group 0's records 79 and 82 to d 0 saved a card with those two states
  cleared (image +0x493 0xFF -> 0x3F, +0x494 0xFF -> 0xCF) and image +0x1E2 (`Game_work` +0x66 = `Game_downtown_unit_count`, the stage 5 unit count,
  `SV(u32, 0x1E0) = GW(u32, 0x64)`) 0 -> 2, though `units5` read 0 on every state line through pass 38300 (set at the save). Not cosmetic:
  six of the card's seven children replay differently from pass 10187 (`route-cityhall_raid` ends in stage 0, not stage 6). The PC
  state line's `wrcut` (m7-segroute113; m7-segroute113fix) counts the records that walk would clear and store: whole 16-record words
  before the terminator only (the walk returns at the terminator without storing the current word), and only in gmode 3 (`-1` for a stage
  without a valid group, checked first; `-3` for a stage with one outside gmode 3, e.g. during the stage load, when the index points
  at objects not yet set up); 0 on a route that keeps every piece.
- Save image +0x180 (u32) = `Game_work` +0xC (`Game_play_frames`), the play-time frame counter (`Save_image_build`, `SV(u32, 0x180) =
  GW(u32, 0xC)`), which counts every frame up to 0xA4CB7F; with the title text (+0x2F..+0x37) and +0x104..+0x108 it is the play
  time, so two saves of one route made at different passes differ there (m7-pcplay70).
