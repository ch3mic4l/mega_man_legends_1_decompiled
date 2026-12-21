# m7-stageasm42 r1: st1a/st1d FUNCTIONAL retries

Merge/range base: `cce415e400816a2204ed24016fcece425a242324` (master
`a132d297d132d1916e15cd757cf9c261fa10137b`). Merge-tree `make check` and
`make pc-check` passed before follow-up work.

## Step 0: measured inventory before code changes

All 77 guarded functions are FUNCTIONAL; there are no pure ASM functions in these
two overlays. Each measurement uses the same compiler, linked-address resolver,
strict differing-line count and expected symbol extent as `tools/diff.py FUNC
--nonmatching`; compiled once per unit at its unchanged -G0. Counts include
unresolved relocation spellings when NON_MATCHING changes a preceding function's
offset. Sizes are C / original bytes. `tools/dupes.py --list` and
`tools/families.py --json` supplied family membership; the documented spawner
family supplements exact opcode groups.

Recorded device exclusions describe earlier matching forms; this task does not
reintroduce or repair them. In particular, st1d `func_8010D27C` still has its
explicit D7 FUNCTIONAL comment: a raw pointer is held across a call solely for a
saved register. It is excluded here alongside the historical hard-doc exclusions.

13 eligible; 64 excluded.

