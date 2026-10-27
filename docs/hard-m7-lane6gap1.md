# m7-lane6gap1 (lane 6, r1): the extern gaps of four main FUNCTIONALs

(Continues `docs/hard-m7-lane6.md` and `docs/hard-m7-lane6big16.md`.) Each of the four functions was logged as "not matchable at `-G32`"
because of a global the asm addresses by `lui` while the C reaches it otherwise. Part 1 measured three ways out. The figures are
`tools/diff.py FUNC --nonmatching` (lines, size) at `18a73367` with only the change named; nothing below is committed except the two MATCHes.

- **(a) `-G0`**: the function compiled at `-G0` (as a probe; a real cut is a D1 gate), with the extern as a scalar of its real type.
- **(b) `-G32`, real size**: the extern declared with its real size (`.extern sym,size`: at most 32 B is `gp_rel`, more is absolute).
- **(c) other**: a maspsx rule or a per-symbol list.

| function | global | before | (a) `-G0` | (b) `-G32` real size | neighbours |
|---|---|---|---|---|---|
| `func_80036D40` | `D_80097D18` (3 words) | 22 lines | 21 lines | **MATCH** with `s32 [3]` | none (the extern has no other user in the file) |
| `func_800364B0` | `D_80097D0C` (3 words) | 29 lines | 14 lines | **MATCH** with `s32 [3]` | none |
| `func_80013FB8` | `D_80098934` (one word) | 36 lines (984 / 988 B) | 3 lines, score 15: only the relocation names differ, so a match once cut | 13 lines as a scalar (`gp_rel`, the asm is absolute); `[9]` or a struct over it: 36 lines (cc1 keeps the address in a register); a size over 32 B would be false (`D_80098938` is a symbol of its own) | `D_80098934` has 37 users in main, every access absolute |
| `func_8005ACA8` | `D_80098934` | 78 lines | 64 lines | 64 lines (`gp_rel` scalar) | as above |
| `func_8002EE90` | `D_8009888C` (one word) | 151 lines (153 at `-G0` as before) | 120 lines | 126 lines (`gp_rel` scalar) | `func_8002EA50` in the same file: 90 lines at `-G32`, 86 at `-G0` |

**Why (b) works for two and not for the others.** `func_80036D40` and `func_800364B0` pass the vector's *address*. With an unsized
`[]` cc1 CSEs the address into a saved register (`s2`); an extern of known size makes it emit `lui`/`addiu` at each use, which is the
asm. The other three *load* a one-word global at each use: cc1 at `-G32` makes that `gp_rel` because the word is 4 bytes, and the asm
uses `lui`/`lw`. No honest declaration of a 4-byte word is absolute at `-G32`, so (b) cannot close them.

**(c), what it would take.**
1. A `-G0` cut per function (D1 gate, as for `func_8001FE38` and the others in `docs/compiler.md`): moves the function into a file of
   its own at `-G0`. `func_80013FB8` matches; `func_8005ACA8` and `func_8002EE90` gain 14 and 31 lines but stay FUNCTIONAL (the
   rest is register allocation and scheduling).
2. A maspsx rule (D1 gate): an absolute access for these words would need evidence from real ASPSX that the original saw them as
   absolute, then a re-measure of all of main (the 37 users of `D_80098934` include functions that MATCH today).
3. A per-symbol absolute list in the maspsx patch: possible, but it states a fact the build cannot check. Not recommended.

Recommendation: keep the real-size form for address-taken vectors (done here). The per-use word loads need the `-G0` cut for
`func_80013FB8`; the other two do not match even then.
