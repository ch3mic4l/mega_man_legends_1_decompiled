# m7-sweep83 (decomp lane, r1): hard log

Range base: the merge of master at the start of the task (`77b7e8b1`, `make check` green). The merge had three doc conflicts: both branches had split `docs/pc-card.md`
(decomp: `pc-card.md` + `pc-card-c.md` + `pc-card-paths.md`; master: `pc-card.md` + `pc-card-t9.md`, same text). The merge takes master's layout and repoints every link to the
two retired files (`pc-card-c.md` -> `pc-card.md`, `pc-card-paths.md` -> `pc-card-t9.md`) in src, tools, tests and docs.

## The walks

`tools/pc/walk_farm.py` is **not on master yet** (checked at the start of the task: no `tools/pc/walk_farm.py`; only `swalk.sh`, `walkgen.py`, `datawalk.py`), so no 30-stage x 32-seed table
was made. The stops come from sweep82's list. After sweep82 every stop it named is either logged hard (`func_8010D7E8`, `func_80100DFC`, `func_801289F4` in `hard-m7-sweep82.md`;
`st14:Stg_test_flag529_scene_zero`, 60 B, in `hard-m7-swfix7`), or has a FUNCTIONAL on lane3 (`func_80105870`, `func_801088B0`), or is the one below.

## Not converted

- **`st1a:func_8011FFAC`** (604 B, `INCLUDE_ASM` on every branch; stage 26, 2 seeds in sweep82's re-walk): the per-tick step of an effect object (class with the record's `state` byte at +0xA
  stepping 0, 2, 4, 6 through two byte tables `D_801330A4` / `D_801330A5`). Best plain C: **13 differing lines, built 600 B against 604 B (score 515)**; with the state byte as an `s32`
  local the shape is right except for one thing: the compiler computes `&rec->f1C` and `&rec->pos` (the arguments of `func_80030150`) in the delay slot / first block (`addiu a0,s0,0x1C`,
  `addiu a1,s0,0x14` before the `lbu 0xB` countdown), where the target computes them after the join of the `state` update (`li v0,6` fills the delay slot of the `bnez`), and the `state` local
  lands in `a2` instead of `v0`. The farm permuter (25 min x 8 cores, 167,000 iterations) reached score 80 only with an empty `do { } while (0)` after the state store (a scheduling device,
  not MATCHING; applied by hand it gives 7 differing lines, score 85, the same register difference). Forms tried: `s32`/`u8` for `cur` and `state` (u8 `state`: 608 B), the ternary
  `(cur == 6) ? 0 : cur + 2` (604 B but the branch inverted, score 630), `StgMove` view or `&arg0->f1C` for the call, the 0x97 store before / after the 0x9A update (before: 1720 -> 515), the
  D_801330A5 byte through a dead local. Needs a FUNCTIONAL with a functest (callees `Pool_defer_class60_free`, `Pool_take_class80_object`, `func_80049C24`, `func_800341BC`, `func_80030150`: all but
  `func_80049C24` have a hook in `src/pc/functest/wraps.[ch]`; that one needs a wrapper first). The best C (score 515, our own code):

```c
extern u8 D_801330A4[];
extern u8 D_801330A5[];
void func_8011FFAC(StgRec *arg0) {
    StgFx *fx;
    u8 timer;
    s32 cur;
    s32 state;

    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    timer = arg0->f0B - 1;
    arg0->f0B = timer;
    if (timer == 0) {
        Pool_defer_class60_free((u8 *)arg0);
    } else {
        cur = arg0->state;
        state = cur + 2;
        if (cur == 6) {
            state = 0;
        }
        arg0->state = state;
        *(u8 *)((u8 *)arg0 + 0x96) = D_801330A4[state & 0xFF]; /* PS1-layout */
        cur = D_801330A5[arg0->state];
        *(u16 *)((u8 *)arg0 + 0x9A) = (*(u16 *)((u8 *)arg0 + 0x9A) + 8) & 0x3F; /* PS1-layout */
        *(u8 *)((u8 *)arg0 + 0x97) = cur; /* PS1-layout */
        arg0->f1C += (arg0->f44 + arg0->f4C) << 16;
        arg0->f20 += arg0->f46 << 16;
        arg0->f24 += (arg0->f48 + arg0->f50) << 16;
        func_80030150((s32 *)&arg0->f1C, (s16 *)&arg0->pos);
        if (*(s8 *)&arg0->f0E == 0 || (*(s8 *)&arg0->f0E -= 1, *(s8 *)&arg0->f0E == 0)) {
            fx = (StgFx *)Pool_take_class80_object();
            if (fx != NULL) {
                fx->kind = 1;
                fx->f2 = 0xF;
                fx->f3 = 4;
                *(u8 *)((u8 *)fx + 0xC) = 0; /* PS1-layout */
                *(u16 *)((u8 *)fx + 0x1C) = *(u16 *)((u8 *)arg0 + 0x90); /* PS1-layout */
                *(u16 *)((u8 *)fx + 0x1E) = *(u16 *)((u8 *)arg0 + 0x92); /* PS1-layout */
                *(u16 *)((u8 *)fx + 0x20) = *(u16 *)((u8 *)arg0 + 0x94); /* PS1-layout */
                arg0->f0E = 2;
            }
        }
        *(u16 *)((u8 *)arg0 + 0x90) = arg0->pos.x; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x92) = arg0->pos.y; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x94) = arg0->pos.z; /* PS1-layout */
    }
    if (func_80049C24((u8 *)arg0) != 0 || (arg0->f9C & 0x02000000)) {
        arg0->f08 = 4;
        *(u8 *)((u8 *)arg0 + 0x96) = 0; /* PS1-layout */
        *(u8 *)((u8 *)arg0 + 0x97) = 0x40; /* PS1-layout */
    } else if (arg0->f00 & 1) {
        func_800341BC((u8 *)&arg0->pos, *(u16 *)((u8 *)arg0 + 0x98) + 0x10, 0, 0xA000, arg0->f01, (u8 *)&arg0->f9C, arg0->f0D | 0x08000000, 0, 0x80); /* PS1-layout */
    }
    arg0->f9C = 0;
}

```
