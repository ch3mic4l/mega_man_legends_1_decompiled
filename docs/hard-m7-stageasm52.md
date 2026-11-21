# m7-stageasm52 r1: st1a/st1d third-round retries

Merge/range base: `5509213f5d8528bf8bf0bf521f576d9952a42a5f`.
Master merged cleanly; make check, make verify, make pc-check, extentlint and
xdeclcheck passed before follow-up work. No compiler flags or cuts changed.

## Step 0: before code changes

All 43 requested functions measured with `tools/diff.py FUNC --nonmatching`
and their exact objdiff unit names, using current linked overlay ELFs at -G0.
The first 12 are the stageasm42 r2 ranking, including the two excluded fades.
The remaining 31 are every r1 active-family exclusion. Bytes are built/expected
symbol extents; strict differing lines include relocation differences.

| Overlay / function | Lines off | Built / expected B | Earlier work / family decision |
|---|---:|---:|---|
| st1a `func_801022DC` | 7 | 344 / 348 | stageasm42 r2: branch-local cursor, u32 shade and grey reuse; j418 protected 30m exhausted. Earlier swfixst1b, stageasm24, sw29, smallasm2, sweep89/90: flat bank versus invalid 2-D row, packet/lookup forms and rejected volatile/local candidates. |
| st1a `func_80122DEC` | 8 | 436 / 436 | stageasm42 r1/r2: nested live step, product/counter/endpoint forms; j411 rejected signature/device; protected j416 30m no gain. Excluded this round. |
| st1a `func_80122FA0` | 8 | 436 / 436 | stageasm42 r1/r2: same fade forms; j412 rejected signature; protected j417 30m no gain. Excluded this round. |
| st1a `func_8012C1C0` | 17 | 104 / 104 | stageasm42 r1/r2, sweep71/72/76, farmhits7: widths, corners/cells/differences, early returns, subtraction, bounds and result variables; four searches best 120, no legal match. Separate player arrays must stay separate. |
| st1a `func_80129BD8` | 24 | 332 / 336 | stageasm42 r1/r2, swfixst1a, stageasm24, stageasm1, farmhits24, smallasm2: sequential full-width trig, typed subrecords, frame/shade/RGB variants, camera real arrays; r2 RGB multiply improved to 24. |
| st1a `func_8011CB80` | 45 | 724 / 716 | stageasm42 r1, swfixst1b, farmhits17: choice/branch/ternary/combined condition, dispatch/loop/countdown and shared stores; no improvement. Constants occupy extra saved registers. |
| st1a `func_8011C080` | 48 | 480 / 480 | stageasm42 r1, swfixst1a, stageasm24, sweep95/100, smallasm2: bank/branch/loop and narrow index forms; several farm searches (j332 30m) rejected duplicate branch/empty loop candidate. Keep real narrow-index evidence. |
| st1a `func_80121968` | 51 | 680 / 684 | stageasm42 r1, swfixst1b, farmhits17: fieldwise and grouped position copies, separate scales, product widths and matrix scope; one-use raw matrix pointer refused. |
| st1a `func_80121C14` | 56 | 704 / 704 | stageasm42 r1, swfixst1b, farmhits17: strict -2001 threshold, grouped position/fixed copies, velocity/scale widths, difficulty branches; real typed position improved 59 to 56. |
| st1a `func_8011BDD8` | 112 | 632 / 680 | stageasm42 r1, swfixst1b, farmhits17: typed bands, coordinate/width/shade and sequenced trig/while forms; full-width allocator-clobbered delta and byte loop required. |
| st1a `func_80128F2C` | 153 | 752 / 864 | stageasm42 r1, stageasm36/37/34, farmhits24: real Ent8 entries and signed radius improved 183 to 153. Older packet-uninitialized/frame-device drafts refused. |
| st1d `func_80111D78` | 174 | 1196 / 1248 | stageasm42 r1, sweep74/99, hard.md: group loop 912/1248 versus macro 1196/1248; typed IDX row and logical condition worse. Earlier 30m best 2945 not adopted; 25m farm queued out. |
| st1a `func_80108318` | 14 | 764 / 776 | Still excluded: family open elsewhere. st00:Stg_bounce_update FUNCTIONAL; st09:Stg_bounce_update FUNCTIONAL; st14:Stg_bounce_update FUNCTIONAL; st1d:Stg_bounce_update FUNCTIONAL Earlier: families5/farmhits7: family port, 14 lines; farmperm4 best 70. |
| st1a `func_8010CBD4` | 0 | 1080 / 1080 | Still excluded: family open elsewhere. st00:func_80106B10 MATCHING; st09:func_8010A13C FUNCTIONAL; st14:func_80108290 UNKNOWN; st1d:func_80113238 MATCHING Earlier: devsweep2/swfix7/sweep98: early address/load and store-order device; plain packed-delay form 41 lines, 1040/1080 B. |
| st1a `func_8010D124` | 0 | 352 / 352 | Still excluded: family open elsewhere. st00:Stg_interactive_object_talk FUNCTIONAL; st09:Stg_interactive_object_talk FUNCTIONAL; st0e:Stg_interactive_object_talk FUNCTIONAL; st13:Stg_interactive_object_talk FUNCTIONAL; st14:Stg_interactive_object_talk FUNCTIONAL; st1d:Stg_interactive_object_talk FUNCTIONAL Earlier: devsweep2/functd7: one-field raw pointer D7; inline form 21 lines, 344/352 B. |
| st1a `func_8010D7E8` | 24 | 292 / 300 | Still excluded: family open elsewhere. st09:Stg_actor_init FUNCTIONAL; st14:Stg_actor_init FUNCTIONAL Earlier: families3/stageasm5/sweep82/walkstops1/farmwalk1: late init stores and folded global reload; 292/300 B plain form. |
| st1a `func_8010DDAC` | 1 | 248 / 248 | Still excluded: family open elsewhere. st09:func_8010DB84 FUNCTIONAL; st14:func_8010BCD8 FUNCTIONAL Earlier: devsweep2: raw single-field pointer D7; matching form requires that device. |
| st1a `func_8010E470` | 8 | 124 / 128 | Still excluded: family open elsewhere. st09:func_8010E248 FUNCTIONAL; st14:func_8010C39C FUNCTIONAL Earlier: families3/18/stageasm1/24/34/36/smallasm1: state-increment/store variants; 124/128 B, hoisted state load; score-zero empty loop rejected. |
| st1a `func_8010E9E4` | 6 | 400 / 400 | Still excluded: family open elsewhere. st09:Stg_ground_obj_init FUNCTIONAL; st13:Stg_ground_obj_init FUNCTIONAL Earlier: devsweep2: early table load; inline-at-store form 14 lines. |
| st1a `func_8010EB74` | 4 | 232 / 232 | Still excluded: family open elsewhere. st09:func_8010E94C FUNCTIONAL; st13:func_8010F4A0 FUNCTIONAL Earlier: devsweep2/functd7: early subrecord pointer with only one use remains D7. |
| st1a `func_8010FB10` | 4 | 384 / 384 | Still excluded: family open elsewhere. st09:func_8010F8E8 FUNCTIONAL; st13:func_8011043C FUNCTIONAL Earlier: devsweep2: early read/address and unexplained store ordering remain excluded. |
| st1a `func_80116874` | 21 | 304 / 316 | Still excluded: family open elsewhere. st13:func_80100CA0 FUNCTIONAL Earlier: sweep82/83/stageasm24/farmhits24/walkstops1/farmwalk1: plain address-at-use 304/316 B; early single-use pointer refused. |
| st1a `func_80116C10` | 1 | 248 / 248 | Still excluded: family open elsewhere. st13:func_8010103C FUNCTIONAL Earlier: devsweep2: raw single-field pointer D7; matching form requires that device. |
| st1a `func_80117658` | 1 | 88 / 88 | Opened: all other members MATCHING. st13:func_80101A84 MATCHING Port the existing device-free sibling; keep/add independent test first. Earlier: devsweep2 old D7 form refused; stageasm18 explicitly removed pointer in st13 sibling and identified this port. |
| st1a `func_80120950` | 76 | 728 / 772 | Still excluded: family open elsewhere. st03:func_801125F8 FUNCTIONAL; st05:func_8012478C FUNCTIONAL; st0e:func_8010714C FUNCTIONAL; st14:func_801115E0 FUNCTIONAL Earlier: families4/sweep100: plain walk 75 lines, 716/772 B; dead SVECTOR draft 59 lines is not retained. |
| st1a `func_80124158` | 129 | 1228 / 1216 | Still excluded: family open elsewhere. st00:func_80111810 FUNCTIONAL; st09:func_801179AC FUNCTIONAL; st0e:func_8010918C FUNCTIONAL; st13:func_80105088 FUNCTIONAL; st14:func_801012CC FUNCTIONAL; st1d:func_801109A4 FUNCTIONAL Earlier: families5/sweep99/hard.md: stage-watch port, ordering of flag edge/bit number; two prior searches of sibling did not solve temp coalescing. |
| st1a `func_80125E80` | 184 | 860 / 932 | Still excluded: family open elsewhere. st09:func_8011A09C FUNCTIONAL; st0e:func_8010D448 FUNCTIONAL; st13:func_80108B70 FUNCTIONAL; st14:func_80104B38 FUNCTIONAL Earlier: families5/sweep72/hard-ptrorder: map/row/index/tile typed drafts, stack/loop variants; several searches, prior best 55 lines but not current legal baseline. |
| st1d `func_80106560` | 14 | 764 / 776 | Still excluded: family open elsewhere. st00:Stg_bounce_update FUNCTIONAL; st09:Stg_bounce_update FUNCTIONAL; st14:Stg_bounce_update FUNCTIONAL; st1a:Stg_bounce_update FUNCTIONAL Earlier: families5/farmhits7: same 764/776 B family, 14 lines; farmperm4 best 70. |
| st1d `func_80108670` | 10 | 408 / 408 | Still excluded: family open elsewhere. st09:Stg_actor_variant_init FUNCTIONAL; st0e:Stg_actor_variant_init FUNCTIONAL; st13:Stg_actor_variant_init FUNCTIONAL; st14:Stg_actor_variant_init FUNCTIONAL Earlier: devsweep2: raw single-field pointer D7 remains excluded. |
| st1d `func_8010965C` | 6 | 268 / 268 | Still excluded: family open elsewhere. st09:func_8010BED8 FUNCTIONAL; st0e:func_80103710 FUNCTIONAL; st14:func_8010A02C FUNCTIONAL; st1d:func_8010E278 FUNCTIONAL Earlier: devsweep2/farmhits25: inline pointer 4 lines, 264/268 B; score 10 needs junk/chained assignment. |
| st1d `func_80109C28` | 16 | 340 / 340 | Still excluded: family open elsewhere. st09:func_8010C4A4 ASM; st0e:func_80103CDC ASM; st13:func_8010DEF4 FUNCTIONAL; st14:func_8010A5F8 FUNCTIONAL Earlier: families3/stageasm7/23/sweep100: fade channel-load/mask scheduling; target loads blue twice. |
| st1d `func_80109F78` | 15 | 200 / 200 | Still excluded: family open elsewhere. st09:func_8010C7F4 ASM; st0e:func_8010402C ASM; st13:func_8010E244 FUNCTIONAL; st14:func_8010A948 FUNCTIONAL; st1d:func_8010EB88 FUNCTIONAL Earlier: stageasm7/23/smallasm1/hard.md: fade load/pack order; sibling best 800 not close. |
| st1d `func_8010A040` | 12 | 236 / 236 | Still excluded: family open elsewhere. st09:func_8010C8BC ASM; st0e:func_801040F4 ASM; st13:func_8010E30C FUNCTIONAL; st14:func_8010AA10 FUNCTIONAL; st1d:func_8010EC50 FUNCTIONAL Earlier: stageasm7/23/smallasm1/hard.md: turn plus fade, duplicate blue load and pack-register order. |
| st1d `func_8010A9CC` | 0 | 180 / 180 | Still excluded: family open elsewhere. st09:Stg_actor_reaction_begin FUNCTIONAL; st0e:Stg_actor_reaction_begin FUNCTIONAL; st13:Stg_actor_reaction_begin FUNCTIONAL; st14:Stg_actor_reaction_begin FUNCTIONAL; st1d:Stg_actor_reaction_begin_alt FUNCTIONAL Earlier: devsweep2/functd7: real bytes64 view does not remove the second single-use pointer D7. |
| st1d `func_8010E278` | 6 | 268 / 268 | Still excluded: family open elsewhere. st09:func_8010BED8 FUNCTIONAL; st0e:func_80103710 FUNCTIONAL; st14:func_8010A02C FUNCTIONAL; st1d:func_8010965C FUNCTIONAL Earlier: devsweep2/farmhits25: inline pointer 4 lines, 264/268 B; score 10 needs junk/chained assignment. |
| st1d `func_8010E384` | 14 | 268 / 272 | Opened: all other members MATCHING. st09:func_8010BFE4 MATCHING; st0e:Stg_state_tint_step MATCHING; st13:Stg_state_tint_step MATCHING; st14:func_8010A138 MATCHING; st1d:Stg_state_tint_step_alt MATCHING Port the existing device-free sibling; keep/add independent test first. Earlier: sweep79/80/farmwalk1: channel/hold/load order and pointer forms; 40m local and 90m farm searches rejected scratch-local candidate. |
| st1d `func_8010EB88` | 15 | 200 / 200 | Still excluded: family open elsewhere. st09:func_8010C7F4 ASM; st0e:func_8010402C ASM; st13:func_8010E244 FUNCTIONAL; st14:func_8010A948 FUNCTIONAL; st1d:func_80109F78 FUNCTIONAL Earlier: stageasm7/23/smallasm1/hard.md: same fade load/pack order as 09F78. |
| st1d `func_8010EC50` | 12 | 236 / 236 | Still excluded: family open elsewhere. st09:func_8010C8BC ASM; st0e:func_801040F4 ASM; st13:func_8010E30C FUNCTIONAL; st14:func_8010AA10 FUNCTIONAL; st1d:func_8010A040 FUNCTIONAL Earlier: stageasm7/23/smallasm1/hard.md: same turn/fade load order as A040. |
| st1d `func_8010F5DC` | 0 | 180 / 180 | Still excluded: family open elsewhere. st09:Stg_actor_reaction_begin FUNCTIONAL; st0e:Stg_actor_reaction_begin FUNCTIONAL; st13:Stg_actor_reaction_begin FUNCTIONAL; st14:Stg_actor_reaction_begin FUNCTIONAL; st1d:Stg_actor_reaction_begin FUNCTIONAL Earlier: devsweep2/functd7: raw single-field pointer D7; bytes64 alone insufficient. |
| st1d `func_801109A4` | 129 | 1228 / 1216 | Still excluded: family open elsewhere. st00:func_80111810 FUNCTIONAL; st09:func_801179AC FUNCTIONAL; st0e:func_8010918C FUNCTIONAL; st13:func_80105088 FUNCTIONAL; st14:func_801012CC FUNCTIONAL; st1a:func_80124158 FUNCTIONAL Earlier: sweep74/99/nearmiss1/hard.md: stage watch; return-type variants identical, edge-before-bit improved old draft; restricted searches exhausted. |
| st1d `func_801113A4` | 182 | 860 / 936 | Still excluded: family open elsewhere. Non-identical spawner relatives st13:func_80108B70 and st1a:func_80125E80 remain FUNCTIONAL. Earlier: sweep67/69/70/71/72/ovlbig1: stage spawn-pass model; macro/loop/width drafts, 30m search best 1190, no zero. |
| st1d `Stg_anim_palette_step` | 11 | 500 / 500 | Still excluded: family open elsewhere. st00:Stg_anim_palette_step MATCHING; st02:func_80105E60 MATCHING; st03:Stg_anim_palette_step FUNCTIONAL; st05:Stg_anim_palette_step FUNCTIONAL; st07:func_80105034 MATCHING; st08:Stg_anim_palette_step FUNCTIONAL; st0b:Stg_anim_palette_step FUNCTIONAL; st0d:Stg_anim_palette_step MATCHING; st13:func_80113D98 MATCHING; st14:Stg_anim_palette_step MATCHING; st15:Stg_anim_palette_step MATCHING; st16:Stg_anim_palette_step MATCHING; st17:Stg_anim_palette_step FUNCTIONAL; st1a:Stg_anim_palette_step MATCHING; st1e:func_801034B8 MATCHING Earlier: sweep65/66/67/70/74, devsweep2/3, stageasm44/45/47, hard-ptrorder: intermediate halfword store refused; shared frame slot alone is allowed. |
| st1d `func_80113788` | 21 | 344 / 352 | Still excluded: family open elsewhere. st00:Stg_interactive_object_talk FUNCTIONAL; st09:Stg_interactive_object_talk FUNCTIONAL; st0e:Stg_interactive_object_talk FUNCTIONAL; st13:Stg_interactive_object_talk FUNCTIONAL; st14:Stg_interactive_object_talk FUNCTIONAL; st1a:Stg_interactive_object_talk FUNCTIONAL Earlier: stageasm7/sw29/smallasm2: group address at use 20-21 lines, 344/352 B; early single-use pointer refused. |

