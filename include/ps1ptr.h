#ifndef PS1PTR_H
#define PS1PTR_H

#include "common.h"

/* PS1 addresses in data (docs/PLAN.md section 2.7, conventions C1-C2). An address that the game reads verbatim
 * from the disc or the EXE (a field of a chunk, a table entry) is a `u32` field on both platforms, never a
 * `T *`: on the PC build a pointer is 8 bytes and the data keeps its PS1 layout. Code follows such an address
 * with PS1_P(T, v), and turns a pointer to an object in the PS1 RAM image back into the 4-byte address with
 * PS1_A(p). A stored address of *code* (a dispatch table entry, a callback slot) is called through PS1_FN(T, v), T a
 * function type: a code address is not a place in ps1ram, so PS1_P is the wrong tool for it on the PC.
 *
 * PS1 (the build `make check` proves): exactly the casts the code has today, so a macro costs no byte.
 * VERSION_PC: through ps1_to_host / ps1_from_host, declared here and defined by the PC runtime
 * (src/pc/runtime/ps1ram.c): they map a PS1 RAM or scratchpad address into the host-side image and back, and abort
 * with a message on any other value (docs/pc-port.md, "Address translation"). */

/* C3: the layout contract of a struct that overlays PS1 data (a disc record, an object in ps1ram): its size, checked
 * where the type is declared, on both platforms (STATIC_ASSERT is the array-typedef trick, valid for cc1 2.7.2 too:
 * it is a declaration only, so it moves no PS1 byte). Field offsets stay documented next to the type. */
#define PS1_LAYOUT(Type, size) STATIC_ASSERT(sizeof(Type) == (size), layout_##Type)

/* C3: the marker for a type that only native code defines and uses (it may hold host pointers; it never lives in ps1ram,
 * in the EXE or on the disc, so it has no PS1 layout to keep): a declaration only, which checks that the type is complete. */
#define NATIVE_ONLY(Type) STATIC_ASSERT(sizeof(Type) > 0, native_##Type)

#ifdef VERSION_PC

void *ps1_to_host(u32 addr);
u32 ps1_from_host(const void *p);

/* The arena (docs/PLAN.md 2.7, "Ordering tables"): ps1ram at offset 0, then the .psxprim section that holds the
 * primitive and ordering-table buffers natively defined C owns. The linker script (src/pc/runtime/arena.ld on
 * Linux/Windows; src/pc/runtime/arena_macho.s on Mach-O) places both and defines g_arena, the arena's base; an
 * ordering-table link is a byte offset into it, so the 24-bit tag keeps its PS1 size. ps1_arena_off aborts on a pointer
 * outside the arena or at 16 MiB or more. */
extern u8 g_arena[];
u32 ps1_arena_off(const void *p);

#define PS1_ARENA_OFF(p) ps1_arena_off((const void *)(p))

/* A natively defined primitive or ordering-table buffer: `PRIM_BUF(name, size)` defines `u8 name[size]`, 4-aligned,
 * in .psxprim (no initializer: the section is NOBITS). PC side only; a PS1 build defines such a buffer where the
 * game does. */
/* PC_NOBITS_SECTION(name): the section attribute of an arena section with no file contents (ELF: @nobits; PE/COFF, the Windows build:
 * the "b" flag; docs/pc-windows.md; Mach-O: an S_ZEROFILL section in the __ARENA segment, src/pc/runtime/arena_macho.s). The trailing
 * `#` comments out the flags gcc appends. */
#ifdef _WIN32
#define PC_NOBITS_SECTION(name) section("." name ",\"bw\"#")
#elif defined(__APPLE__)
/* Mach-O holds the zero-fill arena in its own segment, after the standard __DATA segment (so .bss and common symbols stay before the
 * guard page); the assembly provider puts __ps1ram before __psxprim. The section name argument is bare (no leading dot). */
#define PC_NOBITS_SECTION(name) section("__ARENA,__" name ",zerofill")
#else
#define PC_NOBITS_SECTION(name) section("." name ",\"aw\",@nobits#")
#endif
#define PRIM_BUF(name, size) u8 name[size] __attribute__((PC_NOBITS_SECTION("psxprim"), aligned(4)))

#define PS1_P(T, v) ((T *)ps1_to_host((u32)(v)))
/* PS1_P for an address the original follows even when it is 0 (a pool allocation it never checked): the PS1 then reads and writes low RAM (KUSEG 0), so the host maps 0 to the
 * start of the RAM image instead of NULL, and so does the rest of that KUSEG mirror (an address below PS1_RAM_SIZE: such a 0 stepped by an offset); any other address translates as PS1_P does. Only for a site where the original has no null test (docs/hard.md, "Null companion"). */
void *ps1_to_host_low(u32 addr);
#define PS1_P_LOW(T, v) ((T *)ps1_to_host_low((u32)(v)))
/* An extern-backed RAM region whose separate PS1 symbols overlap: do not let
 * the host optimizer use a symbol's declared size or distinct-object identity.
 * The out-of-line address translations are opaque (PC build has no LTO).
 * On PS1 preserve the original expression tokens, including alias information. */
#ifdef PS1_NO_GENERIC /* C99 lint parser: no GNU typeof; T describes the same scalar. */
#define PS1_RAM_REF(T, lv) (*PS1_P(T, PS1_A(&(lv))))
#else
/* Infer width, sign and qualifiers from lv; T is retained for the C99 parser. */
#define PS1_RAM_REF(T, lv) (*PS1_P(__typeof__(lv), PS1_A(&(lv))))
#endif

#define PS1_A(p) ps1_from_host((const void *)(p))
/* The way back of PS1_P_LOW: the start of the RAM image is the address 0 the original used, not 0x80000000 (PS1_A's answer); any other pointer is PS1_A's. */
u32 ps1_from_host_low(const void *p);
#define PS1_A_LOW(p) ps1_from_host_low((const void *)(p))

