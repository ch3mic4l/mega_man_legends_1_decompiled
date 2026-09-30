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

### func_8001D58C (`src/main/game_80017618.c`, 0xBC bytes)

Appends a selector-4 command to the CD request queue (`docs/boot-flow.md`) from a packed 32-bit id: bits 28-29 pick one of
four entries in each of two pointer tables (`D_80088F9C`, `D_80088EF8`), bits 16-27 index the table that entry points to,
and the low 16 bits (times 8) index an array of 8-byte records the second table yields. The node gets the first table's
word, the record's two words (the second with bit 30 of the id or-ed in), then two words are read from the request
struct behind `D_80098A84` (at +8 and +12) and stored to `D_800989BC` and `D_800989C0`, and the queue tail `D_800989A4`
advances by 0x10; the id itself is stored to `D_800989B8` first. The original's order at the end is: read +8, store
`D_800989BC`, read +12, tail update, store `D_800989C0`. `tools/diff.py`: the queue-tail half matches (both reads are
word reads, written as casts from byte-offset addresses of the request pointer; a byte pointer used for the offset
arithmetic does not make the access byte-wide. That form keeps cc1 from moving its loads above the stores to
`D_800989BC`, and the tail update sits between the `D_800989BC` and `D_800989C0` stores). Best form, 18 differing lines (180 bytes against 188), with `u32 sel = (arg0 >> 28) & 3; u32 idx = (arg0 << 4) >> 20;`,
`D_80088F9C[sel][idx]` and `D_80088EF8[sel][idx] + lo * 8`: cc1 folds the two index scalings into the shifts (a shift and
mask pair per index), where the original keeps each as three separate operations (shift, mask, then a scale by 4, and the
shift pair for the 12-bit index followed by the scale). Also tried: the scale written out as `* 4` with byte-offset
arithmetic, `u8`/`u16`/`s32` types for the two indices, a bitfield struct for the id, separate locals for the mask and
the low half, `do { } while (0)`, a dummy label and an empty `if` as barriers before the tail read. The permuter
(12 min, `-j3`) reached a best of 755 (18 differing lines) by wrapping one store in a `do { } while (0)`, which also
makes cc1 build the bit-30 mask early, as the original does, but does not change the index folding. None of the forms
tried matched. Probably the original expressed the indexing in a form where the scale is not
foldable (for example through a macro or an inline helper); not found.

### func_8001D6D8 (`src/main/game_80017618.c`, 0xD4 bytes)

Removes every queued command of selector 7 from the CD request queue, then appends one (selector 7, its argument in the
third word): scan the nodes from the start of the buffer (`D_800A3A50`, the second node) to the tail `D_800989A4`; for
each node whose first word is 7, shift all following nodes down by one (four words each) and lower the tail by 0x10;
finally store the new node at the tail and advance it. The shape is that of `func_8001D494` (same file, which matches): the
compaction is one pointer copying `dst[0..3] = dst[4..7]` in a `for (dst = p; dst + 4 < end; dst += 4)` loop with
`end = D_800989A4` read once before the loop, inside `for (p = D_800A3A50; p < D_800989A4; p += 4)`. Best form: 11
differing lines (216 bytes against 212), all in register assignment (reading `D_800989A4` in the inner condition instead
of through `end` gives 9 differing lines but reloads it on every inner iteration, which the original does not): the original keeps the outer tail read in the first argument register (after copying the argument to a
temporary first) and computes the next-node pointer for the inner loop before copying the tail into the inner bound,
while cc1 puts the tail read in the second result register and copies it before the pointer. Also tried: `q = p + 4` as
a live second pointer for the inner test (two induction variables, with the body through `q`, through `dst`, and with
negative offsets from `q`: 26 to 33 differing lines), a do-while outer loop (18), writing the tail back from `end` (23),
declaration order permutations (no change), a value copy of the argument, and a `register` copy (no change). The
permuter (10 min, `-j3`) reached 205 from 225. None of the forms tried matched; the remaining difference is register
allocation, not addressing (the file is compiled at `-G0`).

### func_8001B89C (`src/main/game_80017618.c`, 0x2B0 bytes)

The CD state handler for a seek/read request (states 0..3 of `D_800989C4`, fall-through between them; it waits for the
ready status, then builds a filter and a position from the request record behind `D_80098A84` and issues three commands).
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
the sector position passes `D_800989B0`, either queues the next chunk (`func_8001D58C`) or ends the request
(`func_8001CB7C`); then it calls through the state table `D_80087680` with the current request's first word. Not matching
at the file's flags: 11 differing lines and 8 bytes too large (344 against 336). cc1 at `-O2` keeps the address of the
repeatedly used status byte `D_80098A98` in a saved register across the calls, where the original rebuilds it before each
call. The C in `.team/ldr-b2-r1-noexp.c` **matches exactly** when the file is compiled with `-O2 -fno-expensive-optimizations`
(same `-G0`, the rest of the pipeline unchanged). The same flag makes `func_8001D494` (2 lines) and `func_80017684`
(1 line) fail, so the flag cannot simply be turned on for the whole file. Things that did not stop the hoisting at plain
`-O2`: `do { } while (0)` wrappers, `goto` forms, `for (;;) break`, `volatile` on the status byte. Only `-O1` or the flag
above did. This is a compiler-settings question (D1 territory), not a global-addressing failure. Options: a per-file
flag override for a split-out file, or leave as `INCLUDE_ASM`.