Device exclusions and the prohibited functions/family remain excluded. A partial
family with one MATCHING member is still open: in particular 0CBD4 and
Stg_anim_palette_step are not opened by this inventory. The state-tint family
has a completed same-overlay member (`Stg_state_tint_step_alt`); 17658 has completed
st13 `func_80101A84`. The latter needs a test before the matching-form port.

## Retry figures

| Function | Start | End | Form | Built / expected B | Result / remaining difference |
|---|---:|---:|---|---:|---|
| st1a `func_8011CB80` | 45 | 45 | FUNCTIONAL unchanged | 724 / 716 | Chained choice store, local choice and history snapshot: 54/51/47 lines, 732/724/724 B; rejected. Dispatch/register/branch scheduling remains. |
| st1a `func_8011C080` | 48 | 37 | FUNCTIONAL improved | 480 / 480 | Reuse the signed scan index for both weighted loops. Toggling the flag before/after bank selection: 59 lines at 476/480 B. Wider shared index: 84 lines, 424 B; narrow width and reuse have measured comments. |
| st1a `func_80121968` | 51 | 51 | FUNCTIONAL unchanged | 680 / 684 | Assembly/source audit found no new angle beyond recorded copy/product/matrix variants. Raw single-use matrix pointer still refused. |
| st1a `func_80121C14` | 56 | 56 | FUNCTIONAL unchanged | 704 / 704 | Whole typed motion view: 82 lines, 720 B; rejected. Retain real position subrecord and strict -2001 threshold. |
| st1a `func_8011BDD8` | 112 | 112 | FUNCTIONAL unchanged | 632 / 680 | Assembly/source audit: allocator-clobbered delta and trig/source reload order prevent the tempting hoist; recorded band/width variants exhausted. |
| st1a `func_80128F2C` | 153 | 134 | FUNCTIONAL improved | 768 / 864 | Six initialized endpoint halfwords in a real local aggregate. All six fields are consumed; no padding/uninitialized halves. Byte index, earlier entry initialization, and both: 156/155/154 lines at 788/756/784 B; rejected. Loop/frame/call scheduling remains. |
| st1d `func_80111D78` | 174 | 142 | FUNCTIONAL improved | 1220 / 1248 | Scan the actual StgSpawnMap array by index. Byte match flag: 174 lines, 1204 B; unsigned bounds: 174 lines, 1196 B; rejected. Window-walk register/stack allocation remains. |
| st1a `func_80117658` | 1 | 0 | MATCHING | 88 / 88 | Port completed st13 form, removing the early single-use pointer. Normal PS1 byte identity; new independent fixture first in its own commit. Naming pass keeps func_ until action semantics are known, consistent with st13. |
| st1d `func_8010E384` → `Stg_state_tint_step` | 14 | 0 | MATCHING | 272 / 272 | Port completed same-overlay tint form and use the family name. Normal PS1 byte identity; retained independent fixture uses the real StgRec callback signatures. |
| st1a `func_801022DC` | 7 | 7 | FUNCTIONAL unchanged | 344 / 348 | No fresh angle after prior protected j418 search and r2 lookup/cursor forms; no repeated search. |
| st1a `func_8012C1C0` | 17 | 17 | FUNCTIONAL unchanged | 104 / 104 | No fresh angle beyond recorded cell/corner/width/bounds variants; no repeated search. |
| st1a `func_80129BD8` | 24 | 24 | FUNCTIONAL unchanged | 332 / 336 | No fresh angle beyond recorded typed records/camera/frame/shade/packing variants. |

