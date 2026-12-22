# F04 · Which records need work?

## Decision page

The census found 1,032 direct accesses to storage a kind can replace. A batch would name the fields one hook needs and still require a layout check for each kind.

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

Reproduce in a fresh US build in MJS. The input hashes pin the 1.0.1 C,
overlay headers and symbols. Timer hooks added later shift physical lines,
so read the pinned inputs in a separate directory with the current scanner
and byte-identical PS1 build. Use `summary` for the tables or `sample` for
the manual audit list in place of `inventory`.

```sh
ninja -j4
mkdir build/f04
git archive 59798a1cefcee5adc13061d567e8f941dc762498 src/main src/ovl include/ovl config | tar -x -C build/f04
mkdir build/f04/build
ln -s "$PWD/build/us" build/f04/build/us
cd build/f04
../../.venv/bin/python ../../tools/reccensus.py inventory
```

A new source snapshot requires a fresh review of spellings, table bounds
and dispatch membership. A GAP exits nonzero.

### What counts

* The key is **stage, pool, f02**, all numbers in hex. In main/game_states.c the
  six stage pool walkers use the tables installed at scratch offsets 58 through
  6C. Each stage from st00 through st1e installs six. Pools 20 and 40 have a
  second index. Take the union of all non-null subhandlers, including sparse
  rows. The other four tables give direct targets. Skip null root slots.
* Follow named `PS1_FN` arrays transitively on the incoming pointer, including
  parenthesized casts, chained pointer views and the st05 OBJ macro. For a
  bare local address, take the union of indexed loads on every branch. An
  unsupported load or missing assignment in a handler stops the census with
  a GAP. Inventory CALL rows include every overlay `PS1_FN` and the separate
  st18 function-pointer call. Ordinary callees have no inferred ownership.
  Membership does not prove reachability in play.
* The original separate source pass found 1,097 handler/table edges. Five
  calls through local addresses add two edges each (st08 and st0b puff
  effects, st0b, st0c and st12 source/child dispatch). Both passes share
  the ELF traversal. Separate digests guard the 1,107 distinct edges and
  the 15,892 key/handler memberships across 5,149 distinct handlers.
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
| Handlers | 4743 (3489) | 74 | 68 | 7 | 1032 | 17 | 33 | 7 | 0 | 3803 | 4892 |
| Outside | 4526 (2557) | 293 | 171 | 11 | 279 | 13 | 24 | 1 | 93 | 4591 | 5001 |
| Both | 9269 (6046) | 367 | 239 | 18 | 1311 | 30 | 57 | 8 | 93 | 8394 | 9893 |

**1,032 handler sites (21.1%) directly address replaceable storage.**
An independent grep found 1,467 overlay `PS1_FN` uses and one call through
a function-pointer local (st18/takeoff.c:330). Of these 1,468 inventory
rows, 1,112 follow the incoming slot (including both st18 assignments and
the call), 356 are listed only (29 computed and 327 outside handlers) and
zero are GAPs. None dispatch on another object in a handler.

**3,803 handler sites (77.7%) remain UNKNOWN.** The reasons describe what
the line shows. A local pointer can refer to the incoming slot, and a
single named member can appear alongside an indirect access.

| Reason | Handler sites |
|---|---:|
| Incoming offset +0–2B | 313 |
| +2C–37 | 64 |
| +38–47 | 74 |
| +48–4B | 21 |
| +4C–8F | 174 |
| +90–AB | 89 |
| +AC–C3 | 108 |
| +CC–17F | 218 |
| +2C8–307 | 37 |
| Multiple PS1-layout tags on one line | 129 |
| Incoming member | 243 |
| Local member | 165 |
| Local offset | 200 |
| Offset on another or unrecognized base | 127 |
| Mixed offsets, bases or scratch and record expressions | 214 |
| Declared byte-pointer local plus a constant or indexed by one | 769 |
| Prose | 211 |
| Unresolved expression | 647 |

Of the 127 offsets on other bases, 20 land in replaceable regions through
other incoming views (17 ObjHdr, two byte pointers and one StgVariantRec).

### Manual audit

