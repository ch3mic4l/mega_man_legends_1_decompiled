# m7-sbss857c1 (lane6, 2026-12-06): F056 `Math_steer_direction`: actor_anim.c owns main's .sbss 0x8009857C-0x8009865C

**Status (2026-12-06): tool part landed in m7-sbsstool1; cut landed in m7-sbsscut1 (SBSS-Q1 (a)).** (`configure.py` needed no change: it already takes `bss_source` from splat's script; `docs/shift.md`, "The one accepted override".)

Coder: Claude Opus 5.5. BASE `89572c806f` (the Step 0 merge of master into lane6); claim `77c100b98e`. Brief: F056-Q1 (a), user
2026-12-05 20:4x. **Result: stopped at the design (brief step 3).** The cut needs a change to `tools/shift.py`, which refuses it today.
With that one-line change applied in a job clone only, the cut is **byte-identical**: `make check` exits 0, shift census all
acknowledged (MJS `261206-074239-aa8721`). Nothing but this note and the claim rows is committed.

## The range

Every reader of the range, in every main and overlay asm and in `src/`: only `Math_steer_direction` (`src/main/actor_anim.c`,
FUNCTIONAL; its functest `src/pc/functest/Math_steer_direction.c` places the objects in a ps1ram window). In the asm bss file the
labels inside the range all come from that one function.

| Address | Object (as the asm uses it) | Size | Reader |
|---|---|---|---|
| 0x8009857C | `D_8009857C` MATRIX | 0x20 | Math_steer_direction |
| 0x8009859C | (no label; nothing reads it) | 0x60 | none |
| 0x800985FC | `D_800985FC` SVECTOR | 8 | Math_steer_direction |
| 0x80098604 | `D_80098604` SVECTOR | 8 | Math_steer_direction |
| 0x8009860C | `D_8009860C` VECTOR | 0x10 | Math_steer_direction |
| 0x8009861C | `D_8009861C` VECTOR | 0x10 | Math_steer_direction |
| 0x8009862C | (no label; nothing reads it) | 0x10 | none |
| 0x8009863C | `D_8009863C` VECTOR | 0x10 | Math_steer_direction |
| 0x8009864C | `D_8009864C` VECTOR | 0x10 | Math_steer_direction |

0x8009865C is 0xDF8 above `_gp` (0x80097864). Neighbours: 0x8009856C-0x8009857B (`Actor_effect_counts_by_class`, `D_80098570`..`78`) are read only
by `game_800358F0.c` (`func_80037440`, `Actor_test_pool_room`); 0x80098660 and up by `game_80037534.c`. main's `.sbss` order is
therefore game_800203A8 (0x80098550) -> game_800358F0 (0x8009856C) -> actor_anim (0x8009857C) -> game_80037534, while the text
order puts actor_anim before game_800358F0. A link script may list inputs in any order, so this does not block the cut (one yaml row
per piece), but our unit boundaries are probably not the original files' (actor_anim through game_800358F0 may be one file).

## What refuses it today

1. **`tools/shift.py read_main`** (run by every `make check` through the shift census) refuses an `sbss`/`.sbss` subsegment type
   ("this shift supports five sections") and any subsegment whose `linker_section` or `linker_section_order` is not its type's own
   section. The input actor_anim needs, `actor_anim.c.o(.sbss)` at 0x8009857C, can only be written by splat in one of those two
   ways. A `.sbss` type would go into splat's own `main_SBSS_START` group, before all of bss (0x80098158), which is the wrong
   address and a pair the shift has no pad for. The `linker_section` form keeps the input inside `main_BSS_START`/`_END`, so every
   range and delta of the shift stays as it is.
2. m7-sbss856c's second blocker ("the matching build's object does not have it") does not apply here. That cut defined the object
   only under `NON_MATCHING`. Here the statics are in the plain C that the matching build compiles.

## Measured (job clone only, MJS, revision `77c100b98e`)

- `261206-070703-68bb5c`: BASE `make check` rc 0, `make pc-check` rc 0. The first form (all three bss rows at ROM start 0x88958)
  failed to link: on PSX, main's bss comes from ROM (`ld_bss_is_noload` off; the EXE carries the zeros), so a bss row's size is ROM
  start to next ROM start, and the first piece came out empty.
- `261206-072029-fd3ab3`: link script printed: order `bss_80098158.bss.s.o(.bss)`, `actor_anim.c.o(.sbss)`, `88958.bss.s.o(.bss)`
  inside the BSS pair, as intended.
- `261206-074239-aa8721`, the working form:
  - yaml: `{ start: 0x88958, type: bss, vram: 0x80098158, name: bss_80098158 }`,
    `{ start: 0x88d7c, type: .bss, vram: 0x8009857C, name: actor_anim, linker_section: .sbss }`,
    `{ start: 0x88e5c, type: bss, vram: 0x8009865C }`;
  - shift.py: `if value != natural and not (key == 'linker_section' and sec == 'BSS' and value == '.sbss'):`;
  - C: the seven objects plus the fillers `static s32 D_8009859C[8], D_800985BC[8], D_800985DC[8]` and `static s32 D_8009862C[4]`
    as file statics **in address order**, the externs and the `NON_MATCHING`/`INCLUDE_ASM` guard removed.

  Result: **`make check` rc 0** (all files byte-identical, disc verified, shift census 3,847 sites all acknowledged, dataclash 0).
  `nm` puts the 11 statics in `.sbss` at 0x00..0xD0 in declaration order. The same objects declared in reverse order give rc 2
  (gcc 2.x emits file statics in declaration order). gcc keeps the unread fillers.

## The tool change (proposal)

| File | Change | Size |
|---|---|---|
| `tools/shift.py` | `read_main`: accept `linker_section: .sbss` on a `bss`/`.bss` subsegment (still counted as BSS); keep refusing the `sbss`/`.sbss` types and any other override; module docstring | ~5 lines + docstring |
| `docs/shift.md` | the "Which section holds an address" audit: the one accepted override | 1 paragraph |
| `tests/test_shift.py` | accepted (`.bss` + `linker_section: .sbss` inside BSS, input counts unchanged), still refused (`.sbss` type, `linker_section: .sdata` on bss, `linker_section_order: .sbss`) | ~3 tests |
| `configure.py` + `tests/test_configure.py` | the shifted link's `bss_source` is hard-coded as `asm/us/main/data/88958.bss.s`; after the split the tail piece is `88e5c.bss.s`. Derive it from the yaml (the last bss row), or keep the file name with `name: 88958` on the last row (smaller, but the name then no longer says the ROM start). `make check` does not build the shifted link, so this showed up only on reading | ~10 lines + 1 test |

Risk: low to medium. The input sits between the BSS markers, so the shift deltas, `place` and the tail check (the last input before
`main_BSS_END` is still the asm bss file) are unchanged. What has not been run yet: `make nonmatching` (the shifted link) and
`tests/test_shift.py`/`tests/test_configure.py` with the change.

## Open after the tool change (for the promotion task)

- **Fillers.** 0x70 bytes in the range are read by nothing anywhere. Keeping the later objects at their addresses needs file
  statics there, at most 32 bytes each, or gcc puts them in `.bss`. The original probably had objects there that its code no longer
  read. They are new unread objects: a form question (named `D_<addr>`, a comment that nothing reads them). Ask under
  `docs/lane-rules-promotion.md` whether that is MATCHING or a FAKEMATCH class.
- **PC side.** The statics become native file statics on PC, so nothing in ps1ram changes in 0x8009857C-0x8009865C any more. The
  functest's ps1ram window has to become a check of the statics, through an accessor the PC build alone compiles, or a `PC_HOOK`.
  No pointer types are involved, so C8 / `config/pc_native_data.yaml` need nothing. Route cards and state identity: the window only
  ever held scratch values written before they were read; a card that hashes all of ps1ram would see it stay zero. Check this with
  a tip test.
- `Math_steer_direction` then goes MATCHING (byte-identical above). After the yaml change, `tools/diff.py` needs `make expected` (the
  probe's diff stopped on "expected ... out of date"). Then the naming pass.
- The same mechanism would also carry m7-sbss856c's `Actor_effect_counts_by_class` (game_800358F0's `.sbss` 0x8009856C-0x8009857B, the row before
  this one).
