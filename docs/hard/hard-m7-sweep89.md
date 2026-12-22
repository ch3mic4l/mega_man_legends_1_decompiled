# m7-sweep89 (decomp lane, r1): hard log

Range base: the merge of master at the start of the task (`0dcb8d178`, `make check` green). Candidates came from an `INCLUDE_ASM` census (overlay functions up to 400 B,
no identical copy in another overlay, not hard-logged, unclaimed by another lane or lane branch).

Converted: see `git log 0dcb8d178..HEAD`. First items:
- `st1e` `func_80102AFC` region: the redundant `(s8)` cast dropped (formlint PLAIN MATCHES), `make check` byte-identical.
- `st0d` `func_80102B14` **did not need `StgRec.f180` widened.** The exact form is a record view over the entries from 0x180
  (`typedef struct { u8 pad0[0x180]; SVECTOR e[20]; } StgEnt18;`, `((StgEnt18 *)rec)->e[i].pad`): it keeps the base register the record pointer itself,
  where `(u8 *)rec + 0x186 + i * 8` (a fresh pseudo for the sum) and `&rec->f180[i]` casts give `addu v0,v0,s0` instead of the target's `addu v0,s0,v0`.
  `StgRec.f180` stays 11 entries (about 45 users of the fields behind it in st00, st0e, st14, st18). The same view form closed `st19` `func_801039B8`
  (`StgSubTab`: the sub-record's 8-byte entries) and the `[][7]` array in `st1a` `func_801022DC` (a 2-D extern instead of `base + row * 7`).
- `tools/next.py` runs clean in `~/MML1-decomp` on this base (a candidate list, `func_8001DD88` first): sweep88's failure on master does not reproduce, so no fix.
- `D_800B526D` (st1a): the scalar form is the only one that matches `func_801031C8` (`|=` after a run of stores; the array form keeps the address in a register),
  so `config/xdecl_exceptions.yaml` lists the pair of files with the array form.

## Left as `INCLUDE_ASM`

| Function | Unit | Best plain form | What differs |
|---|---|---|---|
| func_8010453C | st07/attract_demo | 352 B vs 356 B, score 2036 | the target re-materialises the 0x1000 constant for the second matrix block (`li v0,0x1000` after `ScaleMatrix`); mine keeps it parked in a saved register across the call and puts the `RotMatrix` vector in another; farm permuter job `oot542lu` submitted |
| func_801DB800 | support/support_screen | 8 differing lines, score 315 | the original loads `D_800C1B61` into a0 once; mine puts it in a1 and hoists it (many index forms tried); farm permuter job `ooi5c9mn` submitted |
| func_80100BD0 | st17/stage_entry_and_health_hits | 22 differing lines, score 1510 | register allocation of the 3-entry stride-8 loop (counter in a2, constant 0x200 in a3, `i + 1` computed early); farm permuter job `oolznoit` submitted |
| func_80100A40 | st0c/subgate_scene_and_near_actors | 11 differing lines, score 350 | the `D_801129A0` pointer load and the shared `-1` are scheduled at the top in the target but after four stores in mine; a local `r` already gives the right registers; farm permuter job `op4y2yi6` submitted |
| func_80100E58 | st1d/stage_entry_and_path_actor | not attempted | table call plus an actor-loop counting two kinds; branchy for the time left |

The farm permuter jobs waited in the queue for the whole task (the AVX2 NFS nodes were full of other lanes' 2,400 s jobs); any result is picked up by a later task.
