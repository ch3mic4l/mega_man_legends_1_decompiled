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

### m7-namepass16 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `logo D_80059BB4` | `Logo_cd_wait_frames` | data | `Logo_cd_set_mode` (`src/logo/main_80011A64.c:121-130`) sets a 0/2-frame mode delay; `Logo_cd_ready_cb` (`:67`) resets the read timeout to 128 and `Logo_movie_step` (`src/logo/main.c:415-419`) decrements the same frame counter. |
| `logo D_80059B90` | `Logo_strip_wait_for_first_sector` | data | `Logo_cd_ready_cb` (`src/logo/main_80011A64.c:71-79`) skips sectors until sector_hdr[2] is zero after a full strip buffer, then clears the flag; `Logo_movie_read_start` (`src/logo/main_80011940.c:47`) clears it on a new read. |
| `logo D_80059C78` | `Logo_fade_sprites` | data | `Logo_fade_setup` (`src/logo/main_80011A64.c:202-224`) initializes two banks of 80 textured sprite packets; `Logo_fade_draw` (`:250-263`) colors and submits the selected bank. |
| `logo D_8005A8F8` | `Logo_fade_draw_modes` | data | `Logo_fade_setup` (`src/logo/main_80011A64.c:227-235`) initializes five SetDrawMode packets per buffer; `Logo_fade_draw` (`:251-263`) submits the selected row packets. |
| `logo D_8001DFA4` | `Logo_fade_image_data` | data | `Logo_fade_setup` (`src/logo/main_80011A64.c:181-201`) supplies this resource at +0x14 and +0x220 to LoadImage for the logo fade CLUT and pixels; no assertion about the pictured artwork or full file format is needed. |
| `logo D_800461C4` | `Logo_launch_image_data` | data | `Logo_scene_launch` (`src/logo/main_80011A64.c:353-370`) loads the launch scene CLUT and pixels from this resource at +0x14 and +0x40. |
| `logo D_8005A970` | `Logo_launch_sprites` | data | `Logo_scene_launch` (`src/logo/main_80011A64.c:371-394,411`) initializes the two textured sprite packets and submits the current buffer packet. |
| `logo D_80059B40` | `Logo_launch_draw_modes` | data | `Logo_scene_launch` (`src/logo/main_80011A64.c:395-396,412`) initializes both draw-mode packets (the second retains its existing interior label D_80059B4C), then submits the selected packet. |

### m7-shllogoname1 r1

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `logo D_80059B1C` | `Logo_init_clear_rect` | data | Eight-byte `RECT` that `Logo_system_init` passes to `ClearImage` with red, green and blue all zero. |
| `logo D_80059B4C` | `Logo_launch_draw_mode1` | data | Twelve-byte draw-mode packet at `Logo_launch_draw_modes[1]`. `Logo_scene_launch` passes its address to the second `SetDrawMode` call and later submits the draw mode for the current buffer. |
| `logo D_80059BA4` | `Logo_movie_stop_flag` | data | Four-byte flag cleared by `Logo_movie_read_start`. `Logo_movie_step` leaves the playback state when this flag or `Logo_cd_errors` is nonzero. |
