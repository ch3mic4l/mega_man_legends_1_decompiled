# m7-solsw125 r1: bounded FUNCTIONAL-to-MATCHING retries

Base: `960e701b6389819d53523704c39fe2bbc4871270`; pool: ten functions in
`src/ovl/st1a/text_80113460.c`. Five typed-pointer replacements matched; five
D14 initializers remain byte-for-byte unchanged and FUNCTIONAL. No compiler
settings, shared headers, other source files, or fixtures were changed.

Measurements used the configured overlays compiler (`-O2 -G0`), after
`make expected`. Initial `tools/diff.py FUNC --unit st1a/text_80113460
--nonmatching` results were MATCH for eight functions, 5 lines / score 25 for
func_801169B0, and 14 lines / score 70 for func_80116EBC. The latter two scratch
results included changed local-jump offsets and literal-versus-symbol address
presentation; each promoted function subsequently passed the normal linked,
address-resolved comparison and the complete byte-identity check.

## Misses

The older D14 census is `docs/hard/hard-m7-cast15c.md`. The 2026-11-04 ruling refuses
the word store across f15C/f15E, including the overlapping union. Those forms
were not tried as promotion candidates. The new probe replaced the word store
with `f15C = 0x200; f15E = 0x4210;` and removed the now-redundant separate f15E
store where present. Each function was then measured in isolation; all other
bodies were restored between probes.

| Function | Original scratch result | Best tested plain form | Disposition |
|---|---|---|---|
| func_80113E04 | MATCH | 1 line, score 200, 228 / 228 B | The z store is `sh` instead of `sw`; unchanged FUNCTIONAL. |
| func_80114A7C | MATCH | 13 lines, score 735, 168 / 164 B | Splitting the packed store adds 4 B and changes the constant/store sequence; unchanged FUNCTIONAL. |
| func_80114DD8 | MATCH | 1 line, score 200, 184 / 184 B | The z store is `sh` instead of `sw`; unchanged FUNCTIONAL. |
| func_80115A90 | MATCH | 1 line, score 200, 184 / 184 B | Same plain-field miss as its in-pool family member func_80114DD8; unchanged FUNCTIONAL. |
| func_80117AB4 | MATCH | 1 line, score 200, 88 / 88 B | The z store is `sh` instead of `sw`; unchanged FUNCTIONAL. |

Sizes above are built / expected. Retry command:
`.venv/bin/python tools/diff.py FUNC --unit st1a/text_80113460 --nonmatching --by-name`.
These were scratch measurements, not promotion evidence. The first batched
probe also shifted later symbols because func_80114A7C grew by 4 B; isolated
measurements removed that noise. All temporary edits were restored. No cast
word-store, union, fabricated view, parked constant, or compiler-setting change
was retained or proposed as MATCHING. These are bounded misses, not a claim
that every possible legal spelling has been exhausted.

## Successful forms and families

- func_801146D8: `StgInitA *` supplies f02 and is passed without a cast to the
  existing typed func_80114B20 parameter. The existing `SceneRec *` reads f09
  and f10. This uses the 2026-11-02 typed-pass ruling and 2026-10-26 distinct-field
  ruling; the old scene-local experiment alone was already logged in
  `docs/hard/hard-m7-stagesingle4.md` and was not repeated.
- func_80114CB8 and func_80115970: the existing `StgMsgCur` view supplies both
  f02 and f12. This removes each raw one-field pointer under the 2026-10-26
  ruling. Their different effect arguments keep them out of one exact family.
- func_801169B0 and func_80116EBC: `Stg1aActorTail` describes the actual fields
  from actor +0x4E0 through +0x518. The 0x3C-byte view is formed from the enclosing
  actor, rather than extending its 0x14-byte f4E0 array. The first function uses
  distinct f20/f30 fields and the bearing position; the second uses f10 and
  f34/f36/f38. Both satisfy the 2026-10-26 distinct-field ruling. Lint-proven
  plain forms were applied, and retained narrowing has measured comments.

`tools/families.py --json` found these relevant exact families:

- func_80114DD8 and func_80115A90: both in the pool, both retained FUNCTIONAL.
- func_801169B0: outside-pool sibling st13 func_80100DDC, left untouched.
- func_80116EBC: outside-pool sibling st13 func_801012E8, left untouched.

The other six pool functions had no exact family in that census. Existing
fixtures for the four promoted functions that have them were retained; there
was no dedicated fixture for func_801169B0. No fixture was run locally and no
farm job was launched, as the task reserves those runs for the orchestrator.
