# m7-retry22d: stage FUNCTIONAL retries, st16 to st1f (lane swfix)

Task m7-retry22d r1 (mml-coder5, branch `swfix`, BASE 9f872cd290a5ec0fe31611a62b7f358f25b5bd5c, no master merge). Pool: the
`#ifdef NON_MATCHING` functions of st16..st1f, smallest first, minus the files the open branches (farmhits, decomp, lane3, lane4,
lane6) and this branch change against master. 12 tried: 9 MATCHING, 3 kept FUNCTIONAL (below; r2 sent st18 `func_80101A40` back after review).

## Kept FUNCTIONAL

| overlay | function | size | best honest form | figures | why it misses |
|---|---|---|---|---|---|
| st1a | `func_80101AC0` (`text.c`) | 120 B | the `f24` read written at the `f0C` store (`effect->f0C = PS1_P(StgRec, rec->f24)->f01;`), every order of it among the header stores and `f0D = 0` | best 7 lines, 124 vs 120 B (flag, f0C, kind, f3, f0D); f0C first 8 lines (128 B); f0C first then f0D 10 (128); f0D first 13 (128); f3, f0C, f0D 12 (124); f3, f0D, f0C 13 (128) | The asm loads `rec->f24` before the three header stores and stores `f0D` before `f0C`; only the early `linked_record` pointer read (retry17a form a) matches, which is the 11-04 hoisted plain read (device). The 11-09 load-then-store ruling does not move a read above other stores. |
| st18 | `func_80101A40` (`text.c`) | 164 B | `switch (r->state)`, `r->state++`, then `position[1] = 0`, `position[0] = fix.x >> 16`, `position[2] = fix.z >> 16` (the original's store order: state, position[1], position[0]) | 11 lines (score 305), 164 vs 164 B, for `s16[4]`, `s16[3]`, `u16[4]`, an `SVECTOR` local, `r->state = r->state + 1`, `return` arms and `(s16)` value casts; an if-chain 148 vs 164 B; the triple in index order (position[0] first) matches but swaps two independent stores (review P2, refused 11-01 / 11-09) | gcc keeps the `fix.x` `lh` below the `position[1]` stack store. The farm permuter (job adea771b, 20 min) reaches 0 only with a temp loaded before that store: the refused carry temp (11-02) / hoisted plain read (11-04). |
| st1a | `func_8011C620` (`text_80117BCC.c`) | 368 B | `STG_SET_HALF_PAIR` on the `StgScale` view for +0x158, `STG_SET_SCALEZ_COLOUR` for +0x15C, a file-local partial view (`u32 f51C`, `u32 f520` after `StgSub440`), `STG_SET_HALF_PAIR` for f44/f46, f48/f4A, f64/f66, and `(s8)s->f9A` value casts (same code as the `*(s8 *)&` reads) | 6 lines, 368 vs 368 B (score 80) | The `f51C = 0` store, now an in-struct store, is scheduled below the `Game_stage_mode` `lb`; the original's word store kept its place (not an in-struct store, like the f158 cast this body's comment describes). No honest typed form keeps it there; a `u32 *` into the record is the refused raw pointer. No permuter run: the only lever is that alias class. |

## Notes on the MATCHING ones (forms used)

- st18 `func_80101644`, st1e `func_8010227C`, `func_80102A88` (116 B family of st15 `func_80100FF0`): the plain `f158` word store is
  scheduled into the f08 load delay slot (in-struct store against scalar globals); `STG_SET_HALF_PAIR` on the existing `StgScale`
  view (x/y, then z/colour) keeps the word stores in place. st15 `func_80100FF0` (same asm, outside st16..st1f) can take the same form.
- st1a `func_80105DD8`: the +0x54 word is link 12 of the 13 record addresses at +0x24..+0x57 (`func_80106018` frees and clears all
  13): file-local `StgEventLinks` view. The in-struct read let gcc move the `D_800B55F8` store below it; that byte is Player_work
  f448, and `pl->f448 = 0x30` (the form `include/plwork.h` asks for) keeps the order.
- st18 `func_80100AE8`: file-local partial `StgVertexRec` (24 `SVECTOR` from +0x180) for the brightness loop, `STG_SET_BYTE_PAIR`
  for f0E/f0F, the block-scoped named `bright` of the 11-01 ruling (as MATCHING main `func_80036C50`; `const` misses by 2 lines, a
  function-level declaration by 11 lines, 148 vs 140 B).
- st17 `func_8010F41C`, `func_8010F23C`, `func_8010F7DC`, st1a `func_80118560`: `STG_SET_SCALEZ_COLOUR` for the +0x15C word (11-07),
  plus `h[0]`/`h[1]` (st17 `func_8010F41C`) and the file's `StgAnimCursorBlock` fields through the `void *` parameter (st1a; a typed
  local adds a saved register).

## Skipped without an attempt (refused forms, no later ruling lifts them)

st17 `func_80117AA4` / st19 `func_80111C08` (byte-offset cast read, 11-08), st1a `func_8012C1C0` (register allocation, no ruling),
st19 `func_80113460`, `func_80113930`, `func_80113048`, `func_80114CC0`, `func_80114DAC`, `func_80113134` (one-call pointer),
`func_80113548`, `func_8011327C`, `func_8010DDB4` (refused 11-09), st1b `func_80104FE4` (halfword store through a held pointer),
st19 `func_80110630` (one jalr delay-slot line), st16 `func_80100A7C`, st1d `Stg_actor_reaction_begin(_alt)`, `func_8010253C`,
`Stg_actor_variant_init`, `func_8010D27C` (D7 held pointer), st1e `func_80100D84` (write-only frame vector), st1c `func_80102E3C`
(the +0x74 word over `f74` and its pad: no macro covers it, `STG_CLEAR_WORD` refused 11-08).