All seven priority functions were audited in order; five received compiled
form trials, with three closer forms retained. The two opened family ports were
completed. The final three were not retried without a new angle. No permuter
was launched: prior searches already cover the remaining near misses, and the
new family forms matched directly. Fades remain excluded at 8 lines each; the
29 still-open active-family entries above remain excluded. No prohibited
function, compiler flag, cut, or foreign overlay was changed.

## Remaining eligible ranking

| Rank | Function | Lines | Built / expected B |
|---:|---|---:|---:|
| 1 | st1a `func_801022DC` | 7 | 344 / 348 |
| 2 | st1a `func_8012C1C0` | 17 | 104 / 104 |
| 3 | st1a `func_80129BD8` | 24 | 332 / 336 |
| 4 | st1a `func_8011C080` | 37 | 480 / 480 |
| 5 | st1a `func_8011CB80` | 45 | 724 / 716 |
| 6 | st1a `func_80121968` | 51 | 680 / 684 |
| 7 | st1a `func_80121C14` | 56 | 704 / 704 |
| 8 | st1a `func_8011BDD8` | 112 | 632 / 680 |
| 9 | st1a `func_80128F2C` | 134 | 768 / 864 |
| 10 | st1d `func_80111D78` | 142 | 1220 / 1248 |

## Independent fixture evidence

The new `st1a_func_80117658` test covers every flag/counter byte pair (65,536
fixtures), callback changes to both bytes, post-call counter reload, modulo-byte
wrap, the untouched record image and exact helper choice/arguments. PASS:
327,682 checks. Increment 1→2 killed 65,280 checks; restored PASS. The fixture
was committed before the production port. The retained tint test passed 2,022
checks after fixing its production and table callback prototypes to `StgRec *`.
The shared spark family test passed 2,077 checks (including signed-radius cases),
and the spawn-pass model passed 421 checks. Weighted choice passed 27,282 checks.
Final normal/sanitizer farm evidence is recorded in the task report.