Under `-O2 -fno-expensive-optimizations` (scratch compile of the file, not enabled for it; `docs/compiler.md`,
"-fno-expensive-optimizations, observed and not adopted") this C **matches exactly**, the two compared variables being `u32`
(a signed type gives a signed comparison). It needs these externs next to the ones the file already declares (`D_8009896C`,
`D_80098964`, `D_800988EC`, `D_800989C8`, `D_800989C4`, `D_800988D0`, `D_80098A98`, `D_80098AB8`, `D_80098A84`,
`func_8001D2BC`, `CdReset` and the Cd callbacks):

```c
extern u32 D_800989D8;
extern u8 D_80098A9D[];
extern u32 D_800989B0;
extern u32 D_800989C0;
extern s32 D_800989B8;
extern void (*D_80087680[])(void);
void func_8001D58C(u32 id);

void func_8001C95C(void) {
    if (D_8009896C != 0) {
        D_80098964 = 0;
        D_800988EC = 0;
        D_8009896C = 0;
        D_800989C8 = 0;
        D_800989C4 = 0;
        CdSyncCallback(NULL);
        CdReadyCallback(NULL);
        while (CdReset(0) == 0) {
        }
    }
    if (D_800988D0 == 2) {
        func_8001D2BC(1, NULL, &D_80098A98);
        D_80098AB8[0] = D_80098A98;
        if (D_80098A98 & 0x20) {
            func_8001D2BC(0x11, NULL, &D_80098A98);
            D_800989D8 = CdPosToInt(D_80098A9D);
            if (D_800989D8 >= D_800989B0) {
                if (D_800989C0 & 0x40000000) {
                    func_8001D58C(D_800989B8);
                } else {
                    func_8001CB7C();
                }
            }
        }
    }
    D_80087680[*(s32 *)D_80098A84]();
}
```

The flag is not enabled for the file: it breaks `func_8001CD60` (64 differing words) and `func_8001D494` (2) in their
natural form, and `CD60` lies between `CC7C` and `CF98`, which want the flag, so no contiguous split exists.

### func_8001CC7C (`src/main/game_80017618.c`, 0xE4 bytes)

Starts a sector-by-sector read of file `arg0` (file table entry at `D_80082CD0`, 12 bytes each) into the buffer `arg1`:
sets the state bytes, converts the file's start address to a position, sets the remaining-size word from the entry,
installs `func_8001CD60` as the ready callback and issues the seek and read commands. The position conversion has to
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

Same as `func_8001CC7C` for the ring-buffer reader: it first clears the ten ring flags `D_80098B38` (filled from the
top with a byte pointer), resets the write index `D_80098998`, then sets up the position and size exactly like
`func_8001CC7C` and installs `func_8001D078` as the ready callback. Not matching: 21 differing lines, 8 bytes too large.
The clearing loop's induction values are allocated in the opposite order to the original's, and the file-table lookup has
the same scratch-value problem as `func_8001CC7C`. None of the forms tried matched (a pointer or an index for the loop,
the lookup before or after the loop, the assignment folded into the call). Not a global-addressing failure.

Under `-O2 -fno-expensive-optimizations` (scratch compile, not enabled for the file; `docs/compiler.md`,
"-fno-expensive-optimizations, observed and not adopted") it reaches 16 differing lines (score 725); the permuter (about
20 minutes, `-j3`) got to 185 of 725.

### func_8001D648 (`src/main/game_80017618.c`, 0x90 bytes)

Starts a read from a packed id: bits 28-31 choose one of the pointer tables (`D_80088F9C` for file indices,
`D_80088EF8` for record tables), bits 16-27 index it, and the low 16 bits (times 8) index the record whose first word
(24 bits) is added to the file's start from `D_80082CD0`; the sum goes to `func_8001D6D8`. Same shape problem as
`func_8001D58C`: cc1 folds the shift, mask and scale of the two indices into one expression each, where the original keeps
them as separate steps. Best 18 differing lines (140 against 144 bytes) with the index computed once into a local. Also
tried: `(id >> 16) & 0xFFF`, the shift pair, the scale written as `* 4`, both table reads before or after the record
index, and the record pointer as `s32 *` or `u32 *`. None of the forms tried matched. Not a global-addressing failure.