/* A PS1 function address read from data, to be called as T, a typedef of a function type: `PS1_FN(ObjCall, e)(obj)`.
 * pc_ps1_fn is the one place the native function table goes (risk R4; src/pc/runtime/r4.c, docs/pc-port.md, "R4 table"): a
 * binary search of the table the entry program installed, an abort with the address (and the nearest names) for a miss, and the
 * same abort in a program without a table. An address in an overlay window (0x800D8800 up) is looked up in the table of the overlay
 * whose id is the word at the window's first address (docs/pc-port.md, "Overlays"). pc_ps1_fn_addr is the way back, for the places that
 * store a code address into PS1 data: the PS1 address of a native function in the table, an overlay's included (an abort for a function
 * that is not in it). */
void (*pc_ps1_fn(u32 addr))(void);
u32 pc_ps1_fn_addr(void (*fn)(void));

/* A function that several dispatchers call through different types (Scene_idle_handler, the empty filler of 95 handler tables, called as
 * void(StgRec *), void(TitleCtl *) and void(s32 *)) has one native definition per type, a *twin*: the call type picks it. The kind of a
 * call type is PS1_FN_KIND(T): 1 for void(StgRec *), 2 for void(s32 *), 0 for every other type, which takes the table's function as it is.
 * pc_ps1_fn_as(addr, kind) is pc_ps1_fn, then the twin of that function for the kind, if the entry program installed one
 * (pc_r4_install_twins; src/pc/runtime/fntwins.c, docs/pc-port.md, "Typed twins"). A twin's own kind is PS1_FN_KIND_OF(&twin): its type. */
struct StgRec;
/* The supported call types, X(kind, parameter type) per type of a function returning void: the one list that PS1_FN_KIND_OF, the twin
 * registrations (PS1_FN_TWIN, a compile error for an unsupported type) and tools/tablecheck.py (which reads it by preprocessing) share. */
#define PS1_FN_KIND_LIST(X) X(1u, struct StgRec *) X(2u, s32 *)
#ifdef PS1_NO_GENERIC /* tools/pc/pc_check.py's parse pass: its C parser reads C99 and has no _Generic; the kind does not matter to what it looks for */
#define PS1_FN_KIND_OF(p) ((void)(p), 0u)
#else
#define PS1_FN_KIND_CASE(kind, param) void (*)(param): kind,
#define PS1_FN_KIND_OF(p) _Generic((p), PS1_FN_KIND_LIST(PS1_FN_KIND_CASE) default: 0u)
#endif
#define PS1_FN_KIND(T) PS1_FN_KIND_OF((T *)0)
void (*pc_ps1_fn_as(u32 addr, u32 kind))(void);
#define PS1_FN(T, v) ((T *)pc_ps1_fn_as((u32)(v), PS1_FN_KIND(T)))
#define PS1_FN_ADDR(f) pc_ps1_fn_addr((void (*)(void))(f))

/* A compiler barrier for FUNCTIONAL code that must keep the asm's order of two accesses one of which goes through a pointer from PS1_P: the host
 * compiler assumes such a pointer does not alias a named global whose address the translation unit never takes (a named `D_800xxxxx` in ps1ram
 * is that), and moves a load across a store to it. Nothing on the PS1 (below). */
#define PS1_ORDER() __asm__ volatile("" : : : "memory")

/* A stack slot of the original that the code copies whole but never fully writes (the unwritten part is stack residue on the PS1): zero on the host so
 * that the copy is deterministic; nothing on the PS1 (below), where the residue is what the original has. It is also the split macro of an
 * unset local in a FAKEMATCH(ps1-split) body (R2, user 2026-11-19; docs/lane-rules.md). ps1-split macros: PS1_RESIDUE (user 2026-11-19, R2) */
#define PS1_RESIDUE(lv) ((lv) = 0)

/* A variable shift count whose PS1 instruction (sllv/srlv/srav) uses only the low five bits: the host masks the count so that a count of 32 or more, or a negative one,
 * has the defined result the original has instead of C's undefined shift; nothing on the PS1 (below), where a mask in the source would add an andi. */
#define PS1_SHIFT_COUNT(n) ((u32)(n) & 31)

#else

#define PS1_P(T, v) ((T *)(v))
#define PS1_P_LOW(T, v) ((T *)(v))
#define PS1_RAM_REF(T, lv) lv
#define PS1_A(p) ((u32)(p))
#define PS1_A_LOW(p) ((u32)(p))
#ifdef TABLECHECK /* tools/tablecheck.py: a PS1_FN call shows in its parse as a cast of ps1_fn_mark(v), told from an explicit cast (the PC twin selection is PS1_FN's) */
void *ps1_fn_mark(u32 v);
#define PS1_FN(T, v) ((T *)ps1_fn_mark(v))
#else
#define PS1_FN(T, v) ((T *)(v))
#endif
#define PS1_FN_ADDR(f) ((u32)(f))
#define PS1_ORDER() ((void)0)
#define PS1_RESIDUE(lv) ((void)0)
#define PS1_SHIFT_COUNT(n) (n)

#endif

/* A pointer the original reads through even when an allocation returned 0 (no null test in the asm): p itself, or low RAM address 0 when p is
 * NULL (PS1_P_LOW: the start of the RAM image on the PC, plain 0 on the PS1, where the codegen is that of the bare `p != NULL ? p : 0`).
 * Allowed in MATCHING code by the user's 2026-11-10 ruling (question 27); p is evaluated twice, so pass a local. */
#define PS1_LOW_IF_NULL(T, p) ((p) != NULL ? (p) : PS1_P_LOW(T, 0))

#endif /* PS1PTR_H */
