# m7-farmhits26: farm permuter on main FUNCTIONAL near misses without a logged run

One farm run each (`tools/permute_farm.py FUNC --time 45m --cores 8`, 2,700 s). No run reached score 0. Source tree unchanged
(the permuter bases were scratch edits, reverted).

| Function | Base (from plain C) | Iterations | Best permuter score | Verdict |
|---|---|---|---|---|
| `func_80028DE0` | 27 lines, permuter base 400 (down-counting `do { i--; ... } while (i != 0)` loops, signed `(s8)obj[0]`) | 415,919 | 325 | no hit. The best output only wraps the draw loops in `do { ... } while (0)` (a device). The remaining diff is the `lui/ori` load of `Draw_timer_last` (a literal integer pointer, C5 forbids it). The committed `for` form stays: it scores better by `tools/diff.py` (10 lines) than the do/while rewrite (27 lines). |
| `func_80024BAC` | 22 lines, permuter base 3580 (body of `func_800267AC` copied in, instead of the forwarding form) | 295,404 | 3010 | no hit. The best is far from 0 (the `func_800267AC` figure is the same 22 lines: saved registers swapped in the record walk, packed word in a0 instead of v1). The forwarding form stays. |
| `func_80038648` | 83 lines, permuter base 3580 (committed plain C, 628 vs 588 B) | 107,041 | 1710 | no hit. The 19-line / 592 B form in `docs/hard/hard-m7-mainuntried1.md` needs an `__asm__("D_80098678")` scalar alias (a device), so it is not a base. |

## Triage of the other candidates (best figure <= 20 lines)

Almost every other function with a plain-C best figure of 20 lines or fewer already has a logged permuter run, is already MATCHING,
or only matches with a device. None got a new run.

| Function | Why not rerun |
|---|---|
| `Actor_seek_target` (23 -> 56) | permuter runs logged |
| `func_8003EEC0` (1 line) | 161k iterations, best 175 |
| `func_8002DD1C` | 270k iterations; only a device form scores 0 |
| `Moji_cmd_EC_swap_answers` | the hit needs `do {} while (0)` |
| `func_8005B5D8` | 141k iterations |
| `Stage_choice_set` | 18 min run, best 15 |
| `func_80031F84` | the hit reads a never-assigned local (UB) |
| `Bearing_step_toward_angle` | 566k iterations |
| `func_80039E50` | 355k iterations, unchanged |
| `func_80031DCC`, `func_80031EF0`, `func_80031E60` | farmperm4 runs logged (E60's output was invalid) |
| `Stage_effect_pickup_test` | two 30 minute runs |
| `func_80060618` | two 25 minute runs |
| `func_8004B414` | permuter 200, the `volatile` device |
| `func_800221E0` | the aspsx patch was declined, and it needs a pad |
| `func_8002F420` | 94 lines |
| `Map_window_draw` | handwritten asm |
| `func_8002466C` | reads an unset local (UB) |
| `Load_screen_expand_ring`, `Shadow_draw_queued_quad`, `func_80037CD8` | not MATCHING: each is FUNCTIONAL with devices (`#ifdef NON_MATCHING`, PS1 build `INCLUDE_ASM`) |
