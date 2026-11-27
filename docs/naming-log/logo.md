# Naming log: logo

Part of `docs/naming-log.md` (split by tools/namingsplit.py, m7-namesplit1): the per-task `## ` sections that name logo most (general: none), in the old order. A new section goes at the end of the part of the unit the task changed most.

## m7-shlname2fix r1
- Proposed, not applied: support `D_801DC268` `Support_weapon_list_pos` -> `Support_menu_selection` (review P2 #2: the weapon
  list's cursor and `Support_roll_car_menu`'s destination answer share the word). Applied in 53f5859d9 and undone in a later
  commit: `func_801D9388` is FAKEMATCH and `tools/fakematch.py --check --range` accepts only default-name renames in its body.
  The extern comment and the `docs/naming.md` row already describe both uses.
- LOGO `func_80011DA8`'s comment and proposal (`Logo_fade_setup`) stay: the orchestrator released m7-names2's LOGO and main
  claim (`docs/claims.md`, row "released 2026-11-21").
