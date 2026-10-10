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
  `Moji_work` 0x800BB6B8, `Scene_work` 0x800C4C48.

