# st14 rulings (m7-st14rulings1 r1)

The 2026-11-18 rulings allow the one-statement boundary (F1), the edited D7 bodies (F3), and form 2 of the [per-kind record declaration](../record-kinds.md). All eight rows matched in linked comparisons. Each boss work access uses the kind 0x17 record, with `work` at +0x4E0 in the 0x5A4-byte pool slot.

| Function | Bytes | Tier and measured form |
|---|---:|---|
| `func_8010C39C` | 128 | FAKEMATCH (F1). A one-statement loop keeps the state load after the acceleration store. |
| `func_8010EFF8` | 248 | FAKEMATCH (D7). Holds the address of `St14BossRec.work.flags` across calls. |
| `func_8010F110` | 344 | FAKEMATCH (D7). Takes the player address before the hit check and reads the distance and timer through `St14BossRec.work`. |
| `func_8010F268` | 444 | FAKEMATCH (D7). Holds the player address for the later turn and uses `St14BossRec.work` for the near slots and draw words. |
| `St14_boss_apply_hits` (`func_8010ED0C`) | 396 | Promoted to MATCHING through `St14BossRec.work` for the hit result, lock, warning and near-slot status. |
| `St14_boss_update_near_slots` (`func_8010EE98`) | 352 | Already MATCHING at the merge base. Rechecked the form 2 access for joint positions, near slots and draw words. |
| `func_8010F934` | 120 | Already MATCHING at the merge base. Rechecked the form 2 access for hit result, lock and draw words. |
| `func_8010EA18` | 344 | Already MATCHING at the merge base. Rechecked the initializer's form 2 work access. |

The four FAKEMATCH fixtures remain registered. The existing fixtures for applying hits and updating near slots also remain registered. The hit routine's naming pass calls its near-slot index `slot` and its four-pass damage decay counter phase `decay_phase`.
