# m7-retry15c: FUNCTIONAL retries, families 491 / 185 / 162 and st09 func_80107D28 (r1)

Base `e2d224e1c`. Pool: family 491 (st13 `func_801102D4`), family 185 (st13 `func_8010C420`, st1d `func_80113ACC`), family 162
(st09 `func_80109FA0`, st0e `func_801012F0`, st13 `func_8010B9F0`, st14 `func_801080F4`, st1d `func_8011309C`), st09
`func_80107D28`. The forms already logged in `docs/hard/hard-m7-cast15c.md` were not repeated. Only the 2026-11-01..04 rulings were
used. Every pool file was checked free before each commit.

## Results

| overlay | function | result | note |
|---|---|---|---|
| st13 | `func_8010C420` | **MATCHING** (9b66dcb84) | early return `if (Sce_flag_test(f0C + 0x400) != 0 \|\| (s8)f0E == -1) return 0; return 1;`, with no identical arms (D12) |
| st1d | `func_80113ACC` | **MATCHING** (9b66dcb84) | the same body |
| st13 | `func_801102D4` | FUNCTIONAL, unchanged | the honest form (`sub = &r->sub`, `(s16)sub->f4`) gives 8 lines, 260 vs 264 B. The asm keeps s1 = s0 + 0x348 alive across the rsin/rcos calls, and only `f4` is read through it: a single-use pointer across calls (D7). The committed NON_MATCHING keeps the identical-arms device (D12) |
| st09 | `func_80109FA0` | FUNCTIONAL, unchanged | the asm does `sw 0x200, 0x15C(s0)` then `sh 0x4210, 0x15E(s0)`: the refused +0x15C word store (D14). The user's 2026-11-04 ruling refuses both a cast and a u32/u16 union for it. The asm also has a word store `sw 0x08880000, 0x30C(s0)` over typed halfwords (cast word store, refused 2026-11-04) |
| st0e | `func_801012F0` | FUNCTIONAL, unchanged | the same asm (family 162) |
| st13 | `func_8010B9F0` | FUNCTIONAL, unchanged | the same asm |
| st14 | `func_801080F4` | FUNCTIONAL, unchanged | the same asm |
| st1d | `func_8011309C` | FUNCTIONAL, unchanged | the same asm |
| st09 | `func_80107D28` | FUNCTIONAL, unchanged | the same +0x15C sequence (`sw 0x15C` then `sh 0x15E`, D14), refused by the same ruling |

## Notes

- Family 162 and `func_80107D28` belong to the f15C group of the 2026-11-04 ruling. They stay FUNCTIONAL unless the ruling changes.
  No new form exists to try: any typed view of the word at +0x15C overlaps `f15E`.
- Family 162 copies in busy files, not edited: st00 `func_80106974` (`leaping_actors.c`) and st1a `func_8010CA38`.
- Family 185, other copies:
  - Still FUNCTIONAL, not in this pool: st00 `func_801073A4` (`interactive_objects.c`) and st0e `func_80101D20` (`ruins_actors.c`).
    They should take the same early-return form.
  - MATCHING, but using the identical-arms device (D12): st09 `func_8010A9D0` (`ground_objects.c`), st14 `func_80108B24`
    (`interactive_and_patrol_actors.c`) and st1a `func_8010D468` (`ground_actors.c`). Those files were busy; they could switch to the early-return form.
- Family 491, other copies: the MATCHING st09 `func_8010F780` (`ground_objects.c`) and st1a `func_8010F9A8` (`ground_actors.c`) use the same
  identical-arms device as the st13 NON_MATCHING. This is for the device sweep.
