# m7-solsw126 r1: bounded FUNCTIONAL to MATCHING retries

Base: `960e701b6`, branch `solsw126`, 2026-11-06.
Result: **1 promoted / 0 fresh misses / 9 untried after measurement and history review**.
All ten pool entries were scored. Only `st1d:func_8010253C` received fresh source
trials; the other nine retain their exact initial FUNCTIONAL bodies. No permuter,
farm test or local pc-test ran. Compiler configuration, shared headers, prototypes,
fixtures, claim rows and foreign family copies remain unchanged.

## Measurement conditions

`make expected` generated the expected objects. Measurements used
`.venv/bin/python tools/diff.py FUNC --nonmatching --unit UNIT` and the configured
`-G0 -O2` overlay pipeline. An initial unit spelling was corrected from
`ovl/stXX/...` to `stXX/...`; those lookup failures are not scores. Sandboxed legacy
compiler runs failed without emitting assembly (MASPSX reported missing `-G0`);
successful compiler/build checks used approved execution outside the sandbox,
without changing the pipeline. Scratch trials also used `--by-name` while the
linked ELF was stale. Promotion required a normal linked MATCH and `make check`.

## Promoted: st1d func_8010253C

About five active minutes, including history, trials, plain-form cleanup and
verification. Prior boundary: `hard-m7-devsweep2.md`, `hard-m7-stageasm42.md`,
`hard-m7-retry2a.md` and `hard-m7-retry9a.md` record the held raw pointer to one
field (D7). The existing `StgSpawnCfg` is already used by the adjacent spawn
handler. Its actual timer (`f50`, record +0x430) and linked-object id (`f5A`,
record +0x43A) are both used here, on the same completed-wait path. Thus the
2026-10-26 typed sub-record ruling applies to two distinct existing fields;
there is no fabricated field access, new view type or layout change. The timer
increments on the waiting path and resets after the completed-wait calls.
The typed record covers 0x5E bytes from +0x3E0, within the existing record.

| Form | Differing lines / score | Generated / original bytes |
| --- | ---: | ---: |
| Initial FUNCTIONAL body | 13 / 362 | 228 / 216 |
| Existing StgSpawnCfg for target read and timer reset, raw root alias retained | 13 / 362 | 228 / 216 |
| Typed root fields, removing the redundant root byte-pointer local | 2 / 10, by name | 216 / 216 |
| Also use config->f50 for the timer read and increment | 2 / 10, by name | 216 / 216 |
| Normal linked plain C, after dropping NON_MATCHING/INCLUDE_ASM | MATCH | 216 / 216 |

The two scratch differences were internal jump addresses in the stale linked
context. The normal linked diff and full-disc byte verification settle them.
Formlint's five plain-form simplifications were applied: widen the target id,
remove redundant narrowing assignments, and remove the redundant signed cast of
`f0D`. The required signed `f0E` expression cast remains. The signed timer local
is needed: widening changes 13 lines and shrinks 216 to 212 bytes; the source
records those figures. No arbitrary frame local was introduced.

Conversion: `76c8667f9a1d71b8f0e89c1d1990dd8069993ddf`.
Naming: `0f3e71211` (local names, short comment, proposed symbol name).
The existing assembly-derived `src/pc/functest/st1d_func_8010253C.c`, its wrapper
references and registry entry are retained unchanged. No test execution is
claimed; the task reserves suites for the orchestrator. No exact-copy family
was reported for this function.

## Full measured pool and prior-attempt screen

Sizes are generated/original bytes. MATCH below describes a scratch byte result,
not permission to promote a refused form. The nine screened entries received no
new source-form retry; each took roughly one active minute or less to measure
and screen, with shared family history read once.

