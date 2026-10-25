# hard.md continued: m7-families8

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## m7-families8 (lane 3): stages 14 and 26 again, the open families

Base `50d421a7` (lane3 `e67bf2a7`, families7, with master merged; `make check` byte-identical).

### 1. Stages 14 and 26 at 60,000 frames

Both stages reach **60,000 frames** again on this tip (forged card saved at pass 8000, then Continue; `ssweep.sh N 60000 600`, the decomp-branch script run from the scratchpad). No new stop; nothing to convert.

### 2. The 88 B pair `st0c:func_80108690` / `func_801086E8` (= `st11:func_80106FCC` / `func_80107024`)

`tools/families.py` lists these as `apply` families (the st0a and st10 members are MATCHING, st0c and st11 are ASM). The MATCHING members carry a `do { ... } while (0)` around the difference (comment: without it 84 B instead of 88 B), a scheduling device the family rules exclude, so they were not applied.

An honest form was tried on st0c's `func_80108690` (45 min): `s16` or `s32` parameters with `s16` locals, inline casts, plain `s32 d = a - b; if (d < 0) d = -d;`. All give **84 B against 88 B, 8 differing lines (score 140)**: the target copies the parameter (`move a3,a1`) and sign-extends in place in `a1`; the plain forms extend into a fresh register. Farm permuter (job my6xoa1l, 8 cores, 10 min, 52,233 iterations): best score 100, but it only adds a `StgRec *new_var = rec` copy and an `s16` temporary that is read before it is assigned on one path: devices, not kept. Left `INCLUDE_ASM`. The two sources keep their device unchanged.

### 3. The 804, 716 and 1328 B families

Not re-run: families7 (docs/hard-m7-families7.md) ended at permuter scores 850 and 1045 with device forms only and concluded that a hand pass on the scheduling is next; this box went to the stage re-sweep and the 88 B pair, and no new idea for those three was found.
