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

### func_80017860 (`src/main/game_80017618.c`, 0xC bytes)

A single trap instruction, then the return with its filler slot: no arguments, no data. No C
construct found that makes cc1 emit it. An inline-asm statement with the instruction spelled out does not get through
maspsx (it rejects the two-operand form); a raw instruction word in an inline-asm statement matches byte-for-byte, but
that is not decompiled code (the PC build cannot use it), so it was not kept. Keep as `INCLUDE_ASM`; a proper
translation needs the origin of this trap (an abort-style stub) identified.

### func_800176A4 (`src/main/game_80017618.c`, 0x38 bytes)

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

Counterpart of `func_800176A4` (same file; see that entry) for blocks of 8 words (32 bytes). The original loads all 8 words
into 8 temporaries, stores all 8, then advances the pointers and the count like `func_800176A4`. A 32-byte struct
assignment (`Block32 *`, `*dst++ = *src++`) gives two groups of four loads and stores with pointer copies in front (22
differing lines, 96 bytes against 88), so a single group of eight is not what cc1's block move produces; eight explicit
local temporaries with indexed loads and stores gave 28 differing lines (116 bytes). The permuter was not run on this
function (it would repeat the `func_800176A4` search). Keep as `INCLUDE_ASM`.

### func_8001B89C (`src/main/game_80017618.c`, 0x2B0 bytes)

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
FUNCTIONAL (`#ifdef NON_MATCHING` C, `INCLUDE_ASM` in the `#else`; equivalence by `make nonmatching-check` until the boot-rung RAM compare
exists); these parked ones can follow once their C is written against the landed declarations.
The thread functions use kernel prototypes and addresses not committed either: `OpenTh(void (*)(void), u32 sp, u32 gp)`,
`CloseTh(s32)` in `include/psyq/libapi.h` and `THREAD_ROUTINES` 0x801F8000, `THREAD_SLOTS` 0x801F8100, `THREAD_SLOTS_LAST_BYTE`
0x801F82FF, `THREAD_CURRENT` 0x801F8300, `THREAD_STACKS` 0x801FEC00, `BIOS_BLOCKS` 0x100, `BIOS_TCB_PTR` 0x110 in
`include/memmap.h` (the thread slot is `ThreadSlot`, 0x80 bytes: state at +0, a countdown halfword, handle +8, sp +0x10, gp +0x44,
restore byte +0x70; those types are already in `src/main/game.c`). Add them in the commit that lands the first of these functions.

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
  not an unsized-extern case at all. The native-pointer external `D_80098938` of `func_8001A110` is an acknowledged PC issue, not a new lint site.
- `func_80011F04` (keep, note): the pad/display objects, their interior aliases and the sine/cosine tables have aggregate/array evidence.
  The function mixes gp-relative `D_80098A8C` with absolute objects (the earlier d1trial recorded this), so a whole-function `-G0` cannot
  explain it. The models of `D_800D9B00`, `D_80098824`, `D_80098864` and `D_80098934` (sizes, extents) are **provisional**, not established.
- `func_80012E98` (keep, note): `D_801F8300` is the resident thread-slot address word, beyond the small-data window; its role is a fixed resident
  address, not a discovered array.
- `func_800120A8`, `func_8001215C` (keep): two real display-buffer records; the interior `.draw` alias and the backward offset are PS1 layout.
- `func_800121AC`, `func_80012298`, `func_800122D0`, `func_80012350` (keep): typed pad records, accessed through record pointers; no
  scalar-extern flag dodge.
- `func_80012938`, `func_80012F78` (keep): scalar stores are gp-relative. `func_80012F78` has a PC blocker (entry below).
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

### func_80012F78 (`src/main/game.c`): PC blocker, not a matching problem
MATCHING on the PS1 (byte-identical). The store of the thread routine `D_80098158 = PS1_A(fn)` is a **code address**, and on the PC build
`ps1_from_host` accepts only RAM/scratchpad data pointers (or null): the native functions its callers pass (`func_80013420`, `func_800155A4`, and
the stage code) lie outside those ranges, so it aborts before the thread switch. Registering the functions in `pc_ps1_fn` does not help: that is
the forward map (PS1 address to native function), this is the inverse. Required: a native-function-to-PS1-address operation (`pc_ps1_fn_addr`,
M7 study G.1, risk R4) routed through at this store, tested with the forward and inverse mapping. `ps1_from_host` must not be made to accept host
code pointers or truncate them. The source carries a `TODO(R4, M7 study G.1)` comment at the store. The tier stays MATCHING (it describes the
PS1 code); it is not FUNCTIONAL (that would need an equivalence test and would not remove this defect). Not runnable boot code until the store is routed.

