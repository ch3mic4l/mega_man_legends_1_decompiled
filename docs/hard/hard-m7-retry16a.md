# m7-retry16a r1: FUNCTIONAL retries in st19, st10, st06, st1e, st02, st07

Base: `39d3c2fc61602faf182612334f56859d7b269161` (no master merge). Pool: the
159 FUNCTIONAL functions (the census also caught the static inline helper
`Stg_copy_position`, which is not one) of the six overlays, all in files no other lane's
branch changes (decomp, lane3, lane4, lane6, swfix). Each was measured with
`tools/diff.py --nonmatching` after `make expected`; figures are score /
differing lines, before -> after. Score 0 means the FUNCTIONAL C already
matches but holds a device that a ruling refuses.

## Matched (one family commit, `93cee2579`)

| Unit | Function | Before | After | Form |
| --- | --- | --- | --- | --- |
| st06 | `func_8011C0CC` | 50 / 8 | MATCH | typed u/v pair table + record quad view, as st19 `func_80109A38` (MATCHING) |
| st10 | `func_8010A584` | 70 / 12 | MATCH | same form; functest dropped as in the st19 precedent (`92df02a2b`) |

## Device-blocked (score 0, 69 functions)

The FUNCTIONAL C already matches; each body holds a refused device and no
ruling after 2026-11-04 opens it. Not retried.

| Device (ruling) | Count | Examples |
| --- | --- | --- |
| cast word store / union at +0x15C (f15C, 11-04) | 53 | `func_80103F08` (st02); 4 of them also carry D10 code: `func_8010DD70`, `func_8010E234`, `func_80112C9C`, `func_80112F34` |
| carry temp across a store (11-02) | 7 | `Stg_emit_expanding_effect`, `Stg_emit_fading_effect` |
| frame gap without one same-overlay sibling (D5) | 3 | `func_80105AB8`, `func_80114988`, `func_80105D20` |
| early address held across calls (D7, 11-03) | 2 | `func_80114CC0`, `func_80101B4C` |
| narrow param vs word callers (11-04) | 1 | `Stg_linked_slot_create` |
| early table pointer (F354, 11-03) | 1 | `Stg_entry_setup` |
| write-only local (D6) | 1 | |
| field stored back to itself (D2) | 1 | `func_8011DEA8` |

## Near misses tried

| Unit | Function | Score / lines | Form tried | Why it misses |
| --- | --- | --- | --- | --- |
| st02 | `func_80103704` | 10 / 5 | plain halfword store at +0x15C | the one-line miss is the f15C word store; the cast is refused (11-04) |
| st06 | `func_8010C0F4` | 10 / 35 | plain field forms | same f15C store; the rest is register allocation from it |
| st06 | `func_80108F6C` | 15 / 47 | one halfword test | matching needs the halfword split into two byte tests, refused 11-03 |
| st10 | `func_80107D4C` | 80 / 56 | none new | every form left is already in `docs/hard*.md` (last tried 11-03/11-04); no ruling since opens one |
| st06 | `func_8011D4AC` | 80 / 69 | dead test dropped | the match keeps identical if/else arms (D12) and needs a frame sibling in another overlay (refused 11-04) |
| st10 | `func_80103010` | 85 / 36 | none new | as for `func_80107D4C` |
| st06 | `func_8011C890` | 100 / 50 | none new | as for `func_80107D4C` (swfix lastasm3) |
| st19 | `func_80110630` | 200 / 9 | none new | as for `func_80107D4C` |

Not retried, each with its blocking form already in `docs/hard*.md`:

- 43 more score 5..480 only because the device-free form misses and the
  device is refused: 19 f15C, 21 D7 (mostly the st06 `leashed_scene_actors.c` and
  st19 `script_actors.c` effect setters), 2 F354 (`Stg_entry_setup` in st02
  and st07), 1 carry temp (st19 `func_80111C08`). st06 `func_8011D4AC`
  (D12) is in the near-miss table.
- st19 `func_80113048` and `func_80113930` (5 / 1 each): the +0x4E0 address
  held in a pointer local across a call (D7; `hard-m7-retry9c.md`,
  `hard-m7-devsweep2.md`).
- 35 more score 148 or more; none is in a family with a MATCHING member, and the
  time boxes went to the closer ones above.

## Follow-up outside the pool

st0b `func_8010F3B8` (`src/ovl/st0b/effects_and_shots.c`) has the same asm as
st19 `func_80109A38` and should take the same form. st0a `func_80109364` and
st0d `func_80109498` differ and need their own measure.