| Unit / function | Initial lines / score | Bytes | Disposition and prior boundary |
| --- | ---: | ---: | --- |
| st0c `func_80106478` | 0 / 0 | 364 / 364 | Unchanged; D14 word store at +0x15C. `hard-m7-cast15c.md`; 11-04 cast-word and overlapping-union refusal. |
| st0c `func_801088B8` | 0 / 0 | 256 / 256 | Unchanged; same D14 refusal. `hard-m7-cast15c.md`, `hard-m7-retry15b.md`: the family's real halfword store remains `sh`, not the required `sw`; no repeat. |
| st1c `func_80102E3C` | 0 / 0 | 276 / 276 | Unchanged; same D14 refusal. `hard-m7-cast15c.md`, `hard-m7-sweep65.md`; x/z/y independent fixed-position stores already present. |
| st1d `func_80100720` | 0 / 0 | 512 / 512 | Unchanged; same D14 refusal. `hard-m7-cast15c.md`; no compiler or overlapping-view workaround. |
| st0c `func_801083C4` | 8 / 40 | 260 / 260 | Unchanged; seven substantive a0/s0 tail-base differences plus binder-symbol context. `hard-m7-retry8b.md`, `hard-m7-retry13b.md`, `hard-m7-solsw18.md`: endpoint views, local copies, early returns and store orders already measured; no fresh ruled form. Existing word clears remain under FUNCTIONAL. |
| st1d `func_8010253C` | 13 / 362 | 228 / 216 | Promoted via the existing two-field typed configuration; normal linked MATCH, as above. |
| st0c `func_80108028` | 16 / 80 | 716 / 716 | Unchanged; scratch symbol/context differences and the unresolved pre-call computed-heading local. `hard-m7-retry8b.md`, `hard-m7-retry13b.md`: older scratch zero does not settle that question; inlining was already tried. No new ruling assumed. |
| st0c `func_80107C1C` | 24 / 2730 | 352 / 316 | Unchanged; word clears over typed field pairs, including +0x15C, and descriptor-load scheduling. `hard-m7-smallasm2.md`, `hard-m7-stagefam3.md`, `hard-m7-retry13b.md`: the former promotion was demoted for cast-word stores; broad/named clears and word copies already tried. |
| st0c `func_801084C8` | 38 / 305 | 452 / 456 | Unchanged; angle mask/register allocation and held one-use sub pointer. `hard-m7-famport4.md`, `hard-m7-retry13b.md`, `hard-m7-solsw54.md`: typed-pointer, packed-copy and independent-load probes already logged; no new mask/frame exception. |
| st0c `func_80109974` | 81 / 6004 | 504 / 424 | Unchanged; route-turn/copy/call allocation. `hard-m7-stageasm56.md`, `hard-m7-retry7c.md`, `hard-m7-solsw54.md`: consumed-local reuse, heading variants and frame-gap attempts already logged. No qualifying original same-overlay sibling covers a new artificial gap. |

## Foreign exact-copy families

Fresh `tools/families.py --json` census, matched by both overlay and symbol
(the same address in another overlay is not this pool function). All foreign
members below remain untouched. There is no successful owned family form to port.

| Bytes | Pool function, st0c | Other members outside the pool |
| ---: | --- | --- |
| 256 | `func_801088B8` | st03 `func_8010E5C8`, st05 `func_80116668`, st06 `func_80115BAC`, st08 `func_80107C70`, st0a `func_8010B938`, st10 `func_801085DC`, st12 `func_80105308`, st1b `func_80107334` |
| 260 | `func_801083C4` | st0a `func_8010B444`, st10 `func_801080E8`, st11 `func_80106D00` |
| 316 | `func_80107C1C` | st0a `func_8010AC9C`, st10 `func_80107940`, st11 `func_80106558` |
| 364 | `func_80106478` | st0a `func_801094F8`, st10 `func_8010619C`, st11 `func_80104DB4` |
| 424 | `func_80109974` | st03 `func_8011137C`, st05 `func_80123878`, st06 `func_8011FC94`, st08 `func_8010B0A0`, st12 `func_80106F28`, st19 `func_8010B64C`, st1b `func_8010A380` |
| 456 | `func_801084C8` | st0a `func_8010B548`, st10 `func_801081EC`, st11 `func_80106E04` |
| 716 | `func_80108028` | st0a `func_8010B0A8`, st10 `func_80107D4C`, st11 `func_80106964` |

No exact-copy family was reported for the three owned st1c/st1d functions.

## Existing unresolved question

The 716-byte shooter computes `heading = r->f56 + r->f320.vy` before the turn
call, then passes `heading & 0xFFF` to it. Earlier retries left that local as an
unanswered scheduling-form question. The 11-03 rule explicitly permits a plain
memory load before an opaque call, while this is a computed sum. No extension
of that rule is assumed here; `func_80108028` remains FUNCTIONAL.
