## GTE

M6 task 8. **Part 1** wrote the core and the header from psx-spx only; **part 2** ("Measured against PCSX-Redux" below) measured
it with 60,001 vectors on PCSX-Redux and decided the [A] items of part 1, so the text below says **[M]** where a behaviour was
measured. `src/pc/gte/gte.c` (+ the private `gte_state.h`, in `libpcrt.a`) models the GTE: one register file of 32 data
and 32 control registers, every command psx-spx documents, the register-access quirks. `include/gte.h` is the only header game
code includes. Written from psx-spx only ("Geometry Transformation Engine (GTE)": GTE Overview, Registers, Saturation, Opcode
Summary, Coordinate / General Purpose / Color Calculation Commands, Division Inaccuracy); no other implementation was read
(`docs/legal.md`: not PCSX-Redux, Mednafen, DuckStation, PSn00bSDK, nor Sony's libgte/inline_c/gtemac/DMPSX). One instance,
no timing: a command takes effect at once, there are no load/store delay slots (a stated non-goal).

**`include/gte.h`, three forms.**
- *PS1* (`!VERSION_PC && !PERMUTER && !M2CTX`): `__asm__ volatile` that cc1 2.7.2 accepts: `gte_mtc2/ctc2(n, v)`,
  `gte_mfc2/cfc2(n)` (a statement expression), `gte_lwc2/swc2(n, ptr, off)` (`"memory"` clobber; `gte_lwc2_m(n, ptr, off)` is the LWC2 without it, the loaded word an `"m"`
  input, so a store to that word stays before it and other memory values may stay in registers across it), `gte_cmd(imm25)` (`cop2`),
  and one macro per command (`gte_rtps` … `gte_gpl(sf)`, `gte_mvmva(sf, mx, v, cv, lm)`, the `gte_rtv0` … shorthand set), each
  expanding to the word `include/gte_macros.inc`'s `cop2op` builds (`fake << 20 | sf << 19 | mx << 17 | v << 15 | cv << 13 |
  lm << 10 | op`). **Measured:** cc1 and `as` leave the load-delay slot after `mfc2`/`cfc2` unfilled (the next instruction may use
  the result), so `gte_mfc2`/`gte_cfc2` carry their own `nop`; `gte_mfc2_nd`/`gte_cfc2_nd` are the variants without it, for
  code that fills the slot itself. The immediates are `"i"` operands: no register, no scheduling change.
- *PC* (`VERSION_PC`): `static inline` wrappers / macros calling `pc_gte_*` (`src/pc/gte/`), pointers as host `void *`.
- *M2CTX / PERMUTER*: no asm; calls to never-defined `gte_*_` functions, so m2c and pycparser see ordinary calls.

`tests/test_gte_identity.py` compiles a scratch file that uses every macro (all 256 MVMVA field combinations, every shorthand,
the register moves, `lwc2`/`swc2`, a use right after `mfc2`) through the real pipeline (`configure.cc_stages` / `gprobe.compile_c`)
at both `-G` settings (main 32, overlays and LOGO 0), disassembles it with `objdump`, and compares the emitted words with
words derived from psx-spx's field layout and the comments of `gte_macros.inc`; it also checks that the PS1 form is asm and the
PC form is calls, that the M2CTX/PERMUTER form parses with pycparser, and that the PC form passes `gcc -Wall -Wextra -Werror`.
It skips cleanly without the toolchain and writes only under a temp directory.

**Interface** (`gte_state.h`): `pc_gte_mfc2/mtc2(n[, v])`, `pc_gte_cfc2/ctc2(n[, v])`, `pc_gte_lwc2/swc2(n, addr)`,
`pc_gte_cmd(word)` (bits 0-24; the prefix in bits 25-31 is not looked at), `pc_gte_decode`, `pc_gte_reset`,
`pc_gte_get_regs(out[64])` / `pc_gte_set_regs(in[64])` (data 0..31 then control 0..31, as MFC2/CFC2 return them), the table
and division (`pc_gte_unr_table`, `pc_gte_divide`). `set_regs` writes each register without MTC2's side effects (no SXYP push,
no IRGB write into IR1..3; ORGB, LZCR ignored; FLAG's bit 31 recomputed). The vector comparison does not use it: it replays
every vector through `pc_gte_mtc2/ctc2/lwc2` like the game's own code (`build/pc/pc_gtetest --replay`).
The register file keeps each register as MFC2 returns it (16-bit signed sign-extended, SZ/OTZ zero-extended, packed pairs as two
halves); SXYP and IRGB/ORGB are derived on read, LZCR is stored when LZCS is written [M].

**Register quirks (psx-spx):** SXYP is a move-on-write FIFO window (a write shifts SXY2→SXY1→SXY0; a read is SXY2); the SZ FIFO is
four deep; IRGB writes IR1..3 = 5-bit fields × 80h, ORGB reads IR1..3 / 80h clamped to 0..1Fh, no flags; LZCR counts the leading
equal bits of LZCS (1..32); H reads back sign-extended but is used unsigned; RES1 is plain read/write; ORGB and LZCR are
read-only (MTC2 / LWC2 leave them alone), LZCR is computed when LZCS is written and is 0 until then [M]; OTZ (psx-spx labels it a
result register, "(R)") is nevertheless writable by MTC2 / LWC2, 16 bits zero-extended [M] (why that is within the fidelity rule: "Provisional
departures" below); FLAG writes are masked with 7FFFF000h and bit 31 is the OR of bits 30..23 and 18..13; the MVMVA garbage matrix
(mx = 3) and the far-colour bug (cv = 2: the result is only the last two products of each row; the flags are staged, assumption 8 below [M]).

**Commands:** RTPS, RTPT, NCLIP, OP, DPCS, DPCT, INTPL, MVMVA (every mx/v/cv), NCDS, NCDT, NCCS, NCCT, CDP, CC, NCS, NCT, SQR, DCPL, AVSZ3,
AVSZ4, GPF, GPL, with sf and lm. MAC0..MAC3 are signed 32-bit registers (psx-spx: "1,31,0"); IR1..3 and the colour FIFO come from that
32-bit value; the 44-bit overflow check (FLAG 30..25) is made after every addition of an accumulator, which wraps to 44 bits [M];
SZ3 (RTPS/RTPT) is the 44-bit total SAR 12, and SX2, SY2, IR0 and OTZ come from the full MAC0 total, which FLAG 16/15 checks against 32
bits [M]; IR/SZ/OTZ/SXY/IR0/colour saturation with their FLAG bits, IR3's "checked as if lm = 0" rule in RTPS/RTPT; RTPT's depth cue
(MAC0, IR0, FLAG 12) is the last vertex's only [M]. The fake command number (bits 20-24) is ignored.

**The division.** `n = min(1FFFFh, ((H << z) * d + 8000h) >> 16)`, with psx-spx's `unr_table` and its two Newton steps, overflow
(`H >= SZ3 * 2`, which includes `SZ3 = 0`) giving n = 1FFFFh and FLAG bit 17. The table is **generated at first use** from the closed
formula `max(0, (40000h / (i + 100h) + 1) / 2 - 101h)`, i = 0..100h (257 entries). *How it was checked:* once, outside the
repo, the 257 values of the table printed on psx-spx's page were parsed and compared with the formula's: all 257 equal (sum 25186,
32-bit FNV-1a D73341FFh; every 16th entry FFh E1h C6h AEh 99h 85h 73h 63h 54h 47h 3Ah 2Eh 24h 19h 10h 07h 00h). `pc-gtetest` re-checks
those properties (seven entries by hand, every 16th, the sum and the hash, monotonic non-increase) without carrying the table.

**Decided by psx-spx (not assumptions).** MAC1..3 and MAC0 are signed 32-bit registers, and IR1..3 / the colour FIFO are taken from
the 32-bit MAC value ("the 32bit MACn values divided by 16", "[IR1,IR2,IR3] = [MAC1,MAC2,MAC3]"): with sf = 0 a total that does not fit 32
bits wraps in MACn *before* IR is saturated (round 1 had kept the wider value; found in review; Redux agrees: the colour and MVMVA
families match). The IR3 flag rule of RTPS/RTPT (FLAG.22 checked as if lm = 0), the temporary IR of `MAC+(FC-MAC)*IR0` saturated as lm = 0,
and SQR's/OP's formulas are implemented as written.

**Provisional departures of part 1, as measured in part 2.**
- *Command 00h* (and every other unnamed number): psx-spx's opcode summary says of 00h only "N/A (modifies similar registers than
  RTPS...)", with no formula, and "N/A" for the others. The PC GTE is a no-op that leaves every register unchanged, FLAG included.
  **Measured:** Redux raises a ReservedInstruction exception for all 42 numbers and changes no register, so the registers agree and the
  exception is the only difference. A register file cannot raise a CPU exception and the game uses none of these numbers, so the no-op
  stays and the difference is acknowledged (`config/pc_gte_acknowledged.yaml`, class `UNNAMED op:cmd off-by-1`, 1800 vectors).
- *OTZ and MTC2:* **measured:** Redux accepts MTC2 / LWC2 to OTZ (16 bits, zero-extended), so the PC GTE now writes it [M]. This is the
  fidelity rule's "psx-spx is silent or vague" case, not an override of a definite statement: psx-spx's "(R)" role labels are not a
  reliable prohibition of software writes (FLAG is labelled "(R)" too, yet CTC2 writes it and psx-spx gives its write mask), and psx-spx
  never says that a write to OTZ is ignored. So the measured behaviour fills the gap; the earlier "OTZ is read-only" reading was part 1's
  assumption, not psx-spx's text. The vector harness needs no AVSZ3 trick to set OTZ any more, but the vectors still use that trick in
  their prelude so that the OTZ value is also reachable by a command.

**Assumptions [A], and what the vectors decided.**
1. *The 44-bit overflow check is made once on a command's total.* **Refuted.** The check is made after every addition of an accumulator,
   and the accumulator wraps to 44 bits at each step (`acc44`): TR*1000h, each product, the interpolation and the GP adds.
2. *MAC0-derived values come from the stored 32-bit MAC0.* **Refuted.** SX2, SY2, IR0 and OTZ come from the full MAC0 total; SZ3 and the
   IR3 flag come from the wrapped 44-bit MAC3 total SAR 12. MAC0 stores only its low 32 bits (FLAG 16/15 check the full total).
3. *"/ 10000h", "/ 1000h", "MAC / 16" are floor shifts.* **Confirmed.**
4. *MAC0 is checked once on the total.* **Confirmed.**
5. *FLAG is not reset by an unnamed command.* **Confirmed** (all 64 registers are unchanged).
6. *The power-on state is all zero.* **Confirmed, with one exception:** LZCR is a stored register that is computed when LZCS is written
   (so 0 at power-on, not 32). The PC GTE stores it likewise.
7. *LWC2 into SXYP pushes like MTC2.* **Confirmed.**
8. *The far-colour bug's flags are those of the full sum.* **Refuted.** It is staged: stage 1 is FC*1000h plus the first product (MAC
   overflow flags, and an IR flag-only check with lm = 0 always); the last two products are then added as MAC/IR normally.
9. *GPL with sf = 1 sets FLAG 30..25 on a 44-bit overflow.* **Confirmed** (the flags). The wrap to 44 bits that part 1 also assumed cannot be
   told from no wrap: the low 32 bits of the result are the same either way (a mutation without the wrap gives 0 differences); the code wraps.

Also measured: RTPT's depth cue (MAC0, IR0, FLAG 12 / 15 / 16) is the last vertex's only.

**Test** (`make pc-test`, `build/pc/pc_gtetest`, `src/pc/gtetest/`, no SDL3): every expected value is derived by hand in a comment from
psx-spx's formulas on small numbers: sign extension and the 32-bit registers, SXYP, IRGB/ORGB, LZCS/LZCR (11 cases), control registers,
FLAG masking and bit 31, LWC2/SWC2 through `ps1ram`, `get_regs`/`set_regs`, the table, nine divisions (including the overflow
path and the 20000h → 1FFFFh saturation case psx-spx quotes), RTPS (sf 0/1, FLAG, behind the camera, lm), RTPT, NCLIP (winding, overflow),
AVSZ3/4, the MVMVA grid (3 matrices × 4 vectors × 4 translations) and its details (cv = 2, mx = 3, saturation, 44-bit overflow), SQR, OP,
NCS/NCT/NCCS/NCCT/NCDS/NCDT/CC/CDP/DCPL/DPCS/DPCT/INTPL, GPF/GPL, and the 42 unnamed command numbers (no-ops, see above), the 32-bit cut of MACn on both sides (MVMVA, GPL; boundaries 7FFFFFFFh /
80000000h, sf = 0 and 1), OTZ as a writable register, LZCR as a stored register, and five hand-derived cases of what part 2 measured
(`test_measured`: the per-step 44-bit overflow, SZ3 from the 44-bit total, SX2 from the full MAC0, RTPT's last-vertex depth cue, the
cv = 2 stage-1 flags). The MVMVA grid asserts MAC1..3 and IR1..3 separately for each of its 48 combinations. One line,
`pc-gtetest: PASS (N checks)` (805 today) or `FAIL (...)`. This proves the code agrees with psx-spx as read and with what was measured; the comparison with Redux is `make pc-gte` below.

**Command words in the game.** One census, counted from the generated asm of the whole tree (main, LOGO and the 44 overlays; counts only,
every instruction line whose word is a COP2 command, i.e. bits 31..25 = 25h; data words that merely look like one are excluded):
**262 GTE command sites with 28 distinct command words**, exactly the vector generator's list (`GAME_WORDS`, 28 words). Sites by
mnemonic: `mvmva` 93, `rtps` 53, `rtpt` 32, `nclip` 25, `dpcs` 19, `avsz4` 11, `avsz3` 10, `op` 4, `sqr` 3 and one each of `gpf`, `ncs`,
`nct`, `ncds`, `ncdt`, `nccs`, `ncct`, `cdp`, `cc`, `dpct`, `intpl` and `dpcl` (the asm's mnemonic for command 29h, which the
generator and psx-spx call DCPL; the word is in `GAME_WORDS` as DCPL, and it sits in library code at 8007B368). Every word is a named command (no unnamed number occurs). Part 1's
"261 sites / 27 words" missed that one `dpcl` site; the earlier "33 distinct forms, 9 in game code and 24 in library code" split
was not re-derived and is dropped.

### Measured against PCSX-Redux (M6 task 8, part 2; `make pc-gte`)

`tools/pc/redux_gte.py` (needs `make redux`, no game data) compares the PC GTE with PCSX-Redux's, register by register.
`tools/pc/gte_vectors.py` makes the vectors from a seed (default seed 1, count 60000, plus one power-on vector: **60,001 vectors,
11,709,129 operations**; each vector from its own `random.Random("gte/<seed>/<plan>/<i>")`, so nothing is stored in the repo and the
plans do not reshuffle when `--count` changes). A vector loads every data and control register (FLAG last), reads all 64 back, runs its
script (a command, MTC2/CTC2/MFC2/CFC2/LWC2/SWC2 operations) and reads all 64 back again. **Where the comparison looks:** the full
64-register snapshots are taken at two points per vector, **before the script** (right after the load: what the access path produced, class
segment `pre`) and **after the script** (`post`); there is no snapshot between the script's operations. Inside the script
(segment `op`) only what an operation returns is compared: an MFC2/CFC2/SWC2 returns the one register (or word) it names, an
MTC2/CTC2/LWC2 returns 0 and a command returns the number of exceptions it raised (0, or 1 for an unnamed number). So a difference that
appears in the middle of a chain and is overwritten by a later command before the `post` snapshot is invisible, unless the script reads
it. A
prelude sets OTZ with an AVSZ3. There is no reset between vectors, but every register is overwritten at the start of each, so a vector
does not depend on the one before.
Per family: AVSZ3 1823, AVSZ4 1775, CC 1693, CDP 1694, CHAIN 1800 (command sequences), DCPL 1685, DPCS 1680, DPCT 1689, GPF 1996, GPL 1886,
INTPL 1696, **MVMVA 11442 (all 256 sf/lm/mx/v/cv combinations; the default run has 39 to 213 vectors per combination, 39 the minimum)**, NCCS 1686, NCCT 1686, NCDS 1707, NCDT 1694,
NCLIP 1952, NCS 1702, NCT 1696, OP 1760, POWERON 1, REGS 7200 (round trips and quirks of all 64 registers), RTPS 2402, RTPT 2099,
SQR 1757, UNNAMED 1800 (all 42 numbers, 00h included). Inputs: random, boundary-biased (7FFFh/8000h, 7FFFFFFFh, powers of two), the 28 command
words the game uses, and aimed ones (44-bit partial sums, MAC0 beyond 32 bits, the division at its limits, tiny and zero values, FLAG preloaded).

**How Redux is driven.** Our own PS-X EXE (`tools/pc/redux/gte_player.S`) executes the stream of instruction words (the real MTC2/CTC2/
MFC2/CFC2/LWC2/SWC2/COP2 encodings) in a RAM slot reached through the uncached alias, interrupts off, CU2 on; `redux/gte_vectors.lua`
hands it batches and writes each result word to `build/pc/gte/`. Redux's CP2 is never read from Lua. Redux raises a ReservedInstruction
exception for an unnamed command number and pauses; the guest's handler steps over the instruction, a Lua listener resumes the emulator
and `smoke.run_group(..., ignore_re=...)` does not count those lines as failures. The PC side is `build/pc/pc_gtetest --replay IN OUT`
(`src/pc/gtetest/replay.c`), which replays the same stream through `pc_gte_mtc2/ctc2/mfc2/cfc2/lwc2/swc2/cmd`.

**Fidelity rule** (user ruling 2026-10-02, as for the GPU): psx-spx first; where psx-spx is silent or vague, copy what Redux measurably does
and write it down as [M]; where Redux contradicts what psx-spx definitely states, keep psx-spx and list the class in
`config/pc_gte_acknowledged.yaml` with the psx-spx statement and the reason. Redux's source was not read (GPL): its behaviour comes only
from the vectors.

**Result:** `pc-gte: 60001 vectors, 58201 match, 1800 acknowledged, 0 unexpected`; seeds 2 and 3 give the same split. Time: Redux (interpreter)
23.9 s for the 11.7 million operations, the PC replay 0.2 s, the whole `make pc-gte` run about 38 s plus the `pc_gtetest` build. The outcome of each [A] item
is in the list above; the behaviours measured are marked [M] in `src/pc/gte/gte.c` and in the sections above.

**Acknowledged** (1 class): `UNNAMED op:cmd off-by-1`, 1800 vectors: Redux fires a ReservedInstruction CPU exception for every unnamed
command number (00h and the 41 others); the registers agree (nothing changes in either), only the exception differs. psx-spx lists 00h as
"N/A (modifies similar registers than RTPS...)" and the rest as "N/A" and mentions no exception; a register file cannot raise one, and
the game does not use these numbers.

**Is the vector set sensitive?** Mutation checks (done outside the repo): reverting one measured behaviour in `gte.c` at a time and re-judging
with `--reuse-redux` (about 15 s each, the rebuild included) gives U > 0 for each of: no 44-bit check after each step (3069 unexpected vectors), no wrap
to 44 bits (854), SZ3 from the low 32 bits of the total (566), truncating instead of floor shifts for SX2 (903), IR0 (203) and OTZ (279), MAC0 also
checked on its first product (65), the far-colour bug's flags from the full sum (531), no SXYP push by LWC2 (363), OTZ read-only (610), the depth
cue of every RTPT vertex (82), FLAG reset by an unnamed command (1365 unexpected, and the acknowledged count falls to 435). Two mutations gave 0:
GPL without the 44-bit wrap and SZ3 as a 32-bit cast of the already shifted total; both are equivalent (the result differs in no observable bit).

**Re-judging after a change of `src/pc/gte/`:** `make pc-gte` once, then `.venv/bin/python tools/pc/redux_gte.py --reuse-redux`. The runner
rebuilds the replay program itself before it judges (`nice -n 19 ninja -j16 build/pc/pc_gtetest` through `build/pc/build.ninja`, which
`make pc-gte`'s `configure_pc.py` step writes; a `--replay FILE` of your own is used as it is), so the edit is always the code under test. The Redux
results are kept in `build/pc/gte/redux.out` with `redux.meta.json`, which records the **identity of the reference that produced them**:
the Redux binary (resolved path, SHA-256, commit), the guest (SHA-256 of the built EXE and its symbols), the Lua driver (SHA-256, batch
size), the execution flags, and the stream (SHA-1, operation and vector counts, seed, count, families, SHA-256 of the generator),
plus the SHA-256 of the results. `--reuse-redux` reuses them only when every part equals the current one; any difference (another
`--redux`, a rebuilt or updated Redux, a changed `gte_player.S`, `gte_vectors.lua`, generator or flag, other vectors, damaged results) is a
fresh Redux run, with an `info:` line naming the first difference (this was chosen over exit 2: a stale cache never blocks a run, it
just costs the 24 s). A reused run says `reused: made <time> by Redux <commit> (binary sha256 ...)`, and the last line names that recorded
commit. A fresh run removes the old pair before it writes the new results and writes the metadata last. Judging from kept results takes
about 15 s (regenerating the 11.7 million operations takes 13 s, hashing the Redux binary 0.2 s); `--explain SUBSTR` shows the differing words of the first vectors of a class.

**What the tool writes, and where.** `vectors.bin`, `ours.out`, `redux.out`, `redux.meta.json`, `--log` and the scratch directory
(`build/pc/gte-work/`) are each checked before the first write or subprocess: inside `build/` (lexically and resolved), no symbolic link
at the path or any directory below `build/` on the way, and no second hard link on an existing file; files are opened with
`O_NOFOLLOW`. Otherwise exit 2 with a one-line message. Any `OSError` of the setup or the I/O (an unwritable output or scratch directory, an
unreadable kept file, a full disk) is likewise `pc-gte: setup error: ...`, exit 2, with the scratch directory removed and the Redux process
group stopped.

