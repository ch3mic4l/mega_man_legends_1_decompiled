# m7-sweep91 (decomp lane, r1): hard log

Range base: `314143e8a` (master was already merged, `make check` green). Candidates came from an `INCLUDE_ASM` census (111 overlay functions of 16 to
400 B, not hard-logged, not converted on master or any lane branch), then a looser family check: a function whose instruction words match another overlay's
copy except for the relocated immediates (`lui`/`lw`/`sw`/`addiu` low halves) is lane3's family and was skipped.

Addendum 1 (the sweep90 review) first: st0c `func_80100A40` shifts the sign-extended positions as `u32`; st17 `func_80108BD4` keeps its pad, now with the
siblings that share the frame (`func_801091EC`, `func_80107330`, `func_8010976C`: frame 0x30, only 0x20/0x24/0x28 used).

## The two sweep90 farm permuter jobs
Both ran 1,200 s on 8 cores and finished without a score-0 hit (no device-free conversion):
- st0b `func_80113324` (`otrm99xa`): best score 480 (start 1,825).
- st17 `func_80113EC8` (`otv46wqr`): best score 300 (start 1,310).
Both stay `INCLUDE_ASM`.

## Left as `INCLUDE_ASM`

| Function | Unit | Best plain form | What differs |
|---|---|---|---|
| `func_80109A38` | st19/proximity_actor_shots | 4 buffers of a textured quad, `D_80118044/45` byte pairs, packet from `func_8002D464` (224 B) | 228 B, 23 differing lines (score 990): cc1 strength-reduces the `obj + 0xD4/0xD8` loads onto a second pointer (`lw a0,-4(s2)`); the target keeps `lw 0xD4(s3)` and `s3 += 8`. The same code (other table addresses) is in st10 `func_8010A584`, st0b `func_8010F3B8`, st17 `func_801105F8`, st06 `func_8011C0CC`: a family, lane3's. The farm job was cancelled before it returned. |
| `func_8010DCCC` | st14/boss_and_lake_group | position probe: `StgPos probe = pos; probe.z +/- 0x100` by heading, two `func_80048EA4` calls, a range test on `pos.x` (260 B) | 256 B, 16 differing lines (score 209), every instruction but the frame: the target frame is 0x30 (probe at 0x10, saved registers at 0x20..0x2C), the plain form 0x28. An 8-byte unused slot is the only way found; no sibling is known, so it stays asm. |
| `func_8010CF78` | st1d/gunner_and_patrol | `slot = func_80036294(...)`, `slot->pos = *(StgPos *)&rec->f180[1 or 2]` (268 B) | 260 B, 9 differing lines (score 247): the target stores each returned pointer to a stack word (`sw v0,0x10(sp)`, `sw v0,0x14(sp)`) that is never read: write-only locals, so not MATCHING. FUNCTIONAL would need a functest. |

## Not done, found on the way
- The nine 8-byte `jr ra; nop` stubs of st00 (`func_80101618`, `func_8010DE60`, `func_8010E9BC`, `func_8010EF74`, `func_80110854`, `func_801171C4`, `func_801174BC`,
  `func_801174C4`, `func_80118518`) are a family of 280 overlays (the same stub). `void f(void) {}` matches (checked on `func_8010DE60`, then reverted).
  Left to lane3's family work; each is one line.
- `tools/next.py` counts a function's copies only when they are identical up to a minimum size; the 224 B quad-emitter above showed 0 copies and has four.
