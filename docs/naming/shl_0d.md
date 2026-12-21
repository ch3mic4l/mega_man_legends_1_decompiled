# Names: shl_0d

Part of `docs/naming.md` (split by tools/namingsplit.py, m7-namesplit1): the name rows of shl_0d, each under the heading and table header it had there; the prose of a section is in `docs/naming/notes.md`. A new row goes under its task's heading (add the heading and the table header when the section is new). A link `naming-log.md#x` in a row names a section now in `docs/naming-log/<unit>.md`.

### The farmhits22 conversion (m7-farmhits22 r1, 2026-10-27): name kept

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `shl_0d 0x800D8988` | same | func | kept (FUNCTIONAL): per-frame step of a lit effect (level ramp, end by func_800D8A6C or the player's timer, sound 0x137); the helpers it calls are unread |

## Per-task naming notes

| `shl_0d 0x800D8840` | `Shl_initialize_segmented_beam` | func | behaviour (m7-shlname1 r1, the earlier proposal applied): state 0 seeds the beam from the player's slot-0xD variant, builds transform and contact segments and plays sound 0x136. The extentlint finding fixed: the row view goes through `PL_WORK.f4F4` (tools/diff.py MATCH). |
| `shl_0d 0x800D8988` | `Shl_update_segmented_beam` (was `func_800D8988`) | func | behaviour (proposed while FUNCTIONAL; renamed in m7-shlname3 r1 now that it is FAKEMATCH and `tools/fakematch.py --check --range` accepts a `[sym]` default-name rename): the beam's per-frame step: grows the level, probes the path (`Shl_probe_beam_path`), ends on `Shl_test_player_effect_end` or the player's timer +0x562, else redraws it (`Shl_update_beam_transform`). |
| `shl_0d 0x800D8AB8` | `Shl_update_beam_transform` | func | behaviour (m7-shlname1 r1, the earlier proposal applied): aim/origin matrix from D_800B5578, path step and level-dependent beam length. |
| `shl_0d 0x800D8D08` | `Shl_append_beam_segments` (was `func_800D8D08`) | func (MATCHING) | m7-shlname4 r1: behaviour: steps the beam from its fixed-point origin by the f44/f46/f48 direction and appends each 8-step segment (and a short tail) as a near-object pair through `Nearobj_append_pair` with colour mask 0x08000000, clearing its two words at +0xCC. Test `src/pc/functest/shl_0d_Shl_append_beam_segments.c` |
| `shl_0d 0x800D8D08` | `Shl_update_beam_contact` | func | superseded: named `Shl_append_beam_segments` (m7-shlname4 r1). Former proposal: register full/short beam segments, clear contacts. |
| `shl_0d 0x800D9010` | `Shl_probe_beam_path` | func | behaviour: first path hit index plus one; optional effect 0x8A at start. |
| `shl_0d 0x800D91FC` | `Shl_test_beam_contact` | func | behaviour: any full-segment contact word has flags outside address mask. |
| `shl_0d D_800D9268` | `Shl_beam_widths` | data | proposed; width at +0xC0 feeds contact endpoints; initializer extent finding defers it. |

### m7-namepass12 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `shl_0d 0x800D92A8` | `Shl0d_beam_probe_vector` (was `D_800D92A8`) | data | `Shl_initialize_segmented_beam` stores the address of these six signed halfword bounds at record +0x78, the same field used by the nine `ShlNN_collision_bounds` objects (`src/ovl/shl_0d/segmented_beam.c:76`). The beam-specific name also identifies the bounds that `Shl_probe_beam_path` passes directly to `func_80049C54` for each pair of segment endpoints (`src/ovl/shl_0d/segmented_beam.c:304`). |

### m7-shllogoname1 r1

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `shl_0d D_800D9258` | `Shl0d_beam_step_factors` | data | Eight bytes. `Shl_initialize_segmented_beam` copies the selected byte to +0xBF. `Shl_update_beam_transform` multiplies each rotated direction component by this signed factor and shifts right by four to obtain the step between contact segments. |
| `shl_0d D_800D9260` | `Shl0d_beam_length_scales` | data | Eight bytes. The initializer copies the selected byte to +0xBE. `Shl_update_beam_transform` multiplies this signed scale by the beam level at +0xBD for the Z component of the scale vector. |
| `shl_0d D_800D9268` | `Shl0d_beam_contact_radii` | data | Eight 32-bit entries. Via record +0xC0, `Shl_append_beam_segments` passes the selected entry as both endpoint radii to `Nearobj_append_pair`. |
| `shl_0d D_800D9288` | `Shl0d_beam_width_scales` | data | Eight 32-bit entries. Via record +0xC8, `Shl_update_beam_transform` uses the selected entry for both X and Y components of the scale vector. |

## m7-subrec134 r1: shl_0d `text.c`, first pass (2026-12-10)

New file-local type `Shl0dBeamLevel` (4 bytes, a view over StgRec 0xBC..0xBF,
cast from `(u8 *)rec + 0xBC` and tagged at each cast). One field:

| Field | Offset | Type | Readers (opcode) | Writers |
| --- | --- | --- | --- | --- |
| `count` | 0x01 (StgRec 0xBD) | u8 | `Shl_update_beam_transform`, `Shl_probe_beam_path`, `Shl_test_beam_contact` (each `lbu`); `Shl_append_beam_segments` also reads it with `lbu` | `Shl_initialize_segmented_beam` (`sb`, 8); the FAKEMATCH `Shl_update_segmented_beam` (kept raw) |

The `Shl_append_beam_segments` view `Shl0dBeam` calls this byte `count`.
Bits 3..7 hold the number of full beam segments and bits 0..2 hold the tail's
step count. The bytes 0xBE and 0xBF (signed length scale and step factor) and the
word 0xC8 have one reader function each (`Shl_update_beam_transform`), and the
words from 0xCC one (`Shl_test_beam_contact`), so they stay raw and tagged
([M33]). The matrix at 0x8C and the fix upper halves at 0x1E/0x22/0x26 are
read by `Shl_update_beam_transform` alone and also stay raw.

Fix round (2026-12-10): subreclint's [M33] check tied no reader function to
`count` read through inline casts, and the byte 0xBC (`fBC`) had none. 0xBC is
now padding (`padBC[1]`), and `Shl_update_beam_transform` and
`Shl_test_beam_contact` read `count` through a view local initialised at its
declaration (the form `Shl_probe_beam_path` already used), each tagged
`PS1-layout` at its cast. Code bytes unchanged.
Second fix (2026-12-10, devicelint D7 early address): `Shl_update_beam_transform`
declares that view local in a block at its one use, after the calls, instead
of at the top of the function. Code bytes unchanged.

## m7-wordview2 (StgRecPosHalves, 2026-12-13)

- `text.c`: the 3 `u16` reads of StgRec's position high halves (+0x1E / +0x22 / +0x26, the integer parts of the 16.16 words `f1C` / `f20` / `f24`) now read `((StgRecPosHalves *)rec)->f1C_hi` / `f20_hi` / `f24_hi`, a view cast over the owner record, still tagged `/* PS1-layout */`; byte-identical (MATCHING kept). Functions: `Shl_update_beam_transform`.
- Kept raw: none in this file.
- No names changed.

### m7-frenb4 r1 (row SH)

| Address | Name | Kind | Source |
|---|---|---|---|
| `Shl0dBeam.f02` | `length_scale` (was `f02`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:36); sites: `src/ovl/shl_0d/segmented_beam.c` |
| `Shl0dBeam.f03` | `step_factor` (was `f03`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:36); sites: `src/ovl/shl_0d/segmented_beam.c` |

### m7-frenb4 r1 (row hFX)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgFx.kind` | `flag` (was `kind`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/shl_0d/segmented_beam.c` |
| `StgFx.f2` | `kind` (was `f2`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/shl_0d/segmented_beam.c` |