| Overlay / function | Start lines | C / original B | Form | Eligibility / reason |
|---|---:|---:|---|---|
| st1a `func_801022DC` | 39 | 344 / 348 | FUNCTIONAL | eligible |
| st1a `func_80103CB8` | 21 | 532 / 532 | FUNCTIONAL | device: hard-m7-smallasm2, skipped-device groups |
| st1a `func_80103ECC` | 46 | 880 / 876 | FUNCTIONAL | device: hard-dwaudit (empty do/while around stores) |
| st1a `func_8010441C` | 27 | 532 / 532 | FUNCTIONAL | device: hard-m7-smallasm2, skipped-device groups |
| st1a `func_80105DD8` | 2 | 152 / 152 | FUNCTIONAL | device: hard-m7-devsweep2 (D4/D10/local ordering) |
| st1a `func_801066A0` | 36 | 664 / 668 | FUNCTIONAL | device: hard-dwaudit (empty do/while around stores) |
| st1a `func_8010693C` | 2 | 144 / 144 | FUNCTIONAL | device: hard-m7-devsweep2 (D4/D10/local ordering) |
| st1a `func_80108318` | 14 | 764 / 776 | FUNCTIONAL | active family: st00, st09 |
| st1a `func_8010CBD4` | 0 | 1080 / 1080 | FUNCTIONAL | active family: st00, st09 |
| st1a `func_8010D124` | 0 | 352 / 352 | FUNCTIONAL | active family: st00, st09, st13 |
| st1a `func_8010D7E8` | 24 | 292 / 300 | FUNCTIONAL | active family: st09 |
| st1a `func_8010DDAC` | 1 | 248 / 248 | FUNCTIONAL | active family: st09 |
| st1a `func_8010E470` | 8 | 124 / 128 | FUNCTIONAL | active family: st09 |
| st1a `func_8010E9E4` | 6 | 400 / 400 | FUNCTIONAL | active family: st09, st13 |
| st1a `func_8010EB74` | 4 | 232 / 232 | FUNCTIONAL | active family: st09, st13 |
| st1a `func_8010FB10` | 4 | 384 / 384 | FUNCTIONAL | active family: st09, st13 |
| st1a `func_801146D8` | 0 | 932 / 932 | FUNCTIONAL | device: hard-m7-devsweep2 (D4/D10/local ordering) |
| st1a `func_80116874` | 21 | 304 / 316 | FUNCTIONAL | active family: st13 |
| st1a `func_80116C10` | 1 | 248 / 248 | FUNCTIONAL | active family: st13 |
| st1a `func_80117658` | 1 | 88 / 88 | FUNCTIONAL | active family: st13 |
| st1a `func_80117B0C` | 2 | 76 / 76 | FUNCTIONAL | device/ABI: hard-m7-swfixst1a (callee cast/extra argument removed) |
| st1a `func_80118270` | 9 | 108 / 108 | FUNCTIONAL | device: hard-m7-stageasm1 (scheduling, raw held base, or frame pad) |
| st1a `func_80119320` | 0 | 1012 / 1012 | FUNCTIONAL | device: hard-m7-devsweep1 (parked brightness constant) |
| st1a `func_80119714` | 2 | 996 / 996 | FUNCTIONAL | device: hard-m7-devsweep1 (parked brightness constant) |
| st1a `func_8011BA74` | 4 | 528 / 524 | FUNCTIONAL | device: hard-m7-smallasm2, skipped-device groups |
| st1a `func_8011BC80` | 1 | 136 / 136 | FUNCTIONAL | device: hard-m7-devsweep2 (D4/D10/local ordering) |
| st1a `func_8011BDD8` | 112 | 632 / 680 | FUNCTIONAL | eligible |
| st1a `func_8011C080` | 48 | 480 / 480 | FUNCTIONAL | eligible |
| st1a `func_8011C260` | 7 | 868 / 868 | FUNCTIONAL | device: hard-m7-devsweep2 (D4/D10/local ordering) |
| st1a `func_8011CB80` | 45 | 724 / 716 | FUNCTIONAL | eligible |
| st1a `func_80120950` | 76 | 728 / 772 | FUNCTIONAL | active family: st03, st05 |
| st1a `func_80121968` | 51 | 680 / 684 | FUNCTIONAL | eligible |
| st1a `func_80121C14` | 59 | 704 / 704 | FUNCTIONAL | eligible |
| st1a `func_80121ED4` | 22 | 300 / 300 | FUNCTIONAL | device: hard-m7-stageasm1 (scheduling, raw held base, or frame pad) |
| st1a `func_80122268` | 13 | 480 / 480 | FUNCTIONAL | device: hard-m7-smallasm2, skipped-device groups |
| st1a `func_801226E4` | 91 | 900 / 832 | FUNCTIONAL | device: hard-m7-sw29 (held pointer, spills, or statement order) |
| st1a `func_80122A24` | 30 | 420 / 420 | FUNCTIONAL | device: hard-m7-stageasm1 (scheduling, raw held base, or frame pad) |
| st1a `func_80122DEC` | 43 | 448 / 436 | FUNCTIONAL | eligible |
| st1a `func_80122FA0` | 43 | 448 / 436 | FUNCTIONAL | eligible |
| st1a `func_80124158` | 129 | 1228 / 1216 | FUNCTIONAL | active family: st00, st09, st13 |
| st1a `func_801254E8` | 12 | 228 / 228 | FUNCTIONAL | device: hard-m7-stageasm1 (scheduling, raw held base, or frame pad) |
| st1a `func_80125628` | 21 | 532 / 536 | FUNCTIONAL | device: hard-m7-smallasm2, skipped-device groups |
| st1a `func_80125E80` | 184 | 860 / 932 | FUNCTIONAL | active family: st09, st13 |
| st1a `func_80128F2C` | 183 | 872 / 864 | FUNCTIONAL | eligible |
| st1a `func_801292AC` | 64 | 264 / 248 | FUNCTIONAL | prohibited 248-byte family (task ruling) |
| st1a `func_80129714` | 44 | 204 / 252 | FUNCTIONAL | device: hard-m7-stageasm1 (scheduling, raw held base, or frame pad) |
| st1a `func_80129BD8` | 35 | 332 / 336 | FUNCTIONAL | eligible |
| st1a `func_80129EC4` | 56 | 500 / 536 | FUNCTIONAL | device: hard-m7-smallasm2, skipped-device groups |
| st1a `func_8012ABE0` | 3 | 296 / 296 | FUNCTIONAL | device: hard-m7-devsweep2 (D4/D10/local ordering) |
| st1a `func_8012AD08` | 1 | 344 / 344 | FUNCTIONAL | device: hard-m7-devsweep2 (D4/D10/local ordering) |
| st1a `func_8012C1C0` | 17 | 104 / 104 | FUNCTIONAL | eligible |
| st1d `func_80100920` | 117 | 1436 / 1304 | FUNCTIONAL | device: hard-m7-swarm31 (unused frame locals) |
| st1d `func_80101DFC` | 14 | 248 / 268 | FUNCTIONAL | device: hard-m7-stageasm7 (single-use held pointer) |
| st1d `func_8010253C` | 13 | 228 / 216 | FUNCTIONAL | device: hard-m7-devsweep2 (single-use held raw pointer, D7) |
| st1d `func_80102864` | 13 | 400 / 400 | FUNCTIONAL | device: hard-m7-sw29 (held pointer, spills, or statement order) |
| st1d `func_80102B54` | 47 | 512 / 520 | FUNCTIONAL | device: hard-m7-sw29 (held pointer, spills, or statement order) |
| st1d `func_80106560` | 14 | 764 / 776 | FUNCTIONAL | active family: st00, st09 |
| st1d `func_80108670` | 10 | 408 / 408 | FUNCTIONAL | active family: st09, st13 |
| st1d `func_8010965C` | 6 | 268 / 268 | FUNCTIONAL | active family: st09 |
| st1d `func_80109C28` | 16 | 340 / 340 | FUNCTIONAL | active family: st09, st13 |
| st1d `func_80109F78` | 15 | 200 / 200 | FUNCTIONAL | active family: st09, st13 |
| st1d `func_8010A040` | 12 | 236 / 236 | FUNCTIONAL | active family: st09, st13 |
| st1d `func_8010A9CC` | 0 | 180 / 180 | FUNCTIONAL | active family: st09, st13 |
| st1d `func_8010B77C` | 44 | 288 / 340 | FUNCTIONAL | device: hard-m7-sw29 (held pointer, spills, or statement order) |
| st1d `func_8010CF78` | 18 | 268 / 268 | FUNCTIONAL | device: hard-m7-sw29 (held pointer, spills, or statement order) |
| st1d `func_8010D27C` | 9 | 424 / 424 | FUNCTIONAL | device: existing FUNCTIONAL D7 comment, gunner_and_patrol.c; recorded below |
| st1d `func_8010E278` | 6 | 268 / 268 | FUNCTIONAL | active family: st09 |
| st1d `func_8010E384` | 14 | 268 / 272 | FUNCTIONAL | active family: st09, st13 |
| st1d `func_8010EB88` | 15 | 200 / 200 | FUNCTIONAL | active family: st09, st13 |
| st1d `func_8010EC50` | 12 | 236 / 236 | FUNCTIONAL | active family: st09, st13 |
| st1d `func_8010F5DC` | 0 | 180 / 180 | FUNCTIONAL | active family: st09, st13 |
| st1d `func_801109A4` | 129 | 1228 / 1216 | FUNCTIONAL | active family: st00, st09, st13 |
| st1d `func_801113A4` | 182 | 860 / 936 | FUNCTIONAL | active family: st13 spawner (hard-m7-sweep72; non-identical symbols) |
| st1d `func_80111AF0` | 3 | 184 / 184 | FUNCTIONAL | eligible |
| st1d `func_80111D78` | 174 | 1196 / 1248 | FUNCTIONAL | eligible |
| st1d `Stg_anim_palette_step` | 11 | 500 / 500 | FUNCTIONAL | active family: st00, st03, st05, st08, st0d, st13, st17 |
| st1d `func_80113788` | 21 | 344 / 352 | FUNCTIONAL | active family: st00, st09, st13 |

