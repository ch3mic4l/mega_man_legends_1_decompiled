# m7-stageasm7 r1: st1d `INCLUDE_ASM` give-ups (lane 4, 2026-10-29)

The st1d give-ups, smallest first. Lines off = `tools/diff.py --nonmatching` differing lines; size = our object vs the expected symbol size (equal when `diff.py` prints no size pair). Overlay build, -G0.

Landed MATCHING (no row needed): `func_8010F180`. `func_80113788` and `func_80101DFC` first landed MATCHING with an early raw `grp = (u8 *)rec + K` pointer kept only for scheduling (devicelint D7, refused in the r1 review); r2 demoted both to FUNCTIONAL with the device-free body (INCLUDE_ASM kept in the `#else`): `func_80113788` (`text_80113238`, `st1d_func_80113788`) 21 lines off, 344 vs 352 B, the group word `0x048C0002` stored at its point of use at `+0x30C`; `func_80101DFC` (`text`, `st1d_func_80101DFC`) 14 lines off, 248 vs 268 B, the id byte stored at `+0x43A` in each branch. The matching form of both needs the early pointer (`+0x308` / `+0x3E0`) and is not allowed. Not reached: `func_80100920` (1,304 B, a table call through `D_80114A74`, unaligned struct copies, repeated `func_8002FFC4` / `func_800341BC` runs; the time box ran out).

| Function | Unit | Size (ours / expected) | Lines off | Result |
|---|---|---|---|---|
| `func_80109F78` | `text_80105FB0` | equal / 200 | 15 | FUNCTIONAL (`st1d_Stg_actor_fade_step`). Colour-fade start. The target loads `+0x64`, `+0x65`, `+0x66` and `+0x66` again before the `andi` chain; ours loads `+0x66` and `+0x64` straight after the call and hoists the `+1`, then packs in another register order. |
| `func_8010EB88` | `text_8010A570` | equal / 200 | 15 | FUNCTIONAL (`st1d_Stg_actor_fade_step_alt`). Same asm as `func_80109F78`, same difference (load order and the early `addiu a1,a1,1`). |
| `func_8010A040` | `text_80105FB0` | equal / 236 | 12 | FUNCTIONAL (`st1d_Stg_actor_face_player_fade`). Turn plus the same fade. The target loads `+0x64`, `+0x65`, `+0x66`, `+0x66`; ours loads `+0x66` first and reorders the `andi`/`sll`/`or` chain (register names and order only). |
| `func_8010EC50` | `text_8010A570` | equal / 236 | 12 | FUNCTIONAL (`st1d_Stg_actor_face_player_fade_alt`). Same asm and difference as `func_8010A040`. |
| `func_80109C28` | `text_80105FB0` | equal / 340 | 16 | FUNCTIONAL (`st1d_Stg_actor_update_fade`, production `func_8010965C` runs). Update with the same inlined fade: same load-order / register difference in the pack. |
| `func_8010CF78` | `text_8010A570` | equal / 268 | 18 | FUNCTIONAL (`st1d_Stg_object_with_children_step`). The target keeps `a0` in `s0` and reads `0xE(s0)`, `0x190(s0)`; ours copies the record pointer into `s1` (`move s1,s0`, an extra saved register and `sw s1,0x14(sp)`) and spills the call results at different slots. Handler takes `u8 *` for tablecheck. |
| `func_8010B77C` | `text_8010A570` | 288 / 340 | 44 | FUNCTIONAL (`st1d_func_8010B77C`). The target does `lb` of `+0x350` once, keeps it in `v1`, and holds `s0+0x308` in `s2` (frame 0x28); ours reloads the byte (`lbu`), has frame 0x20 and no `s2`, and orders the table-entry address arithmetic differently. Largest gap of the task. |
| `func_80102B54` | `text` | 512 / 520 | 44 | FUNCTIONAL (`st1d_func_80102B54`). Five-state handler. The target computes the `(x & 7) * 10` index twice (a second `sll`/`addu` run); ours shares it; the `h[0]`/`h[0xA]` increments use swapped registers. |
| `func_80102864` | `text` | equal / 400 | 13 | FUNCTIONAL (`st1d_St1d_path_wait_link_fa7_then_anim_3`). The target loads `+0xB` first, then `+0xC`, and stores `+0xB` after the `+0x426` reload; ours reads `+0xC` earlier and stores `+0xB` immediately. Order of two byte read-modify-writes. |

No farm permuter run was made for these: none was a near miss of 8 lines or fewer.
