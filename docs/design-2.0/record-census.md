# F04 · Which records need work?

## Decision page

**Keep the sweep stopped.** Start with the existing views and pass named values at the hooks. Ask for a typing batch only when a particular hook needs a missing member. The estimates below count typing tasks, separate from feature implementation. Nothing here authorizes a retype.

| Feature | Reads and writes in the proposed path | Coverage at 1.0.1 and proposed batch |
|---|---|---|
| [Controls B](controls.md) | Read pad layout, inversion, aim mode and stage override in Game_work. Read Player_work input gating, button masks, mode and weapon action. Supply held/edge input and movement during fire. Read target position and pass aim to the camera. | Partial. GameWork and PL_WORK have gaps (including player +108 and +11C in hex). actor_actions.c already has ActRec, ActButtons, SeekRec, PoolHead and SeekPoolSlot50. CameraWork is partial. Keep pitch on PC and use Camera_get_shot_pitch. **First candidate, 1–2 tasks, medium risk**, only for input or weapon fields the hooks cannot take from locals. Check both script flags and recoil. |
| [Skip C and text T1](cutscene-skip.md) | Read Scene_work activity/mode, pad edge, seen flag and loading state. Override the skip decision. Read and advance Moji_work window input, speed, waits and voice state through the command loop. Compare Sce_flag, inventory, Game_zenny, chapter and Stage_request across runs. | SceneRec, MojiSlot, MojiScriptCmd and Stg_req exist. Sce_flag is a byte array, Game_work has separately named globals and partial views. Preserve choice and command execution. **0 tasks** for the decision hook. If a wait is opaque, **1 window member, medium risk**. |
| [Renderer](renderer.md) | Read GPU packets, GTE transforms and VRAM for presentation. For interpolated drawing (foundation F04, GPU-Q5), snapshot player and actor position, camera, root and joint poses. Write only presentation data. | Packet and MATRIX types, StgPos, PL_WORK, StgRec and CameraWork exist. Actor_joint_pose_build (actor_anim.c) chooses joint storage at +0x240 for class 40 and +0x1E8 otherwise by byte arithmetic. **0** for presentation. **2–3 tasks, high risk** if capturing poses requires typed joint spans. Prove each pool extent and lifetime before interpolating. |
| [Save A, F1 and timer](save-timer.md) | Read Stg_req, stage/entry, transition and timer requests, scenario flags, player position/yaw and elapsed time. Write entrance position/yaw in Cd_sector_ring before sealing. Read slot labels and write the separate timer extension. | Stg_req, PL_WORK and SaveSlotRecord exist. GameWork is partial. Save_image_build in memcard_save.c packs raw bytes. **1–2 tasks, high risk** for a bounded saved-place view and a new PC extension if needed. Keep the two timer request globals separate. Use stage/area plus Sce_flag for refusals. No boss type until a specific live signal is proven necessary. |
| [Glyphs A](glyphs.md) | Read bindings and font uploads. Replace eight cells in PC VRAM. Draw the prompt separately. | **0 tasks**. No actor access. Optional B can read typed MojiSlot and MojiTextCell at draw time. |

### Recheck of the three historical deferrals

* **StgScriptCurB** remains a candidate. In st1a/text.c near line 1926 the second channel uses unsigned views at +2/+5 over signed StgScriptCur indices. One task, medium risk from sign extension at indexing.
* **TitleCtl / SceneRec** already merged. See include/ovl/titlectl.h and include/scenerec.h (m7-frenb1 P1). Zero tasks.
* **st1a transform** has a St1aTransform view (include/ovl/st1a_decls.h). The eight word stores at E0 kind 3B +0x18 remain in effects.c near line 365. One task only if needed, high risk from mixed MATRIX and word access, padding and slot extent.

