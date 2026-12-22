# m7-retry15a r1: original FUNCTIONAL family retry audit

Base: master merge `b1cec2aaa7771e24311b59866960432137384ebe`, merging
`0cd0f24bfff09d7a26ccb3dd84c49e5391653146` into `580ddde062a0227f6d8ef1e0b484f086eed1aba7`.
The merge was conflict-free. All 16 assigned bodies remain unchanged FUNCTIONAL.
The merge brings in the +0x15C cast-store demotions: despite the brief's older
"never demoted, no device comment" description, every assigned body now has
that refused store and a device comment. No source, fixture, compiler setting
or shared layout changed in this retry range.

## Prior logs and governing ruling

Searched every pool symbol in `docs/hard*.md`, including the solsw/retry logs,
before measuring a new form. `docs/hard/hard-m7-cast15c.md` lists all 16 existing
cast-store sites. The `hard-ptrorder.md` reference to st05 `func_8010A860`
describes its per-frame callee `func_8010A9EC`, not this initializer.
The st0a family-92 comment already rejects combining the two stores into a
single final word; that candidate was not repeated.

User ruling 2026-11-04 (retry10d/retry13c, D14): a cast word store over the
shared `u16 f15C/f15E` pair is refused, as is an overlapping `u32/u16` union
used for the same word-then-halfword writes. A new private record view or a
helper would merely conceal that store, so neither was tried. The current
StgScale view also declares z and colour as halfwords. No new ruling is needed.

## Fresh baseline measurements

`tools/diff.py FUNC --unit UNIT --nonmatching --context 0`, after `make expected`
and a green linked `make check`; no `--by-name` measurements. MATCH measures
only the existing FUNCTIONAL body and does not authorize its promotion.
All baseline bodies have the target size (212, 396, or 208 bytes).

| Unit | Function | Baseline differing lines / score | Bytes | Result |
|---|---|---|---|---|
| st0a/near_actors | `func_80107700` | 0 / 0 | 212 / 212 | Unchanged FUNCTIONAL; D14 cast word store remains refused. |
| st0c/subgate_scene_and_near_actors | `func_80105794` | 0 / 0 | 212 / 212 | Unchanged FUNCTIONAL; D14 cast word store remains refused. |
| st10/area_spawns_and_near_actors | `func_801054B8` | 2 / 10 | 212 / 212 | Unchanged FUNCTIONAL; D14 cast word store remains refused. |
| st11/area_spawns_and_near_actors | `func_801040D0` | 0 / 0 | 212 / 212 | Unchanged FUNCTIONAL; D14 cast word store remains refused. |
| st12/near_actor_modes | `func_801045E4` | 2 / 10 | 212 / 212 | Unchanged FUNCTIONAL; D14 cast word store remains refused. |
| st06/near_actors | `func_8010C5C4` | 2 / 10 | 212 / 212 | Unchanged FUNCTIONAL; D14 cast word store remains refused. |
| st05/vertical_scene_actors | `func_80110C64` | 0 / 0 | 212 / 212 | Unchanged FUNCTIONAL; D14 cast word store remains refused. |
| st1b/near_actor_modes | `func_80105408` | 0 / 0 | 212 / 212 | Unchanged FUNCTIONAL; D14 cast word store remains refused. |
| st03/forest_dialog_partner | `func_8010BA38` | 0 / 0 | 212 / 212 | Unchanged FUNCTIONAL; D14 cast word store remains refused. |
| st06/near_actors | `func_80108394` | 0 / 0 | 396 / 396 | Unchanged FUNCTIONAL; D14 cast word store remains refused. |
| st0a/woods_scenes_and_hopper | `func_80101DF4` | 0 / 0 | 396 / 396 | Unchanged FUNCTIONAL; D14 cast word store remains refused. |
| st0c/subgate_scene_and_near_actors | `func_80101D04` | 0 / 0 | 396 / 396 | Unchanged FUNCTIONAL; D14 cast word store remains refused. |
| st10/area_spawns_and_near_actors | `func_80101384` | 0 / 0 | 396 / 396 | Unchanged FUNCTIONAL; D14 cast word store remains refused. |
| st11/area_spawns_and_near_actors | `func_80100640` | 0 / 0 | 396 / 396 | Unchanged FUNCTIONAL; D14 cast word store remains refused. |
| st05/roamers_and_spawns | `func_8010A860` | 0 / 0 | 396 / 396 | Unchanged FUNCTIONAL; D14 cast word store remains refused. |
| st0a/woods_scenes_and_hopper | `func_80103098` | 2 / 10 | 208 / 208 | Unchanged FUNCTIONAL; D14 cast word store remains refused. |

