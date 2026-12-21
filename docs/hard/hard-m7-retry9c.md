# m7-retry9c: FUNCTIONAL retries, st19 / st12 / st01 / st00 small files (r1)

Base `cc426213e`. Pool: st19 `script_actors.c` (3 FUNCTIONAL), st12 `near_actor_modes.c` (3), st01 `text.c` (1), st00
`interactive_objects.c`, `leaping_actors.c`, `charging_actors.c` (1 each). Excluded by the brief: the `docs/hard/hard-m7-retry2a.md` list,
st16 `func_80100A7C`, `Stg_entry_setup` of st17/st1d, the 456 B family, `func_80121314`, `func_8011CA58`, `func_80109FBC` and
the never-touch list. Only the 2026-11-01..03 forms were tried; forms logged in `docs/hard/hard-m7-stagerule1.md`,
`docs/hard/hard-m7-stagesingle2.md` and `docs/hard/hard-m7-devsweep2.md` were not repeated. Every file was checked free before each
commit; st12 `near_actor_modes.c` became busy (lane4) during the task and was not changed.

## Results

| overlay | function | result | note |
|---|---|---|---|
| st00 | `func_80104A08` | **closer FUNCTIONAL** (ab3f6c995) | the st09 `func_801088B0` body with a typed sub-record pointer for the two effect clears (`Stg00Fx *effect`, fields w0/w4; 2+ field uses, D7 ruling 2026-10-26) and an unsized `[]` extern for `D_80098844` (the 10-28 refusal was of the scalar form): 77 lines / 492 vs 476 B / score 2323 at the base, now 6 lines / score 130 at full size. The rest: the asm reads the kind byte (`f02`) before the +0x34C store and the table word before the effect clears. Three scratch variants (F, G, I) reach 0 only with carry temps that hoist those reads over unrelated stores (refused 2026-11-02). Functest `st00_func_80104A08` kept (passes) |
| st19 | `func_80113048`, `func_80113930` | FUNCTIONAL, unchanged | 1 line (score 5) each; the match needs the +0x4E0 sub-record address held in a pointer local across a call (D7, single use); no 11-01..03 ruling covers it |
| st19 | `func_80113460` | FUNCTIONAL, unchanged | 12 lines (score 539); same +0x4E0 D7 pointer |
| st12 | `func_801027E0` | FUNCTIONAL, unchanged | 22 lines (score 454); D7 single-use tail pointer |
| st12 | `func_80102E44` | FUNCTIONAL, unchanged | 40 lines (score 724); a wait pointer held across `rand()` (D7; not a plain load before an opaque call, so the 11-03 early-load ruling does not apply) |
| st12 | `func_801019EC` | FUNCTIONAL, unchanged | 23 lines (score 313); frame 0x60 with sp+0x10..0x1F unused; no original sibling has a 0x60 frame, so the 11-03 single-sibling rule refuses the gap |
| st00 | `func_80107060` | FUNCTIONAL, unchanged | 21 lines (score 693); raw rec+0x308 address with a single use (D7; one use, so the typed sub-record form does not apply) |
| st00 | `func_80105DEC` | FUNCTIONAL, unchanged | matches only in its pointer-to-local device form (D7, `docs/hard/hard-m7-stagerule1.md` F706) |
| st01 | `Stg_entry_setup` | FUNCTIONAL, unchanged | 9 lines (score 480); needs the F354 early pointer (refused 2026-11-03) |

## Notes

- `docs/hard/hard-m7-stagerule1.md` (the func_80104A08 row near line 354) calls the old form "4 lines, PS1_ORDER device". At
  `cc426213e`, remeasured on the PS1 build (`PS1_ORDER()` is `((void)0)` there), the committed form gave 77 lines / score 2323;
  the "4 lines" was not reproduced.
- Audit flag, not in scope: MATCHING siblings carry the same D7 devices as the st19 / st00 leftovers. These are st19
  `func_80114CC0`; the 552 B family (st0a, st0b `func_801085DC`, st0c, st0d, st0f, st10, st11, st13, st19, st1a, st1b, st1c);
  and the 364 B family (st06 `func_8010A020`, st0c, st1a, st1b). Some of them are noted in stagerule1 already.

## Questions

None. No form outside the rulings was committed.
