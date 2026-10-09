# Hard functions

Functions that did not match inside the time box (45 min manual + 30 min permuter, `CLAUDE.md`). Each entry says
where it stands and what is still off, so a later attempt does not start from zero. They stay `INCLUDE_ASM`.

## LOGO

### func_800110EC (`src/logo/main.c`, 0x70 bytes)

Best: **1 differing line** (`tools/diff.py` score 10), permuter base score 10; 45k iterations (about 20 min, `-j3`)
found nothing better. Everything matches except the operand order of one addition that forms the address of the
header halfword: in the original the register holding the shifted index is the first source operand and the base
address the second, and cc1 emits them the other way round.
The C that gets there:

```c
if (D_80059BD0[D_80059C04] == 0) return 0;
off = D_80059C04 << 15;
*arg1 = off + 0x80100000;
*arg0 = (D_80059C04 << 15) + 0x80100000 + (*(u16 *)((u8 *)&D_80100006 + off) << 5);
return 1;
```

with `extern u8 D_80100006;` (the symbol splat named at the header halfword, so the object carries the same
relocation). Tried without effect on that one line: `off + &sym`, `&sym + off`, `(u32)` and `(s32)` casts, array
indexing, a `u16 *` temporary, the sum in the other association orders (they change the register allocation and
score 300 or more worse). What made the rest match: the early `return 0` (branch shape), the shared
`0x80100000` constant and `(idx << 15)` computed twice, once before and once after the store through `arg1`.

### func_80011940 (`src/logo/main.c`, 0x120 bytes)

Best: **18 differing lines, 4 bytes short** (`tools/diff.py` score 840; 288 bytes built against 292), permuter best
750 after two runs (the r1 run reached 785 on an older base, the r2 run of 20 min at `-j3` on the final base
reached 750; neither found 0). The function resets the CD read state, converts a file-table entry to a CD position,
installs the ready callback and queues the three commands (set filter, seek, read) through the command helper.
Almost everything lines up: the order of the constant stores (moving the `D_80059BC8 = 1` store to right after the
`D_80059BD0` clears made the load of the constant 1 hoist the way the original does, with `D_80059BC8` declared
`volatile` as in `func_80011A64`), the `CdlLOC` / `CdlFILTER` stack layout and the `D_8001D3DC` index scaling.
What is still off: the original forms the address of `D_80059C40` again for each of the three command calls (a fresh
high/low address pair before each call), while cc1 forms it once and keeps it in a saved register across all three,
which is where the 4 missing bytes and the shifted register use come from. In toy tests cc1 shared a repeated
address argument across calls in every loop-free shape tried; only a genuine loop made it recompute, which this
function does not have. The C that gets there:

```c
typedef struct { u8 minute; u8 second; u8 sector; u8 track; } CdlLOC;
typedef struct { u8 file; u8 chan; u16 pad; } CdlFILTER;
typedef struct { s32 unk0; s32 unk4; u32 unk8; } LogoFile;
extern LogoFile D_8001D3DC[];
CdlLOC *CdIntToPos(s32 i, CdlLOC *p);

void func_80011940(s32 idx) {
    CdlLOC loc;
    CdlFILTER filter;

    D_80059BD0[0] = D_80059BD0[1] = D_80059BD0[2] = D_80059BD0[3] = 0;
    D_80059BC8 = 1;
    D_80059C74 = 7;
    D_80059BDC = 0;
    D_80059BD4 = 0;
    D_80059B90 = 0;
    D_80059BA4 = 0;
    D_80059C3C = 0;
    D_80059C58 = 0;
    D_80059BA8 = LOGO_STRIP_BUF;
    CdIntToPos(D_8001D3DC[idx].unk0, &loc);
    D_80059BB0 = D_8001D3DC[idx].unk4;
    filter.chan = 1;
    filter.file = 1;
    CdReadyCallback(func_80011A64);
    func_80011C84(0xD, (u8 *)&filter, D_80059C40);
    func_80011C84(2, (u8 *)&loc, D_80059C40);
    func_80011C84(0x1B, NULL, D_80059C40);
}
```

with `D_80059BD0` declared as a 4-byte array and `D_80059BC8` volatile.

### func_80011DA8 (`src/logo/main.c`, the fade-in setup)

Matches byte for byte (permuter score 0) as C, but only with a type pun, so it stays `INCLUDE_ASM`. The function
starts the intro state machine by setting the state words at 0x80059C50 and 0x80059C54 (two word stores of 2 and 0),
then loads two images and builds the 160 quad primitives and the 10 draw-mode primitives. The word stores cover
four bytes each, while the other state handlers (`func_80012094`, `func_800121D8`, `func_80012264`,
`func_80012300`, `func_800125E8`) read and write single bytes at offsets 0 and 1 of both words. Declaring each word as
a union of a word and four bytes (the valid-C model) breaks those handlers: cc1 keeps the address of a nonzero
interior offset in a saved register and shares it across uses, where the original forms a fresh high/low address
pair for every access (the original bytes behave like separate variables). Toy tests with a struct, a byte array, a
`volatile` union and an array-of-struct base all shared it; a lone access is not shared, two or more are. So the
byte handlers only match with separate byte globals, and the word stores then overwrite parts of other objects.
Fix later, together with the symbol pass: it needs either the real layout of this state (the original source of these
bytes) or a way to stop cc1 sharing the interior address. Not FUNCTIONAL either: the pun is exactly what the rule
against overlapping accesses rejects.

### func_800177CC (`src/main/game_80017618.c`, 0x14 bytes)

FUNCTIONAL since decomp7-r1 (`NON_MATCHING` C zeroing first..last inclusive; the match state below stands).

Clears memory a word at a time from a start pointer up to and including an end pointer: a word store of zero, then a
branch that compares the end pointer with the start pointer's old value, with the pointer increment in the branch delay
slot. The closest C is `do { *first = 0; } while (last != first++);` (`u32 *first, *last`), which cc1 compiles with an
extra copy of the pre-increment pointer (24 bytes against 20; score 105-110). Also tried: `while (first++ != last)`,
`for (;;) { *p = 0; if (p == last) break; p++; }`, `first <= last` and `first != last + 1` loops, a separate
pointer variable and a `register` pointer (all 24-40 bytes). The permuter (6 minutes, about 9000 iterations, `-j3`)
never got below 105. Probably the original is a different construct (an inline or macro with a count or end
pointer) that avoids the post-increment copy.

### func_80031930 (`src/main/game_8001F23C.c`, 0x58 bytes)

Both free one slot of a table of 0x10C-byte records and update a bitmask: the slot's index (argument minus the table base,
divided by 0x10C, unsigned) selects a bit counted from the top of a word; the bit is set in a status word, the status word
is then masked with a second word, and the record's first byte is cleared. The two functions differ only in the three
globals (`D_800BFB20`/`D_80098A60`/`D_800989F0` and `D_8009CF88`/`D_80098808`/`D_800987CC`). The original builds the status
word's address separately for the read and for each of the two writes (the final write repeats it) and the mask word's
address for its read. `tools/diff.py func_80031930 -G 0` and `tools/diff.py func_800318D8 -G 0`: MATCH with the two words
declared as plain scalars (`extern s32`) and the table base as `extern u8 D_800BFB20[]` (indexing and the unsigned
division as `(u32)(arg0 - base) / 268`). At `-G32` the scalars are small-data-relative (8 differing lines, 72 bytes
against 88), and the incomplete-array form (`extern s32 D_80098A60[]`, accessed as element 0) stays absolute but cc1 builds
the status word's address once and reuses it for the read and both writes (13 differing lines, 84 bytes against 88). Also
tried at `-G32` on `func_80031930`: volatile words, a constant-address cast expression instead of a declaration, a
temporary for the intermediate value, and reading the mask into a local first (11 to 17 differing lines). None of the
declaration and expression forms tried matched at `-G32`; `-G64` was not run. An undiscovered declaration form or original
translation-unit configuration remains possible. Same cause as the other `-G32` entries here; keep both as
`INCLUDE_ASM`.

### func_800318D8 (`src/main/game_8001F23C.c`, 0x58 bytes)

Near-copy of `func_80031930` (same file) with different globals; same findings and status as that entry. Keep as
`INCLUDE_ASM`.

### func_800175FC (`src/main/game_800155A4.c`, 0x18 bytes)

Builds the constant address 0x80098B44 in the first argument register (high half, then a separate or-in of the low half),
loads a word from it straight into the stack-pointer register, waits one slot, and returns. The ordinary read forms tried
did not match: they folded the constant into the load (small-data-relative or a split high half) and did not update the
stack pointer. Tried, all with the stack pointer as a local register variable and the address as a
pointer variable pinned to the first argument register: plain, volatile-cast and volatile-declared reads, a pointer to
pointer, and a temporary in between. Best result: 1 differing line (100 score, 20 bytes against 24): the address build and
the load into the stack pointer match, but cc1 emits no filler slot after the load, where the original has one. Without
pinning the pointer, cc1 loads through the stack pointer itself (4 differing lines). None of the forms tried matched. An
undiscovered form or original translation-unit configuration remains possible (the original may be hand-written
assembly). Keep as `INCLUDE_ASM`.

Current status (decomp8): FUNCTIONAL, an empty `NON_MATCHING` body (native no-op) in `src/main/game_800155A4.c`; same status, saved-word difference and `PC_HOOK` recommendation as `func_800175D8` below (it is the restoring half of that pair).

### func_800354E0 (`src/main/game_800320B8.c`, 0x28 bytes)

Clears one bit of a global word: the argument selects a bit counted from the top (the top bit shifted right by the
argument), and the word is read, masked with the inverse of that bit and written back. The original builds the global's
address (`D_80098798`) separately for the read and for the write-back, and the read's address build comes after the
shift. `tools/diff.py func_800354E0 -G 0`: MATCH with `extern u32 D_80098798;` (plain scalar) and
`D_80098798 &= ~(0x80000000 >> n);`. At `-G32` and `-G64` that scalar gives 4 differing lines (32 bytes against 40; the
word is small-data-relative, since the maspsx extern patch makes a small scalar extern small-data-relative). The
incomplete-array form (`extern u32 D_80098798[]`, accessed as element 0) stays absolute but cc1 builds the address once
and reuses it for read and write (11 differing lines, 36 bytes against 40); a temporary for the mask, a temporary for the
loaded value, a volatile-declared array, a plain pointer variable and an aggregate declaration (a struct with an array
member, not evidenced) gave 7 to 11 differing lines. The best form (read through the array, write through a
constant-address cast) matches the code but not the relocation of the write (2 differing lines; the write uses the
numeric address instead of the symbol), so it is not a match. None of the declaration and expression forms tried matched
at `-G32`; the permuter was not run (no form was near enough on the relocation). An undiscovered declaration form or
original translation-unit configuration remains possible. Same cause as `func_80031930`; keep as
`INCLUDE_ASM`. (3 callers.)

### func_80017820 (`src/main/game_80017618.c`, 0xC bytes)

Returns whether the stack pointer is below the first argument (an unsigned compare of the stack-pointer register against the
argument, result in the return register), with a filler slot after the return. With the stack pointer as a local register
variable, the code is the right compare, but cc1 moves it into the return's delay slot (8 bytes against 12, 2 differing
lines) where the original keeps the compare before the return and a filler slot after it. Tried: the stack pointer compared
below the limit directly, and the same compare with the operands reversed, each returned directly, through a `u32`-returning signature, through an `int` temporary, through an `if` returning 1
or 0, through a copy of the register variable, and a volatile-declared register variable (which adds a frame adjustment,
20 bytes, 2 differing lines). None of the forms tried matched; the permuter was not run (the difference is delay-slot
scheduling, which no tried expression form changed). An undiscovered form or original translation-unit configuration
remains possible (the original may be hand-written assembly). Keep as `INCLUDE_ASM`.

### func_800319F4 (`src/main/game_8001F23C.c`, 0x58 bytes)

Same routine as `func_80031930` (same file) for a table of 0x24-byte records: the slot index (argument minus the table base
`D_800A2D08`, divided by 0x24, unsigned) selects a bit from the top of a word; the bit is set in a status word
(`D_80098818`), the word is masked with a second word (`D_800987EC`), and the record's first byte is cleared. Same findings
as that entry. `tools/diff.py func_800319F4 -G 0`: MATCH with the two words as plain scalars (`extern u32`), the table
base as an incomplete array, and `(u32)((u8 *)arg0 - (u8 *)D_800A2D08) / 36`. At `-G32` the scalars are
small-data-relative (8 differing lines, 72 bytes against 88; `-G64` identical), the incomplete-array form (element 0) builds
the status word's address once (13 differing lines, 84 bytes against 88), and a volatile-declared status array gave 17
differing lines (92 bytes). A pointer subtraction on the record type instead of the byte-difference cast produces a signed
division sequence (27 differing lines). None of the declaration and expression forms tried matched at `-G32`. Keep as
`INCLUDE_ASM`.

### func_800175D8 (`src/main/game_800155A4.c`, 0x20 bytes)

Counterpart of `func_800175FC` (same file): stores the stack pointer to the word at 0x80098B44, then loads the
stack pointer with 0x1F800400 (scratchpad top), and returns. The original builds the store address in the first argument
register with a separate high and low half, has a filler slot after the store, and builds the new stack pointer value in
two steps. Tried: the stack pointer as a local register variable, stored through a constant-address cast and through
`MEMMAP_PTR`, then assigned `SCRATCHPAD(0x400)`, with and without an empty volatile statement that reads the variable. Best
result: 6 differing lines (score 380, 20 bytes against 32): cc1 folds the constant into the store (small-data-style split
high half), emits no filler slot, and moves the last half of the new value into the return's delay slot. None of the forms
tried matched; the permuter was not run (the differences are address-build and scheduling, not expression shape). The
original may be hand-written assembly. Keep as `INCLUDE_ASM`.

Current status (decomp8): FUNCTIONAL. `src/main/game_800155A4.c` has an empty `NON_MATCHING` body (a native no-op) with this entry's `INCLUDE_ASM` in the `#else`, so the matching build is unchanged. The original saves the stack pointer in `D_80098B44` and switches to the scratchpad stack (0x1F800400); its partner `func_800175FC` restores the pointer. The no-op is an intentional machine-state difference, not RAM equivalence: `D_80098B44` is not written and the scratchpad stack is never used (no other reference to the saved word was found in the main and overlay assembly; the call sites use no return value). The `NON_MATCHING` no-ops also run in the PS1 non-matching build (`make nonmatching-check`), not only in the PC build. `D_80098B44` is outside the excluded stack range of `config/pc_ram_excluded.yaml`; any comparison exception must be narrow and justified on its own, never a whole data page. Review r1 recommends making the adaptation explicit with a `PC_HOOK` boundary when the native runtime integrates, keeping the PS1 code.

### func_80017860 (`src/main/game_80017618.c`, 0xC bytes)

A single trap instruction, then the return with its filler slot: no arguments, no data. No C
construct found that makes cc1 emit it. An inline-asm statement with the instruction spelled out does not get through
maspsx (it rejects the two-operand form); a raw instruction word in an inline-asm statement matches byte-for-byte, but
that is not decompiled code (the PC build cannot use it), so it was not kept. Keep as `INCLUDE_ASM`; a proper
translation needs the origin of this trap (an abort-style stub) identified.

### func_800176A4 (`src/main/game_80017618.c`, 0x38 bytes)

FUNCTIONAL since decomp7-r1 (`NON_MATCHING` C, a do-while of four-word copies; the match state below stands).

Copies `count` blocks of 4 words (16 bytes) from the first argument's pointer to the second's, looping with a do-while (count is
not tested before the first pass). The original loads the four words of a block into four temporaries straight from the
source pointer (no copy of either pointer), stores them, then advances the source pointer, decrements the count and
branches, advancing the destination pointer in the branch's delay slot (the same tail as the matched word-copy loop
`func_80017684`). Tried, all do-while unless noted: a 16-byte struct assignment through `Block16 *` (`*dst++ = *src++`, also
with `s32 *` pointers cast at the use, with separate `src++`/`dst++`, a `while` loop and a never-used fourth argument): best
13 differing lines (score 285, 64 bytes against 56): cc1 first copies both pointers into fresh registers for the block
move and loads into different temporaries. Four explicit local temporaries with `src[0..3]` indexing or `*src++`, with
`src->w[i]` members, and with the pointers advanced as byte offsets: 15 to 23 differing lines (72 to 104 bytes), because the
loop optimizer then builds derived pointers for the later elements. The permuter (25 min, `-j3`, about 75k iterations on the
struct-assignment form) reported a best of 255 that just deleted the loop body, so it is not a match. None of the
forms tried matched. The original may be hand-written assembly or use a form not found.

### func_800176DC (`src/main/game_80017618.c`, 0x58 bytes)

FUNCTIONAL since decomp7-r1 (`NON_MATCHING` C, a do-while of eight-word copies; the match state below stands).