## Retry figures

| Function | Start | End | Form | Built / expected B | Remainder / evidence |
|---|---:|---:|---|---:|---|
| st1d `Stg_tile_restore_tick` (`func_80111AF0`) | 3 | 0 | MATCHING | 184 / 184 | Existing `IdxRecord` array row selects its `node` field. This removes the differing `addu` operand order without a scalar alias or early pointer. Fresh linked diff MATCH; quick suite PASS 66,291,913 checks; retained test PASS 413 checks. Production hand mutant `node = f2C` killed 127/413 checks. Required farm permuter j409 / wcp3jne0 ran 1,800 s (301,930 iterations, 1,591 errors); no improvement. The hand-written typed row matched independently. |
| st1a `func_8012C1C0` | 17 | 17 | FUNCTIONAL, unchanged | 104 / 104 | Tried cell widths, logical/nested condition, early return and corner locals. Load/branch scheduling remains; the separate real player arrays must not become a fake contiguous record. |
| st1a `func_80129BD8` | 35 | 28 | FUNCTIONAL, improved | 332 / 336 | Sequence each trig call, then perform defined unsigned multiplication at its field update. Remaining register and load scheduling. Callee mutation of the record remains observable in the original order. |
| st1a `func_801022DC` | 39 | 31 | FUNCTIONAL, improved | 348 / 348 | Byte-valued shade/mode lookup held as `u8` (asm `lbu`); saved-register allocation and packet pointer scheduling remain. |
| st1a `func_80122DEC` | 43 | 8 | FUNCTIONAL, improved | 436 / 436 | Nested live-step branch and cached step shared by four components. Four product temporaries use `v0` instead of `t2`. Farm j411 / wdbkplww stopped at score 0 after 12 s (947 iterations, 9 errors): REJECTED for changing the real void callee return type and adding an empty do/while. |
| st1a `func_80122FA0` | 43 | 8 | FUNCTIONAL, improved | 436 / 436 | Same semantic form and four temporary-register differences. Farm j412 / wdc5y2m2 stopped at score 0 after 6 s (419 iterations, 1 error): REJECTED for changing the real void callee return type to `long`. |
| st1a `func_8011CB80` | 45 | 45 | FUNCTIONAL, unchanged | 724 / 716 | Choice-chain, branch, ternary, combined condition and loop variants do not improve the original; dispatch/register scheduling remains. |
| st1a `func_8011C080` | 48 | 48 | FUNCTIONAL, unchanged | 480 / 480 | Weight selection, if/else and while forms tie; instruction/register scheduling and literal relocations remain. Retain the existing asm-supported narrow counter and its NEEDED comment. |
| st1a `func_80121968` | 51 | 51 | FUNCTIONAL, unchanged | 680 / 684 | Fieldwise fix, typed position and separate scale forms are worse. A one-use raw matrix pointer across a call would be D7 and is not retained. |
| st1a `func_80121C14` | 59 | 56 | FUNCTIONAL, improved | 704 / 704 | Real typed `StgPos` subrecord used for x/y/z. Remaining saved-register, branch and call scheduling; original strict -2001 threshold preserved. |
| st1a `func_8011BDD8` | 112 | 112 | FUNCTIONAL, unchanged | 632 / 680 | Typed band view worsens the distance; sequenced trig and while forms tie. Retain original byte counter with asm-width evidence. |
| st1d `func_80111D78` | 174 | 174 | FUNCTIONAL, unchanged | 1196 / 1248 | Typed IDX row and logical condition forms both worsen it. Large control-flow and register allocation differences remain. |
| st1a `func_80128F2C` | 183 | 153 | FUNCTIONAL, improved | 752 / 864 | Existing real 8-byte `Ent8` entry replaces byte indexing and memcpy radius helpers. Explicit `(s16)` reads preserve the signed radius stored in `u16 h6`; write conversion is modulo 65536. Broad loop/register scheduling remains. Added st1a-only signed radius cases to the retained family model. |

