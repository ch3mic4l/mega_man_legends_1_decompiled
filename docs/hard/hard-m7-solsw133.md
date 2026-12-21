# m7-solsw133 r1: bounded FUNCTIONAL-to-MATCHING retries

Base `960e701b6`, branch `solsw133`, 2026-11-06. Nine assigned functions scored with
`tools/diff.py FUNC --unit UNIT --nonmatching` under the unchanged configured
compiler pipeline (all five files are overlay `-G0`, `-O2`). `make expected` ran
first. Only the assigned st13 function was promoted; every unsuccessful probe
was restored byte for byte in the source. No permuter, farm test or local
pc-test was run. All work ended before the 17:30 PST conversion cutoff.

## Measurements and restored probes

The initial column is the address-resolved scratch compile of the retained
NON_MATCHING bodies; a MATCH here can still contain a refused device. The
initial halfword trials used `--nonmatching --by-name` while their source was
dirty; final-value-only probes for the two longer st06 initializers were also
verified with a fresh linked ELF and address resolution. These figures are
scratch measurements, not normal-build promotion evidence.
The cutscene mask's best result was also verified with address resolution after
rebuilding `build/us/ovl/st1a.elf` with that probe present under NON_MATCHING.

| Function | Unit | Initial result | New form tried | Probe result | Disposition |
|---|---|---|---|---|---|
| `func_8010080C` | st01/title_screen | MATCH, D14 device | Typed f15C and f15E stores, preserving the initial zero colour before its final assignment | 1 line, score 200, 180 / 180 B | Unchanged FUNCTIONAL: halfword store instead of the original word store |
| `func_801134B8` | st06/text_8011335C | MATCH, D14 device | Same typed halfword form | 1 line, score 200, 144 / 144 B | Unchanged FUNCTIONAL: store width |
| `func_80113784` | st06/text_8011335C | MATCH, D14 device | Typed final-value halfword stores, with no call between the overwritten zero and final colour | Best: 1 line, score 200, 284 / 284 B (address resolved) | Unchanged FUNCTIONAL: store width |
| `func_80113A1C` | st06/text_8011335C | MATCH, D14 device | Typed final-value halfword stores, with no call between the overwritten zero and final colour | Best: 1 line, score 200, 280 / 280 B (address resolved) | Unchanged FUNCTIONAL: store width |
| `func_80113DE4` | st06/text_8011335C | MATCH, D14 device | Same typed halfword form | 1 line, score 200, 188 / 188 B | Unchanged FUNCTIONAL: store width; no new frame claim made |
| `func_80105DD8` | st1a/text_80105278 | 2 lines, score 10, 152 / 152 B; refused cast read remains | Construct the address from `(u16)f54` and `(u16)f56`, shifting the latter as u32; retain the allowed lock_clear mask | 6 lines, score 610, 160 / 152 B (by name) | Unchanged FUNCTIONAL: two halfword reads do not reproduce the word load |
| `func_801066A0` | st1a/text_80105278 | 36 lines, score 680, 664 / 668 B | Set-once non-const lock_clear mask for both linked-byte clears | Best: 2 lines, score 20, 668 / 668 B (address resolved) | Unchanged FUNCTIONAL: two independent constant loads remain reversed |
| `func_801074DC` | st1a/text_80105278 | 5 lines, score 25, 496 / 496 B; D14 device | Typed f15C/f15E halfword stores | 5 lines, score 470, 496 / 496 B (by name) | Unchanged FUNCTIONAL: store width remains wrong |

Sizes are built / original. The explicit intermediate f15E = 0 is eliminated
in the three initial one-line misses. Keeping it in the two longer st06
initializers produced 26 lines / score 1005 (288 / 284 and 284 / 280 B).
A final-value-only variant is equivalent there because no intervening call
can observe the overwritten zero; it reduced both to one store-width
difference. The initial zero was retained for st1a func_801074DC because
opaque calls occur before its final colour assignment.

For `func_801066A0`, the mask-only scratch comparison initially reported 32
lines / score 170 by name because the player fields have different relocation
spellings. Fresh linked address resolution reduced that to the actual two
instruction-order differences (score 20). Two additional independent-store
orders were measured: child position/fixed-coordinate stores grouped X/Y/Z
(38 lines / 210 by name), and player saved-position stores X/Y/Z (32 / 170 by
name). Neither matched. The refused empty do/while reload boundary was not
retried. The original source was restored rather than keeping a partial gain.

## Promotion

`st13:func_80111E90` initially matched only with a raw early-address pointer.
The existing, size-asserted `StgLiftSub` declaration was moved above it, and the
pointer now accesses five real fields: flags, timer, f08, f14 and f3C. This is
the 2026-10-26 D7 typed-sub-record ruling, with distinct field uses on both
sides of the opaque scene-flag query. The existing `StgStateHw` view supplies
the state/f0B halfword reset. No overlapping type or shared header was added.
The NON_MATCHING/INCLUDE_ASM split was removed. Normal linked, address-resolved
`tools/diff.py func_80111E90 --unit st13/text_80111B50` reports MATCH, 248 B.

Conversion commit: `5b2c1a1902cb892aead170464815754a7c2364c6`.
Naming commit: `bd7fd44ee3b9a68d9a400057927b6af0b66f7818`.
The locals are `sub` and `countdown`; the actor identity is unknown, so the
function keeps its address name. Its existing equivalence fixture is retained
unchanged. The narrow counter remains necessary: formlint widening changes
13 lines and shrinks 248 to 244 B; its existing evidence comment is retained.

## History and family boundaries

The prior cast-word census is `docs/hard/hard-m7-cast15c.md`. Its 2026-11-04 refusal
covers both the cast word store and the overlapping u32/u16 union at +0x15C;
neither form was retried for promotion. `docs/hard/hard-m7-retry15d.md` also records
`st1a:func_801074DC`'s family blocker. `docs/hard/hard-m7-lockmask1.md` records the
separate +0x54 cast-read refusal for `func_80105DD8`. `docs/hard-dwaudit.md`,
`docs/hard/hard-m7-swfixst1b.md` and `docs/hard/hard-m7-stageasm42.md` record the old
cutscene forms. The st0b function also named `func_80111E90` is a different
372 B function; its Stg_rowtab_create history does not apply to this st13 pool.

`tools/families.py --json` found these copies outside the pool; none was edited:

- 248 B: st00 `func_8010AD08`, already MATCHING, sibling of the st13 promotion.
- 144 B: st06 `func_8010EF94`, sibling of `func_801134B8`.
- 188 B: st06 `func_801141EC`, sibling of `func_80113DE4`.
- 496 B: st00 `func_80102410`, st09 `func_801035F4`, st14 `func_80105FC4`,
  st1d `func_80105724`, siblings of st1a `func_801074DC`.

No unresolved ruling was used for a promotion. Scratch compiler failures with
`FileNotFoundError: '-G0'` were infrastructure failures, then rerun with the
unchanged toolchain outside the sandbox; they were never counted as scores.