Counterpart of `func_800176A4` (same file; see that entry) for blocks of 8 words (32 bytes). The original loads all 8 words
into 8 temporaries, stores all 8, then advances the pointers and the count like `func_800176A4`. A 32-byte struct
assignment (`Block32 *`, `*dst++ = *src++`) gives two groups of four loads and stores with pointer copies in front (22
differing lines, 96 bytes against 88), so a single group of eight is not what cc1's block move produces; eight explicit
local temporaries with indexed loads and stores gave 28 differing lines (116 bytes). The permuter was not run on this
function (it would repeat the `func_800176A4` search). Keep as `INCLUDE_ASM`.

### func_8001B89C (`src/main/game_80017618.c`, 0x2B0 bytes)

FUNCTIONAL since m7-cdseek-r1 (`NON_MATCHING` C: a `switch` on `Cd_state` with the fall-through 0..3 kept; the match state below stands).

The CD state handler for a seek/read request (states 0..3 of `Cd_state`, fall-through between them; it waits for the
ready status, then builds a filter and a position from the request record behind `Cd_cur_request` and issues three commands).
The dispatcher only matches as an if-chain with gotos (tests in the order 1, 0, 2, 3; a `switch` gives another tree), and
the front half matches that way. Not matching, best 21 to 31 differing lines. It needs the request-record reads
(word at +4 used twice, the 24-bit offsets at +8 and +12) to stay as separate loads in a fixed order, so the record
pointer is `volatile` and each field is read in its own statement; that form compiles to the right order but then (a) the
frame is 8 bytes larger than the original's (two more words of locals) and (b) the two file-table lookups use different
scratch values than the original. With the compiler flag `-fno-expensive-optimizations` the address-rebuilding half of
the function gets closer, but it still does not match (21 lines), and that flag is not enabled for the file. None of the
forms tried matched. Not a global-addressing failure (the file is `-G0`; the externs are scalar and array as in the
other functions).

With `-O2 -fno-expensive-optimizations` (a scratch compile of the whole file, not enabled for it; see `docs/compiler.md`,
"-fno-expensive-optimizations, observed and not adopted") the function reaches 8 differing lines (score 162): the second
file-table index goes in a named local (`bidx = b * 3`, found by the permuter), the 8-byte frame difference and one branch
delay slot remain.

### func_8001C95C (`src/main/game_80017618.c`, 0x150 bytes)

FUNCTIONAL since decomp7-r1 (`NON_MATCHING` C from `.team/ldr-b2-r1-noexp.c`, the state table called through `PS1_FN` on the `u32` entries; the match state below stands).

The per-frame CD supervisor: on an error flag it resets the drive, in the "reading" state it polls the status and, when
the sector position passes `D_800989B0`, either queues the next chunk (`Cd_enqueue_4_id`) or pauses the drive
(`Cd_pause_drive`); then it calls through the state table `D_80087680` with the current request's first word. Not matching
at the file's flags: 11 differing lines and 8 bytes too large (344 against 336). cc1 at `-O2` keeps the address of the
repeatedly used status byte `D_80098A98` in a saved register across the calls, where the original rebuilds it before each
call. The C in `.team/ldr-b2-r1-noexp.c` **matches exactly** when the file is compiled with `-O2 -fno-expensive-optimizations`
(same `-G0`, the rest of the pipeline unchanged). The same flag makes `Cd_enqueue_2` (2 lines) and `func_80017684`
(1 line) fail, so the flag cannot simply be turned on for the whole file. Things that did not stop the hoisting at plain
`-O2`: `do { } while (0)` wrappers, `goto` forms, `for (;;) break`, `volatile` on the status byte. Only `-O1` or the flag
above did. This is a compiler-settings question (D1 territory), not a global-addressing failure. Options: a per-file
flag override for a split-out file, or leave as `INCLUDE_ASM`.

Under `-O2 -fno-expensive-optimizations` (scratch compile of the file, not enabled for it; `docs/compiler.md`,
"-fno-expensive-optimizations, observed and not adopted") this C **matches exactly**, the two compared variables being `u32`
(a signed type gives a signed comparison). It needs these externs next to the ones the file already declares (`Cd_error_flags`,
`D_80098964`, `Cd_mode`, `D_800989C8`, `Cd_state`, `D_800988D0`, `D_80098A98`, `D_80098AB8`, `Cd_cur_request`,
`Cd_control_b_retry`, `CdReset` and the Cd callbacks):

```c
extern u32 D_800989D8;
extern u8 D_80098A9D[];
extern u32 D_800989B0;
extern u32 D_800989C0;
extern s32 D_800989B8;
extern void (*D_80087680[])(void);
void Cd_enqueue_4_id(u32 id);

void func_8001C95C(void) {
    if (Cd_error_flags != 0) {
        D_80098964 = 0;
        Cd_mode = 0;
        Cd_error_flags = 0;
        D_800989C8 = 0;
        Cd_state = 0;
        CdSyncCallback(NULL);
        CdReadyCallback(NULL);
        while (CdReset(0) == 0) {
        }
    }
    if (D_800988D0 == 2) {
        Cd_control_b_retry(1, NULL, &D_80098A98);
        D_80098AB8[0] = D_80098A98;
        if (D_80098A98 & 0x20) {
            Cd_control_b_retry(0x11, NULL, &D_80098A98);
            D_800989D8 = CdPosToInt(D_80098A9D);
            if (D_800989D8 >= D_800989B0) {
                if (D_800989C0 & 0x40000000) {
                    Cd_enqueue_4_id(D_800989B8);
                } else {
                    Cd_pause_drive();
                }
            }
        }
    }
    D_80087680[*(s32 *)Cd_cur_request]();
}
```

The flag is not enabled for the file: it breaks `Cd_ready_cb_buffer` (64 differing words) and `Cd_enqueue_2` (2) in their
natural form, and `CD60` lies between `CC7C` and `CF98`, which want the flag, so no contiguous split exists.

### func_8001CC7C (`src/main/game_80017618.c`, 0xE4 bytes)

Starts a sector-by-sector read of file `arg0` (file table entry at `Cd_file_table`, 12 bytes each) into the buffer `arg1`:
sets the state bytes, converts the file's start address to a position, sets the remaining-size word from the entry,
installs `Cd_ready_cb_buffer` as the ready callback and issues the seek and read commands. The position conversion has to
take the table load directly as its argument while the same value is stored to `D_80098A7C`; the original keeps it in a
scratch value across the store and the call, where cc1 keeps it in a saved register and moves it into the argument later
(best 7 differing lines under `-fno-expensive-optimizations`, 18 lines and 232 against 228 bytes at the file's flags). Tried: a `lba`
local, the assignment folded into the call argument, a different order for the two file-table reads. The permuter (10 min,
`-j3`, with `-fno-expensive-optimizations` to mirror the earlier finding) reached 120 of 340 (score) and was stopped.
None of the forms tried matched. Not a global-addressing failure.

Under `-O2 -fno-expensive-optimizations` (scratch compile, not enabled for the file; `docs/compiler.md`,
"-fno-expensive-optimizations, observed and not adopted") it reaches 7 differing lines (score 330): the original builds the
address of `D_80098814` ahead of the file-table index arithmetic and cc1 places it after it, and the table load goes into
the position conversion's argument register directly in the original where cc1 moves it in the call's delay slot. The
permuter (two runs of 15 minutes, `-j3`) got no better than 120 of 330 with valid C.

### func_8001CF98 (`src/main/game_80017618.c`, 0xE0 bytes)

FUNCTIONAL since decomp7-r1 (`NON_MATCHING` C; the ring flags are cleared by index; the match state below stands).

Same as `func_8001CC7C` for the ring-buffer reader: it first clears the ten ring flags `Cd_ring_flags` (filled from the
top with a byte pointer), resets the write index `Cd_ring_write_idx`, then sets up the position and size exactly like
`func_8001CC7C` and installs `Cd_ready_cb_ring` as the ready callback. Not matching: 21 differing lines, 8 bytes too large.
The clearing loop's induction values are allocated in the opposite order to the original's, and the file-table lookup has
the same scratch-value problem as `func_8001CC7C`. None of the forms tried matched (a pointer or an index for the loop,
the lookup before or after the loop, the assignment folded into the call). Not a global-addressing failure.

Under `-O2 -fno-expensive-optimizations` (scratch compile, not enabled for the file; `docs/compiler.md`,
"-fno-expensive-optimizations, observed and not adopted") it reaches 16 differing lines (score 725); the permuter (about
20 minutes, `-j3`) got to 185 of 725.

### func_8001BB4C (`src/main/game_80017618.c`, 0xCA4 bytes)

FUNCTIONAL since decomp7-r1: the typed rewrite in the file (record words as `rec[]`, the work block as `w[]`, `PS1_P` on every stored address, `Cd_*` names for the states 0..2 and 4) replaces the byte-order transcription below; the byte match was not retried. Its matching history stands.

The loader's chunk dispatcher: an outer switch on `Cd_state` (states 0 to 3: start the first read, wait, forward the
request, then the record reader), whose last state loops while the current sector's flag in `Cd_ring_flags` is 1, and
runs an inner switch on `D_800989C8` (ten sub-states: read a record header from the sector buffer `Cd_sector_ring`,
copy its fields into the work block at `D_800C5604` per record type, upload image and sound data in chunks through
`LoadImage`, `func_800176A4`, `func_800176DC` and the `SsVab*` calls, and count down `D_800C5608`). Three jump tables
(`jtbl_80010244`, `jtbl_8001025C`, `jtbl_80010284`) match in their own file now, so this is not a rodata block. First
attempt: a full transcription of the function compiles to 3232 bytes against 3236 and reaches 238 differing lines (of
about 810 words); the best form is kept outside the repository (`.team/ldr-b3-r1-bb4c-best.c`, local). What that form
established, each step reducing the count (392, 308, 277, 267, 258, 238): the loop-invariant pointers (the work block and
the two derived pointers at +8 and +0x1C) and the constant 1 are hoisted as in the original once the work block is
reached through a pointer variable assigned at the top of the loop body (not before the loop); the `D_800C1CC8`-family
byte tables need to be 2-D arrays of 8-byte rows (separate elements of one extern array, not byte offsets) or cc1 hoists
their addresses too; the record pointer needs two variables, one used up to the first switch and for the `+ 0x100` data
addresses, a copy for the field reads inside the per-type cases (the original keeps both, in different registers);
the texture-page arithmetic (`y + ((y & 0x100) >> 4) - 0xF0 - (y & 0x100)`) matches only as three statements on an
unsigned variable (a single expression is re-associated by cc1); the `D_8009BE48` rectangle goes through a local pointer
assigned in each case; `D_800C5608` is decremented through a pointer (that makes cc1 share the tail between cases as
the original does). Still off in that form: the record pointer and the first index in different registers than the
original in every per-type case (one cascade of register assignment), the order of a few stores around the delay slot
of the first comparison in type 1, and the copy loops of the two data-upload states (branch sense and loop rotation).
None of the forms tried matched in the first attempt.

Second attempt (bb4c-r1): 244 differing lines in this build for the first form, 88 for the best (3244 bytes against
3236); the best form is kept outside the repository (`.team/bb4c-r1-best.c`, local). Steps that reduced the count (244,
243, 237, 146, 135, 128, 121, 113, 97, 95, 88): the sector buffer `Cd_sector_ring` reached through a function-level pointer
assigned at the top of the loop body, next to the work-block pointers (the hoisted loads then come out in the original
order); in type 1, the store of the field at +40 before the two stores of zero (a store to a scalar global is not moved
past a store through an in-struct pointer, so source order decides); the three inner conditions written as
`(u32)w[0] >= 0x800` with the large-chunk branch first and the copy loop in the else branch (the biggest single step,
244 to 146 together with the previous one); every sector address written as `(u8 *)((D_800987A8 << 11) + (s32)buf)`
(operand order of the sum follows the cast form); in type 3, the field at +24 stored before the zero stores and the
rectangle size stores; the tail of inner case 1 decrementing `D_800C5608` through a pointer and testing the same
pointer; `D_80098AD4` declared as a flat `s32` array and indexed through a byte-offset cast (`* 8`), with cases 7 and 8
written as chained assignments (`D_800C5614 = table[...] = value`, the table store second in source order): cases 7 and
8 then match completely; in type 5, the store of the flag byte after the store of the VAB address; in types 4/9/10, the
computation of the second half before the constant store. `D_80098AD4` was retyped from a two-dimensional to a flat
array (it has no other user).

Tried without gain (each either no change or worse): separate variables for the second texture-page computation (153);
the global words `D_800C5618`/`D_800C561C` as array or union members (127; cc1 then shares one address register
across their uses); the rectangle pointer typed as `s16 *` for the whole function (124) or only in case 2 (98, 111);
a local for the VAB base constant (a variable assigned once is folded away; assigned in two places it stays a register
but the call argument is still rebuilt; 91); `for` loops for the copy loops, goto-rotated loops, declaration order of
the source and destination pointers, `u32 x` at case scope, a separate pointer for the field at +16, moving the
rectangle size stores around the counter pointer assignment: all same count.

Permuter (three runs, always `-j3` under `nice`, whole function scored, only wrapped regions mutated): run 1, case 0
declarations through the record pointer copy, case 1 body, and the types 4/9/10 index and page arithmetic, about 4 min
(stopped by hand to restructure; best score 1200); run 2, the same three regions after the
restructure, 30 min, best 905 against a base of 1145; run 3, the three copy loops, 30 min, best 1135 against 1145. The
low-scoring outputs of runs 2 and 3 are not usable: they move the rectangle width or height store into the
`v != -1` branch, or make a copy loop test a stale copy of the count, which changes behaviour; the behaviour-preserving
mutations did not change the differing-line count.

What remains at 88 lines, by cause: (1) about 45 lines, one register-assignment cascade in the types 4/9/10 and 1 paths:
the record pointer and the first index (the field at +12) sit in swapped registers relative to the original, and it
carries into the second texture-page computation (different registers for the page value and the shift amount);
(2) about 18 lines, the three copy loops (inner cases 1, 8, 9): the count and the destination pointer are in swapped
registers; (3) about 6 lines, in the types 4/9/10 `D_80098A54 == 10` path the constant store lands before the
multiplication result is read instead of after; (4) 4 lines, case 5: the VAB base address is rebuilt before the call
where the original keeps it in a register; (5) 2 lines, case 2: the original stores the rectangle x before loading the
next global, ours after; (6) the rest, branch-target and size consequences of the above (8 bytes of size difference).
None of the forms tried matched.

### func_800123FC (`src/main/game.c`, 0x28 bytes)

FUNCTIONAL since decomp7-r1 (`NON_MATCHING` C with the volatile count; the match state below stands).

The VSync callback: adds 1 to `Frame_vsync_count` (0x80098888) and returns it. Target code addresses the word by
its full symbol address three times (load, update-store, reload), each time building the address afresh: the word is **not** gp-relative.
Our `-G32` compile makes any `extern` scalar of at most 32 bytes gp-relative, so the usual forms do not reach it.
Best: **6 differing lines** (score 430, 32 bytes against 40) with `extern volatile s32 Frame_vsync_count;` (every access
gp-relative, in the same load, update, store, reload order; nothing else got closer). Tried: `extern s32` scalar (24 bytes, gp-relative); unsized
`extern s32 x[]` with `x[0]++` (28 bytes, the address built once and shared, no reload); the same volatile (a shared
base register, 7 lines); an `extern` struct of 36 bytes with the count as first member, volatile and not (shared base,
8 to 9 lines). Rebuilding the address for each access looks like a scalar the compiler emitted as a plain
symbol access (what -G0 does for every scalar); `src/main/game.c` mixes this with gp-relative functions
(`func_80011C90`, `func_80011F04`), so a per-file `-G0` is not the answer either. Not tried: the permuter (no near
match), a definition of the word in this file. Needs a compiler-flag insight, not a source reshuffle. The main loop
`func_80011C90` reads and zeroes the same word the same way, so the answer will probably serve both.

d1trial result (2026-10-02, `d1trial-r2`): the function **matches at `-G0` with `extern volatile s32 Frame_vsync_count;`** (2 differing lines
without `volatile`, 32 against 40 bytes), against 6 lines at `-G32` plain. So a matching C form exists at `-G0`; what is unresolved is the file
boundary: the function sits in the G/Z alternation of the first half of `game.c`, between neutral `func_80012350` and gp `func_80012424`, so a `-G0`
adoption would need a finer cut of `game.c` (not adopted, `docs/compiler.md`).

### func_800177E0 (`src/main/game_80017618.c`, 0x18 bytes)

Fills words from `arg0` up to and including `arg1` with -1: the constant is hoisted into a register, the store is the loop
head, and the exit test compares the end pointer with the destination pointer **before** the increment (the increment
sits in the branch delay slot). Best: **4 differing lines** (score 115, 28 bytes against 24) with `do { *arg0 = -1; } while (arg1 != arg0++);`:
the post-increment compare is copied into a second register first, which also pushes the -1 into another register. Tried:
`while (1) { *arg0 = -1; if (arg1 == arg0) break; arg0++; }` (score 300, a branch on equality plus an unconditional jump); `*arg0++ = -1` with
`arg0 - 1 != arg1` (score 280, 32 bytes). The permuter (10 min, `-j3`, ~10,000 iterations) reached score 15 only with
a read of an uninitialised local, which is not valid C; the next best was 105. Needs the copy elided, not a source
reshuffle that has been found yet.

