# m7-mainseventeenth1-r1 (lane 3, 2026-10-28): six FUNCTIONALs of `game_80031618.c` (a -G0 file) to a device-free MATCHING form

Range base: the master merge `ae2e2bc73`. Every function's earlier rows (`docs/hard*.md`) were read first.

**Matched (MATCHING, functests dropped):** `func_80031DCC`, `func_80031E60`, `func_80031EF0` (`19b85f1f7`; nested `if`s with `return 1` / `return 0`, the angle difference taken as `u32` and masked, the limit as `(s32)((u32)w << 0x10) >> 0xF`).

**Not matched** (figures: best device-free form, lines off, bytes against the expected symbol size, what differs):

| Function | Best form | Lines off | Bytes | What differs |
|---|---|---|---|---|
| `func_80031734` | `for (i = 0; i < 0x20; i++)` over `used = Pool_classE0_in_use` read once, test `(s32)(used << i) >= 0`, `slot = Pool_classE0_records + i * 0x50` inside the `if`, stores in the order `+2`, `+0x10`, `+4`, `+0xC`, `+8`, `[6]` (committed form is the older loop with `slot += 0x50`: 26 lines, 124 B) | 6 (score 80) | 120 B expected, 120 B built | store order and the `slot` register in the hit branch. Farm permuter (job `svbbhu81`): best score 15, and it needs a second pointer temp (`new_var = slot; new_var[0xC] = 0`), a device |
| `Bearing_step_toward_angle` | unchanged committed form (see `docs/hard/hard-m7-mainnear1.md`, `docs/hard/hard-m7-mainsmall1.md`) | 9 (score 110) | 112 B expected, 112 B built | the original holds the result in `v1`, cc1 puts it in `a2`/`a3`; no new idea this round, not retried |
| `func_80031F84` | committed form (`result = 0` first, `t = func_80031198(a, b)`, `(flag & 0xFFFF) == 0`) | 13 (score 96; the old "6 lines" counted only the prologue) | 308 B expected, 308 B built | prologue only: the target saves `s0`, sets `move s0,zero` (`result`), then `s2`, `s1` and fills the `bnez` delay slot with `move s1,a3`; cc1 saves `s2`, `s1`, `ra`, `s0` and puts `move s0,zero` in the delay slot |

`func_80031F84` variants measured this round (lines off): `u16 pad = b->pad` local 13; `if (b->pad & 1) {} else {...}` 13; `(u16)flag == 0` 13; `!(flag & 0xFFFF)` 13; `result` unset until an `else result = 0` arm 30; `result = 0` after the call 29; `t` declared before `result` 13;
`result = 0` as a statement before the `if` 13; `(flag << 0x10) == 0` 14; parameter `u16 flag` with `flag == 0` 11 (score 81, the best, but it changes the prototype that the callers' PC build sees and the prologue schedule stays wrong, so it is not taken).
No form moves `move s0,zero` ahead of the delay-slot choice. The only permuter 0/25 hits are the never-assigned-local read and the two-identical-arms `if (t)`, both devices (`docs/hard/hard-m7-stops9.md`, `docs/hard/hard-m7-lane4d.md`).
