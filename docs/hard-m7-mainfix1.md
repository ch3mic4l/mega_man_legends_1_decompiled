# m7-mainfix1 r1: direct FUNCTIONAL coverage

## Step 0 (before source changes)

Measured on the master-merged tree with `tools/diff.py FUNC --nonmatching`. All twelve lack direct fixtures or coverage through callers: exact-symbol source and registration searches were checked; caller fixtures either do not exist or replace the call. The pair has tested callees, not tested callers. Main flags remain unchanged. Newest pool-wide history is `hard-m7-mainretry3.md`; the pair also has `hard-m7-mainold1.md`. Specific underlying attempts are listed below. No historical failed search is repeated.

| Function | Start lines off | End lines off | Form | Built / expected bytes | Coverage and previous attempts |
|---|---:|---:|---|---|---|
| `func_8005DE28` | 45 | 41 | FUNCTIONAL | 276 / 276 | No direct coverage; callee func_8005E144 fixture only. mainold1/mainsecond1: rect store/read variants; permuter interleaved loads device. |
| `func_8003450C` | 51 | 45 | FUNCTIONAL | 416 / 416 | No direct coverage; func_80015DB4 replaces this call; callee func_800346AC tested separately. mainold1/mainthird1/maintwentyfifth1: 2-arg stale-stack form rejected. |
| `func_80011C90` | 59 | 59 | FUNCTIONAL | 620 / 628 | No fixture; endless main loop, hardware waits and coroutine scheduler. mainretry3/hard.md: D1 volatile frame-count cut. |
| `Frame_vsync_cb` | 7 | 7 | FUNCTIONAL | 36 / 40 | No fixture. mainretry3/hard.md: volatile counter -G0 cut not authorized. |
| `func_800131FC` | 7 | 7 | FUNCTIONAL | 112 / 112 | No fixture; endless coroutine dispatcher. mainretry3/devsweep1: parked zero index search already run. |
| `func_800133D8` | 9 | 9 | FUNCTIONAL | 52 / 64 | No fixture. mainretry3/hard.md: D1 absolute stores after cut. |
| `Title_toggle_stage` | 10 | 10 | FUNCTIONAL | 100 / 100 | No fixture. mainretry3/mainsixteenth1: store reordering and empty-do hit rejected. |
| `func_80019DE0` | 39 | 39 | FUNCTIONAL | 436 / 436 | No fixture. mainretry3/mainthird1: 0x7F/0xF scheduling, parked constants in earlier searches. |
| `Cd_supervise` | 31 | 31 | FUNCTIONAL | 340 / 336 | No fixture. mainretry3/d1lane1: forbidden scalar alias for result buffer, D1 cut not adopted. |
| `Debug_draw_text` | 131 | 131 | FUNCTIONAL | 1048 / 1104 | No fixture. mainretry3/mainsixth1: glyph switch, byte reads, scalar vs [] and -G experiments. |
| `func_8002196C` | 24 | 24 | FUNCTIONAL | 420 / 424 | No fixture. mainretry3/mainninth1: uninitialized vector pad prohibits MATCH. |
| `func_80037CD8` | 0 | 0 | FUNCTIONAL | 648 / 648 | No fixture. mainretry3/devsweep2/maineighth1: unused frame local; current MATCH still contains device. |
| `func_80038648` | 86 | 86 | FUNCTIONAL | 628 / 588 | No fixture. mainretry3/farmhits26: scalar asm alias and negative loop base rejected; 107041 iteration search. |
| `func_800433FC` | 0 | 0 | FUNCTIONAL | 244 / 244 | No fixture. mainretry3/devsweep2: unused six-word frame pad; current MATCH still contains device. |

## Work log


The byte figures are unchanged after the retries. Both direct fixtures were committed before their retries. `func_8005DE28` now groups its four actual callee-visible rectangles in one aggregate, reducing 45 to 41 lines (score 2115 to 2095). Every member is used; no padding local or fake view was added. `func_8003450C` now uses mask/high-byte guard continues, reducing 51 to 45 lines (score 2893 to 2863). Its real three-argument `func_800346AC` declaration and explicit initial-zero keep policy remain intact. These were the only fresh body retries.

No eligible fresh <=8-line retry remains: `Frame_vsync_cb` requires the previously deferred D1 volatile/-G cut; `func_800131FC` already had a device-bearing zero-index search; the zero-line `func_80037CD8` and `func_800433FC` identities retain documented frame devices. Repeating those searches or claiming their identities as device-free MATCHING would be misleading. No compiler flags or G cuts changed, and no permuter was repeated.

### Coverage limits

`func_80011C90` remains an honest no-fixture entry: it calls `__main`, initializes the game, enters an infinite frame loop, waits on live VSync state and drives GPU/device and coroutine work. `func_800131FC` likewise loops forever through a PS1 state table and yields through `func_80012E98`. The PC fixture runner calls returning test functions; neither body can be exercised as a normal bounded fixture without adding an escape or replacing coroutine execution. Their bodies and compiler flags were left unchanged. This task adds no fake coverage claim for them.

The ten other previously untested pool functions receive independent assembly-derived fixtures. Shared wrappers are fixture-gated; newly intercepted same-unit calls forward to the real callee outside their fixture. Models compare whole RAM and scratchpad, exercise call order and callee-visible state where relevant, and include far-store controls and hand-mutant checks. `func_8002196C` explicitly tests the existing zero-pad PC policy, while retaining assembly for the unwritten PS1 pad. These tests do not remove the existing FUNCTIONAL reasons or prove arbitrary device timing.

### Targeted fixture results

- `func_8005DE28`: pc-functest: PASS (1767 checks, 1 function(s)).
- `func_8003450C`: pc-functest: PASS (1695 checks, 1 function(s)).
- `Frame_vsync_cb`: pc-functest: PASS (17 checks, 1 function(s)).
- `func_800133D8`: pc-functest: PASS (19 checks, 1 function(s)).
- `Title_toggle_stage`: pc-functest: PASS (4099 checks, 1 function(s)).
- `func_80019DE0`: pc-functest: PASS (63 checks, 1 function(s)).
- `Cd_supervise`: pc-functest: PASS (3395 checks, 1 function(s)).
- `Debug_draw_text`: pc-functest: PASS (718 checks, 1 function(s)).
- `func_8002196C`: pc-functest: PASS (515 checks, 1 function(s)).
- `func_80037CD8`: pc-functest: PASS (587 checks, 1 function(s)).
- `func_80038648`: pc-functest: PASS (15 checks, 1 function(s)).
- `func_800433FC`: pc-functest: PASS (14339 checks, 1 function(s)).

All fourteen requested entries were reached: twelve direct fixtures and two justified no-fixture notes. No MATCHING promotion or naming pass resulted. The final full normal/sanitizer farm remains a separate exact-SHA gate.
