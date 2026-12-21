# m7-retry14a r1: FUNCTIONAL retry audit

Base: master merge `54739b54cc43201ac0054a27f8f64cc3cce340e9`, merging
`cf9cbcda5` into `df802ccd4`. All eight pool entries remain unchanged
FUNCTIONAL. No new candidate, permuter run, source edit, fixture edit or
compiler-setting change was made: the November 1–4 rulings open no unlogged
device-free form for these entries. Previously measured forms were not repeated.

## Fresh measurements and ruling audit

These are linked-resolver `tools/diff.py FUNC --nonmatching --unit UNIT`
measurements after `make check` and `make expected`; no `--by-name` results.
Bytes are built / target. A MATCH measures the existing FUNCTIONAL body
and does not authorize its promotion with a refused device.

| Unit | Function | Lines / score | Bytes | Result and ruling |
|---|---|---|---|---|
| main/game_800485E4 | `Moji_cmd_A5_aim_camera` | 24 / 120 | 528 / 528 | Unchanged FUNCTIONAL. The fourth camera word is PS1 stack residue; the redundant yaw assignment and early single-use request-byte pointer remain devices. No ruling permits unset stack reads or those scheduling forms. Dead-assignment removal was already measured in mainsecond1 (58 lines, 536 B). |
| main/game_8002D004 | `func_8002DD1C` | 0 / 0 | 76 / 76 | Unchanged FUNCTIONAL. The two-local pair feeding a stack struct is explicitly refused (11-02 mainrule1). The honest Row8 assignment is already 2 lines / 60, 76 B; long-long, direct-store, initializer forms and the 270,268-iteration search were logged. |
| main/game_80017618 | `Cd_enqueue_4_id` | 11 / 55 | 188 / 188 | Unchanged FUNCTIONAL. The request-node/current-request raw-word view is refused. Typed request and range forms were tried, including solsw15's 16 / 730, 188 B. There is no opaque call supporting early-load ordering, and no loop supporting a parked constant. Protected stack helpers were untouched. |
| st0e/switches_and_objects | `func_8010B9D0` | 0 / 0 | 628 / 628 | Unchanged FUNCTIONAL. The early f2C pointer survives calls for repeated accesses to one distinct field; that still counts as one use (11-02). Allowed duplicated reset arms do not legalize it. Direct-field and merged-tail forms were already measured. |
| st0e/switches_and_objects | `func_8010B6D0` | 0 / 0 | 208 / 208 | Unchanged FUNCTIONAL. The early f2C pointer is used for one store after calls (D7). Independent-store ordering supplies no second field use; direct-field forms and the prior farm search were logged. |
| st0e/switches_and_objects | `func_8010A2A4` | 0 / 0 | 820 / 820 | Unchanged FUNCTIONAL. The early +0x2C pointer has one eventual halfword read at +6. The 11-02 stagebig1 ruling specifically refuses this function's invented subrecord; consumed-local reuse does not remove D7. Its other held plain read cannot use the opaque-call exception without an intervening call. |
| st0e/switches_and_objects | `Stg_obj_init_child` | 0 / 0 | 308 / 308 | Unchanged FUNCTIONAL. The early f2C pointer survives calls for one final store. A direct initial f2C store does not create a second distinct field or an honest subrecord. The direct-field form was already 12 lines, 296 / 308 B. |
| main/game_8002D004 | `Spawn_head` (in `func_8002EA50`) | 67 / 2240 | 1096 / 1088 | Unchanged FUNCTIONAL. Spawn_head is a static inline helper with six call sites, not a separately linked function; the measurement is its enclosing spawn dispatcher. Typed target/player and loop forms were already retried in mainbig5 (ten forms). No new permitted form was found. |

The four current st0e scratch bodies resolve to MATCH, unlike some older
15/75, 2/10, 17/85 and 7/35 figures. These use the merged tree and current
resolver; they are not source-form gains.

## Earlier attempts consulted

Searched every pool symbol in `docs/hard*.md` before considering changes,
including retry and solsw logs. Relevant main rows: devsweep2,
mainsecond1/3/4, mainrule1, mainretry3, maineighteenth1, mainnear1,
farmhits26, lane4a/b, maintwentyfirst1, mainbig5, functd7, retry3a/11a/11b/12a,
earlyload1 and solsw1/4/8/15/26/40/56. Stage rows: stagebig1, stagefam4,
stagerule1 and the matching retry/solsw rows. Unqualified names in other
overlays were not treated as these functions (notably st03's different-sized
func_8010B6D0).

The allowed early memory load, two real sub-object pointers, consumed-value
reuse, duplicated arms, independent stores and loop-constant rules do not
remove the remaining devices. Fake array/word views, invented subrecords,
cross-overlay frame justification, no-call read hoists and narrowed ABIs
remain refused. No new ruling question is needed.

## Families and ownership

Fresh `tools/families.py --json` census: 1,095 families. All four pool files
are free under other-lane branch diffs and explicit running-task reservations.
No source changed and no form was available to port.

| Family size | Free pool member in st0e/switches_and_objects.c | Busy copies skipped |
|---|---|---|
| 628 B | `func_8010B9D0` | st13/objects_and_actors.c `func_80107640`; st14/stage_objects.c `func_80103B10` |
| 208 B | `func_8010B6D0` | st13/objects_and_actors.c `func_80107340`; st14/stage_objects.c `func_80103810` |
| 820 B | `func_8010A2A4` | st13/objects_and_actors.c `func_80105F14`; st14/stage_objects.c `func_801023E4` |
| 308 B | `Stg_obj_init_child` | st13/objects_and_actors.c and st14/stage_objects.c `Stg_obj_init_child` |

st14's file is in lane3's branch diff. st13's file has +0x15C casts and is
reserved by cast15c1 even though absent from that diff union. All these
copies are currently FUNCTIONAL. The four main entries have no family in
this census. Ownership was rechecked before committing.

## Validation and outcome

No MATCHING promotions, closer retained bodies, names or new fixtures.
Existing bodies and equivalence evidence remain intact. The sandbox's
MASPSX `FileNotFoundError: '-G32'` produced no source result; the authorized
compiler path succeeded. A stale ignored st1d split lacked the demoted
Stg_entry_setup.s; project-venv configure with `--unit st1d --force-splat`
regenerated it without tracked-file changes.

The task report records the review range, final lint/build results and
separate exact-SHA farm verdict. Local checks do not replace that verdict.
