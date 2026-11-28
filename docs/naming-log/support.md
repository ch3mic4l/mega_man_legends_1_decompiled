# Naming log: support

Part of `docs/naming-log.md` (split by tools/namingsplit.py, m7-namesplit1): the per-task `## ` sections that name support most (general: none), in the old order. A new section goes at the end of the part of the unit the task changed most.

## m7-solsw36 r1

No MATCHING promotion survived this retry pass, so no naming pass is due. The
two SUPPORT trials were restored. Function, global, field and local names and
all existing comments remain unchanged; no names-table row was added.

## m7-solsw129 r1

`support func_801D8704` is MATCHING using the existing `SupCmd` layout. The naming pass adds a short comment identifying the second SUPPORT model initializer and its timer, and names the pointer argument `record` and the typed local `cmd`; `fix_x`, `fix_y` and `fix_z` already describe their roles. The existing long behavior comment is retained. The model identity and the shared timer's wider meaning are not established, so no global or field is renamed.

`Support_model_b_init` remains a proposed row in `docs/naming.md`: a rename would change `src/pc/functest/support_func_801D8704.c`, outside the assigned source pool. The existing equivalence fixture remains registered and unchanged for the orchestrator's final tests. No other pool function was promoted or renamed.
