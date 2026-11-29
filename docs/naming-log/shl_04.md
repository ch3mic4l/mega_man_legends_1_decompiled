# Naming log: shl_04

Part of `docs/naming-log.md` (split by tools/namingsplit.py, m7-namesplit1): the per-task `## ` sections that name shl_04 most (general: none), in the old order. A new section goes at the end of the part of the unit the task changed most.

## m7-retry11c r1

No functions were promoted or changed. The shl_04 matching scratch form needs a ruling on whether the different shl_06 shot initializer counts as a sibling for its unused frame slot; it is not retained. No naming-table rows or source naming pass are warranted. The complete census, new rejected component/store orders, family ownership and frame evidence are in `docs/hard/hard-m7-retry11c.md`.

## m7-namepass4 r1

| Address | Name | Evidence |
|---|---|---|
| `shl_04 0x800D8ADC` | `Shl04_follow_contact_nop` (was `func_800D8ADC`) | Behaviour: Shl04_update_follow calls this empty hook with the follow record and 1 on contact. |