Second pass on `func_800123FC` (decomp batch 2, 30 min box): cc1 itself does not decide this. For a `volatile` scalar at `-G32`
`return ++x;` already compiles to the target's shape in cc1's text (load, add, store, one reload); building the address
afresh for each access comes from `as`. Our `-G32` link turns it gp-relative because cc1 emits `.extern x,4` and our maspsx patch
(`tools/maspsx-patches/0001`) treats `0 < size <= G` as small, so the target needs an `.extern` that is absent, size 0 or above 32
while the access stays a plain scalar load. Everything that changes the size changes the access too: `extern volatile int x[N]`,
a struct, a union and a `*(volatile int *)&x` of an incomplete struct all give a load of the symbol's address plus a shared base register (9 lines
or more); `__attribute__((section))` on an extern is ignored. A definition in the unit is not an option (the symbol list
already defines it). So no source form for the `-G32` object exists that I found; the remaining explanations are in the
tooling: the original unit was not compiled at `-G32` (a `-G0`, or at least a threshold strictly below 4 bytes, `game.c` piece: hypothesis only, a 4-byte scalar is still gp-relative at `-G4` and `-G32` and absolute at `-G0` (reviewer's probe); its neighbours show
full-address access for most D_ symbols too; `func_80011C90` mixes both), which is a D1/segment-split question for the orchestrator, not
a source one. Not pursued: splitting `game.c` at this function with a `files:` `-G0` entry (new splat segment, changes the object
layout; decision gate).

## Stage-overlay duplicate families left (decomp5-r1)

### function-pointer dispatch on a state byte (largest family, ~554 asm copies in the stage overlays; an unsigned state byte at offset 8 or 9 of the record selects a four-byte table entry for an indirect call)
C matches (`extern void (*D_xxxx[])(StgRec *); D_xxxx[arg0->f08](arg0);`, `f09` for the other half): 265 of the 538
tried copies matched with the byte offset and 273 are the other offset or another shape. Not committed: every copy
adds an `extern` whose type contains a pointer, 277 new `extern-ptr` lint sites (C8) in `make pc-check`, each a
function-pointer table in ps1ram data. How the PC build names these tables (a `u32` field plus a function lookup, or
a native definition in `config/pc_native_data.yaml`) is the M6 function-address question (`docs/pc-port.md`, the
callback survey), not a per-function decision. Do it in bulk with `famapply.py --shape` once that is decided.
Update (d1amend r2): `PS1_FN(T, v)` now exists (`include/ps1ptr.h`): the table is a `u32[]` and the entry is called through
it, so these copies may convert without lint sites. Not converted yet.

### `func_80108828` (st03, 18 copies, 52 bytes), `func_80112968` (st00, 8 copies, 44 bytes), `func_801073A4` (st00, 7 copies, 76 bytes)
Several C forms tried (ternary, if/else, explicit casts, temporaries), each within a few lines of the target; no match
in the 45-minute box. Candidates for `tools/permute.sh`, which has not been run on them.

## Boot-rung batch (decomp6-r1): parked functions

Functions of the boot rung (`tools/pc/redux_fncov.py`, `rungs[0]`) that did not match inside the time box. Each entry gives
the state and the best C, so a later session can resume; every one is a **FUNCTIONAL candidate** (the behaviour is understood,
the C below is believed equivalent). Since the user's M7 decision 4 (2026-10-03) boot-rung functions that do not match are committed
FUNCTIONAL (`#ifdef NON_MATCHING` C, `INCLUDE_ASM` in the `#else`; equivalence checked against the asm by hand and by
`make nonmatching-check`; the RAM compare of the rung is marked pending in the comment, not done); these parked ones can follow once their
C is written against the landed declarations.

Per-function notes on the object models of the committed matches of this batch (review decomp6-r1, finding 3). An unsized `extern T x[]`
read as `x[0]` is a *model* that keeps a full `lui`/`lw` address in a `-G32` file; it is evidence neither of an original array nor of a compiler
flag. None of these matches changes the lower bound `-G >= 32`, rules out 64, or authorises a per-file override (`docs/compiler.md`).
- `func_80053A30`, `func_80053788` (keep): they walk the five `0xC4` Moji records (`func_80053788` also through strided views of the index and
  word fields, offsets and strides documented in the source). Real arrays/large aggregates; the scalar globals each touches (`D_80098A58` in
  the first, three in the second) are still gp-relative. No whole-function `-G0` explanation.
- `func_80064060` (keep, note): the four records and the handler table are real arrays. The separate `D_80098824[0]` scalar model is provisional:
  the same object is also reached absolutely in the mixed-addressing start-up function `func_80011F04`, so its absolute use here is not
  independent proof of a `-G0` boundary.
- `func_8006471C` (keep, note): the mode byte is `Game_work + 0x5B`, a member of the known `0x210`-byte `Game_work`, not an original one-byte
  array; the table bases are real data objects. Four destination address words stay gp-relative in the same function.
- `func_8001A110`, `func_8001AE6C` (keep): both are in the approved `-G0` file `game_80017618.c`; strided sequence fields, command records and a
  code-address table in the first, a plain `u8 D_80098840` (no `[]` hack) in the second. Neither is a `-G32` workaround, and `func_8001AE6C` is
  not an unsized-extern case at all. `D_80098938` (the sound queue's write end) was once an `extern u8 *` (8 host bytes over a 4-byte PS1 slot, which corrupted the queue on the PC: m7-a110); it is now a `u32` PS1 address read with `PS1_P` and written with `PS1_A`, and no longer a lint site.
- `func_80011F04` (keep, note): the pad/display objects, their interior aliases and the sine/cosine tables have aggregate/array evidence.
  The function mixes gp-relative `D_80098A8C` with absolute objects (the earlier d1trial recorded this), so a whole-function `-G0` cannot
  explain it. The models of `D_800D9B00`, `D_80098824`, `D_80098864` and `D_80098934` (sizes, extents) are **provisional**, not established.
- `func_80012E98` (keep, note): `D_801F8300` is the resident thread-slot address word, beyond the small-data window; its role is a fixed resident
  address, not a discovered array.
- `func_800120A8`, `func_8001215C` (keep): two real display-buffer records; the interior `.draw` alias and the backward offset are PS1 layout.
- `func_800121AC`, `func_80012298`, `func_800122D0`, `func_80012350` (keep): typed pad records, accessed through record pointers; no
  scalar-extern flag dodge.
- `func_80012938`, `func_80012F78` (keep): scalar stores are gp-relative. `func_80012F78`'s PC blocker is resolved (entry below).
- `func_8001F740` (keep, note): `Game_stage` is a member of the known `Game_work`; the dispatch table is genuinely indexed. The absolute
  access of an aggregate member alone does not locate a new file boundary.
- `func_800133D8`, `func_80013420`, `func_80013578`, `func_8002037C`, `func_80067E18`: back to `INCLUDE_ASM` in the matching build, FUNCTIONAL
  in the `NON_MATCHING` build (entry below).

### Boot-rung FUNCTIONAL functions: the Z tail of `game.c`, `func_8002037C`, `func_80067E18`
FUNCTIONAL (committed `#ifdef NON_MATCHING`, `INCLUDE_ASM` in the `#else`); **matching needs the D1 file-boundary decision**.
- `func_800133D8`, `func_80013420`, `func_80013578` (`src/main/game.c`). They lie after `func_80012F78` in the Z tail whose cut window is
  `0x80012fa4..0x800131fc` (boundaries 0x80012fa4, 0x80012fc8, 0x80012fec, 0x800130d0, 0x8001319c, 0x800131fc; nothing picks one; `docs/compiler.md`,
  "D1 amendment, 2026-10-02", "Not adopted"). The d1trial measured `func_800133D8` as a MATCH at `-G0` with plain scalar externs and 6 differing
  lines at `-G32` plain; the unsized-extern form reached a byte match at `-G32` only by keeping the absolute address, which is the file-boundary
  question, not a source fact. The C: clear the 12-byte task record, start the main state loop at `func_80013420` (it dispatches on a state byte
  through a code-address table with `PS1_FN`); `func_80013578` is the title/stage toggle that stores `Game_stage`. Objects inside the gp window are
  plain scalars; the ones beyond it (`Game_stage`, `D_800C1B61/62/63/92`, `D_800C0C2A`) are incomplete arrays only so the `NON_MATCHING` build
  links (a scalar is gp-relative and overflows `R_MIPS_GPREL16`).
- `func_8002037C` (`game_8001F23C.c`) and `func_80067E18` (`game_80064060.c`): scalar-only models (one-word objects, and in the first a code-less
  address word `D_8009893C = &D_800BEAD8`) at addresses that generated `D_` symbols name separately; that does not prove the original had separate
  objects. Neither claims a new `-G0` boundary. Matching needs independent object/aggregate evidence or the D1 decision.
- Equivalence for all five: `make nonmatching-check` (main built with `-DNON_MATCHING`, the Redux boot smoke reaches the first stage); final by the
  boot-rung RAM compare (M7).

### func_80012F78 (`src/main/game.c`): PC blocker, resolved
MATCHING on the PS1 (byte-identical). The store of the thread routine into `D_80098158` is a **code address**. *Historical:* it was `PS1_A(fn)`, and
on the PC build `ps1_from_host` accepts only RAM/scratchpad data pointers (or null), so the native functions its callers pass (`func_80013420`,
`func_800155A4`, the stage code) made it abort before the thread switch (`ps1_from_host: host pointer ... is not inside ps1ram`); the `TODO(R4, M7
study G.1)` at the store asked for a native-function-to-PS1-address operation. *Resolved (m7-a110):* the store is `PS1_FN_ADDR(fn)`, which on the PC
is `pc_ps1_fn_addr` (the inverse of the R4 table's forward map) and on the PS1 is `(u32)(fn)`; `ps1_from_host` was not taught code pointers. The TODO
is gone from the source. The tier stays MATCHING (it describes the PS1 code; `make check` is the proof).

### Boot-rung FUNCTIONAL functions: the roots and the thread set (`src/main/game.c`)
FUNCTIONAL (decomp7-r1; `#ifdef NON_MATCHING`, `INCLUDE_ASM` in the `#else`). Matching state of each:
- `func_80011C90` (main loop, 0x274): best 14 differing lines. (1) the wait loop: the target loads the scratchpad byte before the loop and reloads the
  count inside; without `volatile` cc1 hoists the count, with it the count's address is hoisted too (the `func_800123FC` volatile-scalar problem, a
  compiler-flag/object-model question); (2) the scratchpad base registers are built after `func_80011F04` in the target; (3) `li a0,1` for `VSync`
  sits before the count clear. The `break 1,0` of the debug flag has no C form (a comment; a no-op on the PC).
- `func_80012BC4` (0xBC): register assignment of the first loop. `func_80012E10` (3 lines): operand order of the `OpenTh` arguments.
  `func_80012C80` (8 lines). The three also store/call code addresses (R4: a native function has no PS1 address; same blocker as `func_80012F78`).
- `func_800131FC` (0x70): near-match, register assignment and loop shape. `func_8001326C` (9 lines): the original steps the loop through a pointer
  biased by 0xE.

### Boot-rung FUNCTIONAL functions: `game_8001F23C.c` and `game_80064060.c` (decomp7-r1)
- `func_8001F23C` (0x18C): 23 differing lines; the target keeps the bank in `s0` and the stage in `s1` (ours the reverse) and reads `D_800C1B78`
  twice with separate `lui` (ours shares the address; a 0x40-byte struct pad that unshared it in a neighbour did not work here). Permuter best 625 from 793.
- `func_8001F798` (0x88): loop shape and an 8-byte frame (unused locals); the `StageCopy` array, three arrays with `stage * 3`, with and without a dummy
  `u8 pad[8]` all missed the frame and the load order.
- `func_80031AA4` (0x148): 94 differing lines. Every access of the target is a full `lui`/`lw` and `lui at`/`sw` pair, nothing shared; with `x[]` arrays cc1
  shares the address and the eight temporaries spill. It looks like a function compiled with plain absolute scalar addressing (the `-G0` behaviour for
  4-byte scalars, the same finding as `func_800123FC`): a `-G` decision, not a source reshuffle.
- `func_800664BC` (0x12C): 11 differing lines (the flag byte is loaded before the clear stores and the record pointer sits in `v1` in the target; ours
  picks other registers). Each of the ~25 stores is a separate absolute symbol in the target; the `ResetWork` struct view keeps the behaviour but not
  that addressing.
- `func_80067E6C` (0x18C): 87 differing lines with the `Rec16` form (the target steps pointers through the 16-byte strides of fifteen records). It is
  also the first caller of `func_800176A4` (hand-asm-like, copies 16-byte blocks) in C.
- `func_8006479C` (0x180) matched at the first attempt (plain gp-relative scalars): MATCHING, not listed here.

### Boot-rung FUNCTIONAL functions: `game_80017618.c` (decomp7-r1)
`func_80017B24`, `func_80019DE0` and `func_8001DA8C` are `NON_MATCHING` C; the plain `INCLUDE_ASM` stays in the `#else`. Equivalence waits for the boot-rung RAM compare (M7); `make nonmatching-check` is green with them.
- `func_80017B24` (fade rectangle: fills the TILE and links it and the DR_MODE into the OT of the current buffer): 12 differing lines at best, a register swap between two temporaries. The permuter's best was score 140 after 6 minutes.
- `func_80019DE0` (sound start-up: fills the five SndSlot records and the two-word `SpuEnvRec`, then `SpuSetEnv`/`SsStart`): not attempted for a match.
- `func_8001DA8C` (set scene flag, then its dependent flags): 12 differing lines. The target keeps the first byte store above the compare, so the branch delay slot is not filled; the permuter's better results read an uninitialised variable. Size 576 vs 580 bytes. The form tried: `u32 n` parameter, `D_800BE378[n >> 3] |= 0x80 >> (n & 7)`.

### Stage-load FUNCTIONAL function: `func_80018BB8` (`game_80017618.c`, m7-load)
`NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else` (1624 bytes, a three-sub-state ring of 32 quads). about 115-120 differing lines at best after a
20-minute attempt (size 1612-1632 vs 1624; the committed form, with field stores for the quad set-up, is 179 lines, 1692 bytes). What was learned: the cos/sin table is one `SinCos {s16 cos, sin}` array (a separate array per half gives the
wrong `lui/addu` addressing; the relocation then names `D_80099AD8` where the target names `D_80099ADA`, which `tools/diff.py` counts as a
difference); the inner radius of sub-states 1 and 2 must share one variable with the buffer counter of sub-state 0 (`k`), or cc1 picks other registers; the target
shares the tail `D_80098A6C = n; D_80098A6B++` between sub-states 0 and 1 (a `goto` into the block did not reproduce it). What is left is register
allocation of the quad pointer and the OT pointer and the tail.

### Boot-rung FUNCTIONAL functions: the loader, the sound mixer and the text/message code (decomp7-r1)
All `NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`; equivalence waits for the boot-rung RAM compare (M7), until then `make nonmatching-check` is green.
Not attempted for a match (time box): `func_80053B40` (the message windows, 0x7BC), `func_800203A8` (the debug text queue, 0x450), `func_8001AEF0`
(the sound mixer step, 0x400), `func_8002E7A8` (the actor pool reset, 0x2A8), `func_8003BE6C` (the actor record reset, 0x210),
`func_80019DE0`, `func_80017734`. Two things worth knowing for a later match: `func_80053B40` calls code through three `u32` tables (`D_8008A91C`,
`D_8008AAC4`, `D_8008AAE4`) and `func_8001C95C` through `D_80087680` (the CD request states), all written with `PS1_FN`, which on the PC aborts
until the forward registration (`pc_ps1_fn`: a table mapping a PS1 code address to its native function) exists (R4); `func_8001AEF0` contains no
indirect call. The inverse operation (`pc_ps1_fn_addr`, native function to PS1 address) is a separate prerequisite, for the `func_80012F78` store
only (entry above). The first two tables of `func_80053B40` are indexed by the opcode itself from a base 0x84 entries before the table's first
handler (the code builds `D_8008A91C + op * 4`, so the table proper starts at 0x8008AB2C and has no symbol yet).

### Title rung, st01 FUNCTIONAL functions (decomp8-r1)
`func_80100098`, `func_801002E4`, `func_8010049C`, `func_80100920` and `func_80100A70` in `src/ovl/st01/text.c` are `NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`; equivalence waits for the M7 RAM compare. `make nonmatching-check` does not cover overlays; the working test is `make pc-check` plus a read.
- `func_8010049C` cannot byte-match: its `switch` table lives in the overlay's `.data` (`jtbl_80100004`), while cc1 emits its own `.rodata` table.
- `func_80100920` (the three-part row sweep): 5 differing lines at best (permuter score 70 after 8 minutes); the target builds the colour word in another operand order.

### Stage rung, the pose pair (m7-stage18 r1)
`func_800329D4` and `func_800325D4` in `src/main/game_800320B8.c` are `NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`; both have a `pc_functest` test.
- `func_800329D4` (1,996 bytes): not attempted for a match beyond the m2c output (time box). The original is 330 straight-line instructions that unpack the two packed frames
  (12-bit fields in groups of three words) in place, so its stores overwrite words it still has to read: the halfword at 0x19C comes from the byte at 0x19C shifted left by 4,
  because the word at 0x198 had already been overwritten by the field stored at 0x19A (found with an R3000 interpreter run over the split's text on random records and frames; the C keeps the quirk and says so).
  A match would have to reproduce that order of loads and stores; the C unpacks field by field into the destination instead.
- `func_800325D4` (1,024 bytes): best 9 differing lines (no permuter run; the task allowed it for this function). Two lines are the bone-table pointer's `lui %hi / lw %lo` against the numeric
  `lui 0x800e / lw -0x2a00` (the word at 0x800DD600 has no symbol; a data symbol for it, with the function's `D_` name, may close them), the rest the order of the three scratchpad address
  loads against the first call's argument setup (`jal RotMatrix` delay slot). What got it that close: a `switch` for the mode (`case 0:` before `default:`, then the cases 1, 2, 3 in that order), one
  macro per scratchpad object (`POSE_MAT`, `POSE_VEC`, `POSE_SHIFT`) and the frame pointer `a` assigned after the translation stores.

### func_8004B414 (stage rung, m7-stage19 r1)
The trigger-hit position copy (440 bytes, `src/main/game_800485E4.c`). The C reads the same, but a byte match is one line away: 1 differing line (permuter score 200) with the scratchpad base held in an `int` assigned after `if (r != 0)` and the first halfword read through a `volatile u16 *` (the target reads halfword 0x1F8000C0 twice, `lhu` then `lh`, off one `lui/ori` base; every plain form lets cc1 reuse the first load, and the volatile form makes the second one `lhu` instead of `lh`: the shift by 16 drops the sign extension, so the two read the same). 30 minutes of permuter on the plain base and 12 on the near-match found nothing below it (best 415 on the plain base).
It is now FUNCTIONAL (m7-stage20 r1): `NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`, test `src/pc/functest/func_8004B414.c` on the production callee chain (`func_8004B3C0`, `func_8002FE74`, `func_8004B6AC` as C with `func_8004B1E0`, `func_80048CEC`, `func_80048BEC` and the box tests `func_8004E304`/`E490`/`E750` through `D_8008AA24` as the game has it; nothing is replaced). `func_8004BDC8` is C now (FUNCTIONAL with its own test, m7-bdc8c r1) and runs in the chain; the test covers the result bits 0x300, 0xC00 and 0x3000 alone and combined, and `func_8004B6AC`'s call of BDC8, its nonzero result, the additions of `S+0x106/0x108/0x10A` and the shifts of nonzero corrections (the scripted stand-in is gone from `func_8004B6AC`'s test). Not exercised by the scenes: table indices 4..7, types 0x40..0x7F (the box tests `func_8004EA10`/`ECD0`/`EF90`/`F150`, FUNCTIONAL callees with their own tests). One survivor of the additions/shifts check in `func_8004B6AC`'s test is unreachable and equivalent: the `S+0x10E` -> `S+0x114` shift (B6AC clears `S+0x10E` at entry and no reachable callee writes it). Match attempt this round (about 20 minutes): the volatile first read of each of the three scratchpad halfwords and the reset path's loads in the target's order give 18 differing lines (432 bytes against 440); the second and third halfword in the target are `lui` + offset twice, here `lui/ori` once (a held pointer, tried: 20 lines). The one-line near-match of the earlier session is not reproduced.

### func_8002C794 (stage rung, m7-stage20 r1)
The queue-one-record function (312 bytes, `src/main/game_8001F23C.c`, next to the FUNCTIONAL `func_8002C8CC`). FUNCTIONAL (`NON_MATCHING` C, plain `INCLUDE_ASM` in the `#else`), test `src/pc/functest/func_8002C794.c` on the real callee chain of the height probe (`func_80048E6C` and everything under it is C). Match attempt: 316 bytes against 312, 63 differing lines; the target keeps the count `n` and `n * 12` live across the call to `func_80048E6C` (six saved registers, frame 0x30), cc1 re-derives them from the count word and spends a different register set. Separate `extern` symbols per halfword field (as the asm names them) make the relocations agree, the allocation does not. Permuter 30 minutes (`-j3`): best score 1475, no near-match.

### func_80027F78 (stage rung, m7-stage20 r1)
The vertex projection and ordering-table hook of a player record (932 bytes, `src/main/game_8001F23C.c`, called by `func_80027678`). FUNCTIONAL (`NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`), test `src/pc/functest/func_80027F78.c` (GTE through `include/gte.h`, the OT links through `getaddr`/`setaddr`/`catPrim`). Short match attempt only (the function is over 400 bytes, the rule is a short try): the C compiles to 896 bytes against 932 with 174 differing lines; the original is hand-scheduled (the matrix words go through `$t4`-`$t7`, the ordering-table arithmetic through `$t0`-`$t2` and `$t6`, a loop counter in `$a3`) and the C's allocation differs from the first RTPS on. Not pursued with the permuter (time box).

### func_80019C20 (stage rung, m7-stage20 r1)
The per-frame music hook of the area `D_800C356E` (248 bytes, `src/main/game_80017618.c`, a sibling of `func_80019D18`). FUNCTIONAL (`NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`; the stage table is read through `| PS1_KSEG0_BASE`, which the original does not have: a stage with no table (0) reads low RAM on the console, and `PS1_P` of 0 aborts on the PC), test `src/pc/functest/func_80019C20.c` (the hook entries are the game's own `func_8001D854` through an installed R4 table; a hook that changes `D_800C356E` and the game's other, asm, hooks are not reached). Match attempt: the plain C is 264 bytes against 248 (35 differing lines; the first version without `need` and a restructured one 33): cc1 keeps the flag in `$s0` and saves `$s1` where the original keeps it in `$a1`, nothing live across the second call. Permuter 30 minutes (`-j3`): best score 590, reached only by testing the uninitialised `need` and `table` before the hook call (not a semantics-preserving form), so no match.

### func_80027BE0 (stage rung, m7-stage21 r1)
The triangle queue of a player part's mesh (436 bytes, `src/main/game_8001F23C.c`, called by `func_8002786C`). FUNCTIONAL (`NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`), test `src/pc/functest/func_80027BE0.c` (shared model and driver: `meshtest.h`). Match attempt: 396 bytes against 436 (70 differing lines): the original keeps the loop's constants (the scratchpad words, the index-word masks, the stride) in `$t5..$t9` and bumps three pointers by the stride; cc1 re-derives them per iteration. Not run through the permuter (the GTE macros are single instructions with their operands in C variables; the register choices cannot be steered). Worth knowing for a later match: the first record's RTPT runs before the count is looked at (a mesh with no triangles and list address 0 reads low RAM; the C ORs in the KSEG0 base so the read translates on the PC).

### func_80027D94 (stage rung, m7-stage21 r1)
The quad queue of a player part's mesh (484 bytes, `src/main/game_8001F23C.c`, called by `func_8002786C`, sibling of `func_80027BE0`). FUNCTIONAL (`NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`), test `src/pc/functest/func_80027D94.c` (shared model and driver: `meshtest.h`; the fourth vertex goes through RTPS and the depth is AVSZ4). Match attempt: 460 bytes against 484 (67 differing lines), the same cause as `func_80027BE0` (loop constants in `$t5..$t9`, three pointers bumped by the stride); not run through the permuter for the same reason. A record's vertex-index word holds a fourth index in byte 3 only for quads.

### func_8002786C (stage rung, m7-stage21 r1)
The player parts drawer (884 bytes, `src/main/game_8001F23C.c`; it calls `func_80027BE0` and `func_80027D94`, both C since the two commits before). FUNCTIONAL (`NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`), test `src/pc/functest/func_8002786C.c` (the real callees run, shared model and driver `meshtest.h`).
- `func_8002786C`: two structures tried for a match, 1,064 bytes against 884 (202 differing lines) with the matrix words and the halfwords addressed by raw offsets; the cleaner form that is committed is 832 bytes
  (210 differing lines). The original is the Psy-Q matrix macros expanded inline: every word and halfword load goes through `$a3` and the temporaries `$t4..$t6`, the scratchpad bases are rebuilt with `lui/ori` before
  each group of loads, and the part index is loaded again from the table before each of the three columns and the vector. The project's `gte.h` macros are single instructions with their operands in C variables, so
  the register choices cannot be steered; no permuter run (it does not take the GTE macros).

### func_8004AF28 (stage rung, m7-stage21 r1)
The collision probe of a point (696 bytes, `src/main/game_800485E4.c`, called by `func_8003C88C`). FUNCTIONAL (`NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`), test `src/pc/functest/func_8004AF28.c` on the production chain (`func_8004B1E0`, `func_80048CEC`, `func_80048BEC`, the box tests `func_8004E304`/`E490`/`E750` through `D_8008AA24`, `func_8004A060`).
- Match attempts: the walk as written (tile as `s32`) is 73 differing lines at 700 against 696 bytes (`diff.py --nonmatching`); a `s16 tile` variant was worse (76 lines), reverted. The register use of the original (the part walk in `s0/s2/s3` with the box pair in `s1/s4`, the point's cell loaded twice) is not what the structured walk gives; no permuter run (the function has two nested do-while loops with calls through a table, past the 45-minute box).
- Mutation controls: 42 hand mutants of the C, 35 caught in r1 and 36 since r2: the record height `org[1]` dropped from the part heights (r1 called it equivalent) is caught by the signed-height-wrap fixtures (grid origin (62,62), point (0,0,0), cell 17, record origin (0,32767,0), one box x/z -5..5, one part y0 = 0, y1 = 20, type 8, flag 0x4000: record height 0 returns 1 / marker 1, 32747 (a3 = 32767, no wrap) returns 1, 32748 and 32767 (a3 wraps) return 0 / marker 0, -32768 with y -20..0 returns 0; the halfword sums wrap and `func_8004A060` reads them signed) and by random heights at the ends of the signed halfword. Survivors, with their actual bounds: the flat-floor return of 0 and its three conditions (the point's own cell is listed first by `func_8004B1E0`, so it is walked last and returning 0 there equals walking off the end; only the model-equals-C comparison covers the flat path) and a `0x30` mask of the box-test index (the random scenes use types 0x00..0x3F, the fixtures 0x08, 0x0C, 0x0D; a type of 0x40 or more would index the four asm box tests that the test does not register). The random domain is bounded: positions within +-0x3F0 on a 16 x 16 grid whose origin is 61..63, records within 20 of the point, boxes of extent 8..30, heights within 100 of 0 or of an end of the halfword.

### func_8003C88C (stage rung, m7-stage21 r1)
The per-frame step of an actor record (660 bytes, `src/main/game_8003BE40.c`, between `func_8003C7B0` and `func_8003CB20`). FUNCTIONAL (`NON_MATCHING` C with the plain `INCLUDE_ASM` in the `#else`), test `src/pc/functest/func_8003C88C.c` on the production chain (`func_8004AF28`, `func_8004B414` and its callees, `func_80041DDC`, `func_80051BAC`).
- Match attempt (one build): the record accessed at raw byte offsets with `memcpy` for the two position copies is 28 differing lines at 696 against 660 bytes (`diff.py --nonmatching`): the original copies with `lwl`/`lwr` pairs and four word moves in the asm's order and keeps `$s0` as the record; the C calls the library `memcpy`-sized expansions differently. No permuter run (the box was spent on the test and the callees).
- What the test does not run: the three direct asm callees `func_8004174C`, `func_800426F8`, `func_80042734` are the closure's stubs in a child process with `MML_PC_MISSING=log` (only the set reached, each in the row where it is first reached, is compared; the stubs return 0 without effect, so their effects are not covered) and the asm handlers of the two tables: the before table `D_80089FF8` has C at entries 5, 7, 8 (`func_800400B8`), 9, 10, 12, 15..20 (these run for real in the production-table rows and in half of the random cases), the 9 others (0..4, 6, 11, 13, 14) and all 21 of the after table `D_80089FA4` are asm and are bound to labelled stand-ins that only log which entry the read selected (`x<i>` / `y<i>`): what the 30 asm handlers do is not covered. The older rows replace all 42 entries with two recorders each (even and odd entry), kept as supplemental dispatch coverage (the second read of R+9 after a changing action, which no production handler provides): they say nothing about production handlers. Every literal row compares the whole record, the scratchpad window 0x30..0x13F, the counter window around `D_8009856C` (the 16 stale counters, seeded 0xA0 + k, and 0x20 bytes either side) and the list buffer with a complete expected image, with a collateral-store control (the counters are zero after a row that reaches `func_80037440`, plus one in counter 0 per live slot of class 0x80, else as seeded; the pool, the mode 0 and its selector byte are built explicitly by every setup: an empty pool, or the row's live slots). Since m7-stage22 r1 the three helpers of `func_800400B8` (`func_80040818`, `func_80040710`, `func_80040B68`, and behind the last `func_80040E00`, `func_80040E9C`, `func_800423DC`, `func_80042458`, `func_80037440`, `func_80041DDC`) are production C: 18 PRODUCTION rows of action 7 and 8 (two of them the floor-raise sound rows, two the live-slot rows of the `func_80037440` gate) pin their effects through `func_800400B8` with complete literal images derived by hand (`func_80040710`'s answers 1 (two ways) and 0, `func_80040B68`'s four accepts and the refusals, the `+0x174` / `+0x178` / `+0x104` stores of `func_80040E9C`, the `func_80037440` gate through `D_800899E0[0]`, the zero row of `D_80089A88`), and 5,000 random cases (a vector block behind R+0x78 for `func_80040818`, the fields `func_80040B68` reads biased; counted: 684 reach `func_80040B68`, 82 accept, 84 get `func_80040710`'s answer 1). Not covered: `func_80040818`'s success path (a wall scene, its own test `src/pc/functest/func_80040818.c` pins it; the rows use its two early answers 0 and the random cases never reach it), so a `func_800400B8` that dropped the call or ignored the answer 1 is not caught here.
- Mutation controls: 43 hand mutants of the C, 41 caught; the two left are equivalent: `func_8004AF28` on R+0x2C instead of R+0x14 (the copy just made the two 8-byte areas equal) and `r >= 0` for `r > 0` (the `r == 0` case has left the chain before).
- Mutation controls of the production rows (m7-stage22 r1): 28 hand mutants of `func_800400B8`, `func_80040710` and `func_80040B68`, 27 caught; the one left (`func_800400B8` without its `func_80040818` call) is the uncovered success path above.

### func_80040818, func_80040B68, func_80037440, func_800497CC and the matched helpers (stage rung, m7-stage22 r1)
The stop at pass 7340 of the scripted run (`--press cd:9+400 START --press cd:9+700 CROSS`) was `func_80040818` (the first helper of `func_800400B8`); the run now stops at `func_8003DA34` (552 bytes, the after table's entry 7), same pass.
- `func_80040818` (724 bytes, ledge step; `src/main/game_8003BE40.c`): FUNCTIONAL, test `src/pc/functest/func_80040818.c` (12,413 checks; the scratchpad window 0x30..0x13F is part of every fixture row's literal image, built from the initial window and the row's own data with no production callee and no model run: the last probe's point, the vector words and, from a hand-derived per-row table (`sc_lit`), the cell list at 0x118, the trimmed box at 0xF0..0xFC and the marker at 0xFE; every other byte unchanged), 61 hand mutants of the C, all caught but two equivalent: the logical shift of the direction and the second read of the height; three shared-callee scratchpad stores outside the point and vector ranges (an extra store to 0x130 in `func_80048EA4`, to the stale list slot in `func_8004B1E0`, a wrong 0xFC in `func_8004E304`) pass the r2 test and fail 54, 54 and 47 checks of this one). Match attempt (45 min): 83 differing lines at 756 against 724 bytes (the compiler orders the two probe points' stores and keeps the vector pointer in a register where the asm reloads it).
- `func_800497CC` (wall probe; `src/main/game_800485E4.c`): FUNCTIONAL, test `src/pc/functest/func_800497CC.c` (16,737 checks, 28 of 30 hand mutants caught, the two left equivalent or unreachable: tile 0). Its caller `func_8004976C` is MATCHING.
- `func_80040B68` (664 bytes; the request step of an actor record): FUNCTIONAL, test `src/pc/functest/func_80040B68.c` (40,233 checks, the real `func_80040E00` / `func_80040E9C` / `func_80037440` chain, 48 literal rows each also through an independent asm model, 6 model-only controls, 20,000 random cases; 66 hand mutants, 65 caught, the one left equivalent: clearing `+0x176` after the `func_80040E00` call instead of before, which nothing in that chain reads). Nearest build: 29 differing lines, 660 against 664 bytes (frame 0x30 against 0x28, the argument copied a1 -> a2 -> s2 in the asm, the two row loads swap registers); a 25-minute permuter run (`-j2`) did not close it (best candidate 15 differing lines, frame still 0x30, with a dummy assignment inside a condition: not adopted). Two quirks found on the way (they matter for the matched helpers): `(a3 << 16) == 0` compiles to `sll v0,a3,16` where `& 0xFFFF` gives `andi`; storing 0x86 / 0x82 through `*(s8 *)(rec + 0x174)` gives the `li v0,-0x7a` / `-0x7e` of the target; the two accept conditions joined with `||` in one `if` put the shared accept block after (b) as the target has it.
- `func_80037440` (244 bytes; counts the live slots by id against a limit table): FUNCTIONAL, test `src/pc/functest/func_80037440.c` (40,168 checks, 33 hand mutants, 32 caught, the one left equivalent: clamping the selector at 3 instead of from 4 up). Nearest build 14 differing lines of 61, 240 against 244 bytes: `D_8009856C` is read both as four `$gp`-relative words and as a byte array, which one declaration cannot give; a 15-minute permuter run did not close it. The counter byte wrap (0xFF + 1) is unreachable for the counters 0..15 (zeroed first, 16 slots) but reachable for the negative ids (a class byte below 0x80, whose counter byte in front of `D_8009856C` is not zeroed): two literal fixture rows (`cnt[-1]` and `cnt[-128]` preset 0xFF) and 1/8 of the random cases cover it. The whole limit-table window (-0x900 .. +0x200 around `D_800899E0`) is initialized and restored.
- Matched on the way (C, byte-identical): `func_8004976C`, `func_80040710`, `func_800423DC`, `func_80040E00`, `func_80040E9C`; the last two also have native tests (`func_80040E00.c` 40,156 checks, 23 mutants all caught; `func_80040E9C.c` 20,105 checks, 33 mutants, 32 caught, the one left equivalent: the selector as `u16`; selectors 4 and 6 store 0x86 / 0x45, whose bit 2 is set, so they never restart the animation).

### func_800319F4 and func_80031A4C (stage rung, m7-stage21 r1)
The pool-free pair (88 bytes each, `src/main/game_8001F23C.c`: slot n = (arg - pool) / 0x24 resp. 0x50, the bit `0x80000000 >> n` ORed into the free word, ANDed with the other mask word, the slot's first byte cleared). FUNCTIONAL (`#ifdef NON_MATCHING`), tests `src/pc/functest/func_800319F4.c`, `func_80031A4C.c`. No permuter run: the difference is not statement order but the addressing of the four mask words, which the asm reaches with `lui`/`lw` and `lui at`/`sw` at every access (three accesses, three `lui`). With scalar `extern u32` this `-G32` unit compiles `$gp`-relative (72 bytes); an incomplete or sized extern array (`D_80098818[]`, `[16]`, or a 0x40-byte struct member) is absolute, but cc1 shares the address in one register for the three accesses (84 bytes, 14 differing lines, score 570); `volatile` gives 92 bytes (score 1390); a block-scope scalar `extern` is `$gp` again. The two words `D_800987EC`/`D_800989CC` are also scalars at file scope in the same file (conflicting types if redeclared, an `__asm__("name")` alias worked but did not change the shape). The shape probably needs a `-G0` compile (like `game_80017618.c`) or a different original declaration.

## Read/store ordering audit (ptrorder r1): accepted cases and pattern T

The audit of the 194 FUNCTIONAL definitions (`.team/ptrorder-r1-report.md`) found a few differences between the C and the asm that no game state reaches. Decision of 2026-10-06: pattern T is fixed, category D and `func_80035508` are accepted as below.

### Pattern T (fixed, ptrorder-t r1)
The asm of `func_80025900`, `func_80029608`, `func_80029C18`, `func_8002A6E8`, `func_8002CBDC` and `func_8002D50C` links a primitive with whole-word stores: the new tag word is `length << 24 | the slot's old word`, then the slot word is the primitive's address masked to 24 bits, so the slot's top byte is cleared. The C used `setlen` / `addPrim`, bitfield stores that keep the slot's top byte and set the length exactly; the two differ only for a slot with a non-zero top byte, which the game's `ClearOTag` never leaves. Now fixed: `libgpu.h` has `addPrimLen` and `addPrimsLen` (the whole-word form, the tag store first, the link `PSX_LINK(p)`: the address masked on the PS1, the arena offset on the PC), used at the 11 sites (`func_80025900` 1, `func_80029608` 2, `func_80029C18` 2, `func_8002A6E8` 2, `func_8002CBDC` 1, `func_8002D50C` 3). Two sites are left as they were because they already equal the asm: `func_80025900`'s chained branch (the head's tag word is stored whole there) and `func_8002D50C`'s `setlen(rec + 0x14, 2); catPrim(rec + 0x14, rec)` (the asm stores a fresh tag word, no old word is merged). Tests (`src/pc/functest/func_<name>.c`): `func_80029608`, `func_80029C18`, `func_8002A6E8`, `func_8002CBDC` and `func_8002D50C` follow the stage21 fixture rule (`rendtest.h`: complete literal images of everything the function changes, all 64 GTE registers and a check that nothing outside the listed regions changed, each built from the row's own numbers and a closed-form GTE with hand-derived screen words and slots in the rows; an independently traced asm model and the real C run from the same snapshot and compared with the image; the old `setlen` / `addPrim` form's image asserted to differ on dirty rows and to equal on clean ones; a collateral-store control; one deleted store or command per field of the model, each caught by a row; 3,000 bounded seeded random scenes comparing the model with the C). `func_80025900` stays a link-path test (`linktest.h`: the ordering table, the named tag words, the write pointer and the fill only). Not covered: `func_80025900`'s other words, GTE registers afterwards and the asm's instruction-by-instruction model, and its 3 x 3 split path (`func_8002466C`, FUNCTIONAL C at `game_8001F23C.c:1687` with no test of its own; its link is the bit-field `addPrims`, which is what its asm does); for `func_8002CBDC` the library's sine values (the literal rows use only quarter-turn angles and a zero radius; the sweeps call the library's `rsin` / `rcos` on a table filled for the test); for `func_8002D50C` a line record's third vertex (stack residue in the asm, zero in the C and the model: the registers a line leaves are not claimed against the asm). Mutation controls: restoring `setlen` / `addPrim` / `addPrims` at all 11 sites makes every one of the six tests fail.

### Category D: early `PS1_P` translation (accepted)
These functions translate a table or record pointer with `PS1_P` at entry, or before a count or branch test, where the asm dereferences only later or never: `Tile_faces`, `func_80024F30`, `func_80025900`, `func_800267AC`, `func_80023144` (at entry); `func_80029608`, `func_8002A6E8`, `func_8002CBDC`, `func_8002D50C` (also with a zero count); `func_8002196C`, `func_8001AEF0`, `func_8001BB4C`, `func_8005DCDC`, `func_801010C4` (similar). `PS1_P` aborts on a word outside RAM and scratchpad, so each is a PC abort only for a garbage word behind a zero count or an untaken branch. Accepted: none of the game's table words is such a value (the audit read the data of each; the 39-row stage table for `func_8005DCDC`), and a violation aborts loudly rather than corrupting state. Revisit if a function of the list gets a caller whose pointer can be a non-address.

### func_80035508 (`src/main/game_800320B8.c`): the asm's second store (accepted)
The asm loads `D_800BE478[i]`, stores zero at obj+0xBC, then **re-loads** `D_800BE478[i]` and stores zero at (the new value)+0xC0; the C computes `obj` once (a pointer already translated by `PS1_P`) and stores at `obj + 0xC0`. They differ only if the first store changes `D_800BE478[i]` itself, i.e. `D_800BE478[0] = 0x800BE3BC` (= `&D_800BE478[0] - 0xBC`) with bit 31 of `D_80098798` set. The asm's second store then goes to 0 + 0xC0, a word of PS1 low RAM (KUSEG, address 0xC0); the C's goes to the cached pointer plus 0xC0 = 0x800BE47C = `&D_800BE478[1]`, the next pointer word, which it zeroes. Accepted: the objects in `D_800BE478` are actors and records the game allocates elsewhere, never the pointer table itself, so no game state builds that input.

Fix shape if ever needed (two parts, both required): (1) re-read `D_800BE478[i]` before the second store, as the asm does; (2) an explicit way to address low RAM 0xC0 on the PC. Part 1 alone is not enough: on the input above the reload returns 0, and `ps1_to_host(0)` returns NULL (`src/pc/runtime/ps1ram.c:43`; translating zero does not abort), so an ordinary translated-object `+0xC0` store would dereference NULL plus 0xC0 (a crash with no message, not the PS1's store into low RAM). Part 2 must not change `PS1_P(0)` globally (a null pointer is a legal value elsewhere); it needs a named low-RAM accessor or an `ps1ram`-relative address for that one store. A test would use the input above and check word 0xC0 of the low RAM image.

### func_800341BC (`src/main/game_800320B8.c`): FUNCTIONAL after a near match (m7-userpath r1)
336 bytes. The function appends a record to `D_800A2F48` and, for each set top bit of `*(f + 4) & D_80098798`, stores the 8 source bytes (re-read with `lwl`/`lwr` each time) at the object `D_800BE478[k] + 0xBC`. The C with the same loop structure (a `Raw8` struct of 8 bytes at alignment 1 for the unaligned copy, the count loaded once through `D_800988E0[]`, the pointer array `D_800BE478[]`) compiles to 332 bytes with 35 differing lines: the loop, its branch and the stores are identical; what is left is the register allocation of the early part and the address generation of `D_800988E0` (the original has separate `lui`s for the count address, at its lines 6, 51 and 55, and re-reads the count before incrementing it; the candidate re-reads `D_800988E0[0]` too, but allocates the registers and orders the address `lui`s differently). Tried without a gain: a nested `if (n < 0x40)`, a struct-member label for the scalar, `D_800988E0[0]++`. The permuter ran 30 minutes at `-j3` (97,686 iterations; base score 765, best 455, never 0). Left as FUNCTIONAL: the C reads and writes in the asm's order (the +4 word after the record's stores, the source and the object pointer re-read per iteration, `PS1_ORDER()` between them), equivalence by `pc_functest` `func_800341BC` (literal rows incl. overlap rows, seeded scenes with a model of the asm).

### func_8005E144 (`src/main/game_800485E4.c`): FUNCTIONAL after one short match trial (m7-bigstops r1)
2,228 bytes, a listed big stop (user decision 2026-10-06): the map overlay's drawing (a gouraud quad turned by the player's angle, a draw-area packet, one textured quad per visible map cell, the frame's draw area). Match trial (about 10 minutes, `diff.py --nonmatching`): the C with a 20-way `switch` for the texture words is 2,204 bytes against 2,228 and 284 differing lines (score 8,711); with a formula for the texture words instead of the switch it is 1,600 bytes. The differences are the register assignment (the original keeps the cell window's pointers and the stage table's width in `s7`/`fp`/`s6`, the C allocates `s8`/`s7`/`t7` and a 0x78 frame against 0x70), the order of the `D_80098794` loads and the scheduling of the `mult`/`mflo` pairs; not pursued. The C keeps the asm's `switch` on the tile byte with the four texture words as constants (the cases are generated from the asm's blocks); the test's model derives them from a formula instead (cell `n`: column `1 + 8 * m`, `m` = `n % 10` with 0 and 1 swapped, row `0x81` plus 8 from tile 10, anything >= 20 is tile 0) and the literal rows are the asm's 20 case blocks, so the constants and the formula check each other.

### func_8003DA34 (`src/main/game_8003BE40.c`): FUNCTIONAL after a near match (m7-stage23 r1)
552 bytes, the scripted-path stop at pass 7340 (a 7-way `switch` on the phase byte +0xA of a player record: a jump-table function whose arms call `func_800423A0`, `func_800423C8`, `func_80041DDC`, `func_8003E068` and `func_8001A008`). Match trial: the straight C is 548 bytes with 11 differing lines (`diff.py --nonmatching`, score 440) after the match attempt; the permuter ran about 55 minutes at `-j3` (best score 110 from a variant with a `s32 pad[2]` and a `mask = 0x240` side effect, which compiles to a 0x20 frame against the original's 0x28, so no variant reached 0 and the best text is not used). What is left: the frame size (the original reserves two more words) and the order of the `lhu` of the mask against the first `lbu` of the phase. Tried without a gain: `s32 h`, a `u8` mask, the mask re-read per arm, the phase as a `s8`. The C keeps the asm's loads and stores in order (the mask `+0x11C` halfword is loaded once at entry; the phase is re-read after each callee). Test `src/pc/functest/func_8003DA34.c`.

### func_8004174C (`src/main/game_8003BE40.c`): FUNCTIONAL after a short match attempt (m7-userpath2 r1)
760 bytes, the hit reaction of an object record (damage word at +0x188 with the 24-bit amount, the hit vector at +0x190, health at +0x6E; the angle through `ratan2` or `func_80031198`, the callee state words at `D_800BBD81..94`, then `func_80041A44`, `rand`). The C written to the asm's structure (a `goto` to the small path, the multiplier block, the `v`/`switch` pair, the two flag-driven calls, the yes/no arms) compiles to 764 bytes with 23 differing lines (`diff.py --nonmatching`; the first draft had 102). Not pursued further (the time box for a function over 400 bytes). The C loads in the asm's order (`+0x73` and the health halfword after the calls, the last `+0x71` after the helpers too), equivalence by `pc_functest` `func_8004174C` (the last `+0x71` load is pinned by the place-C row, a record at `D_800BBD81 - 0x71` where `func_8005D4F8` rewrites the byte; the place-B rows pin `+0x73` and the health).

### func_800411DC (`src/main/game_8003BE40.c`): FUNCTIONAL after a match attempt and a 25 minute permuter run (m7-userpath3 r1)
788 bytes, the choice of the nearest reachable object in front of an actor record (the four pools at `D_8009F108` 16 x 0x3C0, `D_800C3580` 4 x 0x5A4, `D_8009CF88` 32 x 0x10C, `D_800BF118` 32 x 0x50; the sine and cosine of the facing stored at the scratchpad words 0x100/0x102 for `func_800414F0`). The C compiles to the same 788 bytes with 11 differing lines, all register assignment (the constant 3 and the loop counter of the third loop, the flag, its increment and the pointer of the fourth); `i = 3` and `l = rsin(...)` are kept from the permuter's best results. Equivalence by `pc_functest` `func_800411DC`.

### func_800414F0 (`src/main/game_8003BE40.c`): FUNCTIONAL after a match attempt and a 30 minute permuter run (m7-userpath3 r1)
596 bytes in C against 604 in the asm, 38 differing lines (the order of the loop-invariant loads and the register choice of the probe point); the permuter's best score was 920, never 0. The reach test of a box against a rotated point (`RotMatrixYXZ`, `func_800301A8`, three probes along the facing, `func_80030374` for the distance). Equivalence by `pc_functest` `func_800414F0`.

### func_8003B140 (`src/main/game_80037534.c`): FUNCTIONAL after a match attempt (m7-userpath3 r1)
312 bytes in the asm. The walk over the 0x800 records at `D_8015C008` that sets or clears the 2-bit choices of the stage's group in `D_800BD3B8`. The asm reads the word at `(obj+0x18) & 0xFFFFFF`, a KUSEG address, which the PC's address translation refuses, so the C ors `PS1_KSEG0_BASE` in (one more instruction, 320 bytes, 27 differing lines). Without the or, and with the block word indexed from a hoisted group pointer, the C is 312 bytes like the asm with 25 differing lines, all of them register assignment (the loop counter, the constants and the record's offset take other registers; the asm keeps the record index in `a0` and the offset in `a1`); no permuter run, since the PC form cannot match anyway. Equivalence by `pc_functest` `func_8003B140` (the stages 5 and 6, where `func_8003BC44` calls asm functions, are not covered).

### func_800317AC (`src/main/game_8001F23C.c`): FUNCTIONAL after a match attempt (m7-userpath3 r1)
120 bytes in the asm, 112 in the C with 4 differing lines: the body matches, but the asm addresses the in-use word `D_800989CC` absolutely (`lui`/`lw`, `lui at`/`sw`) where the file's `extern u32` gives `%gp_rel`; the unsized-array form gives `lui`/`addiu`/`lw 0(a2)` with the address shared in a register (5 differing lines). The same wall as `func_80031734`, the pool function it is the one-slot twin of (slot `arg0` of the 0x50-byte pool at `D_800BF118`). Equivalence by `pc_functest` `func_800317AC` (a negative `arg0` is not covered: no caller passes one).

### func_80031518 (`src/main/game_8001F23C.c`): FUNCTIONAL after a short match attempt (m7-userpath9 r1)
128 bytes in the asm, 124 in the C with 28 differing lines (`diff.py --nonmatching`): the pool allocator for the 32 slots of 0x10C bytes at `D_8009CF88` (in-use word `D_800987CC`; the first free slot from the top bit is marked, its header fields are cleared and its address returned, 0 when full), the same loop as its siblings `func_80031418`, `func_80031498` and `func_80031734`. The body matches in order; what differs is the addressing of the in-use word: the asm uses it absolutely (`lui`/`lw`, `lui at`/`sw`) where the file's `extern u32` gives `%gp_rel`, so every load and store of the word and the register choice after it differ, the wall the siblings have. No permuter run (it cannot change the addressing mode). Reached on the user and scripted paths as the allocator of `st00:func_80111CD0`. Equivalence by `pc_functest` `func_80031518` (complete literal images of the slot area and the word, a collateral-store control, seven flawed models, a seeded sweep; 13 mutants of the C rejected).

### func_8005CCF4 (`src/main/game_800485E4.c`): FUNCTIONAL after a match attempt and a 25 minute permuter run (m7-userpath3 r1)
520 bytes in the asm, 504 in the C with 54 differing lines; the permuter's best score was 900, never 0. The second gauge of an object, drawn with up to five `func_8005D298` calls. The asm keeps a second copy of the x argument in `s3` for every call but the last and the player block's address in `s0` across the first call; no form tried (a copy `x2`, a pointer local, reordered reads) reproduced both. Equivalence by `pc_functest` `func_8005CCF4` through the production `func_8005D298` (a player index outside 0..3 is not covered: the test's windows end there).

### func_80111810 (`src/ovl/st00/text.c`): FUNCTIONAL after a short match attempt (m7-userpath5 r1)
1,216 bytes in the asm (the user listed it FUNCTIONAL-first, 2026-10-07), the per-frame walk of a trigger list for a stage record: the entries (12 bytes: end/key halfwords, cell x/z, box w/h, a pointer to the target records) are tested against the player's cell, and the pad edges of the classes 0x20, 0x40, 0x60 and 0xE0 either set a target's flag (`func_8001DA8C`) or run the handler of an object found by `func_80036294` through the scratchpad tables 0x58/0x5C/0x60/0x6C; at the end the four pad words are copied to their previous-frame copies. The C written to the asm's structure (a `do`/`while` over the entries, the two branches, a `switch` per pair) compiles to 1,228 bytes with 98 to 117 differing lines (`diff.py --nonmatching`) after the 20 minute look. What differs is register assignment: the pad-class constant 0x80000000 and the entry pointer take other saved registers (`s3`/`s4` swapped), the object pointer sits in `a1` where the asm keeps `v0`, and the `lui`/`addiu` of `D_801224EC` is placed elsewhere. No permuter run (the time box for a FUNCTIONAL-first function). The C loads and stores in the asm's order. Equivalence by `pc_functest` `st00_func_80111810`.

### func_80115B64 (`src/ovl/st00/text.c`): FUNCTIONAL after a match attempt and a 5 minute permuter run (m7-sndsep r1)
116 bytes in the asm, a stage-object state handler (an entry of the table at `D_8011CCE8`): if scene flag 0x607 is set, byte +0x0B = 8, byte +0x08 += 1, `func_8001A050(0x119, record + 0x38)` (the queue write), then the word at +0x30 is stored in the node word of IDX record `[+0x44]` (`D_8015C008 + 12 * n`). The C has the same size with one differing line in the symbol-array forms: the last store is `lui at,%hi(D_8015C008)` / `addu at,v0,at` / `sw v1,%lo(at)` in the asm, where gas expands `sym($reg)` as `addu at,at,v0` (the aspsx operand order; no matched object in the repo has it). The literal-address form gives 2 relocation lines (`i`) instead. The permuter (5 minutes) found nothing below that. Equivalence by `pc_functest` `st00_func_80115B64` (rows by hand, 6,000 seeded cases against the asm's steps, 11 wrong models, among them the order of the queue write and the table store, and a stray store rejected; nine mutants of the C rejected, one of them by a crash).

### func_80115D38 (`src/ovl/st00/text.c`): FUNCTIONAL after a match attempt and a 12 minute permuter run (m7-sndsep r1)
188 bytes in the asm, 184 in the C with 2 differing lines. The "player in a box around the record" trigger of a stage object: the player's x/z/y halfwords minus the record's at +0x38/+0x3C/+0x3A, plus 0x3C/0x3C/0xA, as unsigned numbers at most 0x78/0x78/0xAA; then scene flag 0x607, the queue write (`func_8001A050(0x11E, record + 0x38)`), byte +0x0B = 0x10, byte +0x08 += 1. The asm compares with `sltu` against a limit held in a register (0x78 loaded once before the first test and shared, 0xAA loaded just before the third); a constant in the source gives `sltiu 0x79`/`0xAB` (8 differing lines). With `u32 lim = 0x78;` for the first two the body matches and only the third test differs (`sltiu 0xAB` for `li`/`sltu`); a second limit variable makes gcc hoist both (10 lines), a variable assigned just before the test gives the same `sltiu` or one more line. The permuter's best score (120) is a different function (one limit variable overwritten with 0xAA for all three tests). Equivalence by `pc_functest` `st00_func_80115D38` (the edges of the three boxes by hand, 6,000 seeded cases against the asm's steps, 11 wrong models and a stray store rejected, 11 mutants of the C rejected).

### func_801159F8 (`src/ovl/st00/text.c`): FUNCTIONAL after a match attempt and a 10 minute permuter run (m7-sndsep r1)
84 bytes in the asm, 80 in the C with 7 differing lines. The point-in-box test of a stage object's table entry (the entry's signed bytes at +2/+3 are the offsets from the record's halfwords at +0x38/+0x3A, the halfwords at +4/+6 the extents; each difference is taken as a 16-bit number and compared unsigned; the result is the second comparison, or 0). The asm copies `a0` to `a2` at entry and builds the result in `v0` (`move v0,zero` in the delay slot of the first branch); the C keeps `a0` as the record and uses `v0`/`v1` for the temporaries: all 7 lines are that register assignment. A result variable (`r = 0; if (...) r = ...; return r;`, also the `&&` and the `?:` forms), a record-pointer local, `StgPos *pos` and u16 locals give 20 or 7 lines; `?:` is 8 bytes longer. The permuter's best (score 40, after 10 minutes) adds a no-op `arg0->f38 = arg0->f38;` and still differs. Equivalence by `pc_functest` `st00_func_801159F8` (rows by hand incl. the edges and the 16-bit wraps, 6,000 seeded cases, 9 wrong models and a stray store rejected, 10 mutants of the C rejected).

### func_80112568 (`src/ovl/st00/text.c`): FUNCTIONAL after a match attempt and a 20 minute permuter run (m7-userpath8 r1)
372 bytes in the asm, 376 in the C with 24 differing lines. A stage-object state handler: part (1) when scene flag 0x7B1 is set, the map tile of the player's point (`func_80048C60(D_800B51C4)`) equals the word at +0x44 and the flag 0x7E0 + (signed byte +0xD) is clear: +8 = 2, +0xB = 0x10, `func_8001DA8C(0x7B2)`, `func_8001A050(0x105, record + 0x38)`; part (2) with +0xD = 4, +3 non-zero and flag 0x7E1: a 0x28-byte effect record from the primitive buffer (scratchpad 0x70) is queued in `D_800BE6D8` (count `D_800988FC`) and filled (+4 = `D_8011C918[+9] | 0x2E000000`, +9 counted modulo 16, a vector word at +8 and +0x10, constants). The frame matches only with a 0x38-byte local array (`s16 v[0x1C]`: the original has the vector as three halfwords at sp+0x10..0x14 inside a bigger frame). The variants that keep the asm's order of loads (count and tile in locals, the table byte before the store of +9) leave the scheduling of the two stack loads (`lw 0x10(sp)` right after the second halfword store, `lw 0x14(sp)` right after the store of +8 in the target; later, after the stores of +0x14, in the C) and the placement of the second `lui/ori` constant (0x25E0FF); the best hand variant (count read again after the list store, tile compared inline) has 12 differing lines, the permuter's best (score 365) reads the stack word before it is written. Statement orders of the stores (all positions of the two vector stores among the constants), a struct local for the vector and `t = 1; v[t]` forms did not change it. Equivalence by `pc_functest` `st00_func_80112568` (14 hand-derived rows against complete literal images, among them the record whose +9 is byte 1 of the count word (rec = `D_800988FC` - 8, count 255: the count store changes the byte loaded next, so the C needs `PS1_ORDER()` after it) and the counts 0x7FFF and 0x50649 (the last list word of ps1ram); a model in the asm's order; 8,000 seeded cases against it, with the queue slot on the record's bytes, the list store on the count and on the record, the effect record on the record and on the count, the table on byte +9, the record's +9 on the count word and counts up to 0x50649; 25 flawed models (25: byte +9 loaded before the count store) and a stray store rejected; 26 of 27 mutants of the C rejected). The survivor is `D_800BE6D8[n] = a; n = D_800988FC;` (the count read again after the list store): the host compiler moves that load back before the store (the two are distinct named globals), so the compiled mutant behaves like the C; with `PS1_ORDER()` before the reload the mutant is rejected. **Scope of the equivalence claim:** the C and the model store the same bytes as the asm everywhere except bytes +0x12 and +0x13 of the 0x28-byte effect record, the upper half of its word +0x10: the asm loads the word from sp+0x14, of which only the low halfword (0x2BF0) was stored, so the upper half is stack residue, while the C and the model store the word `0x2BF0`. The only reader is `func_8002D50C`: the record's word +4 (`0x2E......`, top byte >> 5 = 1) selects its first branch, which loads the word +0x10 with `LWC2` into GTE VZ0, a signed 16-bit register that takes the low halfword only; the word is then overwritten (`rec + 0x10`) when the record is drawn. So the claim is equivalence of everything the game observes through that consumer, not byte-identical RAM: the two extra bytes of a queued record differ from the original until `func_8002D50C` rewrites them, and a record the draw skips (the culling `continue`) keeps the 0 instead of the residue in the primitive buffer, which is rewritten every frame. The counts are tested over the function's own domain, not the game's: the other allocator of the list (`func_8002D4B8`) refuses a count of 0x100 or more, `func_80112568` does not check it (neither does its asm), so the rows with 0x7FFF and 0x50649 prove the C equals the asm there, not that the game reaches them.

### func_80064A7C (`src/main/game_80064060.c`): FUNCTIONAL after a match attempt and a 9 minute permuter run (m7-card-t7 r1)
228 bytes in the asm, 252 in the C with 23 differing lines. The memory-card "ready" check (flush, `_card_info`, the software wait, the NEW branch with `_card_clear`, the load and `VSync(72)`). The C is written to the asm's basic blocks (a `do`/`while` for the restart at the first flush, the returns of 3, 1, 4 and `-(r != 0) & 3`); what differs is the register assignment: the asm keeps only the constant 1 in a saved register (`s1`, used by the `r == 1` and the `_card_clear` tests) and loads 3 and 2 into `v0` at each test, where cc1 hoists 3 into `s3` as well (a 0x28 frame against 0x20, one more save and restore) and lays the branches out differently. The two loop forms tried by hand (`while (1)` with a `break` and returns, `do`/`while` with `continue`) give 26 and 23 lines. The permuter (9 minutes, `-j3`) reached score 320 (from 1,627) only with a changed expression, `_card_clear((r << 1) << 3)` after `r = slot`, which is a different function; not taken. Equivalence by `pc_functest` `func_80064A7C` (the real HLE, 6,000 seeded worlds against the asm's block sequence, the NEW branch, faults for the waits' other results, 14 flawed models, 17 mutants of the C: one survives, the hardware flush before `_card_clear`, which the clear's own hardware resets make unobservable on the HLE (a 1,536-case search of faults finds none); the software flush before `_card_load` is observable and killed by a duplicate-delivery case; the restart after a `_card_clear` other than 1 is not reachable on the HLE, which returns 1).

### func_80064C08 (`src/main/game_80064060.c`): FUNCTIONAL after a short match attempt (m7-card-t7 r1)
176 bytes in the asm, 164 in the C with 17 differing lines. The free blocks of a card: the 7-byte search pattern (`"bu00:*"` or `"bu10:*"`, a word, a halfword and a byte in `.sdata`) is copied to the stack and `firstfile`/`nextfile` walk the directory, the size words (+0x18) subtracted from 0x1E000, the result shifted right by 13. The asm copies the pattern with `lw`/`lh`/`lb` (sign-extending loads, a 0x60 frame) and stores `sw`/`sh`/`sb`; the C gives `lhu`/`lbu` and a 0x50 frame, 12 bytes shorter. A `char pat[7] = "bu00:*"` literal in each branch gives an unaligned block copy (`lwl`/`lwr`, 4,638 score) and a pointer to `.sdata`, another function; a one-struct copy of the three symbols (`Pat7`) is the form kept. Equivalence by `pc_functest` `func_80064C08` (directories of 0 to 15 files on either card or none, the pattern symbols swapped and with differing tails (no row has a non-zero terminator byte: such a 7-byte pattern is unterminated, and the sanitizer reported a stack-buffer-overflow in `strlen` from `mcd_first`), size words that wrap or have the high bit set, against a model that loads the symbols and shifts logically as the asm does; 10 of 13 mutants of the C rejected; the survivors are the pattern's terminator byte forced to zero on either slot, which is zero in the real data and cannot be set otherwise without an unterminated pattern, and `firstfile`'s result compared `!= 0`, which is equivalent).

### func_80104A08 (`src/ovl/st00/text.c`): FUNCTIONAL after a match attempt and two permuter runs (m7-userpath9 r1, m7-userpath10 r1)
476 bytes in the asm, a C version that is 4 differing lines (score 120) from matching; the C is kept as the FUNCTIONAL version. The st00 actor-slot reset (the sibling of `func_80104864`/`func_801062EC`): clears the halfwords +0x54/+0x58 and the word +0x64, sets bit 2 of byte 0 (an `ori` with the explicit mask 2, stored in the delay slot of the call), calls `func_8002F9C4(rec, 0)`, stores the words +0x158/+0x15C and the sub-record flags 0xE, clears +0x34C/+0x350/+0x35C/+0x360, calls `func_80036478(rec + 0x36C, descriptor[0xF], -0x60)` (descriptor = `D_80098844[rec->f02]`), copies the old halfword +0x1A to +0x37C, clears +0x1A and sets +0x37E = 4, loads the descriptor byte 8 into three halfwords (+0x6E, +0xB0, +0xB2), and switches on byte 3: 0 puts the record on the ground (`func_80048E6C` into +0x16 and, shifted left 16, +0x20; byte +8 = 1, +9 = 0, halfword +0xA = 0; `func_800322A8(rec, 0, 0)`); 1 calls `func_8001DA58` with the halfword +0x37C and, when the result is nonzero, takes the default branch below, and when it is zero hides the record (byte +8 = 1, +9 = 4, +0xA = 0xFF, +0xB = 0, bit 2 of byte 0 cleared with the mask 0xFD, `func_800322A8(rec, 0, 0)`, then the sub-record flags (+0x348) = (flags | 0x40) & 0xFFF9, with no ground call); any other value is the default branch, which grounds like case 0 but with byte +9 = 1 and halfword +0x66 = 0. All paths end with the halfword +0x15E = 0x4210.
The remaining difference is the scheduling of the `lui`/`lw` of `D_80098844` and the load of byte 2 against the stores to +0x35C/+0x360: the asm loads the table word between the +0x350 and +0x35C stores, the C loads it before the +0x34C store (or after +0x360). Tried by hand: the descriptor in a local before or between the stores, the two stores as one chained assignment, the table pointer in a local; the first three keep 4 lines, the table-pointer local gives 13. The permuter (10 min, then 20 min more, -j3, `--stop-on-zero`) found nothing under 120. FUNCTIONAL; equivalence by `pc_functest` `st00_func_80104A08`: the five callees (`func_8002F9C4`, `func_80036478`, `func_80048E6C`, `func_800322A8`, `func_8001DA58`) are all C on the PC and run for real on a synthetic record, descriptor table, animation and frame chain, sine table and an empty collision grid, against a model in the asm's load/store order, 17 flawed models (each rejected by a literal row), the complete state (all of `ps1ram` and the scratchpad) checked after every model and C run with 15 outside-the-windows stray-store controls and a restoration check, only the twelve bytes +0x174..+0x17F masked (the never-initialised translation of the stack matrix, undefined in the original too), 30,000 seeded cases with path counters, 61 mutants of the C (55 rejected; the 6 survivors are equivalent: the +0x15C word store as a halfword (the high half is +0x15E, set last), a repeated `state` store, the final `f66 = 0` (+0x66 is already cleared by the word at +0x64 and no callee writes it), the second read of `D_80098844` (nothing writes it between the reads in a valid record) and the two `PS1_ORDER()` barriers: `PS1_ORDER()` is a compiler barrier on the host (a no-op on the PS1) that keeps the host compiler from moving the `D_80098844` loads across the record stores it cannot prove do not alias that global; the orders differ only for a record containing the global's address, an invalid pointer on the PS1 too, so no valid input tells them apart and the barriers stay for their host aliasing purpose).

### func_8005382C (`src/main/game_800485E4.c`): FUNCTIONAL after a match attempt (m7-card-t8 r1)
The text starter of the card screens (`func_8005382C(slot, text, entry)`: resets a slot's 0xC4-byte record, sets its bit in `D_80098A58`, stops a text still running on the CD side). The C is the asm's code except that cc1 keeps the address of `D_800BB9C8` (slot 4's flag word) in a saved register across its two uses (the asm reloads it with `lui`/`lw` each time and so uses one register fewer); a `volatile`, a struct view and an array form all gave the same register choice, because cc1 CSEs a bare absolute symbol across the call to `Cd_enqueue_2`. FUNCTIONAL with its own test (`src/pc/functest/func_8005382C.c`).

### func_80066764 (`src/main/game_80064060.c`): FUNCTIONAL after a match attempt and a permuter run (m7-card-t8 r1)
The card choice screen (sub-state 0 of the card screens). 12 lines differ; the permuter's best was 945 against a base of 1445. The original keeps the choice byte of `D_80098A58` in two registers (one for the compares, one for the store into `D_80098A48`) and has an extra jump to the return on the choice-below-2 path; no source form tried gave either. FUNCTIONAL with its own test (`src/pc/functest/func_80066764.c`).

### func_8006689C (`src/main/game_80064060.c`): FUNCTIONAL after a match attempt and a permuter run (m7-card-t8 r1)
The load screen's sub-state 1 (five slot loads from the card, 0x4C4 bytes). 84 lines differ; the permuter's best was 2165 against a base of 2170. The original keeps the two copy loops' bases in other registers and shares one exit (the sub-state in `v1`, the step and flag cleared by one `sh`) between its jumps to another sub-state; the source forms tried gave neither. FUNCTIONAL with its own test (`src/pc/functest/func_8006689C.c`: the card layer's real C on the card HLE against the model).

### func_8005AB78 (`src/main/game_800485E4.c`): FUNCTIONAL after a match attempt and a 20 minute permuter run (m7-card-t8f r1)
304 bytes in the asm, 300 in the C with 44 differing lines (score 1505 by hand; the permuter's best, 705 after 58,844 iterations, reads an uninitialised local, a different function). The window-frame MojiDrawFn (state 0: flags |= 0x06000000, the margin byte at parse position + 2 into +0xB4/+0xB6, `D_80098A58 |= 0x200000`, the four corners at +0x88; state 2: flags = (flags | 0x10000000) & 0xF9FFFFFF). The asm loads the state byte `+0x7D` again inside case 0 (and the parse position `+0x6C` twice, once for the byte and once for `+= 3` after the flags store); cc1 folds the reloads into the first loads (the case label's compare and the position load are shared), so the C is 4 bytes shorter and the frame of the loads differs. Variants tried by hand (a pointer copy of the slot, the order of the flags and position stores, the margin local's type) leave the folding as it is. FUNCTIONAL with its own test (`src/pc/functest/func_8005AB78.c`: 8 literal rows against complete images of ps1ram, a model in the asm's load/store order, 8,000 seeded cases, 9 flawed models, a stray-store control, 36 of 36 mutants of the C rejected; `+0xB4` and `+0xB6` always hold the same byte after the first stores, so the model's use of one for the other cannot be told apart and no flaw is built on it).

### func_800346AC (`src/main/game_800320B8.c`): FUNCTIONAL-first after a short match attempt (m7-userpath11 r1, r2)
2,060 bytes in the asm; the C is kept as the FUNCTIONAL version (listed FUNCTIONAL-first by the user, 2026-10-07; no permuter run). Distance from matching, measured with `tools/diff.py func_800346AC --nonmatching`: the first commit (`292c032`, both second points zeroed by initialiser) 2,340 bytes, 355 differing lines, score 22,232; the r1 final (`13cd8fc`, the zero stores by assignment) 2,300 bytes, 345 lines, score 21,232; the r2 final (the A1 endpoint carried through `keep`, below) 2,368 bytes, 366 lines, score 23,234. A variant with the second points left uninitialised measured 339 lines, 2,268 bytes in the first attempt (not kept: undefined behaviour on the PC). The pair test of two records of the near-object table `D_800A2F48` (12-byte records: halfwords x, y, z, flags, word link) for the caller `func_8003450C`, which passes the two record indices as `u32` words by address (`&i, &j`): the flag halfword's low 9 bits times 4 are a sphere radius and bits 10..9 say that the next record is the second point of a segment; boxes first (three unsigned compares of `a - b + reach` against `2 reach`), then the segments are sampled in eighths (steps of `8 >> merge`, or one sample when not merged) and the first sample whose squared radius reaches the squared distance (32-bit wrapping sums, signed compare) ORs the other record's top byte into the word at the object address of each record (`link & 0x7FFFFF`), adds the other's low halfword unless a bit of the own object's third G byte (selected by the other record's class) is set, and, when the link has bit 0x800000, writes four halfwords (centre difference or interpolated centre, and 0 / 1) at +8. The second half's loads all come after the first half's stores (the two objects may alias each other or the tables).
What differs from the asm in the C: the register assignment and the frame (0x48 against 0x38), and the stack history of the A1 slots. The asm writes the slots at stack +8..+0xE (the second point of A) only in the merged-A branch and never clears them, so a call that does not merge A leaves the endpoint a previous call at the same depth wrote; the only read is the second half's centre when only B is merged and t3 is not 0 (`(A0 t4 + A1 t3) / 8`, asm 0x80034DB4), so the original's result there depends on the earlier call. The C carries the four halfwords as a third parameter `keep` (`func_800346AC(u32 *pi, u32 *pj, s16 *keep)`: loaded into A1 at entry, stored where the asm stores the slots), owned by `func_8003450C`, which zeroes it before the loop and passes it to every call of that pass: the lifetime of the slots between the calls of one pass, which have no callee in between. Not reproduced: the residue of the stack at the first call of a pass (what `VSync`, `func_80034EB8` or `func_800358F0` left at that depth); the C takes 0 there. The second point of B is never retained (it is written in the frame only when B is merged and read only then), so it is a plain 0. Measured, the game does not reach the read: a passive Redux probe on the original code (counters at the merged-A branch, the sample-hit site and the centre store, 14,413 passes of the scripted path, 295,200 calls; 14,245+ passes of the user path, 394,164 calls; the probe ended on a Lua stack overflow of its own at that point) saw 0 merged-A calls and 0 hits, and the same counters compiled into the C of the PC build over 40,000 passes of both paths (about 1.1 million calls) saw 0 merged-A calls and 0 centre stores with A not merged. This is a measurement of the played paths, not a proof for all play, so the history is modelled rather than declared unreachable. The cost is +68 bytes against `13cd8fc`.
The first attempt measured above also cost the zero-initialising copies: both of its second points were zeroed to define the unwritten stack, and the differing lines are in the scheduling and register choice throughout the sample loop (the asm keeps the two index pointers in `t6`/`t7`, the table base in `a3` and the step values in `s1`/`t8`; cc1 picks other registers throughout), not in one place, so no permuter run was started.
Equivalence by `pc_functest` `func_800346AC` (no callee): a model in the asm's instruction, load and store order over `ps1ram` with the stack image carried from call to call; 46 literal rows (complete images from a zero endpoint; separations on each axis and through the unsigned wrap, the limit on both sides, sphere touching / missing / overlapping, every merge value of A and B, the sample a wrong step would hit or miss, nine-bit sizes of the second points, the 32-bit wrap, the aliases of the two objects with each other, the link words, G and the flags); 5 sequences of 13 calls on one stack (a nonzero endpoint carried into a call that reads it, replaced by a later merged-A call, kept across a separated and a missing call, read twice; each step's image and the expected `keep` listed by hand); 32 flawed models (26 on the arithmetic and the order, 6 on the history: the endpoint zeroed at entry, which is the first attempt's C, cleared on a separated call, not kept on a miss, kept only once, w lost, z lost; each rejected by a row or a sequence step, the history ones only by the sequences); the whole of `ps1ram` and the scratchpad compared after every model and C run with 11 outside-the-windows stray-store controls and a restoration check; 30,000 seeded single cases and 20,000 seeded sequences of 2..4 calls (one in four starting from a random endpoint) with path counters (the endpoint written and read each above 150); 89,969 checks in all. The model and the C were also compared with the original's instructions run on a small R3000 interpreter written outside the repository (not committed) over every call of the test, 89,866 calls in 50,052 stack sequences: the memory image and the A1 slots after each call agreed on all (a run with the stack zeroed before each call disagreed on the sequences). Mutants of the C, capped as before (RLIMIT_AS 2 GiB, CPU 60 s, timeout 90 s, nice, output discarded, the source restored byte for byte and checked with cmp): 112 of the 117 earlier mutants apply (the other five are on the `& 0xFF000000` form that r1 rewrote as `(x >> 24) << 24`; the seven mask-rewrite mutants on the new form replace them), 101 rejected and 11 survivors; the 7 mask-rewrite mutants all rejected; 19 new ones on the `keep` loads and stores, 15 rejected and 4 survivors; 138 in all, 123 rejected, 15 survivors, all argued equivalent. The 11 earlier survivors: `fa` taken without the `(u16)` cast, a mask `0x700` whose bit 8 is shifted out, `9 >> mb` for mb 1..3 equal to `8 >> mb`, `>> 3` for the radius, which is not negative, a masked object address with bit 0 or 1 cleared (the asm's `lw`/`sw` would fault on a misaligned address, so no valid input), the add test on `0xFFFF00` (bits 8..15 cannot reach bit 31 after a shift of at most 15), the link-flag test also looking at bit 22 (an object address of 4 MiB or more is outside the 2 MiB of RAM), `>> 3` and the wrong second point in the first half's centre when B is not merged (t3 is 0 there, so the quotient is exact and the second point is multiplied by 0), and the removed compiler barrier before the first store, which `memcpy` through a `u8 *` already orders. The 4 new ones: `a1.w` loaded as 0 or from `keep[2]` (A's w endpoint is read only with the weight t1, which is 0 when A is not merged, and is overwritten when it is), `a1.x` through `(u16)` (the field is 16 bits), and `b1` loaded from `keep` (B's second point is multiplied by t3, which is 0 when B is not merged).

### func_8005BCE4 (`src/main/game_800485E4.c`): FUNCTIONAL after a 20 minute match attempt (m7-card-t8g)
556 bytes in the asm, 576 in the C (75 differing lines, score 3185 by `tools/diff.py func_8005BCE4 --nonmatching`; no permuter run). Builds the six primitives of a message window's background (two flat quads, four gradient quads) from the primitive buffer. The C is the asm's statement sequence (the colour table `D_80097F6C` indexed by six per entry, the gradient table at `0x80097F78` read through the three symbols `D_80097F79/7A/7B` the linker script has, the other address being no symbol), but cc1 does not strength-reduce the four-column gradient reads the way the original does (the asm keeps four running pointers `a2/a3/t1/t0` stepped by 4 and the slot pointer `a0` stepped by 4; the C keeps `i * 4` indexes and recomputes the slot address), so the loop is 20 bytes longer. Variants tried: separate-symbol arrays for the six-byte table (removed the relocation-name differences, not the loop shape), a `D_80097F7B[i * 4 - 3]` form (580 bytes), three heads for the pointer (`p`, `p + 0x18`, `p + 0x30`: register swaps `v0`/`a2`). Equivalence by `pc_functest` `func_8005BCE4` (71,867 checks; model `mp_bce4` in `src/pc/functest/mojiprim.h` in the asm's order of loads and stores, each image access its own statement: slot +0x98 loaded before +0x9C is stored (the pointer kept for the first length store), the allocated gradient pointer kept for that quad's length store, every other store through a slot word preceded by its own load of the pointer, and for the last gradient channel the source byte loaded before the destination pointer; 4 literal rows; 6,000 seeded cases with KSEG0/KSEG1 write pointers and entry numbers up to 255; an **alias sweep** of 3,000 cases (r2) that puts the write pointer over the colour and gradient tables, so that the function's own byte stores land on table bytes it reads later (random offsets plus directed cases that aim one store at a later source byte). Of the order differences of the r1 model only one can show in an image: when a source byte is loaded relative to the stores of the same primitive. Two extra flawed models that load a primitive's sources (the colour bytes, the gradient bytes) before its first store are rejected only by this sweep. Three of the others cannot change a result on ANY input, by address arithmetic (r3 re-argued them; the models still follow the asm): slot +0x98 loaded before or after the store to +0x9C (two different words), the gradient pointer kept for the length store instead of reloaded (the word was stored with that value just before), and the last gradient channel's source and destination loads in either order (no store between them). The survivor of the mutation set, the first write-pointer advance 0x18 to 0x1C, is equivalent for the same kind of reason: the scratchpad word is stored again by the next statement and nothing can read it in between (a store to the slot is in RAM, the write pointer in the scratchpad). The slot-pointer RELOADS were argued away in r2 with 'a primitive over a slot's own pointer word makes a wild pointer'; **that was wrong** (r3, the review of r2): it holds for every word that carries a length or a code byte on top (all flat-quad words, and the gradient quad's tag and +4 words), but a gradient quad writes only the low three bytes of its intensity words (+0xC, +0x14, +0x1C), so a slot pointer word that lies there keeps its top byte and gets a new low byte at the first channel store; the asm loads the pointer again for each channel store and stores the other two channels to the new place. The **overlay sweep** (r3, r4: 6,000 write pointers over the five slots, byte-granular for a quarter of them, 5,775 valid runs (t8h r2), 3,001 directed at the slot's pointer words and the three intensity words of each gradient quad, 2,915 of those valid) keeps only the valid runs and checks the C against the model on them. **Valid** (r4, after the review of r3 found a misaligned run accepted): the model stays in the windows, dereferences KSEG0/KSEG1 pointers only and performs no misaligned halfword or word access (`sf_align` in `screenfix.h`, an address error on the R3000; byte accesses are unrestricted, and this function stores bytes only, so its write pointer may be any byte). The flawed model that keeps the gradient quad's pointer (15) differs on valid runs and is rejected. **Pin audit (r4)**: flawed 16 and 17 (a flat quad's pointer kept across its colour stores), 18 (+0x98 loaded late), 19 (the gradient pointer reloaded) and 20 (the last channel's loads swapped) are pinned equal on every valid run, and a model-only audit of 400,000 cases (312,093 valid, 200,501 directed at byte j of a slot pointer word by byte d of primitive t, 124,017 of those valid, the colour and gradient tables seeded with bytes that keep or move a pointer) shows 0 separations for each of them and 39,007 for 15; the test fails if one appears. The argument: 18, 19, 20 have no store between the two placements of the load that can reach the word it reads (a store to the neighbouring aligned word, nothing, nothing); 16 and 17: the stores before the colour loop are byte +3 := 5 and byte +7 := 0x28 (then `|= 2`) through the pointer, which on a pointer word byte j = 3 puts 5 in the top byte and for j = 1, 2 leaves the page or the segment (an invalid run), so only j = 0 is a valid run and then it only replaces the pointer's LOW byte by 5 or 0x28 (the pointer moves inside its 256-byte page); a later store through the moved pointer reaches the word only if the word's low byte is 8..12 or 0x2B..0x2F, and the six slot pointer words are at low bytes 0x50, 0x14, 0xD8, 0x9C, 0x60 (+0x98) and +4 each. The audit is evidence for that arithmetic, not a proof.
The earlier r3 text for these pins said 'pinned equal on every valid run' on the strength of the unaligned-blind filter and the 4-aligned write pointer of the sweep; r4 reran it on the width-aware filter with byte-granular write pointers, and the claim stands. A hand-derived row (slot 0, write pointer r + 0x64) checks the moved pointer: after the first channel store of column 1 the pointer word r + 0xA0 is 0x800BB730 and the other two channels are at +0xD and +0xE of the quad there; the same with the intensity 0x31 (t8h r2, `overlay_literal_odd`) makes the pointer ODD (0x800BB731) and the following byte stores land at odd addresses: the C stores bytes through `MOJI_PB` (no primitive struct is formed), so that run is defined in every build and the sanitizer build tests it like the normal one. 14 + 6 flawed models; 26 mutants, 25 killed, the one survivor equivalent (rerun in r4: 26 mutants, 25 killed, the same survivor; t8h r2: 32 mutants of the byte-lvalue C, 29 killed, 3 equivalent survivors); 943,986 checks).

### func_8005ACA8 (`src/main/game_800485E4.c`): FUNCTIONAL-first (user, 2026-10-08), m7-card-t8g
1,964 bytes in the asm, 1,968 in the C (76 differing lines, score 1725 by `tools/diff.py func_8005ACA8 --nonmatching`; one short match attempt of about 20 minutes, no permuter run). The message-window background MojiDrawFn: rebuilds two corner halfwords, calls `func_8005BCE4`, stores 48 vertex halfwords (`slot->x/y` plus the corner array, minus/plus one pixel), links the six primitives into the layer's ordering-table entry and takes two `DR_MODE` packets (`SetDrawMode` with texture page 0x3C0/0x100). The C already reaches the asm's instruction count within 4 bytes; what differs is the frame (0x38 against 0x30: one more saved register, `s5` for the second `DR_MODE`'s pointer, because the original keeps the two masks `0xFFFFFF` and `0xFF000000` and the scratchpad pointer in `s2/s3/s4`) and the register use around the display-buffer pointer (the original loads the value of `D_80098934` once into `t0` ahead of the first link and reuses it; cc1 keeps the address of `D_80098934` in the saved register `s4` and loads through it per link, which shifts every saved register by one). Equivalence by `pc_functest` `func_8005ACA8` (157,519 checks; model from the asm in its load/store order with the 48 vertex rows extracted from the asm. r2 rewrote it with the asm's lifetimes, each image access its own statement: the cell-count byte (+0x7E) loaded twice and the end-index byte (+0x7C) once, kept for the table lookup; the display-buffer pointer `D_80098934` loaded at the last gradient vertex, between its corner halfword and its slot-pointer load, kept through the four gradient links and the first flat quad's link, and reloaded after each `SetDrawMode`; a slot-pointer link as the asm does it (layer, slot pointer, tag word, entry, store the tag; then the layer and the slot pointer and the entry again, store the entry), no address cached across the tag store; a DR_MODE link (tag word, layer, buffer pointer reloaded, entry, store tag; layer, entry, store entry). 2 literal rows hand-derived including 16-bit wrap, a negative layer and KSEG1 pointers; 5,000 seeded cases; **two alias sweeps** (r2), 1,500 cases each, the overlaps within RAM that the function can make with valid pointers: (B) the buffer pointer variable sits where a link's ordering-table entry is, so the first link's entry store replaces it (the later links of the first stretch keep the old pointer, the ones after a `SetDrawMode` load the new one); (D) a DR_MODE lies over the slot's own layer word, so its tag store changes the layer byte between the two layer loads of one link. 27 flawed models: the 24 of r1 and three of the load order (the pointer loaded again for every link, the first layer load kept for the entry store, no reload after `SetDrawMode`), the last three rejected only by the alias sweeps. **r3 corrections (the review of r2).** (1) The reload after the *second* `SetDrawMode` is NOT unobservable: with the write pointer and the buffer pointer both 0x80098848, layer 31 and the end index and its table entry 0, the ordering-table entry is the variable itself (0x80098848 + 0x70 + 4 * 31 = 0x80098934); the eight packets end below it; the variable is P through the first five links, P + 0xC0 after the first DR_MODE link, P + 0x18 after the second flat quad's link, so the second DR_MODE's reload selects the entry at 0x8009894C while the mutant `o2` (no reload) keeps 0x80098934 and leaves 0x80098914 in the variable instead of 0x80098860. `alias_e_literal` runs that case with absolute expectations, `alias_e_sweep` all 87 layers (27..113) x the four KSEG0/KSEG1 forms of the two pointers, and the flawed model 16 (no reload after the second `SetDrawMode`, only that one) and `o2` are rejected by it. (2) The end-index byte kept needs no test: the only store between its load and a reload would be the halfword store at +0x94, a different address from +0x7C on every input. (3) The slot-pointer reloads: wrong as in the builder entry; the **overlay sweeps** (r3) keep the valid runs of three families: R, a write pointer anywhere over the slot (r + 0x40 .. 0xFC); V, a vertex word of primitive t on its own pointer word, the corner halfword that feeds the store on the pointer's low half set so that the new pointer is 4..0x180 bytes away (a vertex halfword stores an arbitrary value, so the pointer stays valid, and the asm stores the next vertex to the NEW place); D2, a primitive's tag word on the slot's layer word (r + 0x3C), so that the link's tag store changes the layer between the two layer loads of a SLOT link (sweep D covered the DR_MODE links only). Flawed models 17 (the primitive pointer kept for its eight vertex stores, rejected by V), 19 (a slot link keeps its first layer, rejected by D2) and 20 (a DR_MODE link keeps its first layer, rejected by D) differ on valid runs. **18 (the second pointer load of a slot link skipped) was NOT pinned (r4: the review of r3 found the valid run; the r3 text above is withdrawn):** the earlier length and code stores of the builder do not stop the pointer from pointing at itself later, because a *vertex* store can make it: with slot 1 (r = 0x800BB77C), the write pointer 0x800BB80C (r + 0x90), the buffer pointer 0x80140000, the entry 0x80140070 = 0x00123456 and the halfword +0x88 = 0xB814, the first flat quad starts at r + 0x90, its x0 store (+8) lands on its own pointer word (r + 0x98) and replaces its low half with 0xB814, so the pointer is its own address 0x800BB814; at that quad's link the tag store changes the word to 0x800BB8A8 and the asm's second pointer load sees it, while 18 keeps 0x800BB814; the first DR_MODE tag at 0x800BB8CC ends 0x020BB8A8 in the asm and 0x020BB814 in 18. `self_ptr_directed` runs that case (absolute expectations on the three words, the model run valid, the C equal, 18 differs), sweep V has a self-pointer mode for about half of its cases (one selector bit; 1,556 of 3,000 measured; the corner halfword set to the pointer word's low half), and family S enumerates every self-pointer shape (t x which vertex x which pointer word, 1,920 cases). Flawed 18 is rejected by all three (and by family S2, below). **Limit, stated plainly:** the random sweeps find valid self-pointer runs that separate 18 for link t = 0 (the first flat quad) only. Family S2 (any primitive's vertex pair on any link's pointer word, both halves set, 8,640 cases) prints its valid runs per link: 60, 2, 1, 1, 60, 120 for t = 0..5, and only t = 0 separates 18 (a self-pointer on a gradient link needs a gradient quad's vertex word on the pointer word, and the six pointer words lie under the gradient quads' vertex and intensity words, which damage the other pointers; with random fills the run is almost never valid). That was not a proof, and the review of r4 found a valid separator for the LAST gradient link G4#5 (the slot word +0xAC) by a table-aware construction: slot 0, zeroed windows, the write pointer 0x800BB72C, the buffer pointer 0x80140000, the entry 0x80140070 = 0x000BB700, the slot halfwords +0x88 = 0xB765 and +0x8A = 0x800C, the colour table byte +4 = 0xBB. The first gradient quad (0x800BB75C) has its x0/y0 vertex word on 0x800BB764 (the slot word +0xAC) and rebuilds it as its own address; G4#5's tag store then makes it 0x800BB7A4, the asm's second pointer load sees that, the entry becomes 0x000BB7A4 and the first flat quad's tag word at 0x800BB72C ends 0x050BB7A4 (a link that keeps its first pointer leaves 0x050BB764); the scratchpad pointer ends 0x800BB804 in both. `self_ptr_g4_5_directed` runs it in all four KSEG0/KSEG1 forms with absolute expectations (the model a valid run for the asm and for both flawed models), flawed 23 (18 for that link alone) and the production mutant that caches only G4#5's pointer are rejected by it. So the production mutants that cache ALL the links' pointers (killed) and those for the first flat quad (`self_ptr_directed`) and G4#5 (`self_ptr_g4_5_directed`) alone are killed, while the single-link mutants for G4#2, G4#3, G4#4 and the second flat quad (`o4` F4#1) SURVIVE: the review's table-aware probe (111,142 valid cases) found no separator for them either. That is a coverage limit of the search, not an equivalence proof. The reviewer's second finding: the valid-run filter accepted a misaligned halfword or word access (the same case with +0x88 = 0xB815 makes the pointer 0x800BB815 and the next `sh` an address error): r4 tracks width-specific alignment before the accesses are split into bytes (byte accesses unrestricted) and every overlay sweep was rerun: valid runs (r5, after the G4#5 case; the random streams shift with every added case) R 1,193 of 3,000, V 131 of 3,000 (75 of 1,556 self-pointer), D2 1,006 of 3,000, S 82 of 1,920. (4) The mutant `o3` (the second reload moved before the second `SetDrawMode`) survives and is equivalent: the packet written by `SetDrawMode` is the only store in between, and it changes the variable only if the DR_MODE lies over it, where an aligned packet writes the length byte (+3), the code word 0xE100001F (+4) or zero (+8) over it, so a reload after it reads 0x02xxxxxx, 0xE100001F or 0, none a KSEG0/KSEG1 pointer (an invalid run; `alias_e2` runs the three placements: the asm's model leaves the windows rule, the flawed model 21 stays inside it). r4 audited that claim by running flawed 21 beside the asm's model over every family of the test (alias B, D, E, overlay R, V, D2, S): 8,759 valid runs, 0 separations (`pin_audit_21`; the test fails on one). **Found by the r4 audit and fixed in the C:** the asm loads the buffer pointer `D_80098934` BEFORE the store of the last gradient vertex's y3 (the load sits between y3's two halfword loads and its slot-pointer load); the C loaded it after the store. A primitive whose last word is the variable (write pointer 0x80098878, slot corner +0xB4 = 0xFFFF so that x3 is 0, quad[7] = 0x8014: y3 = 0x8015 replaces the variable's high half) makes the asm keep the old pointer for the first five links; `buffer_load_directed` runs it in all four KSEG0/KSEG1 forms with absolute expectations, flawed 22 (the C's old order) is rejected and the mutant `o5` (the old order back in the C) is killed. 45 capped mutants of the C (35 of r1, `o1`, `o2`, `o3`, six `o4` single-link pointer caches, `o5`), **40 killed** (r5: the `o4` G4#5 cache is now killed by `self_ptr_g4_5_directed`); the survivors are `o3` (equivalent, audited above) and the four `o4` single-link caches G4#2, G4#3, G4#4, F4#1 (not equivalent-proved: no valid run found); 645,885 checks.)

### func_80054E54 (`src/main/game_800485E4.c`): FUNCTIONAL-first (m7-card-t8h)
1,200 bytes in the asm, 1,224 in the C (66 differing lines, score 3662 by `tools/diff.py func_80054E54 --nonmatching`; one short match attempt, no permuter run; FUNCTIONAL-first for a function over 1,000 bytes). A MojiCmdFn, the choice-list command (`0xE8`/`0xE9`/`0xEA` scripts): on the first entry it takes the cursor from the script byte or from one of the three remembered cursors `b79/b7A/b7B` (flag `0x8000` from bit 0x80), then counts down `cnt`, tests the pad words `hBA` (cross `0x4000`, triangle `0x1000` with flag `0x8000`, start `0x08` in game state 4), plays sound 0x82/0x83 through `func_8001A008`, and either runs one of the four `0xEA` handlers (`func_80060F84`, `64`, `144`, `224`) or applies the chosen entry: `D_80098A58` gets the cursor (the `0xE8` type through the signed byte table `D_800BE2F8`), the byte target at `+0x74` gets 0xED, the next script comes from `D_8008CACC` or the table behind `+0x44`. The differences are cc1's register and branch layout (it keeps `p`/`sel` in saved registers, the asm reloads); behaviour is the asm's order, which matters here because the byte target `+0x74` may lie on the slot, the script position or the globals. Equivalence by `pc_functest` `func_80054E54` (306,212 checks): a model transcribed from the asm with every load and store in order and the asm's registers as separate temporaries (the script byte of the first entry loaded after the flag/count stores; the position and the cursor loaded after the byte target's store; the sound queue's write end loaded again after the first store); ~35 hand-derived literal rows (every branch, the three remembered cursors, the early return, cross/triangle/start, the four handlers and the unknown cursor, E8 with cursors -2, 0x85, the table behind `+0x44`, the queue full, the byte target over the position's low byte, the cursor, the write end), 6,000 seeded cases in five families (plain, byte target over the slot and globals, script position over the slot, write end over the queue's neighbours and the globals, table pointer into the slot), the callee stubs run in a forked child (`MML_PC_MISSING=log`), complete images of `ps1ram` and the scratchpad through `sf_diff` with the stray-byte controls, and 24 flawed models rejected by the rows or the sweep (the sweep first tries 500 cases per flawed model and 4,000 if none differs). Validity filter: windows, KSEG0/KSEG1 pointers and width-specific alignment (`sf_align`, the r4 rule); the table pointer's index is kept even and in the window. Fixture notes: the byte target on the position's low byte moves the position within its 256-byte page (`0x801301ED` for the row), and the clear of the low byte of `D_80098A58` has its own row (bits 8..15 survive; a row with a pre-image of 0x5A10). Mutation (caps: 2 GiB, CPU 150 s, timeout 170 s because the test takes about 45 s; source restored): 42 mutants of the C, 41 killed; the survivor (`b71 = p[1] & 0x3F` widened to `0x7F`) is equivalent, because bit 6 is clear on the branch that reaches it.

### func_8001FE38 (`src/main/game_8001F23C.c`): FUNCTIONAL-first (m7-card-t8h)
1,348 bytes in the asm; no match attempt beyond a look at the shape (over 1,000 bytes: FUNCTIONAL-first; two jump-table switches, a variadic walk and a callee whose result feeds the cursor). The debug-text formatter: it appends a record to the buffer at `D_800BEAD8` through the cursor `D_8009893C`: four header bytes from `arg0`, the format text with `%` conversions and `$` escapes, a 0 byte. It does nothing when `D_80098A58 & 0x400000`, `D_80098824 != 0`, `D_800987D4` is set and differs from `D_800987DC` (signed bytes), or the cursor is not below `D_800BEF88`. Conversions: flags `- + space 0` (one at most, they set `0x80000000`, `0x2B0`, `0x200`, `0x40000000`), width digits or `*`, `l`, then `x X d i u o b` through `func_800207F8(flags, value, cursor, width)` (an asm function; the cursor advances by its result), `c`, `s` (a PS1 address, the width counting down, the cursor stepping back over the copied 0 and spaces filling the width); `$$` is `$`, `$` + a character `0x41..0x5C` is that character + `0x3E`, any other `$` is dropped.
**Varargs.** Every variadic argument the game passes is one 32-bit word (an int or a PS1 address, `PS1_A`). `include/vararg.h`: on the PC the host's `<stdarg.h>` through `pc_va_s32` (`src/pc/runtime/vararg.c`: the lint's C parser cannot read `va_arg(ap, TYPE)` in a game unit); on the PS1 side (`NON_MATCHING` under cc1 2.7.2, which has no `<stdarg.h>`) an R3000 walk from the last named parameter's home slot. `include/debugtext.h` declares the function for its callers (`func_80055688` calls it with `D_80097F60`).
**Order that matters (and the C keeps it).** The cursor is stored before each byte; the cursor may point at its own variable (the byte then lands in the variable), at the format string (the first format byte is read after the four header stores) or at a `%s` source; after the number callee the cursor is loaded again (the callee may have written over it). `PS1_ORDER()` stands between the named-global stores and the `PS1_P` stores.
**Test** (`src/pc/functest/func_8001FE38.c`, 200,692 checks, ~30 s): `func_800207F8` is replaced by a test double through the linker (`-Wl,--wrap=func_800207F8` in `linkfunctest`, `tools/pc/configure_pc.py`): it records its four arguments, returns the next value of a script and writes that many bytes `0x30+i` at its buffer argument (so a row can put the digits over the cursor variable). 49 hand-derived rows (each a complete expected image of the windows and the callee's calls, worked out from the asm, the model and the C both reproduce them: every gate, the header, every flag, width, `*`, `l`, each conversion, `%s` with padding/cut/empty, `$` forms, the cursor over its own variable with `c`/`s`/the callee, the format under the header, past the bound), the model `model()` transcribed from the asm (registers, labels, load/store order), 24 flawed models (all rejected by the rows and by the sweep), a seeded sweep in six families (plain, the format over the buffer, the cursor over its variable, the cursor over the globals, `%s` sources over the buffer and the cursor, the cursor at the buffer's end; cases kept only when the model's run stays in the windows with aligned halfword/word accesses and ends within a step bound: valid 2229/2432, 652/855, 466/737, 533/601, 722/751, 597/624), coverage counters (each branch seen), collateral-store controls in the buffer window, the globals and the scratchpad. NOT COVERED: the real `func_800207F8` (its digits, padding and sign are its own function's test).
Mutation (caps: 2 GiB, CPU 150 s, timeout 170 s; source restored byte for byte): 76 mutants of the C, 73 killed; the three survivors are equivalent: `flags &= 0x7FFFFFFE` for `0x7FFFFFFF` and `0xF7FFF00E` for `0xF7FFF00F` (bit 0 of the flags is never set: the flag letters set only bits 31, 30, 9, 7, 5, 4) and the variadic read moved before the cursor load (it reads the argument area, not the image). A first run left `'%:'` alive (`c - 0x30 < 0xB`); rows for `:` and `/` killed it.
