## m7-retry8b r1

- `st17:Stg_anim_palette_step` (MATCHING again: st1d's one-store form, parameter typed `StgAnim *`): short header comment; locals
  were already readable (`first_word`, `blend`, `word_count`, `ticks`, `prev_color`, `next_color`, `red`, `green`, `blue`, `total`).
  Name kept; the `docs/naming.md` row notes the copy is MATCHING again.
- `st17:Stg_shot_init` (was `func_801128C4`; MATCHING with st10 `func_8010AF9C`'s form): renamed after st05's `Stg_shot_init`
  (identical asm), header comment shortened to four lines; locals already readable (`rot`, `vec`, `mtx`). `docs/naming.md` row
  added under st05's. Old-name mentions in the dated hard logs (`hard-m7-devsweep2.md`, `hard-m7-farmhits25.md`,
  `hard-m7-sweep98.md`) kept as history.
- `st17:func_801105F8`, `st19:func_80109A38` (MATCHING, the 224 B textured-quad family): four-line header comments; locals
  `packet`, `count`, `u`, `v`, the record view `obj`; types `St17/St19TexUV` (fields `u`, `v`) and `St17/St19QuadRec` (`quad[4]`,
  fields `xy0`, `xy1`). Function names kept: word 6 = 0x14 does not fit a plain textured-quad vertex. st17 row added under st19's.
- `st17:func_80118578` (MATCHING: `f448` as the PL_WORK field, 11-03 `lock_clear` mask local): header comment rewritten
  (four lines); the flag pointer and `flags` locals are gone, locals now `obj` and `lock_clear`, param `stg`. Name kept: what the
  two steps start is not read. New `docs/naming.md` row under the old one.
- `st10:func_80107940`, `st0c:func_80107C1C` (MATCHING: PS1-layout word clears per `stgrec.h`, 11-01 store order): header
  comment cut to three lines; locals already readable (`r`, `height`, st10's `record` param). Names kept: the actor is not
  identified. The `docs/naming.md` row now says which copies are MATCHING (st0a/st11 stay FUNCTIONAL, busy).

## m7-retry8c r1

- `st05:func_80116A2C` (MATCHING again: the +0x348 tail typed as the local `StgSupport348` view, four distinct field uses, the
  10-26 typed sub-record ruling): header comment rewritten (four lines: what it sets up, why no name). Locals were already
  readable (`rec`, `support`). Name kept: the object it drives was not seen on screen. New `docs/naming.md` row under the old
  one; `StgSupport348` matches master's `StgEffectStepTail` and should be folded into it at the merge.

## m7-retry8d r1

- `st14:func_8010B840`, `st09:func_8010D6EC`, `st1a:func_8010D914` (MATCHING: the typed `StgChase348 *tail`, two distinct
  field uses `chase` and `hit`, the 10-26 typed sub-record ruling): header comments say "chase record" instead of "tail group";
  the st09 local `m` is now `mv` like its siblings. Names kept: the object kind was not seen. The `StgChase348` comment in
  `include/ovl/stgrec.h` lists the family. New `docs/naming.md` section `m7-retry8d r1`.

## m7-retry13b r1

- `st11:func_80106558` (FUNCTIONAL: the MATCHING promotion with st10 `func_80107940`'s word clears was demoted in
  m7-retry13b-r1fix, cast word stores refused 2026-11-04): header comment replaced by st10's three-line one; locals already
  readable (`r`, `height`, param `record`). Name kept: the actor is not identified. The `docs/naming.md` row lists st0a and
  st11 as FUNCTIONAL.
