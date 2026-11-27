# hard.md continued: m7-families11

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## m7-families11 (lane 3): the next families of identical asm across overlays

Range base: the merge of `master` into `lane3` (`a338f0c6`; `make check` byte-identical). The families10 question is answered by the brief: the 424 B x8 and
556 B x6 families with the bigger frames stay ASM.

### Converted (MATCHING, every copy byte-identical; `make check` byte-identical at HEAD)

| Family | Source | Copies | Commit |
|---|---|---|---|
| 620 B | `st03:func_80106950` | `st05:func_801095E0` | `3ba540c74` |
| 628 B | `st00:func_80107FAC` | `st09:func_8011047C` | `ccac4d723` |
| 664 B | `st03:func_801072F4` | `st05:func_80109F84` | `467c52c7c` |
| 656 B | `st00:func_801078B8` | `st09:func_8010FD88` | `e00debc31` |
| 764 B | `st00:func_801084D4` | `st09:func_801109A4` | `fb6207050` |

Forms found on the way (all plain C): the 620 B step reads its `u16` counter with an unsigned decrement (`(u16)sub->f4 - 1`, tested as `s16`); the 664 B
one tests `(s16)t >= 0` / `< 0` and clears `state` and its pad byte as one `u16` at the exits; the 764 B one needed the group's flag word as a `u32` at
+0x14 of the `Stg4E0` view (a raw `*(u32 *)((u8 *)obj + 0x4F4)` costs a reload), `D_8011C14C` declared `s16 [3]` (an `[]` with `[i * 2]` is 4 B off), and the `pos.y`
distance test through a cached `y` local (formlint `PLAIN MATCHES`, applied).

`func_80031E60` had two declarations across the st09 files and main's; the overlay now uses main's (`VECTOR *`, `s32`) with casts at the callers
(xdeclcheck; `make check` byte-identical).

### Not converted

- **660 B x2 (`st0b:func_80115BCC`, copy `st0d:func_8010B6E8`)**: cannot be MATCHING. It reads the unset pad half of a stack vector (a `VECTOR` built from three halfword stores
  and then passed on whole), a read of a never-assigned local, which is UB by the ruling. Draft: 83 differing lines, 636 vs 660 B. FUNCTIONAL material
  only (needs a functest); not worth it unless a path reaches it.
- **692 B x2 (`st00:func_80108220`, copy `st09:func_801106F0`)**: both MATCHING since m7-stagerule1 (F687: the st09 C). Before: draft 13 differing lines at the same size; what is left is the load order and registers in
  the last box test (the `StgSeqEnt` origin / extent comparison). Farm permuter (15 min, 34,345 iterations, 349 s on white-box): score 0, but the only change from the draft is a pointer local `s16 *new_var = &D_8011C0C0;` assigned early and dereferenced once in the last box test (`dx = obj->pos.x - *new_var`), an address taken early only to get a saved register, which the rulings count as a scheduling device (not MATCHING). Left as ASM (FUNCTIONAL material, not needed by a path).
- **Merge resolution** (a338f0c6): conflicts in `docs/claims.md`, `docs/naming.md`, `docs/pc-port.md`, `docs/pc-card.md` / `docs/pc-card-t9.md` (master's version
  taken) and `src/pc/functest/{cardscreen.h, functest.h, main.c}` (both sides' additions kept).
- **Findings outside this task** that `tools/formlint.py --range` prints because the xdecl fix touched their files: `st03:func_80106880` (two `NEEDED` locals,
  `s16` -> `s32`, 4 B and 8 B), `st09:func_80101C3C` (`arg0->pos.y` x4 reread, 17 lines), `st09:func_80111650` (`i`, `step`, `actor->f46`, `linked->f0E`
  `NEEDED`, and `frames` `u16` -> `u32` `PLAIN MATCHES`). They are other tasks' functions; a lane that owns them can apply the `PLAIN MATCHES` and add the
  comments.