Four 2-line baseline differences are not gains or regressions: st10
`func_801054B8`, st12 `func_801045E4` and st06 `func_8010C5C4` differ in the
two relocated address instructions; st0a `func_80103098` differs in two jump
targets within the scratch translation unit. They are recorded as differences,
not claimed MATCH.

## New scratch-only typed-field probes

One representative per family, then the standalone function, in pool order.
Both variants replace only the refused cast store inside that function:

- `halfwords`: `rec->f15C = 0x200;` followed by the existing `rec->f15E = 0x4210;`.
- `halfwords_with_clear`: `rec->f15C = 0x200; rec->f15E = 0;` followed by the existing colour assignment.

Both retain the final field values before the next opaque call. The second
also spells out the original word store's transient zero colour. The compiler
eliminates that overwritten halfword clear, making the two variants identical
at each site. This is a measurement of ordinary typed assignments, not a
proposal to preserve redundant writes for scheduling.

Compiled whole-file copies under `/tmp/m7-retry15a` through
`gprobe.compile_c` with `m2ctx.unit_compiler` and `NON_MATCHING`, then compared
with `diff.diff_function` and the current linked overlay resolver. These are
the same compile/diff helpers used by `tools/diff.py --nonmatching`.
No source file was edited or needed restoration. No compiler settings changed.

| Unit | Function | Variant | Differing lines / score | Built / target bytes |
|---|---|---|---|---|
| st0a | `func_80107700` | halfwords | 1 / 200 | 212 / 212 |
| st0a | `func_80107700` | halfwords_with_clear | 1 / 200 | 212 / 212 |
| st06 | `func_80108394` | halfwords | 1 / 200 | 396 / 396 |
| st06 | `func_80108394` | halfwords_with_clear | 1 / 200 | 396 / 396 |
| st0a | `func_80103098` | halfwords | 3 / 210 | 208 / 208 |
| st0a | `func_80103098` | halfwords_with_clear | 3 / 210 | 208 / 208 |

The family representatives each retain precisely the typed `sh` versus target
`sw` mismatch at +0x15C (score 200); the standalone retains that plus its two
baseline jump-target differences. Store reordering cannot change the width of
an assignment to a halfword field. A permuter run was not launched: the residual
mismatch requires the already-refused word access, rather than a permitted
ordering or register choice. No admissible exact form emerged to port.

## Families and ownership

`tools/families.py --json` confirms family 92 is 10 copies, 212 bytes, all
FUNCTIONAL. The nine assigned copies above were measured; st08
`func_8010683C` (`near_actors.c`) was expressly excluded and left alone.
Family 205 is six copies, 396 bytes, all FUNCTIONAL; all six are assigned and
measured above. Neither family has a MATCHING source to reuse. st0a
`func_80103098` is not in a multi-copy family in the current family inventory.

The branch-diff ownership check against master for decomp, lane3, lane4,
lane6 and swfix found no pool source file busy; the brief's running-task
exclusions also do not overlap these files. The shared `include/ovl/stgrec.h`
was not edited. Rechecked immediately before the documentation commit.
No excluded, protected or foreign-lane source file was changed.

## Naming and tests

No function was promoted, renamed or changed, so existing names, comments,
locals and fixture coverage remain. No equivalence-test claim or mutant-kill
claim is added. The task log in `docs/naming-log.md` records no new name.
Final checks, exact tested revision and the required farm job belong to
`.team/m7-retry15a-report.md`. The explicit task brief requests that farmtest
even though this retry range changes documentation only.
