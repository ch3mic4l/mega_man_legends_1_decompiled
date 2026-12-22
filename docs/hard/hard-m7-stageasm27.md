# m7-stageasm27

func_80119B78: superseded: master's form landed (75fe1d7b2); farm permuter uo02qeva 1,800 s, 271,053 iterations, best score 80, no match; prior device-free form 272 / 276 B, 7 lines off.

| Function | Unit | Size (ours / expected) | Lines off | Result |
|---|---|---|---|---|
| `func_80103438` | st06/intro_cue_steps | 708 / 728 B | 28 | FUNCTIONAL: state machine; player field loads and instruction scheduling differ. Prior pp6qpcs7 best score 615. |
| `func_8011EEBC` | st06/flyers_and_routes | 740 / 760 B | 65 | FUNCTIONAL: hit and effect handling; frame/register allocation and scheduling differ. |
| `func_8010E8A0` | st0e/switches_and_objects | 376 / 372 B | 36 | FUNCTIONAL after r3 sanitizer repair: explicitly mask SRAV counts after callbacks; original unmasked C matched but allowed an undefined negative shift. Original vcuqghg0 result reused a dead counter as a boolean and was rejected. |
| `func_80104F10` | st0e/ruins_actors | 400 / 400 B | 0 | MATCHING: vd6i1oln found the input score 0 after relocation resolution. |
| `func_8010DC00` | st0e/switches_and_objects | 536 / 520 B | 77 | FUNCTIONAL: radial effects; frame, register allocation and scheduling differ. |
| `func_80106238` | st19/near_actors_and_gun_foes | 612 / 616 B | 21 | FUNCTIONAL: direction selection; register allocation, branches and scheduling differ. |
| `func_80104124` | st19/near_actors_and_gun_foes | 876 / 912 B | 122 | FUNCTIONAL: spawned body part aiming; frame, register allocation and scheduling differ; the second turn call uses the actual narrow callee prototype. |