Seed 20261221 draws up to ten handler sites per class, then fills to 60
without replacement. Inspection agreed with all 41 positive labels
(14 kind, 10 pair, 10 other, 7 script). There were no scratch labels.
Of 19 abstentions, five touch replaceable regions through other expressions
(st08 sub +1A and f350/f352, st1a gunner heading and ground group, st09
w374).
The st09 tile comparison reads f44/f46 together and the st1a damage test
reads a kind descriptor. The sample overrepresents small classes, so these
fractions cannot be applied to the whole tree.

### Totals by overlay

| Overlay | Pool/kinds | Unique sites | UNKNOWN | UNKNOWN % |
|---|---:|---:|---:|---:|
| st00 | 32 | 327 | 253 | 77.4 |
| st01 | 2 | 0 | 0 | – |
| st02 | 12 | 2 | 2 | 100.0 |
| st03 | 31 | 154 | 131 | 85.1 |
| st04 | 36 | 89 | 73 | 82.0 |
| st05 | 63 | 377 | 278 | 73.7 |
| st06 | 51 | 173 | 114 | 65.9 |
| st07 | 10 | 19 | 19 | 100.0 |
| st08 | 38 | 140 | 117 | 83.6 |
| st09 | 25 | 432 | 297 | 68.8 |
| st0a | 23 | 191 | 140 | 73.3 |
| st0b | 29 | 347 | 311 | 89.6 |
| st0c | 16 | 136 | 102 | 75.0 |
| st0d | 24 | 88 | 78 | 88.6 |
| st0e | 24 | 268 | 238 | 88.8 |
| st0f | 16 | 11 | 5 | 45.5 |
| st10 | 31 | 155 | 116 | 74.8 |
| st11 | 15 | 82 | 65 | 79.3 |
| st12 | 10 | 107 | 91 | 85.0 |
| st13 | 28 | 289 | 212 | 73.4 |
| st14 | 27 | 303 | 243 | 80.2 |
| st15 | 7 | 3 | 3 | 100.0 |
| st16 | 6 | 10 | 10 | 100.0 |
| st17 | 28 | 106 | 91 | 85.8 |
| st18 | 6 | 3 | 3 | 100.0 |
| st19 | 23 | 163 | 135 | 82.8 |
| st1a | 48 | 304 | 205 | 67.4 |
| st1b | 24 | 123 | 107 | 87.0 |
| st1c | 9 | 15 | 9 | 60.0 |
| st1d | 19 | 468 | 348 | 74.4 |
| st1e | 17 | 7 | 7 | 100.0 |
| All | 730 | 4892 | 3803 | 77.7 |

### Breakdown by pool and kind

Hex kind followed by total/UNKNOWN. A bare kind has zero sites. Shared handlers count once per key here and once per overlay above.