Require a separate go for each batch and the [F04 proofs](foundation.md#proof-for-each-step), including both PS1 identity and the PC comparison.

## Measurement appendix

Reproduce at this revision with a built US tree in MJS. Run `ninja` then
`.venv/bin/python tools/reccensus.py inventory`. Use `summary` for the tables alone
and `sample` for the manual audit list. The input hashes pin the 1.0.1 C and
overlay headers. A later source revision requires a fresh review of spellings,
table bounds and dispatch membership. A GAP exits nonzero.

### What counts

* The key is **stage, pool, f02**, all numbers in hex. In main/game_states.c the
  six stage pool walkers use the tables installed at scratch offsets 58 through
  6C. Each stage from st00 through st1e installs six. Pools 20 and 40 have a
  second index. Take the union of all non-null subhandlers, including sparse
  rows. The other four tables give direct targets. Skip null root slots.
* Follow named `PS1_FN` arrays transitively on the incoming pointer, including
  parenthesized casts, direct pointer views, the st05 OBJ macro and the st18
  local function pointer. Inventory CALL rows show each indexed dispatch in a
  handler as followed, on another object or computed. Unsupported forms stop
  the census with a GAP. Ordinary callees have no inferred ownership.
  Membership does not prove reachability in play.
* An independent source pass split function bodies at `PS1_FN`, read array
  names and checked first arguments including two condition calls by hand
  (st0e/switches_and_objects.c:2826 and st14/boss_and_lake_group.c:3538).
  It supplied the expected 1,097 distinct handler/table edges. Both passes
  use the same ELF reader and traversal. Separate digests guard the edges
  and the 15,867 key/handler memberships across 5,124 distinct handlers.
* Join HANDLER to SITE by source unit and function. The last HANDLER column
  lists views observed on the incoming slot (parameter and direct casts with
  recorded layouts, including generic views). Take their union over a key.
  For example st05 pool 20 kind 4E uses StgLeashRec in its state handlers.
  A question mark means no recognized view in that body. A shared view alone
  leaves the tail unresolved. No type is inferred from a similar kind elsewhere.
* Count one tag per physical line containing `PS1-layout`, including extended
  comments and prose. The literal `/* PS1-layout */` count is a subset. Add
  one per PS1_SET_, PS1_GET_ or PS1_COPY_ invocation, even on a tagged line.
  The separate text count uses adjacent opening parentheses. A space followed
  by a reference in commentary is prose. Both conditional arms count.
  File, line, column and form identify a site. OUTSIDE retains the complement
  in src/main and src/ovl, including support overlays without these roots.
* **kind** counts a single direct byte offset on the incoming StgRec view
  in +C4–CB, +180–2C7 or +308–573 (hex, inclusive). These are the replaceable
  STG_REC_0C4_GENERIC and STG_REC_180_GENERIC regions and the tail from
  STG_REC_308 to the asserted size 0x574 in include/ovl/stgrec.h.
  [Record kinds](../record-kinds.md) shows how StgProbeRec, St0dVertexRec
  and StgShooterRec replace these regions. This identifies candidate storage.
  The member type, use of padding and actual extent still need proof per kind.
  **pair** requires adjacent shared members accessed together, including
  vel_x and vel_y. **other** needs
  a separate record view or kind descriptor. **script** requires an explicit
  byte-stream annotation. **scratch** needs a scratch operation or an
  unambiguous scratchpad expression. **UNKNOWN** includes mixed bases, loose
  aliases, single head fields, prose and operations without such evidence.
  The UNKNOWN share measures how often this method abstains. It cannot
  estimate the fraction of objects needing new types.

### Results

Of 730 keys, 13 point to a single null subhandler (EMPTY). The other 717 have
at least one target. The six mixed state spans in SPLITS end after 2, 2, 3,
3, 2 and 6 function words in declaration order. The st18 type 0E child span
has three targets followed by 14 bytes of data. The three tile variant arrays each have three pointers
before eight data words. See the checks in state_words. The inventory includes
st1a's two variant cue tables and its track cue alias.

| Scope | Tags (literal subset) | SET | GET | COPY | kind | pair | other | script | scratch | UNKNOWN | Total |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Handlers | 3959 (2842) | 69 | 50 | 7 | 294 | 11 | 31 | 7 | 0 | 3742 | 4085 |
| Outside | 5310 (3204) | 298 | 189 | 11 | 121 | 13 | 26 | 1 | 93 | 5554 | 5808 |
| Both | 9269 (6046) | 367 | 239 | 18 | 415 | 24 | 57 | 8 | 93 | 9296 | 9893 |

**91.6% UNKNOWN in handlers.** Use the locations to review a proposed hook.
The scanner deliberately recognizes few layouts in the shared head. Even a
specialized subrecord can live there. In the 60-site stratified audit (seed
20261221), 37 positive labels agreed with inspection. Of 23 abstentions,
13 were resolvable with surrounding code. No handler site was labeled scratch.
The class mix in this sample differs from the population.

### Totals by overlay

| Overlay | Pool/kinds | Unique sites | UNKNOWN | UNKNOWN % |
|---|---:|---:|---:|---:|
| st00 | 32 | 327 | 297 | 90.8 |
| st01 | 2 | 0 | 0 | – |
| st02 | 12 | 2 | 2 | 100.0 |
| st03 | 31 | 105 | 101 | 96.2 |
| st04 | 36 | 89 | 86 | 96.6 |
| st05 | 63 | 345 | 327 | 94.8 |
| st06 | 51 | 129 | 101 | 78.3 |
| st07 | 10 | 19 | 19 | 100.0 |
| st08 | 38 | 119 | 116 | 97.5 |
| st09 | 25 | 411 | 362 | 88.1 |
| st0a | 23 | 191 | 165 | 86.4 |
| st0b | 29 | 240 | 217 | 90.4 |
| st0c | 16 | 103 | 97 | 94.2 |
| st0d | 24 | 85 | 85 | 100.0 |
| st0e | 24 | 200 | 192 | 96.0 |
| st0f | 16 | 11 | 11 | 100.0 |
| st10 | 31 | 155 | 148 | 95.5 |
| st11 | 15 | 51 | 48 | 94.1 |
| st12 | 10 | 45 | 41 | 91.1 |
| st13 | 28 | 231 | 190 | 82.3 |
| st14 | 27 | 143 | 137 | 95.8 |
| st15 | 7 | 3 | 3 | 100.0 |
| st16 | 6 | 10 | 10 | 100.0 |
| st17 | 28 | 103 | 91 | 88.3 |
| st18 | 6 | 2 | 2 | 100.0 |
| st19 | 23 | 149 | 139 | 93.3 |
| st1a | 48 | 290 | 248 | 85.5 |
| st1b | 24 | 61 | 59 | 96.7 |
| st1c | 9 | 15 | 15 | 100.0 |
| st1d | 19 | 444 | 426 | 95.9 |
| st1e | 17 | 7 | 7 | 100.0 |
| All | 730 | 4085 | 3742 | 91.6 |

### Breakdown by pool and kind

Hex kind followed by total/UNKNOWN. A bare kind has zero sites. Shared handlers count once per key here and once per overlay above.

| Overlay | Pool | Kinds |
|---|---|---|
| st00 | 20 | 03=121/120 0A 19=25/21 1D 1F=9/7 35=10/10 |
| st00 | 40 | 02=49/31 04=6/2 05 08 |
| st00 | 60 | 06=15/15 0A=15/15 |
| st00 | 80 | 00 02 03 04 05 06 09 0F=2/2 |
| st00 | C0 | 01=4/4 03 04 21 |
| st00 | E0 | 00=6/6 01=15/15 02 03 05=12/12 06=18/17 07=7/7 08=13/13 |
| st01 | 20 | 0A |
| st01 | C0 | 20 |
| st02 | 20 | 0A 27 |
| st02 | 40 | 05 06=1/1 07 |
| st02 | 80 | 00 01 06 07 |
| st02 | C0 | 04 06 |
| st02 | E0 | 0D=1/1 |
| st03 | 20 | 00=15/14 05=15/14 06=15/14 09=14/14 10=6/6 11=15/14 13=15/14 14=15/14 24=22/22 25=24/23 26=26/26 2D=15/14 30=15/14 39=14/14 44=15/14 45=15/14 49=15/14 4E 62=10/9 |
| st03 | 60 | 0C=12/12 0E=5/5 11 15=3/3 1A=11/11 |
| st03 | 80 | 00 |
| st03 | C0 | 04 10=2/1 11=6/6 14 |
| st03 | E0 | 0B=3/3 38=2/2 |
| st04 | 20 | 00=16/14 05=16/14 06=16/14 09=19/17 0D=22/20 0F=19/17 11=16/14 13=25/22 15=16/14 16=16/14 17=16/14 1B=16/14 24=16/14 26=16/14 2A=16/14 2D=16/14 30=16/14 38=16/14 39=16/14 3A=16/14 3F=16/14 42=16/14 45=16/14 47=16/14 49=16/14 4A=16/14 4C=16/14 4D=16/14 53=16/14 |
| st04 | 60 | 0E=13/13 2C=15/15 |
| st04 | C0 | 15 16 |
| st04 | E0 | 0B=5/5 19=15/15 1C=4/4 |
| st05 | 20 | 00=55/50 05=22/20 06=12/12 07=3/3 09=12/12 0C=1/1 0D=22/20 0F=22/20 10=6/6 11=12/12 13=12/12 15=12/12 16=22/20 17=22/20 1A=47/40 1B=22/20 1C=42/42 22=22/20 24=16/16 25=22/20 26=12/12 28 2A=13/13 2D=22/20 30=22/20 32=5/5 34=12/12 38=22/20 39=22/20 3A=22/20 42=22/20 45=22/20 47=22/20 49=22/20 4A=22/20 4D=22/20 4E |
| st05 | 40 | 00=45/41 09=2/2 |
| st05 | 60 | 01=2/2 04=2/2 06=10/10 0D=1/1 11 1A=12/12 1F=11/11 22=6/6 2E=6/6 |
| st05 | 80 | 0B |
| st05 | C0 | 00 01 02 04 |
| st05 | E0 | 0B=5/5 0E=2/2 0F=4/4 18=1/1 19=13/13 1C=1/1 1D=1/1 1E=11/11 23=23/23 32=1/1 |
| st06 | 20 | 00=12/11 05=10/10 06=10/10 09=10/10 0A=10/10 0B 0D=10/10 0F=10/10 10=7/7 13=10/10 14 15=10/10 16=10/10 20=14/11 22=10/10 23=2/2 24=13/13 25 26=10/10 28=10/10 2A=10/10 2D 2E=1/1 2F=2/2 30=10/10 32 3A=10/10 3F 42=10/10 44=10/10 45=10/10 4E |
| st06 | 40 | 0B=3/0 0D=36/15 |
| st06 | 60 | 00=3/3 04=2/2 06=4/4 0F=2/2 10 11 16=1/1 29=1/1 2D=3/3 |
| st06 | 80 | 0B 0C |
| st06 | C0 | 07 08 |
| st06 | E0 | 0A=10/10 0B=5/5 13=7/7 1D=1/1 |
| st07 | 20 | 00=1/1 0B=1/1 28 2B=1/1 |
| st07 | 40 | 09=1/1 0B=1/1 |
| st07 | 80 | 08 0D=2/2 |
| st07 | C0 | 04 |
| st07 | E0 | 14=12/12 |
| st08 | 20 | 08=19/19 09=11/11 10=8/8 11=11/11 13=11/11 17=11/11 1B=24/24 2D=11/11 30=11/11 3A=11/11 3F=11/11 42=11/11 44=11/11 49=11/11 4A=15/15 4D=11/11 4E=3/1 50=11/11 62=10/9 64=11/11 65=11/11 |
| st08 | 60 | 04=7/7 11 21 26=3/3 2F=3/3 |
| st08 | 80 | 0B |
| st08 | C0 | 04 0F=13/13 12=8/8 |
| st08 | E0 | 0B=4/4 18=2/2 19=2/2 1C=1/1 1D=1/1 1F 33=5/5 39=2/2 |
| st09 | 20 | 02=48/46 03=21/21 04=21/18 0E=56/52 13=7/7 19=14/11 35=9/9 37=91/87 3D=15/14 43=16/7 |
| st09 | 40 | 02=30/9 |
| st09 | 60 | 06=14/14 09=6/6 0A=15/15 0B=10/10 13=6/6 |
| st09 | 80 | 0F=2/2 |
| st09 | C0 | 02 0E 21 |
| st09 | E0 | 00 01=10/10 05=5/5 21=7/6 2F=8/7 |
| st0a | 20 | 00=40/38 09=10/10 0B 10=5/5 12=18/18 13=10/10 24=10/10 33=27/27 42=10/10 49=10/10 4E |
| st0a | 40 | 01=47/25 0B=2/0 |
| st0a | 60 | 01=3/3 02=1/1 03=13/13 06=7/7 09=3/3 2E=3/3 |
| st0a | 80 | 00 0F=2/2 |
| st0a | C0 | 0D |
| st0a | E0 | 12=10/10 |
| st0b | 20 | 11=11/11 12=33/33 1D=2/2 2B=2/2 2C=29/29 31 32=20/20 |
| st0b | 40 | 09 0B=3/3 0C=66/43 |
| st0b | 60 | 00 01 02 06=9/9 10 12=33/33 20=5/5 |
| st0b | 80 | 00 05 0B 0F 10 11=6/6 15=12/12 19 |
| st0b | C0 | 04 09 0C |
| st0b | E0 | 15=9/9 |
| st0c | 20 | 00=21/20 05=13/13 10=5/5 13=13/13 15=13/13 24=13/13 33=28/26 3B=12/12 4E=3/0 |
| st0c | 60 | 01=3/3 11 2E=6/6 |
| st0c | 80 | 05 0F=2/2 |
| st0c | E0 | 15=10/10 28=13/13 |
| st0d | 20 | 00=17/17 05=17/17 09=17/17 11=17/17 12=22/22 13=17/17 1D=2/2 22=17/17 38=17/17 3A=17/17 42=17/17 46 49=17/17 55 |
| st0d | 40 | 05=2/2 06=2/2 0E |
| st0d | 60 | 12=25/25 14=1/1 25 |
| st0d | 80 | 15=13/13 |
| st0d | C0 | 04 |
| st0d | E0 | 19 1C=1/1 |
| st0e | 20 | 1D 35=12/12 37=73/68 3E=7/5 |
| st0e | 40 | 05=2/2 06 |
| st0e | 60 | 0D=2/2 13=11/11 1A=11/11 1B=8/8 1C=17/17 1E=2/2 2A=12/12 |
| st0e | 80 | 11=15/15 18 |
| st0e | C0 | 0E 13 21 |
| st0e | E0 | 00=8/8 08 16=5/5 17 2C=1/1 2F=14/13 |
| st0f | 20 | 00=11/11 09=11/11 13=11/11 15=11/11 1D 24=11/11 26=11/11 30=11/11 3A=11/11 44=11/11 45=11/11 47=11/11 49=11/11 53=11/11 5E=11/11 |
| st0f | 40 | 06 |
| st10 | 20 | 00=8/7 09=18/18 0D=14/14 0F=14/14 10=5/5 13=14/14 15=14/14 16=14/14 1C 22=14/14 24=14/14 26=14/14 33=22/20 3B=15/15 42=14/14 44=14/14 4E=3/0 53=14/14 62=10/9 |
| st10 | 40 | 06 |
| st10 | 60 | 00=14/14 01=23/23 2D=1/1 2E=8/8 |
| st10 | 80 | 0B=1/1 0F=2/2 |
| st10 | E0 | 0B=15/15 18=3/3 19=3/3 1C=1/1 28=3/3 |
| st11 | 20 | 00=8/7 06=11/11 10=1/1 11=11/11 13=11/11 1C 33=10/8 42=11/11 |
| st11 | 40 | 06 |
| st11 | 60 | 01=2/2 2E=4/4 |
| st11 | 80 | 0F=2/2 |
| st11 | C0 | 0E |
| st11 | E0 | 0B 28=13/13 |
| st12 | 20 | 10=6/6 13=11/11 4E=3/0 62=8/7 |
| st12 | 40 | 06 |
| st12 | 60 | 11 14=4/4 |
| st12 | 80 | 05=1/1 |
| st12 | E0 | 0B=12/12 20 |
| st13 | 20 | 05=13/13 11=13/13 25=13/13 35=9/9 37=75/71 43=11/4 62=13/11 |
| st13 | 40 | 04=30/6 06 11=8/6 |
| st13 | 60 | 05=9/9 06=16/16 09=6/6 13=8/8 |
| st13 | 80 | 0F=2/2 13 |
| st13 | C0 | 04 10=2/1 11=14/14 14 18=1/1 1C 21 |
| st13 | E0 | 00 27 2B=5/5 2C=1/1 2F=8/7 |
| st14 | 20 | 03=30/30 1D 35=8/8 37=11/11 3D=17/16 4B=4/4 |
| st14 | 40 | 05=7/7 06 15 17=6/2 |
| st14 | 60 | 06=6/6 09=3/3 1A=21/21 23=1/1 28=7/7 |
| st14 | 80 | 0F 17 18 |
| st14 | C0 | 04 0E 17 21 |
| st14 | E0 | 00=6/6 16=7/7 2C=1/1 2D 2F=8/7 |
| st15 | 20 | 00 0A 5F 60=2/2 |
| st15 | 40 | 09 0B |
| st15 | C0 | 04=1/1 |
| st16 | 20 | 0A=4/4 1D 27=4/4 |
| st16 | 40 | 06=2/2 |
| st16 | 80 | 06 |
| st16 | C0 | 04 |
| st17 | 20 | 00 0A=2/2 12=30/30 27=4/4 32=1/1 4F 66 |
| st17 | 40 | 03=10/10 06=2/1 09 0A 0B=5/3 0F=8/2 12=10/8 |
| st17 | 60 | 00=13/13 01=2/2 02=4/4 07=4/3 2E=6/6 |
| st17 | 80 | 00 12=1/1 14 16 1A |
| st17 | C0 | 04 06 0A=1/1 1B |
| st18 | 20 | 0A |
| st18 | 40 | 05 06 |
| st18 | 80 | 0E |
| st18 | C0 | 0B |
| st18 | E0 | 1B=2/2 |
| st19 | 20 | 00=11/11 36=11/11 40=25/25 41=42/42 42=11/11 63=5/1 |
| st19 | 40 | 09=7/2 0A 0B=3/2 |
| st19 | 60 | 00=12/12 01=3/3 02=7/7 11 |
| st19 | 80 | 00 05 0B=1/1 0F=2/2 1B 1F |
| st19 | E0 | 0B=13/13 18=1/1 19=14/14 1C=3/3 |
| st1a | 20 | 03=34/34 11=13/13 30=1/1 35=9/9 3D=13/12 43=16/8 49 57=15/14 58 5A 5B=1/1 5D=1/1 |
| st1a | 40 | 05=1/0 06 09 0B 11=6/4 13=34/16 16=40/32 |
| st1a | 60 | 01=3/3 05=6/6 09=6/6 1A=16/16 30=1/1 32=16/14 33=8/8 34=17/17 35 |
| st1a | 80 | 0F=2/2 13 18 1C 1D 1E 20 21 |
| st1a | C0 | 04 19 21 |
| st1a | E0 | 00=9/9 26=1/1 29=10/10 2F=8/7 31 36 37 3A=2/2 3B=1/1 |
| st1b | 20 | 05=16/16 0A=1/1 10 11=16/16 13=16/16 14=16/16 25=16/16 2D=16/16 30=16/16 39=16/16 44=16/16 45=16/16 49=16/16 4E 62=11/10 |
| st1b | 40 | 05 06=4/4 |
| st1b | 60 | 11 14=4/4 |
| st1b | C0 | 10=1/0 11=18/18 14 1C |
| st1b | E0 | 0B=6/6 |
| st1c | 20 | 09=14/14 13=14/14 15=14/14 30=14/14 44=14/14 45=14/14 49=14/14 4A=14/14 |
| st1c | E0 | 22=1/1 |
| st1d | 20 | 02=43/40 03=39/39 0E=56/52 35=6/6 37=88/84 48=27/27 57=3/3 59=1/1 67=102/96 |
| st1d | 40 | 14=46/45 |
| st1d | 60 | 01=3/3 09=6/6 |
| st1d | 80 | 0F=5/5 |
| st1d | C0 | 04 1A 21 |
| st1d | E0 | 00=10/10 34 35=9/9 |
| st1e | 20 | 09 0A 13 17 26 27=1/1 2D 34 38 5C |
| st1e | 40 | 05 06 |
| st1e | 60 | 38=3/3 |
| st1e | 80 | 22=2/2 |
| st1e | C0 | 04 06 |
| st1e | E0 | 2A=1/1 |
