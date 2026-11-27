# Names: logo

Part of `docs/naming.md` (split by tools/namingsplit.py, m7-namesplit1): the name rows of logo, each under the heading and table header it had there; the prose of a section is in `docs/naming/notes.md`. A new row goes under its task's heading (add the heading and the table header when the section is new). A link `naming-log.md#x` in a row names a section now in `docs/naming-log/<unit>.md`.

### The m7-swfix17 conversions (r1, 2026-10-23): seven names, two proposed, two kept

| Address | Name | Kind | Source |
|---|---|---|---|
| LOGO `0x800110EC` | `Logo_strip_get` (was `func_800110EC`) | func | behaviour: the counterpart of `Logo_strip_release`: returns 0 while `Logo_strip_ready[Logo_strip_read_idx]` is clear, else 1 with the strip buffer's start (`LOGO_STRIP_BUF` + 0x8000 per buffer) and its data (start + 32 x the halfword at +6), which the movie player decodes. MATCHING since m7-swfix17 (the literal-address form) |

### Actor reach box (m7-nearmain1 r1)

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `logo 0x80011DA8` | `Logo_fade_setup` (was `func_80011DA8`) | func (FUNCTIONAL) | m7-shlname4 r1, the m7-shlname2 r1 proposal applied (test `src/pc/functest/logo_Logo_fade_setup.c`): behaviour: `Logo_main`'s one-time set-up of the logo fade (scene 2, the two images into VRAM, both buffers' sprites and draw-mode packets) before the frame loop. |

### m7-maincopy2 r1: LOGO copies of SDK functions (the user 2026-11-24 13:45 rule, "Rules")

| Old | New | Kind | Source |
|---|---|---|---|
| `logo 0x8001D2C8` | `Logo_SpuGetVoiceEnvelope` (was `func_8001D2C8`) | func | m7-maincopy2 r1 (28 B, asm): the LOGO copy of main's Psy-Q `SpuGetVoiceEnvelope` (`config/symbols.us.main.psyq.txt`, 0x80072D2C, size 0x1C; 7 words, 2 operand differences, the `lui`/`lw` pair of the SPU register base). User 2026-11-24 13:45: `Logo_` + the SDK name. |
| `logo 0x8001D2E4` | `Logo_SsVmKeyOffNow` (was `func_8001D2E4`) | func | m7-maincopy2 r1 (208 B, asm): the LOGO copy of main's Psy-Q `_SsVmKeyOffNow` (0x800742C8, size 0xD0; 52 words, 26 operand differences, all relocated halves and branch targets). User 2026-11-24 13:45: `Logo_` + the SDK name without its leading underscore. |