| Overlay | Pool | Kinds |
|---|---|---|
| st00 | 20 | 03=121/97 0A 19=25/13 1D 1F=9/4 35=10/5 |
| st00 | 40 | 02=49/30 04=6/2 05 08 |
| st00 | 60 | 06=15/15 0A=15/15 |
| st00 | 80 | 00 02 03 04 05 06 09 0F=2/2 |
| st00 | C0 | 01=4/4 03 04 21 |
| st00 | E0 | 00=6/6 01=15/12 02 03 05=12/12 06=18/17 07=7/6 08=13/13 |
| st01 | 20 | 0A |
| st01 | C0 | 20 |
| st02 | 20 | 0A 27 |
| st02 | 40 | 05 06=1/1 07 |
| st02 | 80 | 00 01 06 07 |
| st02 | C0 | 04 06 |
| st02 | E0 | 0D=1/1 |
| st03 | 20 | 00=15/8 05=15/8 06=15/8 09=14/8 10=6/5 11=15/8 13=15/8 14=15/8 24=22/15 25=24/15 26=26/17 2D=15/8 30=15/8 39=14/8 44=15/8 45=15/8 49=15/8 4E 62=10/6 |
| st03 | 60 | 0C=12/9 0E=5/5 11=49/49 15=3/3 1A=11/11 |
| st03 | 80 | 00 |
| st03 | C0 | 04 10=2/1 11=6/6 14 |
| st03 | E0 | 0B=3/3 38=2/2 |
| st04 | 20 | 00=16/8 05=16/8 06=16/8 09=19/9 0D=22/9 0F=19/11 11=16/8 13=25/16 15=16/8 16=16/8 17=16/8 1B=16/8 24=16/8 26=16/8 2A=16/8 2D=16/8 30=16/8 38=16/8 39=16/8 3A=16/8 3F=16/8 42=16/8 45=16/8 47=16/8 49=16/8 4A=16/8 4C=16/8 4D=16/8 53=16/8 |
| st04 | 60 | 0E=13/13 2C=15/15 |
| st04 | C0 | 15 16 |
| st04 | E0 | 0B=5/5 19=15/15 1C=4/4 |
| st05 | 20 | 00=55/19 05=22/12 06=12/4 07=3/2 09=12/4 0C=1/1 0D=22/12 0F=22/12 10=6/5 11=12/4 13=12/4 15=12/4 16=22/12 17=22/12 1A=47/21 1B=22/12 1C=42/18 22=22/12 24=16/5 25=22/12 26=12/4 28 2A=13/13 2D=22/12 30=22/12 32=11/11 34=12/4 38=22/12 39=22/12 3A=22/12 42=22/12 45=22/12 47=22/12 49=22/12 4A=22/12 4D=22/12 4E |
| st05 | 40 | 00=45/40 09=2/2 |
| st05 | 60 | 01=2/2 04=2/2 06=10/10 0D=2/2 11=10/10 1A=12/12 1F=11/11 22=6/6 2E=6/5 |
| st05 | 80 | 0B |
| st05 | C0 | 00 01 02 04 |
| st05 | E0 | 0B=5/5 0E=2/2 0F=4/4 18=5/5 19=13/13 1C=12/12 1D=1/1 1E=11/11 23=23/23 32=1/1 |
| st06 | 20 | 00=12/5 05=10/2 06=10/2 09=10/2 0A=10/2 0B 0D=10/2 0F=10/2 10=7/6 13=10/2 14 15=10/2 16=10/2 20=14/7 22=10/2 23=13/7 24=13/3 25 26=11/3 28=10/2 2A=10/2 2D=3/3 2E=1/1 2F=2/2 30=10/2 32 3A=10/2 3F 42=10/2 44=10/2 45=10/2 4E=3/0 |
| st06 | 40 | 0B=3/0 0D=36/15 |
| st06 | 60 | 00=3/2 04=2/2 06=4/4 0F=2/2 10 11=26/26 16=1/1 29=1/1 2D=3/3 |
| st06 | 80 | 0B 0C |
| st06 | C0 | 07 08 |
| st06 | E0 | 0A=10/10 0B=5/5 13=7/7 1D=1/1 |
| st07 | 20 | 00=1/1 0B=1/1 28 2B=1/1 |
| st07 | 40 | 09=1/1 0B=1/1 |
| st07 | 80 | 08 0D=2/2 |
| st07 | C0 | 04 |
| st07 | E0 | 14=12/12 |
| st08 | 20 | 08=19/13 09=11/5 10=8/7 11=11/5 13=11/5 17=11/5 1B=24/18 2D=11/5 30=11/5 3A=11/5 3F=11/5 42=11/5 44=11/5 49=11/5 4A=15/6 4D=11/5 4E=3/1 50=11/5 62=10/6 64=11/5 65=11/5 |
| st08 | 60 | 04=7/7 11=20/20 21 26=3/2 2F=3/3 |
| st08 | 80 | 0B=1/1 |
| st08 | C0 | 04 0F=13/13 12=8/8 |
| st08 | E0 | 0B=4/4 18=2/2 19=2/2 1C=1/1 1D=1/1 1F 33=5/5 39=2/2 |
| st09 | 20 | 02=48/28 03=21/6 04=21/11 0E=56/47 13=7/3 19=14/4 35=9/4 37=91/72 3D=15/7 43=16/5 |
| st09 | 40 | 02=30/9 |
| st09 | 60 | 06=14/14 09=6/6 0A=15/15 0B=10/10 13=6/6 |
| st09 | 80 | 0F=2/2 |
| st09 | C0 | 02=15/15 0E 21 |
| st09 | E0 | 00=6/6 01=10/9 05=5/5 21=7/6 2F=8/7 |
| st0a | 20 | 00=40/31 09=10/4 0B 10=5/4 12=18/18 13=10/4 24=10/4 33=27/18 42=10/4 49=10/4 4E |
| st0a | 40 | 01=47/25 0B=2/0 |
| st0a | 60 | 01=3/3 02=1/1 03=13/12 06=7/7 09=3/3 2E=3/2 |
| st0a | 80 | 00 0F=2/2 |
| st0a | C0 | 0D |
| st0a | E0 | 12=10/10 |
| st0b | 20 | 11=11/5 12=33/33 1D=2/2 2B=2/2 2C=29/29 31 32=20/19 |
| st0b | 40 | 09 0B=3/3 0C=78/51 |
| st0b | 60 | 00=23/22 01=4/4 02=10/10 06=9/9 10=9/9 12=33/32 20=5/5 |
| st0b | 80 | 00 05=3/3 0B=1/1 0F 10=34/34 11=6/6 15=12/12 19=1/1 |
| st0b | C0 | 04 09=10/10 0C |
| st0b | E0 | 15=9/9 |
| st0c | 20 | 00=21/6 05=13/5 10=5/4 13=13/5 15=13/5 24=13/5 33=28/18 3B=12/8 4E=3/0 |
| st0c | 60 | 01=3/3 11=33/33 2E=6/5 |
| st0c | 80 | 05 0F=2/2 |
| st0c | E0 | 15=10/10 28=13/13 |
| st0d | 20 | 00=17/8 05=17/8 09=17/8 11=17/8 12=22/22 13=17/8 1D=2/2 22=17/8 38=17/8 3A=17/8 42=17/8 46 49=17/8 55 |
| st0d | 40 | 05=2/2 06=2/2 0E |
| st0d | 60 | 12=25/24 14=1/1 25 |
| st0d | 80 | 15=13/13 |
| st0d | C0 | 04 |
| st0d | E0 | 19=3/3 1C=1/1 |
| st0e | 20 | 1D 35=12/7 37=73/53 3E=7/3 |
| st0e | 40 | 05=2/2 06 |
| st0e | 60 | 0D=2/2 13=11/11 1A=11/11 1B=8/8 1C=17/17 1E=2/2 2A=12/12 |
| st0e | 80 | 11=15/15 18=2/2 |
| st0e | C0 | 0E 13 21 |
| st0e | E0 | 00=8/8 08=20/20 16=5/5 17=46/46 2C=1/1 2F=14/13 |
| st0f | 20 | 00=11/5 09=11/5 13=11/5 15=11/5 1D 24=11/5 26=11/5 30=11/5 3A=11/5 44=11/5 45=11/5 47=11/5 49=11/5 53=11/5 5E=11/5 |
| st0f | 40 | 06 |
| st10 | 20 | 00=8/1 09=18/10 0D=14/8 0F=14/8 10=5/4 13=14/8 15=14/8 16=14/8 1C 22=14/8 24=14/8 26=14/8 33=22/16 3B=15/9 42=14/8 44=14/8 4E=3/0 53=14/8 62=10/4 |
| st10 | 40 | 06 |
| st10 | 60 | 00=14/13 01=23/23 2D=1/1 2E=8/7 |
| st10 | 80 | 0B=1/1 0F=2/2 |
| st10 | E0 | 0B=15/15 18=3/3 19=3/3 1C=1/1 28=3/3 |
| st11 | 20 | 00=8/1 06=11/5 10=1/0 11=11/5 13=11/5 1C 33=20/17 42=11/5 |
| st11 | 40 | 06 |
| st11 | 60 | 01=2/2 2E=4/4 |
| st11 | 80 | 0F=2/2 |
| st11 | C0 | 0E |
| st11 | E0 | 0B=21/21 28=13/13 |
| st12 | 20 | 10=6/5 13=11/5 4E=3/0 62=8/2 |
| st12 | 40 | 06 |
| st12 | 60 | 11=62/62 14=4/4 |
| st12 | 80 | 05=1/1 |
| st12 | E0 | 0B=12/12 20 |
| st13 | 20 | 05=13/5 11=13/5 25=13/5 35=9/5 37=75/55 43=11/2 62=13/6 |
| st13 | 40 | 04=30/6 06 11=8/5 |
| st13 | 60 | 05=9/9 06=16/16 09=6/6 13=8/8 |
| st13 | 80 | 0F=2/2 13=4/4 |
| st13 | C0 | 04 10=2/1 11=14/14 14 18=1/1 1C 21 |
| st13 | E0 | 00=6/6 27=48/48 2B=5/5 2C=1/1 2F=8/7 |
| st14 | 20 | 03=30/13 1D 35=8/3 37=98/87 3D=17/9 4B=25/12 |
| st14 | 40 | 05=7/7 06 15 17=6/2 |
| st14 | 60 | 06=6/6 09=3/3 1A=21/21 23=1/1 28=7/6 |
| st14 | 80 | 0F 17=5/5 18=2/2 |
| st14 | C0 | 04 0E 17 21 |
| st14 | E0 | 00=6/6 16=7/7 2C=1/1 2D=45/45 2F=8/7 |
| st15 | 20 | 00 0A 5F 60=2/2 |
| st15 | 40 | 09 0B |
| st15 | C0 | 04=1/1 |
| st16 | 20 | 0A=4/4 1D 27=4/4 |
| st16 | 40 | 06=2/2 |
| st16 | 80 | 06 |
| st16 | C0 | 04 |
| st17 | 20 | 00 0A=2/1 12=30/30 27=4/4 32=1/0 4F 66 |
| st17 | 40 | 03=10/10 06=2/1 09 0A 0B=5/3 0F=8/2 12=10/8 |
| st17 | 60 | 00=13/12 01=2/2 02=4/4 07=4/3 2E=6/6 |
| st17 | 80 | 00 12=1/1 14=2/2 16 1A=1/1 |
| st17 | C0 | 04 06 0A=1/1 1B |
| st18 | 20 | 0A |
| st18 | 40 | 05 06 |
| st18 | 80 | 0E=1/1 |
| st18 | C0 | 0B |
| st18 | E0 | 1B=2/2 |
| st19 | 20 | 00=11/5 36=11/5 40=25/17 41=42/40 42=11/5 63=5/0 |
| st19 | 40 | 09=7/2 0A 0B=3/2 |
| st19 | 60 | 00=12/11 01=3/3 02=7/7 11=12/12 |
| st19 | 80 | 00 05 0B=1/1 0F=2/2 1B=2/2 1F |
| st19 | E0 | 0B=13/13 18=1/1 19=14/14 1C=3/3 |
| st1a | 20 | 03=34/18 11=13/5 30=1/1 35=9/5 3D=13/5 43=16/6 49 57=15/12 58 5A 5B=1/0 5D=1/0 |
| st1a | 40 | 05=1/0 06 09 0B 11=6/4 13=34/11 16=40/21 |
| st1a | 60 | 01=3/3 05=6/6 09=6/6 1A=16/16 30=1/1 32=16/14 33=8/8 34=17/17 35 |
| st1a | 80 | 0F=2/2 13=4/4 18=2/2 1C 1D=3/3 1E 20 21 |
| st1a | C0 | 04 19 21 |
| st1a | E0 | 00=9/9 26=1/1 29=10/10 2F=8/7 31 36=3/3 37=2/2 3A=2/2 3B=1/1 |
| st1b | 20 | 05=16/8 0A=1/1 10=5/4 11=16/8 13=16/8 14=16/8 25=16/8 2D=16/8 30=16/8 39=16/8 44=16/8 45=16/8 49=16/8 4E 62=11/5 |
| st1b | 40 | 05 06=4/4 |
| st1b | 60 | 11=57/57 14=4/4 |
| st1b | C0 | 10=1/0 11=18/18 14 1C |
| st1b | E0 | 0B=6/6 |
| st1c | 20 | 09=14/8 13=14/8 15=14/8 30=14/8 44=14/8 45=14/8 49=14/8 4A=14/8 |
| st1c | E0 | 22=1/1 |
| st1d | 20 | 02=43/22 03=39/24 0E=56/45 35=8/5 37=88/66 48=27/21 57=25/18 59=1/1 67=102/80 |
| st1d | 40 | 14=46/33 |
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