Final rows were rebuilt together after all source commits; isolated earlier
trials measured 26/152 lines for 29BD8/28F2C, while the final linked-address
comparison measures 28/153. The final figures above are authoritative.

All 13 eligible functions were tried, closest first. None was left unreached. No
function worsened, no passing test was dropped, and all twelve remaining guards
stay in place. The two fade permuters were configured for 30 minutes but exited
early on score 0; neither candidate is legal C matching evidence.

## Remaining ranking

| Rank | Function | Lines off | Built / expected B |
|---:|---|---:|---:|
| 1 | st1a `func_80122DEC` | 8 | 436 / 436 |
| 2 | st1a `func_80122FA0` | 8 | 436 / 436 |
| 3 | st1a `func_8012C1C0` | 17 | 104 / 104 |
| 4 | st1a `func_80129BD8` | 28 | 332 / 336 |
| 5 | st1a `func_801022DC` | 31 | 348 / 348 |
| 6 | st1a `func_8011CB80` | 45 | 724 / 716 |
| 7 | st1a `func_8011C080` | 48 | 480 / 480 |
| 8 | st1a `func_80121968` | 51 | 680 / 684 |
| 9 | st1a `func_80121C14` | 56 | 704 / 704 |
| 10 | st1a `func_8011BDD8` | 112 | 632 / 680 |
| 11 | st1a `func_80128F2C` | 153 | 752 / 864 |
| 12 | st1d `func_80111D78` | 174 | 1196 / 1248 |