### func_80011C90 (`src/main/game.c`, 0x274 bytes)
The main loop (init, then per frame: wait for the vsync count, `VSync`/`DrawSync`/`ResetGraph`, `PutDispEnv`/`PutDrawEnv`, flip the
display buffer index in scratchpad byte 0, `ClearOTagR` the four tables, load the per-scene word into scratchpad 0x70, run the
frame callbacks, `break 1,0` when the debug flag is set, bump the frame halfword at scratchpad 2). Best: **14 differing lines** (score 570
after the permuter found `do { PutDispEnv(...); } while (0);`; 628 against 620 bytes). What stays: (1) the wait loop: the target loads the scratchpad
byte before the loop and reloads the count inside (`lbu` outside, `lui/lw` in the loop, branch back to the `lui`). Without `volatile` cc1 hoists the count
load and the loop becomes a self-branch; with `volatile` the count's address is hoisted into a register too (the same "plain scalar" problem as
`func_800123FC`, so it is probably the same compiler-flag question, not a source form); (2) the scratchpad base registers
are built after `func_80011F04` in the target and at the function entry in ours; (3) `li a0,1` for `VSync` sits before the `lui at/sw` of the count clear in the target.
Declarations of the best C (reconstructed from the code's use after the trial source was lost; types are unverified, only the
`[]`-versus-scalar choice matters to the addressing). The score and line counts above are **historical** for the trial source, not re-measured
with these declarations:
```c
extern volatile s32 Frame_vsync_count[]; /* trial: unsized, read as [0]; the loop needs it volatile (the func_800123FC problem) */
extern s32 D_800D9BCC[], D_800D9BD0[];   /* two words set from VSync(1) */
extern s32 D_80098A90;                   /* gp-relative scalar */
extern s32 D_80098810[];
extern s32 D_80097864;                   /* the debug flag; at gp itself */
extern u32 D_800806EC[];                 /* per-scene word table, rows of 8 bytes */
extern u32 D_800A4D40[], D_8009BF88[], D_8009AE48[]; /* ordering tables, ClearOTagR'd */
/* D_80098934 (u32[]), D_800C0C48 (GameDB[]), D_80098A8C, D_80098864 are the declarations in src/main/game.c */

void func_80011C90(void) {
    GameDB *db;
    u32 *row;
    s32 buf;
    u32 lim;
    u8 *sp1;
    u8 *sp0;

    __main();
    if (D_80097864 == 0) {
        func_80012938();
    }
    func_80011F04();
    func_80012E10(0, func_800131FC);
    sp1 = (u8 *)MEMMAP_PTR(SCRATCHPAD(1));
    sp0 = (u8 *)MEMMAP_PTR(SCRATCHPAD(0));
    for (;;) {
        lim = *sp1;
        do {
        } while (Frame_vsync_count[0] < lim);
        Frame_vsync_count[0] = 0;
        D_800D9BCC[0] = D_800D9BD0[0] = VSync(1);
        D_80098A90 = DrawSync(1);
        DrawSync(0);
        ResetGraph(1);
        if (D_80098A8C == 0) {
            do { PutDispEnv(PS1_P(GameDB, D_80098934[0])); } while (0);
            PutDrawEnv(&PS1_P(GameDB, D_80098934[0])->draw);
        }
        func_80017734();
        if (D_80098810[0] == 0) {
            DrawOTag(&PS1_P(GameDB, D_80098934[0])->ot[7]);
        }
        func_80012298();
        buf = *sp0 ^ 1;
        db = &D_800C0C48[buf];
        *sp0 = buf;
        D_80098934[0] = PS1_A(db);
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x3C)) = PS1_A(D_800A4D40 + (buf << 12));
        ClearOTagR(db->ot, 8);
        ClearOTagR(D_800A4D40 + (*sp0 << 12), 0x1000);
        ClearOTagR(D_8009BF88 + (*sp0 << 9), 0x200);
        ClearOTagR(D_8009AE48 + (*sp0 << 9), 0x200);
        row = (u32 *)((u8 *)D_800806EC + D_80098864[0] * 8);
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = row[*sp0];
        func_80012C80();
        func_8001A110();
        func_8001C95C();
        func_800203A8();
        func_80053B40();
        func_80064060();
        DrawSync(0);
        func_80017B24();
        func_800178FC();
        if (D_80097864 != 0) {
            /* debug trap: the original executes a break with codes 1,0 (no C form committed; an unimplemented stub on the PC) */
        }
        *(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) += 1;
    }
}
```

