## Memory card

Moved to [`docs/pc-card.md`](../pc-card.md) (the whole section, unchanged, with its subsections: the survey, the tool, the
measured record, "Measured record, T1" and "T1 r2", "T2: image core", "T3: operation model and BIOS-call HLE", "T4: host
side", "T5: replay check", "What this settles of \"Kernel and events\""); T7-T8 (the card layer and the screens in C) are now in
[`docs/pc-card.md`](../pc-card.md) and T9a on (the load and Continue paths) in [`docs/pc-card-t9.md`](../pc-card-t9.md).
Cards that start each stage at one of its own spawn points (`pc_game --save-pos`, `tools/pc/stage_spawns.py`, `SSWEEP_SPAWN=auto tools/pc/ssweep.sh N`)
and the per-stage table of what Continue from them does: [`docs/pc-stagecards.md`](../pc-stagecards.md).