## Equivalence evidence

Temporary production mutants were built into fresh st1a fixture overlays and
linked to separate test executables. All source edits were restored before the
correct-code runs. The first stale-overlay attempt is not counted as evidence.

| Test / production change | Restored checks (PASS) | Mutant failures |
|---|---:|---:|
| `st1a_func_80129BD8`: vertical offset 230 -> 229 | 32,768 | 16,384 / 32,768 |
| `st1a_St1a_draw_screen_flash`: shade bank stride 7 -> 8 | 148,076 | 16,779 / 148,076 |
| `st1a_func_80122DEC`: first handler free threshold `<` -> `<=` | 1,706,465 | 131,140 / 1,837,535 |
| Same test: second handler free threshold `<` -> `<=`, tested separately | 1,706,465 | 131,139 / 1,837,535 |
| `st1a_func_80121C14`: height `< -2001` -> `<= -2001` | 458,752 | 64 / 458,752 |
| `st14_func_801059A8` family model: st1a radius reads signed -> unsigned | 2,077 | 12 / 2,057 |
| `st1d_Stg_tile_restore_tick`: restored node `f30` -> `f2C` | 413 | 127 / 413 |

Mutants can change branch/call counts, so their total check counts need not
match restored totals. The position model explicitly covers -2002, -2001 and
-2000. The spark model adds st1a-only radii -32768, -1, 0, 32767, 8 and 24,
retaining the four original cases for the other overlays. The fade model covers
the full byte step/count domain, wraparound and callee record mutation. The trig
model includes full-width return values and record mutation at call boundaries.

## r2

Merged master in `a4452ebd30915a87f651adf38dbc4c51a162d034`. The only
conflict was the claims row list; both sides' rows were retained. Merge-tree
`make check`, `make verify` and `make pc-check` passed before follow-up work.
All five functions in the r2 pool were reached in the requested order. The
unchanged compiler configuration remains -G0 for both overlays.

| Function | r2 start | Current | Form | Built / expected B | Result |
|---|---:|---:|---|---:|---|
| st1a `func_80122DEC` | 8 | 8 | FUNCTIONAL, unchanged | 436 / 436 | Component/product locals and record forms, step widths, cached count and typed endpoint pointers do not improve the legal baseline. Four product results still use v0 rather than t2. Protected farm j416 / wghce8l0 completed 30m (152,274 iterations); no better candidate. |
| st1a `func_80122FA0` | 8 | 8 | FUNCTIONAL, unchanged | 436 / 436 | Same form as 22DEC; no hand-written improvement to carry across. Protected farm j417 / wghcdxfv completed 30m (122,285 iterations); no better candidate. |
| st1a `func_8012C1C0` | 17 | 17 | FUNCTIONAL, unchanged | 104 / 104 | Raw player widths, typed rectangle origins/extents, separate cell/difference values, early exit, subtraction forms and two-coordinate locals tie or worsen it. Load, sign-extension and register scheduling remain; no fake contiguous player record. |
| st1a `func_80129BD8` | 28 | 24 | FUNCTIONAL, improved | 332 / 336 | Replicate the byte shade with `(color << 3) * 0x00010101u`, preserving the original unsigned result. Typed sprite subrecords, frame offsets and shade widths tie; the OR alternative is farther away. Texture-load, color packing and register scheduling remain, plus literal relocations. |
| st1a `func_801022DC` | 31 | 7 | FUNCTIONAL, improved | 344 / 348 | Initialize the packet cursor in the nonzero drawing branch; hold the promoted lookup value as u32 and reuse its masked grey byte for all three channels. Inline lookup forms tie. Table-base address/load scheduling and a literal relocation remain. Protected farm j418 / wgpe4yat completed 30m (121,543 iterations); no better candidate. |

