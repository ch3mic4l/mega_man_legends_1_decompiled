# m7-closerows1 r1 — five close FUNCTIONAL rows

TAILPLAN-Q2 (a), adjustment 1 (2026-12-17 00:43), requires an untried approach named in the census row or its linked logs before a hand attempt. None of these five rows qualifies. Each stays FUNCTIONAL. The counts below come from the [census](tail-census.md) and its cited work at the start of this round.

| Row | Function | Census lines off | Decision and evidence |
| --- | --- | ---: | --- |
| F210 | st14 `St14_step_walk_and_turn` | 4 | final: no untried lever (census row cites [the return-use survey](hard-m7-f210ret1.md#L9)). The two product results use v0 where the target uses t1. The value-returning declaration was tried. The callee leaves only a rounding bit and no caller consumes it. The void prototype stands under M11/P5. |
| F131 | st00 `Stg_scaling_object_init` | 4 | final: no untried lever (census row cites [the early f08 read](hard-m7-nearretry1.md#L9)). Moving the read above independent stores reached zero. [The retention ruling](hard-m7-neonmatch1.md#L7) rejects this reorder under M26. With the increment last the prior normal build differed by four lines and the guarded build by six. |
| F177 | st0a `Stg_woods_boss_step_circle` | 4 | final: no untried lever (census row cites [the fourth coordinate as a call argument](hard-m7-fnlstage7.md#L22) and [F1](hard-m7-stgpromo5.md#L40)). The shared unused word argument and in-place vector were [already tested](hard-m7-fnlstage7.md#L64). The private view lacks a shared layout contract under P5. F1 gave 20 lines at 1096/1092 B. |
| F165 | st09 `St09_init_ground_offset_actor` | 6 | final: no untried lever (census row cites [word aliases around the hit clears](hard-m7-fnlstage7.md#L27) and [the signed slot](hard-m7-stgpromo5.md#L43)). Word aliases matched the schedule. Caching the slot left six lines. [Signed address arithmetic](hard-m7-fnlstage7.md#L66) reproduced the negative index without establishing either table's containing allocation or the fields' ownership under P5/M34. |
| F152 | st05 `Stg_hit_spin_step` | 8 | final: no untried lever (census row cites [the zero updates](hard-m7-fableswarm2.md#L128)). A parked zero left two unsigned loads in place of signed ones. Cancelling arithmetic and the comma plus parked zero were both tested. The former is refused under D2 and the latter lacks a P5 ruling. |

F152 and F165 reach the target only through a construct without a ruling (F152: the comma plus parked zero, no P5 ruling; F165: signed address arithmetic under P5/M34). m7-tailfinal1 lists both in [docs/hard.md](../hard.md) as ZERODIFF-Q1 (b) candidates ("Exact form exists (refused)"), not final; no re-attempt (closerows1 review P3, 2026-12-17).

## Run boundary

At `c050ae73a303cfcb6e2e3ad01ce9bf3bd2589c79`, before the adjustment, MJS jobs `261217-002100-8fa8be` and `261217-002857-e4e921` stopped in the prerequisite build. MJS cancelled `261217-004227-62b57f` while queued when the adjustment arrived. No candidate was measured, so there is no new allocation or scheduling result from an attempt. The tip checks cover the existing source and fixtures. No source, fixture, tier or census entry changed.
