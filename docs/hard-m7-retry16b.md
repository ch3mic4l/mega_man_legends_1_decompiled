# m7-retry16b: the st13/st14 split-symbol leftovers and FUNCTIONAL retries in st0b/st0e/st13/st14/st17/st1d (r1)

Base `2d44d62bd`. The user reversed the stay-ASM decision for the three split-symbol leftovers on 2026-11-07 (Part 0). The pool is
the FUNCTIONAL functions of st0b, st0e, st13, st14, st17 and st1d, in files no other lane's branch changes. The forms already
logged in `docs/hard*.md` were not repeated.

## Part 0: the split symbols

| overlay | symbol | result | note |
|---|---|---|---|
| st14 | `func_8010D984` (0x70 B) | **FUNCTIONAL** + functest `st14_func_8010D984` (0b53e2375) | The C covers the whole body (`func_8010D984` plus its tail `func_8010D9F8`, 0xA8 B together): `fx = func_80031618()`; when it is not NULL, kind 5, f2 0x17, f3 0, f0C = arg, f38.x = 0 or -0x400 (bit 1 of arg), f38.y = pos.y - 0x80, f38.z = pos.z; then always `func_8001A050(arg & 1 ? 0x195 : 0x192, &pos)`. The functest runs 10 cases (5 args × the allocator live or full), 50 checks. Four mutants fail it (pos.y - 0x7F: 5 of 50; the sound test on bit 2: 4; f0C = 0: 4; the f38.x test on bit 1: 2). On the PS1 side both symbols stay `INCLUDE_ASM` (see below) |
| st14 | `func_8010D9F8` (0x38 B) | stays `INCLUDE_ASM` on both sides | Its first word is the store of f38.z in the delay slot of `func_8010D984`'s last load. Its only callers are 16 `jal`s in `func_80102F6C` (`text_801011D4.c`, in the table at 0x80115534). That function is a copy of st0e code that calls st0e's own `func_8010D9F8`, the 520 B ring of sparks with the signature `(s32 kind, s32 idx, s32 count, void *pos)`. In st14 the same address is the tail, which runs with the caller's `s0`, then pops a frame that is not its own. There is no honest standalone C for it: the tail reads `s0`, `s1` and the frame of `func_8010D984` (a register read, refused by the brief). On PC the `jal`s stay `pc_missing_func` stops |
| st13 | `func_8010D9F8` (60 B) | stays `INCLUDE_ASM` on both sides | The same case. `func_8010D928` (FUNCTIONAL since m7-stageasm18) already covers the whole body in C. The only callers are 16 calls in `func_80106A9C` (`text_80104F90.c`, in the table `D_80117770`), again a copy of the st0e spark-ring caller (`func_8010D9F8(0, k, 1, &p)`). The brief's premise ("the st0e copy has FUNCTIONAL C: port that form") does not hold: st0e `func_8010D9F8` is a different function at the same address, not a copy of this tail |

The PS1 build still needs the asm of both tails: the combined body matched only as one symbol (`97b00859`, m7-swfix2 in
`docs/hard.md`), and that form drops the second entry that `func_80102F6C` / `func_80106A9C` jump to. The stay-asm rows in
`docs/claims.md` are kept for the PS1 side only.

Question for the user: on PS1 the 32 stale calls would run a tail with a foreign frame. They are either dead, or they crash or corrupt
state when that table entry runs. Should the PC build map them to a stop (today), to a no-op, or to the st0e spark ring (what the
copied code meant)?

## Pool

| overlay | function | before (lines / bytes) | result | form tried / why it misses |
|---|---|---|---|---|
