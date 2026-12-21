# F203 · st13 Stg_actor_variant_step

**Keep FUNCTIONAL (2324 bytes).** The st09 port in `st13/objects_and_actors` matches with
`--nonmatching`. A normal linked match is also possible with the two damage reads and
the mode test written as fields. The remaining obstacle is how to pass the two
matrices to `ApplyMatrix` under FP7FIX-Q1, [M33] and [P4]. Keep the fixture.

Trials used BASE `7fd170fe3b30` including t1075. In disposable MJS checkouts, build
`make expected`, take F203 out of its guard for each candidate, build
`ninja -j4 build/us/ovl/st13.elf` and run
`tools/diff.py Stg_actor_variant_step --unit st13/objects_and_actors` without
`--nonmatching`. A match below is that linked comparison. The field proofs used
`subreclint.range_findings` on the trial tree and rebuilt objects.

## Which actor fields work

* **Damage.** At 0x8010CB70 and 0x8010CC28 the actor supplies a word at +0x350.
  Use `((StgVariantRec *)actor)->hit.damage` twice, keeping the low 24 bits and the
  bit 29 test respectively. The two offset assertions in `include/ovl/stgrec.h`
  give +0x348 and +8. The preceding initializer also writes this word.
* **Mode.** At 0x8010D058 the little-endian word at +8 is masked with 0xFFFF00
  and compared to 0x60000. Use `actor->f09 == 0 && actor->state == 6` before the
  animation test. Bytes +8 and +11 do not participate. This and the damage change
  match together without D22. Three hand word reads also match and draw three D22s
  (MJS `261215-110610-3f74ec`).
* **WORDVIEW-Q1/Q2.** The other load is real. `Stg_chase_player_timed` in the same
  unit reads +3 at 0x8010D938 and +8 at 0x8010D94C. F203 reads +3 at 0x8010CEEC
  among other sites. Both use the actor passed in the first argument. A separate
  12-byte `StgActorMode` with three prefix bytes, `u8 f03`, four gap bytes and
  `u32 w08` passed size and offset assertions and matched with both fields used
  in F203. [M33] counted one reader per field, F203 alone (MJS `261215-113553-2c6f00`).
  The timed chase uses `StgRec` and `PS1_GET_BYTE_QUAD_WORD`. Its loads do not
  establish a second reader of this type. It is outside this task. [M34] also
  rules out a view with just the word. The byte condition needs neither change.

## Best linked split trial

`tail-split` (MJS `261215-112418-95e6e5`) matched with the two changes above and
these deltas from BASE.

1. Use the existing `St13Grp1D8 *cnt` at +0x1D8. Set `cnt->f0`, `cnt->f4` and
   `cnt->f5` in the reaction arm. Keep the other record accesses. Use
   `(u8)actor->fA6` for the two low-byte tests. Use `SVECTOR local_off` with
   `vx`, `vy`, `vz` and pass its address. These three changes also matched
   separately and together (MJS `261215-112424-f57f92`).
2. Keep the saved +0x348 base as `StgTail348 *tail` and use `tail->u38.h.f382`.
   Use `PS1_COPY_BYTES8_VIEW(((StgVariantHit *)tail)->position, actor->f180[0])`
   in the three arms. Write the transformed components through the same position.
   Pass the tail as bytes and keep the +8, +0x10 and +0x18 arguments relative to
   that full tail. A separate effect pointer gave 75 differing lines, 2336 bytes.

The three +8 arguments denote +0x350 too. Do not substitute `&hit.damage` for
the owner. `func_800341BC` in `src/main/nearobj_table.c` reads and writes a word
at owner +4. That is +0x354, just beyond `StgVariantRec` and its last field.
The full tail covers that word and the later owners.

The linked split trial still draws **four D17s** for the tail cast, the player
base `(PL_WORK *)D_800B51B0` and the two matrix arguments. The source and
destination hand casts on the three copies are gone. Hand copies through
`SVECTOR *` or `StgPos *` can also match but leave the incompatible views [P5].

An eight-byte `memcpy` matched in isolation on the original raw tail, which
[M4] requires us to type. With the typed tail, count, low-byte and vector changes,
copying to the hit position, `tail` or `(u8 *)tail` gave the same 18 differing
lines, 2292 bytes (MJS `261215-114613-671fa1`). Naming +8 with
`STG_OFF(StgVariantHit, damage)` in all three owner arguments kept that result.

## Why the matrices still block promotion

F203 passes actor +0x228 and +0x268 at the calls at 0x8010D298 and 0x8010D318.
Both fall inside `StgRec.pad1E0`. FP7FIX-Q1 explicitly refuses a hand
`(MATRIX *)` cast of a byte offset. Spelling the offsets as `&actor->pad1E0[0x48]`
and `&actor->pad1E0[0x88]` before casting still does that. The linked
`ps1-split-full` trial also uses `PS1_STGPOS_VECTOR_ARG` on both position
arguments to `func_80031BEC`. It matches and leaves two reported D17s (tail and player).
The matrix casts remain refused even when the diagnostic misses them.
`PS1_CALL_MATRIX_WORDS` covers a different call on eight declared words.

MJS `261215-113553-f4d27a` tested two alternatives.

* A separate `StgVariantMatrices` with `MATRIX` fields at 552 and 616, size 648,
  passed its layout assertions. Passing their addresses with the eight-byte
  position copies written as `memcpy` gave 18 differing lines, 2292 bytes.
  [M33] marked both fields unproven, zero reading functions. Taking their
  addresses supplies no verifiable load in the caller.
* Copying each matrix to a local before calling gave 293 differing lines,
  2444 bytes. It also changes the matrix addresses recorded by
  `src/pc/functest/st13_Stg_actor_variant_step.c` (events at +0x228 and +0x268).

Revisit with supported matrix members and reader evidence, or a ruling covering
this exact call shape. Retain the actor-relative pointers. A split solution
would also need to resolve the tail and player casts.