### func_80012BC4, func_80012E10, func_80012C80 (`src/main/game.c`, thread set-up, open and scheduler)
`func_80012BC4` initialises the four thread slots (state, sp from `THREAD_STACKS` + 0x400 each, gp from the BIOS thread-control block, `tcb`
from the BIOS block table, `sr` 0x40000404) and copies the nine routine words, then points the running-slot word at slot 0. `func_80012E10(idx, fn)`
opens a thread for a slot (handle from `OpenTh(fn, slot sp, slot gp)` under a critical section, state 2). `func_80012C80` is the scheduler pass
over the four slots (state 1 counts a halfword down, 2/4/0x7F run `ChangeTh`; a restore byte resets the callbacks; a debug word reopens the thread with the callback address stored at
0x80098158, a **code address stored with `PS1_A`, which aborts on the PC runtime until the callback survey (R4) has a rule for it**).
`func_80012E10`: 3 differing lines, the operand order of the `OpenTh` arguments (the slot's sp and gp loads). `func_80012C80`: 8 lines.
`func_80012BC4`: the register assignment of the first loop; the best C is below. The permuter ran on `func_80012E10` and `func_80012C80` without a zero.
```c
extern u32 D_80080870[]; /* the nine thread routine addresses (code addresses, copied verbatim) */

void func_80012BC4(void) {
    ThreadSlot *slot = (ThreadSlot *)MEMMAP_PTR(THREAD_SLOTS);
    u32 *dst;
    s32 i;
    u32 stack = THREAD_STACKS;
    u32 off = 0xC0;
    BiosBlocks *blocks = (BiosBlocks *)MEMMAP_PTR(BIOS_BLOCKS);
    u32 gp = PS1_P(Tcb, *(u32 *)MEMMAP_PTR(BIOS_TCB_PTR))->gp;

    for (i = 0; i < 4; i++) {
        slot->state = 0;
        slot->sp = stack;
        stack += 0x400;
        slot->gp = gp;
        slot->tcb = blocks->tcb + off;
        off += 0xC0;
        PS1_P(Tcb, slot->tcb)->sr = 0x40000404;
        slot->restore = 0;
        slot++;
    }
    dst = (u32 *)MEMMAP_PTR(THREAD_ROUTINES);
    for (i = 0; i < 9; i++) {
        *dst++ = D_80080870[i];
    }
    D_801F8300[0] = THREAD_SLOTS;
}
```
```c
extern u8 D_801F8108[], D_801F8110[], D_801F8144[]; /* a slot's handle, sp and gp; incomplete arrays keep absolute addressing */

void func_80012E10(s32 idx, void (*fn)(void)) {
    ThreadSlot *slot;
    s32 off;

    EnterCriticalSection();
    off = idx << 7;
    slot = (ThreadSlot *)((u8 *)MEMMAP_PTR(THREAD_SLOTS) + off);
    *(s32 *)(off + D_801F8108) = OpenTh(fn, *(u32 *)(off + D_801F8110), *(u32 *)(off + D_801F8144));
    ExitCriticalSection();
    slot->state = 2;
}
```
```c
s32 func_800123FC(void);

/* One pass of the scheduler over the four slots: run each one that is ready or whose wait is over. */
#define SLOT_NOW() PS1_P(ThreadSlot, *curp)

void func_80012C80(void) {
    u32 *curp = (u32 *)MEMMAP_PTR(THREAD_CURRENT);

    D_801F8300[0] = THREAD_SLOTS;
    do {
        {
            ThreadSlot *cur = PS1_P(ThreadSlot, D_801F8300[0]);

            switch (cur->state) {
            case 1:
                cur->val--;
                if ((s16)cur->val != 0) {
                    goto next;
                }
                break;
            case 2:
            case 4:
            case 0x7F:
                break;
            default:
                goto next;
            }
        }
        if (SLOT_NOW()->restore != 0) {
            StopCallback();
        }
        {
            ThreadSlot *cur = SLOT_NOW();

            cur->state = 0x7F;
            ChangeTh(cur->handle);
        }
        if (SLOT_NOW()->restore != 0) {
            ResetCallback();
            VSyncCallback(func_800123FC);
            SLOT_NOW()->restore = 0;
        }
        if (D_800979D8 != 0) {
            D_800979D8 = 0;
            EnterCriticalSection();
            CloseTh(SLOT_NOW()->handle);
            SLOT_NOW()->handle = OpenTh(PS1_FN(void, D_80098158), SLOT_NOW()->sp, SLOT_NOW()->gp);
            ExitCriticalSection();
        }
    next:
        *curp += sizeof(ThreadSlot);
    } while (*curp <= THREAD_SLOTS_LAST_BYTE);
}
```

### func_800131FC (`src/main/game.c`, 0x70 bytes)
The task thread's body: clear two bytes, then loop forever dispatching `D_80080894[state]` with the record and calling `func_80012E98(1)` (yield).
Near-match (a few lines of register assignment and loop shape in the last build; not re-measured when it was parked). A `PS1_FN` call through a
code-address table, so no lint site.
```c
typedef void StateFn(s8 *rec);
extern s8 D_80098B1C[], D_80098B1D[];
extern u32 D_80080894[];

void func_800131FC(void) {
    D_80098B1C[0] = 0;
    D_80098B1D[0] = 0;
    for (;;) {
        PS1_FN(StateFn, D_80080894[D_80098B1C[0]])(D_80098B1C);
        func_80012E98(1);
    }
}
```

### func_8001326C (`src/main/game.c`, 0x16C bytes)
The task 0 entry step (the first-stage start): `SetDispMask(1)`, two TILE and DR_MODE packets set up in a loop, then the clears and the
`Cd_enqueue_6(0x1D)` and a number of `Game_work` fields. 9 differing lines: the original steps the loop through a pointer biased by +0xE
(the TILE fields are written relative to it), ours uses the plain element pointer; not reached by the forms tried (index, pointer, biased pointer cast).
```c
extern DR_MODE D_80098A10[]; /* two draw-mode packets, then the two TILEs below; incomplete arrays keep absolute addressing */
extern TILE D_80098A28[];
extern s32 D_800C1B20[], D_800C1B24[];
extern s16 D_800C1B28[], D_800C1B2A[], D_800C1B80[], D_800C1B82[], D_800C1B84[], D_800C1B86[];
extern u8 D_800C1B64[], D_800C1B65[], D_800C1B68[], D_800C1B69[], D_800C1B6B[];
void func_80063EF0(void);
void func_80053788(void);
void func_800665E8(void);
void Cd_enqueue_6(s32 arg0);

void func_8001326C(u8 *arg0) {
    u32 i;
    TILE *t = D_80098A28;

    SetDispMask(1);
    for (i = 0; i < 2; i++, t++) {
        setlen(t, 3);
        setcode(t, 0x62);
        t->w = 0x140;
        t->x0 = 0;
        t->y0 = 0;
        t->h = 0xF0;
        SetDrawMode(&D_80098A10[i], 0, 0, GetTPage(2, 2, 0, 0), 0);
    }
    func_80063EF0();
    func_80053788();
    func_800665E8();
    Cd_enqueue_6(0x1D);
    D_800C1B6B[0] = 1;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74)) = 0;
    D_800C1B20[0] = 0;
    D_800C1B24[0] = 0;
    D_800C1B28[0] = 0;
    D_800C1B2A[0] = 0;
    D_800C1B64[0] = 0;
    D_800C1B65[0] = 0;
    D_800C1B68[0] = 0;
    D_800C1B69[0] = 0;
    D_800C1B80[0] = -1;
    D_800C1B82[0] = -1;
    D_800C1B84[0] = -1;
    D_800C1B86[0] = -1;
    arg0[0]++;
}
```

### func_8001F798 (`src/main/game_8001F23C.c`, 0x88 bytes)
The per-stage copy of halfwords (a count, a source and a destination, three symbols each indexed by stage * 3). The loop shape and an 8-byte frame
(unused locals) were tried in several forms (`StageCopy` struct array, three arrays with `stage * 3`, with and without a dummy `u8 pad[8]`); none
matched the frame and the load order. `func_8001F740` (committed) calls it with the stage byte.

### func_800664BC (`src/main/game_80064060.c`, 0x12C bytes)
Resets the Game_work fields to the start state (about 25 stores through separate absolute symbols) and picks the byte at `D_800C3570` (0xFF or 2 by
`Game_stage` and a flag bit). Best: **11 differing lines** with the C below (score 110; the permuter reached score 10 only through a behaviour-preserving
`new_var = 0` rewrite of the constant stores, which is not worth committing): the flag byte (`D_800C1B92`) must be loaded before the clear stores
and the `D_800C3558` pointer sits in `v1` with the loaded byte in `v0` in the target; ours picks `a0`/`v1`. All 26 externs are `[]`-hack arrays.
```c
extern s32 D_800C1B1C[];
extern s32 D_800C1B2C[];
extern s32 D_800C1B30[];
extern s32 D_800C1B34[];
extern s32 D_800C1B38[];
extern s32 D_800C1B3C[];
extern s32 D_800C1B40[];
extern s32 D_800C1B44[];
extern s32 D_800C1B48[];
extern s32 D_800C1B4C[];
extern s16 D_800C1B50[];
extern s16 D_800C1B52[];
extern s16 D_800C1B54[];
extern s16 D_800C1B56[];
extern s16 D_800C1B58[];
extern s16 D_800C1B5A[];
extern s32 D_800C1B5C[];
extern s8 D_800C1B6A[];
extern s16 D_800C1B70[];
extern s16 D_800C1B72[];
extern s32 D_800C1B74[];
extern s8 D_800C1B88[];
extern s8 D_800C1B89[];
extern s8 D_800C1B8A[];
extern s8 D_800C1B8B[];
extern s8 D_800C1B8C[];
extern s8 D_800C1B8D[];
extern s8 D_800C1B92[];
extern s32 D_800C3558[];
extern s8 D_800C3570[];
extern u16 Game_stage[];

void func_800664BC(void) {
    u8 *p;
    s32 flags;
    s32 var_v0;

    D_800C1B70[0] = 0x80;
    D_800C1B89[0] = -1;
    D_800C1B8A[0] = -1;
    D_800C1B6A[0] = 1;
    flags = D_800C1B92[0];
    p = (u8 *)D_800C3558;
    D_800C1B1C[0] = 0;
    D_800C1B2C[0] = 0;
    D_800C1B30[0] = 0;
    D_800C1B34[0] = 0;
    D_800C1B38[0] = 0;
    D_800C1B3C[0] = 0;
    D_800C1B40[0] = 0;
    D_800C1B44[0] = 0;
    D_800C1B48[0] = 0;
    D_800C1B4C[0] = 0;
    D_800C1B50[0] = 0;
    D_800C1B52[0] = 0;
    D_800C1B54[0] = 0;
    D_800C1B56[0] = 0;
    D_800C1B58[0] = 0;
    D_800C1B5A[0] = 0;
    D_800C1B5C[0] = 0;
    D_800C1B88[0] = 0;
    D_800C1B8B[0] = 0;
    D_800C1B8C[0] = 0;
    D_800C1B8D[0] = 0;
    D_800C1B72[0] = 0;
    D_800C1B74[0] = 0;
    var_v0 = 0xFF;
    if (!(flags & 0x80)) {
        var_v0 = 2;
        if (Game_stage[0] == 0) {
            var_v0 = 0xFF;
        }
    }
    D_800C3570[0] = var_v0;
    p[0x15] = 1;
}
```

### func_80031AA4 (`src/main/game_8001F23C.c`, 0x148 bytes)
Eight (read, clear, mask) triples of pending-event words at 0x80098xxx. Every access in the target is a full `lui/lw` and `lui at/sw` pair for each
word, nothing shared. With `x[]` arrays cc1 shares the address (`lui`/`addiu` into a register) and the eight temporaries spill into `s0/s1`: 94 differing lines,
352 against 328 bytes. The target looks like a function compiled with plain absolute scalar addressing (`-G0` behaviour for 4-byte scalars), the same finding as `func_800123FC`;
a `-G` decision, not a source reshuffle. Source form tried: eight `u32` temporaries read first, eight stores of 0, then `x &= ~t` for each (the order of the target).

### func_8001F23C (`src/main/game_8001F23C.c`, 0x18C bytes)
The stage main step: `func_8001F740`, the stage's sound bank load (`D_800893BC[stage]` → an s16 array: bank id, then one id per entry point; `func_800177CC` clears the
overlay area 0x8015C000..0x80161FFC; two `Cd_enqueue_6` calls; `func_8001D888`, `func_8003A3B4`, `func_8003AD14`), the stage's step through `D_80089714[stage]` (a code
address: `PS1_FN`), `func_8001D928`, the counter and the clear of the eight-word table in Game_work. Best: **23 differing lines** (score 793; permuter 625):
the target keeps `bank` in `s0` and the stage in `s1` (ours the reverse), and reads `D_800C1B78` twice with separate `lui` (ours shares the address; the 0x40-byte
struct form used for the same effect in `func_80011F04`'s neighbours did not unshare it here).
```c
/* The part of Game_work (PS1-layout, 0x210 bytes) this routine touches. */
typedef struct {
    u8 pad0[0x50];
    u8 b50;
    u8 pad51[0x11];
    u16 s62;
    u8 pad64[0];
    u8 b64;
    u8 b65;
    u8 pad66[0x10E];
    u32 tbl[16]; /* 0x174 */
    u8 pad1B4[0x5C];
} StepWork;
PS1_LAYOUT(StepWork, 0x210);

typedef void StepFn(void);
extern s8 Game_stage[]; /* one byte; incomplete array keeps absolute addressing */
extern s8 D_800C1B61[]; /* inside Game_work (+0x51): the entry point index; absolute addressing */
extern u8 D_800C1B92[]; /* inside Game_work (+0x82) */
typedef struct {
    s16 v;
    u8 pad[0x3E]; /* not a real extent: a type over 32 bytes keeps the access off $gp and the address from being hoisted */
} BankId;
extern BankId D_800C1B78; /* the loaded sound-bank id */
extern s16 D_800C1B7A[]; /* the second id; absolute addressing */
extern StepWork D_800C1B10; /* Game_work */
extern u16 D_800896D4[]; /* per stage */
extern u32 D_800893BC[]; /* per stage: PS1 address of an s16 array (bank id, then one id per entry point) */
extern u32 D_80089714[]; /* per stage: PS1 code address of the stage's step */
void func_8001F740(void);
void func_80019F94(u16 arg0);
void func_800177CC(void *first, void *last);
void Cd_enqueue_6(s16 arg0);
void func_8001D888(s32 arg0);
void func_8003A3B4(void);
void func_8003AD14(void);
void func_8001D928(s32 arg0);
void func_80017944(void);

s32 func_8001F23C(void) {
    s32 bank;
    s32 stage = Game_stage[0];
    s32 entry = D_800C1B61[0];
    u32 *slot;
    s32 snd;
    u8 *q;
    StepWork *w;

    func_8001F740();
    func_80019F94(D_800896D4[stage]);
    slot = &D_800893BC[stage];
    bank = *PS1_P(s16, *slot);
    w = &D_800C1B10;
    if (D_800C1B78.v != bank) {
        D_800C1B78.v = bank;
        func_800177CC((void *)0x8015C000, (void *)0x80161FFC);
        Cd_enqueue_6(bank);
        snd = PS1_P(s16, *slot)[entry + 1];
        D_800C1B7A[0] = snd;
        if (snd >= 0) {
            Cd_enqueue_6(snd);
        }
        func_8001D888(0);
        func_8003A3B4();
        func_8003AD14();
    }
    PS1_FN(StepFn, D_80089714[stage])();
    func_8001D928(D_800C1B92[0] & 1);
    w->s62++;
    if ((u32)(w->b50 - 5) >= 2 && (s8)w->b50 != 0xF) {
        w->b65 = 1;
        w->b64 = 1;
    }
    stage = 7;
    q = (u8 *)w + 0x1C;
    do {
        *(u32 *)(q + 0x174) = 0; /* PS1-layout: w->tbl[stage] */
        stage--;
        q -= 4;
    } while (stage >= 0);
    func_80017944();
    return 0;
}
```
