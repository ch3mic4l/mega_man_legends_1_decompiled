# Naming log: shl_0d

Part of `docs/naming-log.md` (split by tools/namingsplit.py, m7-namesplit1): the per-task `## ` sections that name shl_0d most (general: none), in the old order. A new section goes at the end of the part of the unit the task changed most.

## m7-stageasm26 r3 review descriptions (2026-10-30)

Restored the pre-r2 behaviour and FUNCTIONAL rationale for shl_0d `func_800D8988`, shl_02 `func_800D8854`, shl_0b `func_800D8D14`, st03 `func_801134F4`, st12 `func_801019EC` and st15 `func_801003A0`. The assembly-derived functests replace the old byte-identity-only evidence; removed scheduling devices remain removed. Existing symbol and field names are retained.

## m7-namepass12 r1
- `Shl_probe_beam_path` uses `Shl0d_beam_probe_vector`. Each segment probe passes this vector with its two endpoint positions.
