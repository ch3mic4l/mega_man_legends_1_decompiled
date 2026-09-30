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

### func_8001A008 (`src/main/game_80017618.c`, 0x48 bytes)

*Update 2026-09-30: `src/main/game_80017618.c` is now compiled at `-G0` (docs/compiler.md, "-G for the main EXE"), so the `-G0` candidate below is the default build; to be recovered in a later batch.*

Appends a record to a fixed-size table: reads a cursor pointer from a global (`D_80098938`), returns if it equals the
table's end address (`D_800BE6D8`); otherwise clears the first byte of the record, stores the halfword argument at +2
and the two word arguments at +4 and +8, and advances the cursor by 0x14. Accesses to the cursor global in the original,
in order: one read for the end comparison and the byte clear; a second read right after the byte clear, whose value
serves the halfword store, both word stores and the increment; and the final write-back, which builds the global's
address again. Record-field accesses go through the loaded pointer and build no address. `tools/diff.py func_8001A008
-G 0`: MATCH with `extern u8 *D_80098938;` and `extern u8 D_800BE6D8[];` (record fields through `*(s16 *)(p + 2)` and
`*(s32 *)(p + 4)` casts). At `-G32` and `-G64` that declaration gives 6 differing lines (60 bytes against 72; the cursor
is small-data-relative, since the maspsx extern patch makes a small scalar extern small-data-relative), and the
incomplete-array form tried (`extern u8 *D_80098938[];`, which keeps the cursor absolute) gives 17 differing lines
(116 bytes): cc1 builds the array's address once and reuses it for all reads and the write-back, where the original
builds it again for the second read and for the write-back. Same cause as `func_8001D854` and `func_8001D440`: among the
forms tested, only a scalar reaches a small pointer global with a per-access address build, and the patched pipeline
makes that scalar small-data-relative at `-G` above 0. None of the declaration and expression forms tried matched at
-G32 or -G64; the scalar candidate matched at -G0. An undiscovered declaration form or original translation-unit
configuration remains possible. Pending declaration or original translation-unit evidence; keep as `INCLUDE_ASM`. The
52 callers make it worth revisiting once the `-G` question (T7) is settled. (Record layout: byte, pad, halfword, word,
word, 0x14 bytes.)

### func_8001D440 (`src/main/game_80017618.c`, 0x28 bytes)

*Update 2026-09-30: `src/main/game_80017618.c` is now compiled at `-G0` (docs/compiler.md, "-G for the main EXE"), so the `-G0` candidate below is the default build; to be recovered in a later batch.*

Appends a selector-6 command to the CD request queue (`docs/boot-flow.md`): reads the queue tail pointer from a
global (`D_800989A4`, initialised to the request buffer at 0x800A3A40), stores the constant 6 and its argument in the
first two words of the node, then advances the tail by 0x10 and writes it back to the global. The scalar-pointer
candidate below matched at `-G0` (`tools/diff.py func_8001D440 -G 0`: MATCH); the forms tried did not match at `-G32`
or `-G64`, where the best is 4 differing lines (score 220). The original accesses the global by absolute address, a
full address for the load and another for the store (nothing is small-data-relative, and the address is not kept
in a register between the two accesses). With the global declared as a plain `extern u8 *D_800989A4;` cc1 treats the
object (4 bytes, under the small-data limit) as small data and uses small-data-relative addressing, at both `-G32`
and `-G64`. Every other way tried to make the object non-small changes the shape instead: an unsized or sized array
(`u8 *D_800989A4[]`, indexed `[0]`) and a struct over 32 bytes with the pointer as first member both make cc1 form
the address once and keep it in a register (36 bytes against 40; score 415, and also not a match at `-G0` for the
array). `D_800989A4` is reached only by absolute address in main (a scan found 26 absolute accesses in 10 functions,
none small-data-relative). A member of a larger aggregate at a nonzero offset was not tried: no shared base or extent
is evidenced (0x8009899C and 0x800989A8 are small-data-relative on their own).

Of the declaration forms tried, only the scalar-pointer candidate matched, at `-G0`. This is consistent with an
original translation unit compiled at `-G0`, or with an original declaration shape not yet recovered. It is not
evidence against main's provisional `-G32` setting and does not distinguish `-G32` from `-G64`, the open T7
question. Keep this function as `INCLUDE_ASM` pending declaration or original translation-unit evidence.

The C that matches at `-G0`:

```c
extern u8 *D_800989A4;

void func_8001D440(s32 arg0) {
    s32 *p = (s32 *)D_800989A4;

    p[0] = 6;
    p[1] = arg0;
    D_800989A4 = (u8 *)(p + 4);
}
```

The batch-1 function `func_8001D838` (same global, one read, compared against `D_800A3A40`) keeps its array
declaration, which matches at both `-G` values.

### func_8001D854 (`src/main/game_80017618.c`, 0x24 bytes)

*Update 2026-09-30: `src/main/game_80017618.c` is now compiled at `-G0` (docs/compiler.md, "-G for the main EXE"), so the `-G0` candidate below is the default build; to be recovered in a later batch.*

Sets a byte global (`D_80098788`) to its argument only if it is currently zero. `tools/diff.py func_8001D854 -G 0`:
MATCH with `extern u8 D_80098788;`. At `-G32` and `-G64` the scalar is small-data-relative (4 differing lines, 28 bytes
against 36); the incomplete array `extern u8 D_80098788[];` (also tried sized 64, a local temporary for the read, and
`*p` forms) stays absolute but cc1 builds the address once and shares it between the read and the write (5 differing
lines), where the original builds it separately for each. None of the declaration and expression forms tried matched at
-G32 or -G64; the scalar candidate matched at -G0. An undiscovered declaration form or original translation-unit
configuration remains possible. A single-access function (`func_8001D878`, same file) matches with the array. Same
cause and same status as `func_8001A008`.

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
translation-unit configuration remains possible. Same cause and same status as `func_8001A008`; keep both as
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
original translation-unit configuration remains possible. Same cause and same status as `func_8001A008`; keep as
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

### func_8001A050 (`src/main/game_80017618.c`, 0x58 bytes)

*Update 2026-09-30: `src/main/game_80017618.c` is now compiled at `-G0` (docs/compiler.md, "-G for the main EXE"), so the `-G0` candidate below is the default build; to be recovered in a later batch.*

Near-copy of `func_8001A008` (same file; see that entry for the shared cause): appends a record to the same fixed-size table,
through the cursor global `D_80098938` compared with the table end `D_800BE6D8`. It differs only in what it stores: the
first byte is set to 1 (not cleared), the halfword argument goes to +2, and the two words at +4 and +8 are copied from the
two words its second argument points to (not passed as word arguments). `tools/diff.py func_8001A050 -G 0`: MATCH with
`extern u8 *D_80098938;`, `extern u8 D_800BE6D8[];` and the record fields through `*(s16 *)(p + 2)` and `*(s32 *)(p + 4)`
casts. At `-G32` and at `-G64` that form gives 6 differing lines (76 bytes against 88; the cursor is small-data-relative),
and the incomplete-array cursor (`extern u8 *D_80098938[];`, element 0) gives 18 differing lines (124 bytes) at both. None
of the declaration and expression forms tried matched at `-G32` or `-G64`. Same status as `func_8001A008`; keep as
`INCLUDE_ASM`.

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