The fades' r1 false matches cannot recur through callee declaration mutation:
the scratch wrapper feeds canonical prototypes to the compiler outside the
permuter's editable AST and sets both function-type and external-type mutation
weights to zero. Baseline compile succeeds; intentionally changing either real
callee's void return type to long fails with conflicting types. The drawing
package similarly protects `SetDrawMode` and `rand`. Each search uses the
unchanged `tools/permute_farm.py` pipeline, --where nfs, --time 30m, four cores.
The first two submissions (j414 / wgd0lopq and j415 / wgd28pme) failed at startup
because the scratch wrapper duplicated the existing TOML weight_overrides
section. No search result is claimed for those attempts. The corrected package
passed a brief startup check before the retry submissions. All three corrected
searches completed their 1,800-second budgets (farm rc=124, successful client
exit 0). Collected job.txt and permuter.log for each: no output candidate was
written. Fade baseline scores were 40 each; drawing baseline score was 390.
These weighted permuter scores are not the strict linked-address line figures.
The fade forms remain unchanged; there is no shared improvement to apply.

Both retained assembly models pass against fresh production fixture overlays:
`st1a_St1a_draw_screen_flash` 148,076 checks; `st1a_func_80129BD8` 32,768 checks.
The grey-mask hand mutant 0x7F -> 0xFF fails 12,397 / 148,076 checks; the RGB
replication hand mutant 0x00010101u -> 0x00010100u fails 8,144 / 32,768.
The correct source was restored and rebuilt before both passing runs. No test
was dropped. The trig model retains full-width returns, signed frame selection
and record mutations around both calls; the flash model independently checks
complete RAM/scratch packet results and ordering-table links.

### r2 remaining ranking

Fresh linked-address measurements after both source commits, not isolated trial
figures. The seven functions outside the five-function r2 pool were not retried.

| Rank | Function | Lines off | Built / expected B |
|---:|---|---:|---:|
| 1 | st1a `func_801022DC` | 7 | 344 / 348 |
| 2 | st1a `func_80122DEC` | 8 | 436 / 436 |
| 3 | st1a `func_80122FA0` | 8 | 436 / 436 |
| 4 | st1a `func_8012C1C0` | 17 | 104 / 104 |
| 5 | st1a `func_80129BD8` | 24 | 332 / 336 |
| 6 | st1a `func_8011CB80` | 45 | 724 / 716 |
| 7 | st1a `func_8011C080` | 48 | 480 / 480 |
| 8 | st1a `func_80121968` | 51 | 680 / 684 |
| 9 | st1a `func_80121C14` | 56 | 704 / 704 |
| 10 | st1a `func_8011BDD8` | 112 | 632 / 680 |
| 11 | st1a `func_80128F2C` | 153 | 752 / 864 |
| 12 | st1d `func_80111D78` | 174 | 1196 / 1248 |

The r1 promotion `Stg_tile_restore_tick` remains MATCHING (184 / 184 B).
Protected farm results were reviewed on resume; none improved the baseline.
All five scoped functions remain FUNCTIONAL. Final exact-SHA farm validation
is recorded in the task report.
