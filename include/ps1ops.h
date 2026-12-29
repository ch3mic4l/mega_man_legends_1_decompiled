#ifndef PS1OPS_H
#define PS1OPS_H

/* PS1 operations whose C meaning differs from the R3000's (docs/pc-port/ps1-operations.md, "PS1 operations").
 *
 * PS1_SLLV(x, n): a left shift whose count comes from data (sllv/srlv use only the low 5 bits of the count). On the PS1
 * it is the plain `x << n` the game was written with, so cc1 emits the same sllv and `make check` is unchanged. On the
 * PC a count of 32 or more is undefined in C, so the count is masked as the hardware masks it. The user's ruling of
 * 2026-11-01 (docs/lane-rules.md) allows it in MATCHING code.
 *
 * PS1_SRAV(x, n): the same for a right shift whose count comes from data (srav/srlv; the signedness of x picks which).
 * The right-shift form of PS1_SLLV (st0e St0e_select_prompt_zone); the user's ruling of 2026-11-01 allows it in MATCHING code.
 *
 * PS1_SET_HALF_PAIR(lo_field, hi_field, lo, hi) / PS1_SET_BYTE_PAIR(...): set two adjacent fields of one record together
 * where the original writes the pair as one store (a word over two halfwords, a halfword over two bytes). PS1 (also
 * PERMUTER and M2CTX, which parse the plain C): that one store, with the cast only here; PC: two plain stores. Limits:
 * both fields on the same base, adjacent, the pair aligned, no negative low half. The user's ruling of 2026-11-08
 * (docs/lane-rules.md) allows them in MATCHING code; stage code also names them STG_SET_HALF_PAIR / STG_SET_BYTE_PAIR
 * (include/ovl/stgrec.h). Hand-written cast stores stay refused (devicelint D14); there is no macro for a wide store
 * that names one field. PS1_SET_BYTE_PAIR also accepts two documented u8 globals at adjacent symbol addresses, with
 * an even first address (user 2026-11-20 #17).
 *
 * PS1_SET_BYTE_QUAD(f0, f1, f2, f3, v0, v1, v2, v3), PS1_SET_HALF_BYTE_BYTE(h0, b2, b3, v0, v2, v3) and
 * PS1_SET_BYTE_BYTE_HALF(b0, b1, h2, v0, v1, v2): set three or four adjacent fields of one record to constants where
 * the original writes them as one word store. Each field gets its own value, in address order; the word is built from
 * them here (each value masked to its field's width). A word over a halfword and two bytes takes a three-field shape
 * of its own: naming the halfword as two bytes would invent fields the record does not have. Constant values only
 * (user ruling 2026-11-10; devicelint checks it). Limits for these and the two below: real named fields, the same
 * base, adjacent in address order with no padding between, the first aligned to the store's width, no field named
 * twice, and a base without side effects (the PC form evaluates it once per field).
 *
 * PS1_SET_HALF_PAIR_WORD(lo_field, hi_field, word) / PS1_SET_BYTE_PAIR_HALF(lo_field, hi_field, half): store a
 * computed value over two adjacent fields where the original stores it as one word (over two halfwords) or one
 * halfword (over two bytes): a variable, an address, a field read, rand() (user ruling 2026-11-10, classes E and
 * C-wide-computed over a pair). The value is evaluated exactly once: PS1, the one store; PC, two plain stores of its
 * halves, the low half to lo_field (the PS1's little-endian order), through an inline function so that no macro
 * temporary can capture a caller's identifier.
 *
 * PS1_SET_HALF_BYTE_BYTE_WORD(h0, b2, b3, word): the computed-pair macro over three fields, a halfword and two bytes
 * (user ruling 2026-11-10, question 21: each a real field used on its own elsewhere, the computed-pair terms): the word
 * is stored whole on the PS1 (as a member of a one-word struct laid over h0) and as its three parts on the PC, the low
 * halfword to h0, bits 16-23 to b2, bits 24-31 to b3.
 *
 * All six: PS1 (also PERMUTER and M2CTX) one store with the cast only here, PC plain field stores. Stage code also
 * names them STG_... (include/ovl/stgrec.h). A hand-written cast store stays refused (devicelint D16).
 *
 * PS1_GET_BYTE_PAIR_HALF(lo, hi): the read twin of PS1_SET_BYTE_PAIR_HALF, the halfword the original loads (one `lhu`)
 * over two adjacent byte fields (user ruling 2026-11-10, question 31): a u16 value. PS1 (also PERMUTER and M2CTX): that
 * one load, with the cast only here; PC: (u16)(lo | hi << 8), the PS1's little-endian order. The pair-macro terms: two
 * real byte fields on the same base (or two adjacent byte objects, Game_stage and D_800C1B61), adjacent, the pair
 * aligned, a base without side effects (the PC form reads each field once). Stage code also names it STG_GET_BYTE_PAIR_HALF.
 *
 * PS1_SP_BELOW(limit): nonzero when the stack pointer is below `limit` (an unsigned compare of $sp, Stack_test_below_limit). On
 * the PS1 it is one `sltu` in a volatile asm statement, which cc1 keeps before the return (a register-variable $sp lets
 * cc1 move the compare into the return's delay slot: docs/hard.md). On the PC the game runs on the host's stack, which
 * no PS1 address limits: 0, "not below".
 *
 * PS1_BREAK(hi, lo): the R3000 `break` trap, its code field as the disassembler's two parts (Cpu_break_1_6: `break 1,
 * 6`). On the PS1 it is the instruction word itself (maspsx rejects the two-field `break a, b` spelling). On the PC the
 * trap stops the program through ps1_fatal, by PC_HOOK(break_trap) (src/pc/runtime/hooks.c): never silent.
 *
 * The two asm forms are allowed for Stack_test_below_limit and Cpu_break_1_6 only (user ruling 2026-11-07). Under M2CTX and
 * PERMUTER (no asm in their parsers) each is a call of a declared, never defined function, as in include/gte.h. */
/*
 * PS1_DIV(n, d): a signed 32-bit division whose divisor the original does not test. cc1 follows every signed `div`
 * with its own checks: `break 7` for a zero divisor and `break 6` for INT_MIN / -1. On the PS1 (and under M2CTX and
 * PERMUTER) it is the plain `n / d`, so cc1 emits the same div and checks. On the PC both cases are undefined in C (and
 * trap on x86), so they stop through PS1_BREAK(7, 0) / PS1_BREAK(6, 0) first, with the asm's code: everything stored
 * before the division stays stored, nothing after it happens. Signed operands only (`divu` has no `break 6`). */
#ifdef VERSION_PC
#define PS1_SLLV(x, n) ((x) << ((n) & 31))
#define PS1_SRAV(x, n) ((x) >> ((n) & 31))
#else
#define PS1_SLLV(x, n) ((x) << (n))
#define PS1_SRAV(x, n) ((x) >> (n))
#endif

#ifdef VERSION_PC
#define PS1_SET_HALF_PAIR(lo_field, hi_field, lo, hi) ((lo_field) = (lo), (hi_field) = (hi))
#define PS1_SET_BYTE_PAIR(lo_field, hi_field, lo, hi) ((lo_field) = (lo), (hi_field) = (hi))
#else
#define PS1_SET_HALF_PAIR(lo_field, hi_field, lo, hi) (*(u32 *)&(lo_field) = (u32)(lo) | ((u32)(hi) << 16))
#define PS1_SET_BYTE_PAIR(lo_field, hi_field, lo, hi) (*(u16 *)&(lo_field) = (u16)((u32)(lo) | ((u32)(hi) << 8)))
#endif

#ifdef VERSION_PC
#define PS1_SET_BYTE_QUAD(f0, f1, f2, f3, v0, v1, v2, v3) ((f0) = (v0), (f1) = (v1), (f2) = (v2), (f3) = (v3))
#define PS1_SET_HALF_BYTE_BYTE(h0, b2, b3, v0, v2, v3) ((h0) = (v0), (b2) = (v2), (b3) = (v3))
#define PS1_SET_BYTE_BYTE_HALF(b0, b1, h2, v0, v1, v2) ((b0) = (v0), (b1) = (v1), (h2) = (v2))
/* The value and both field addresses are arguments of an inline function: the macro declares no identifier in the
 * caller's scope, so no caller name can be captured (a temporary the macro declared would be in scope in its own
 * initialiser). A field of another width does not compile (a negative array size; pc_check's C parser has no _Generic). */
static inline void ps1_set_half_pair_word_(u16 *lo, u16 *hi, u32 word) { *lo = (u16)word; *hi = (u16)(word >> 16); }
static inline void ps1_set_byte_pair_half_(u8 *lo, u8 *hi, u32 half) { *lo = (u8)half; *hi = (u8)(half >> 8); }
static inline void ps1_set_half_byte_byte_word_(u16 *h0, u8 *b2, u8 *b3, u32 word) {
    *h0 = (u16)word; *b2 = (u8)(word >> 16); *b3 = (u8)(word >> 24);
}
#define PS1_HALF_FIELD_(f) ((u16 *)&(f) + 0 * sizeof(char[1 - 2 * (sizeof(f) != 2)]))
#define PS1_BYTE_FIELD_(f) ((u8 *)&(f) + 0 * sizeof(char[1 - 2 * (sizeof(f) != 1)]))
#define PS1_SET_HALF_PAIR_WORD(lo_field, hi_field, word) \
    ps1_set_half_pair_word_(PS1_HALF_FIELD_(lo_field), PS1_HALF_FIELD_(hi_field), (u32)(word))
#define PS1_SET_BYTE_PAIR_HALF(lo_field, hi_field, half) \
    ps1_set_byte_pair_half_(PS1_BYTE_FIELD_(lo_field), PS1_BYTE_FIELD_(hi_field), (u16)(half))
#define PS1_SET_HALF_BYTE_BYTE_WORD(h0, b2, b3, word) \
    ps1_set_half_byte_byte_word_(PS1_HALF_FIELD_(h0), PS1_BYTE_FIELD_(b2), PS1_BYTE_FIELD_(b3), (u32)(word))
#define PS1_GET_BYTE_PAIR_HALF(lo, hi) ((u16)(*PS1_BYTE_FIELD_(lo) | *PS1_BYTE_FIELD_(hi) << 8))
#else
#define PS1_SET_BYTE_QUAD(f0, f1, f2, f3, v0, v1, v2, v3) \
    (*(u32 *)&(f0) = (u32)(u8)(v0) | ((u32)(u8)(v1) << 8) | ((u32)(u8)(v2) << 16) | ((u32)(u8)(v3) << 24))
#define PS1_SET_HALF_BYTE_BYTE(h0, b2, b3, v0, v2, v3) \
    (*(u32 *)&(h0) = (u32)(u16)(v0) | ((u32)(u8)(v2) << 16) | ((u32)(u8)(v3) << 24))
#define PS1_SET_BYTE_BYTE_HALF(b0, b1, h2, v0, v1, v2) \
    (*(u32 *)&(b0) = (u32)(u8)(v0) | ((u32)(u8)(v1) << 8) | ((u32)(u16)(v2) << 16))
#define PS1_SET_HALF_PAIR_WORD(lo_field, hi_field, word) (*(u32 *)&(lo_field) = (u32)(word))
#define PS1_SET_BYTE_PAIR_HALF(lo_field, hi_field, half) (*(u16 *)&(lo_field) = (u16)(half))
#define PS1_SET_HALF_BYTE_BYTE_WORD(h0, b2, b3, word) (((struct { u32 w; } *)&(h0))->w = (u32)(word))
#define PS1_GET_BYTE_PAIR_HALF(lo, hi) (*(u16 *)&(lo))
#endif

/* The ps1-split macros (user ruling 2026-11-19, R1/R2; docs/lane-rules.md, "FAKEMATCH"): an access the original makes at a
 * width C cannot express over the declared fields (a word read over two halfwords or four bytes), or a local it never sets,
 * written once here. PS1 (also PERMUTER and M2CTX, which parse the plain C): the exact access, with the cast only here, or the
 * store left out as the original leaves it out (PS1_RESIDUE); PC: defined field reads, or the value the function's functest proves. The PC
 * build never compiles the UB form and `make check` proves the PS1 bytes. A function that uses one is FAKEMATCH(ps1-split) and
 * keeps its functest; a hand cast in a .c file stays refused (devicelint D14/D16/D17). One macro per access shape, reused.
 * A registered name has its own two arms (no aliases: tools/fakematch.py refuses an alias or a call of another registered macro).
 *
 * PS1_GET_HALF_PAIR_WORD(lo, hi): the u32 the original loads (one `lw`) over two adjacent halfword fields, the read twin of
 * PS1_SET_HALF_PAIR_WORD. PC: lo | hi << 16 (the PS1's little-endian order). The pair-macro terms: real fields on the same
 * base, adjacent, the pair word-aligned, a base without side effects.
 *
 * PS1_GET_BYTE_QUAD_WORD(b0, b1, b2, b3): the u32 the original loads over four adjacent byte fields. PC: b0 | b1 << 8 |
 * b2 << 16 | b3 << 24. The same terms.
 *
 * PS1_GET_HALF_BYTE_BYTE_WORD(h0, b2, b3): the u32 the original loads (one `lw`) over a halfword field and the two byte fields
 * after it, the read twin of PS1_SET_HALF_BYTE_BYTE_WORD (StgRec's hit word at +0x368 over f368, f36A and f36B). PC: h0 |
 * b2 << 16 | b3 << 24. The same terms.
 *
 * PS1_OR_HALF_PAIR_WORD(lo, hi, mask): the word read-modify-write `|= mask` the original makes (lw, or, sw) over two adjacent
 * halfword fields. PC: lo |= the mask's low half, hi |= its high half (the same bits). The pair terms as above.
 *
 * PS1_GET_WORD_HI_S16(word): the signed halfword the original loads (one `lh` at +2) from the high half of a 32-bit field. PC:
 * (s16)(word >> 16), the PS1's little-endian order. A real u32/s32 field only.
 *
 * PS1_GET_WORD_HI_U16(word): the unsigned twin (one `lhu` at +2). PC: (u16)(word >> 16).
 *
 * PS1_AND_WORD_LO_U16(word, mask): the halfword read-modify-write `&= mask` the original makes (lhu, andi, sh) on the low half
 * of a 32-bit field. PC: word &= mask | 0xFFFF0000 (the high half kept). A real u32/s32 field only.
 *
 * PS1_OR_WORD_VIA(base, off, word, mask): the word read-modify-write `|= mask` the original makes (lw, or, sw) on a declared
 * 32-bit field through a base address it formed earlier (base + off is the field's PS1 address; the base held across calls is the
 * D7 device the marker names). PC: word |= mask on the declared field (base unused). A real u32/s32 field only; the functest
 * proves base + off is that field.
 * PS1_SET_HALF_VIA(base, off, half, value): one sh to a declared s16 field through the PS1 address formed earlier
 * (R1, 2026-11-19, with the D7 early base). The offset is in the PS1 address space, including across split linker labels.
 * PC: assign the declared halfword directly.
 *
 * PS1_SET_MATRIX_PAD_WORD(mat, word): the word store the original makes (one `sw`) over MATRIX m[2][2] and the two bytes of tail
 * padding after it at +0x12 (the "matrix-padding" form, R1), given the whole MATRIX object `mat` (an lvalue, not a pointer):
 * PS1: one `sw` through mat.m[2][2]. PC: mat.m[2][2] = the word's low half, and the two padding bytes
 * after it get its high half, written through a byte view of the whole MATRIX object (m7-ps1split2fix r1, review finding 3: a
 * byte pointer from m[2][2] alone does not cover the padding). The PC branch takes the padding's offset from the declared MATRIX
 * layout at compile time (offsetof, static assertions: m[2][2] at +0x10, t at +0x14) and passes the object and the word once to a
 * typed helper that saves the word and writes both halves from it (m7-ps1split2fix2 r1, review finding 2).
 *
 * PS1_SET_MATRIX_ROT_WORDS(mat, w0, w1, w2, w3, w4): the five word stores the original makes (`sw` at +0, +4, +8, +0xC, +0x10)
 * over the whole rotation part of the MATRIX object `mat` (an lvalue): the halfword pairs m[0][0]/m[0][1] .. m[2][0]/m[2][1], then
 * m[2][2] with the padding (the "wide-store" and "matrix-padding" forms, R1). PS1: the five stores through a word-array member
 * view of the MATRIX, so that cc1 2.x treats them as field references, as it does the original's (st02 St02_step_tumbling_arc_fx:
 * with non-struct word stores, the record's halfword field loads for the RotMatrix calls move above them). PC: each word's halves to
 * its pair in order, and word 4 through ps1_set_matrix_pad_word_ (include/psyq/libgte.h); each word evaluated once.
 *
 * PS1_SET_WORD_HALF(word, n, v) and PS1_SET_WORD_BYTE(word, n, v): the halfword (one `sh`) or byte (one `sb`) store the original
 * makes into half n (0 low, 1 high) or byte n (0..3) of a declared 32-bit field that this record kind uses at narrower widths (the
 * "partial-field-store" form, R1). PC: the word with only that lane replaced (the PS1's little-endian order). A real u32/s32 field
 * only; n a constant.
 *
 * PS1_COPY_BYTES8(dst, src): the 8-byte copy the original makes through an unaligned-capable byte-array view (lwl/lwr, swl/swr:
 * the overlays' `*(Bytes8 *)&dst = *(Bytes8 *)&src`, the "incompatible-view" form, R1). PC: dst = src (two 8-byte objects of one
 * type, e.g. StgPos).
 *
 * PS1_GET_BYTES_HALF(p): the halfword the original loads (one `lhu`) at a byte pointer into a declared byte area (u8 f4E0[]:
 * the "cast-read" form, R1). PC: p[0] | p[1] << 8 (the PS1's little-endian order). p a `u8 *` into a byte array of the record.
 *
 * PS1_SET_WORD_SCALAR(word, v): the word store the original makes through a scalar view of a declared 32-bit field (`*(s32 *)((u8 *)sub
 * + 0xA4) = v`, the "cast-read" form's store, R1): cc1 2.x schedules a non-struct memory reference differently from a field one, so the
 * field store `sub->fA4 = v` moves the store sequence (st0b Stg_init_lake_multipart_actor). PC: word = v. A real u32/s32 field only.
 *
 * PS1_GET_S8_SCALAR(field): the signed byte the original loads (one `lb`) through a scalar view of a declared s8 field (`*(s8 *)(base
 * + 0x53C)`, the "cast-read" form, R1): cc1 2.x treats a non-struct memory reference differently from a field one (shl_09
 * Shl09_update_attachment_matrix: the field read reloads the record address for the next call). PC: the field. A real 1-byte field only.
 *
 * PS1_COPY_BYTES8_VIEW(dst, src): PS1_COPY_BYTES8 between two 8-byte objects of different types with one layout (four s16: an
 * SVECTOR into a StgPos; the overlays' `*(P8 *)&dst = *(P8 *)&src`, the "incompatible-view" form, R1). PC: the 8 bytes copied in
 * order. Both objects exactly 8 bytes.
 *
 * PS1_SET_BYTE_QUAD_WORD(b0, b1, b2, b3, word): the word store the original makes (one `sw`) over four adjacent byte fields (a
 * word copied from another record's four bytes, read with PS1_GET_BYTE_QUAD_WORD: the "wide-store" form, R1). PC: each byte gets
 * its lane of word (the PS1's little-endian order). Four 1-byte fields b0..b3 at consecutive offsets, b0 word-aligned.
 *
 * PS1_GET_BYTE_BYTE_HALF_WORD(b0, b1, h2) / PS1_SET_BYTE_BYTE_HALF_WORD(b0, b1, h2, word): the word load / store the original makes
 * (one `lw` / `sw`) over two adjacent byte fields and the halfword after them (a primitive's u0, v0, clut copied whole from a sprite
 * record's u, v, clut: main Hud_draw_sprite, m7-mainpromo5). PC: b0 | b1 << 8 | h2 << 16, and each field its lane of word. b0
 * word-aligned, b1 at +1, h2 at +2.
 *
 * An unset local (R2) uses PS1_RESIDUE(lv) (include/ps1ptr.h): nothing on the PS1, where the original leaves the slot
 * unwritten; 0 on the PC, the value the FUNCTIONAL bodies and functests use.
 *
 * PS1_GET_BYTES_S16(p): signed twin of PS1_GET_BYTES_HALF, preserving the original lh (cast-read, R1 user 2026-11-19).
 *
 * PS1_COPY_BYTES8_WORDS(dst, lo, hi): copy two adjacent real word fields into an eight-byte object through the original
 * byte-aligned view (incompatible-view, R1 user 2026-11-19; Q1 2026-11-27). PC copies each word's four little-endian bytes;
 * each word is evaluated once. The caller must prove lo and hi are adjacent four-byte fields (for example with record-offset
 * STATIC_ASSERTs); the PC arm checks their widths. dst is a Ps1Bytes8_ byte buffer.
 * PS1_COPY_BYTES8_HALVES(d0, d1, d2, d3, s0, s1, s2, s3): copy four adjacent real halfword fields (s0..s3) onto four adjacent
 * real halfword fields (d0..d3) as one eight-byte block through the original byte-aligned view (incompatible-view; OF1-Q1 (b),
 * user 2026-12-02). PS1 copies the block at d0/s0 (lwl/lwr/swl/swr); PC reads the four sources, then stores the four fields.
 * The caller must prove each group adjacent (record-offset STATIC_ASSERTs); the PC arm checks their widths.
 * PS1_SET_BYTES_HALF(p, value): original halfword store into two consecutive bytes of a declared byte array (partial-field-store,
 * R1 user 2026-11-19; Q1 2026-11-27). PC writes the two array elements; pointer and value evaluated once.
 *
 * PS1_SET_CAMERA_PROBE(probe, py, pz, x, y, z): FM8-R R2 (user 2026-11-30). PC probe is one eight-byte
 * SVECTOR at probe[0]; stores vx/vy/vz and preserves its padding. PS1 names three scalar halfwords for gp-relative stores.
 * Each input value is evaluated once; the unused PC py/pz names need no declarations.
 *
 * PS1_GET_SCRATCH_WORD(off) / PS1_SET_SCRATCH_WORD(off, word): the word the original loads (one `lw`) or stores (one `sw`) at the
 * scratchpad offset `off` (FP6-Q1 (a), user 2026-12-02; the "cast-read" form and its store, R1: the scratchpad has no declared
 * fields, so the access is a cast of its address). PS1: that access through MEMMAP_PTR(SCRATCHPAD(off)), the cast only here. PC: the
 * word's four bytes read or written in the PS1's little-endian order; `off` a word-aligned constant, `word` evaluated once.
 * PS1_GET_SCRATCH_HALF(off): the halfword twin of the read (one `lhu`), under the same ruling. PC: the two bytes in the same order;
 * `off` a halfword-aligned constant.
 *
 * PS1_DRAW_TIMER_LAST(): the word that holds the draw timers' last VSync(1) reading, the game variable Draw_timer_last, as an lvalue where
 * the original reaches it through its numeric address held in a saved register (`lui` / `ori`, which cc1 emits for a number and never
 * for a symbol): the one [M27] exception (FP6S-Q1 (a), user 2026-12-03; docs/lane-rules-promotion.md), this word only. PS1: the word at
 * the memmap.h constant DRAW_TIMER_LAST. PC: the extern's element Draw_timer_last[0], the same object. Reads and stores share the shape.
 *
 * PS1_GET_BYTES_SVECTOR(p): the SVECTOR the original copies (lwl/lwr, the struct's 2-byte alignment) out of eight bytes of a
 * declared byte array (FP6-Q1 (a), user 2026-12-02; the "incompatible-view" form, R1: `*(SVECTOR *)&pool[off + 0xAC]`, a slot of
 * the 32-slot pool Pool_class60_records that every unit declares as bytes). PC: vx, vy, vz and pad each from its two bytes in the PS1's
 * little-endian order (ps1_get_bytes_svector_, include/psyq/libgte.h). p a `u8 *` into the byte array, evaluated once.
 *
 * PS1_COPY_OVERLAP(dst, src): the struct copy the original makes from *src to *dst, two pointers to objects of one size that
 * may overlap (FP8-Q1, user 2026-12-02; the "overlap" form: main Map_probe_move_blocked copies its two 8-byte points to scratchpad 0xC0
 * and 0xC8, and a caller may pass a point that lies inside that area). PS1: the plain assignment `*dst = *src`, which cc1
 * compiles as the original's block move (for up to eight bytes both words are loaded before the first store). PC: memmove
 * (through include/psyq/libc.h, C4: the file that uses the macro includes it), which is defined for overlapping objects and
 * gives that same result. Objects of at most eight bytes (a larger block move stores before its last load); each pointer
 * evaluated once. MC-Q1 (user 2026-12-04) admits it also for the point copies of main Map_probe_floor, Map_probe_ceiling,
 * Map_wall_probe and Map_probe_trigger_part, and F069-Q1 (a) (user 2026-12-07) for that of Map_ground_height (tools/fakematch.py
 * SCOPED_SPLIT holds it to the functions it lists).
 *
 * PS1_CALL_STALE_ARG(Fn1, Fn2, v, a0, a1): the call through the code address v that the original makes with a0 alone, its second
 * parameter's register a1 left holding a1, the value an earlier statement put there (MC-Q2, user 2026-12-04; the
 * "incompatible-call" form, opened for one call: main Map_trigger_lookup's box test, which the asm calls with the box alone while
 * a1 still holds the scratchpad address 0x1F8000C0 of the probe copy before it). PS1: the call through Fn1, the one-parameter
 * function type, with a0 (a1 is not evaluated). PC: the call through Fn2, the table's real two-parameter type, with a0 and a1,
 * so the callee gets the value the PS1 one finds in its register. Fn1 and Fn2 typedefs of function types, a1 without side effects.
 *
 * PS1_CALL_EXTRA_ARG(FnWide, v, a0, a1, extra, pc_call): the call through the code address v that the original makes with one
 * argument more than the callee's prototype takes, the extra value last (PROMO-F138-Q1 (a), user 2026-12-12; the mirror of
 * PS1_CALL_STALE_ARG, the "incompatible-call" form opened for one call: st02 Stg_init_sequence_actor_cd's call of Table_lookup_entry_stage,
 * whose asm sets a2 = 0 that the callee never reads). PS1: the call through FnWide, the wide function type, with a0, a1 and
 * extra (pc_call is not evaluated). PC: extra evaluated once and discarded, then pc_call, the caller's compatible call with the
 * prototype's own arguments (for that call the shared stage_entry_register hook, as St02_init_flight_motion_object makes it);
 * a0 and a1 are not evaluated there, so pc_call names them itself. FnWide a typedef of a function type; a0, a1 and extra
 * without side effects.
 *
 * PS1_CALL_MATRIX_WORDS(fn, arg, w0, w1, w2, w3, w4, w5, w6, w7): the call `fn(arg, m)` the original makes with m the address
 * of eight adjacent word fields that the record declares where it keeps a MATRIX (FP7FIX-Q1 (a), user 2026-12-03; the
 * "incompatible-view" form, R1: main Stage_fade_step hands the words at +0x18..+0x34 of its effect record to RotMatrixY). PS1:
 * that call with the first word's address as the MATRIX pointer, the cast only here. PC: a MATRIX object filled from the eight
 * words (0..4 the rotation halfwords in pairs and m[2][2] with the padding, 5..7 the translation), the call on it, and the eight
 * words stored back from it (ps1_matrix_set_words_ / ps1_matrix_get_word_, include/psyq/libgte.h), so the callee reads and
 * writes a real MATRIX and the record only its declared words. Eight real u32/s32 fields on one base without side effects,
 * adjacent in address order, the first word-aligned (the caller proves the offsets, e.g. with STATIC_ASSERTs; the PC arm checks
 * the widths); fn a function taking (s32, MATRIX *); arg evaluated once.
 *
 * PS1_SET_BYTES_MATRIX(p, w0, w1, w2, w3, w4, w5, w6, w7): the eight word stores the original makes over a MATRIX that a record
 * reached only as a byte array (`u8 *`) keeps at p (F066-Q1 (a), user 2026-12-05 20:4x: main Effect_scale_start resets the
 * matrix at +0x18 of its effect record to the identity as eight `sw`, the m[0][0]/m[0][1], ..., m[2][2]/padding pairs and the
 * translation). PS1: those eight stores through a word view of p, the cast only here, in word order. PC: the words given to a
 * MATRIX object's members and its 32 bytes written to p in the PS1 layout (ps1_set_bytes_matrix_, include/psyq/libgte.h).
 * p a byte pointer without side effects, word-aligned on the PS1; each word evaluated once.
 *
 * ps1-split macros: PS1_SET_CAMERA_PROBE, PS1_COPY_OVERLAP, PS1_CALL_STALE_ARG, PS1_CALL_EXTRA_ARG, PS1_CALL_MATRIX_WORDS, PS1_SET_BYTES_MATRIX, PS1_GET_HALF_PAIR_WORD, PS1_GET_BYTE_QUAD_WORD, PS1_GET_HALF_BYTE_BYTE_WORD, PS1_OR_HALF_PAIR_WORD, PS1_GET_WORD_HI_S16, PS1_GET_WORD_HI_U16,
 * PS1_AND_WORD_LO_U16, PS1_OR_WORD_VIA, PS1_SET_HALF_VIA, PS1_SET_MATRIX_PAD_WORD, PS1_SET_MATRIX_ROT_WORDS, PS1_SET_WORD_HALF, PS1_SET_WORD_BYTE,
 * PS1_GET_BYTES_S16, PS1_COPY_BYTES8_WORDS, PS1_COPY_BYTES8_HALVES, PS1_SET_BYTES_HALF, PS1_COPY_BYTES8, PS1_GET_BYTES_HALF, PS1_SET_WORD_SCALAR, PS1_COPY_BYTES8_VIEW, PS1_SET_BYTE_QUAD_WORD, PS1_GET_S8_SCALAR, PS1_GET_BYTE_BYTE_HALF_WORD, PS1_SET_BYTE_BYTE_HALF_WORD, PS1_GET_SCRATCH_WORD, PS1_SET_SCRATCH_WORD, PS1_GET_BYTES_SVECTOR, PS1_RESIDUE (include/ps1ptr.h) (user 2026-11-19, R1/R2) */
typedef struct { u8 b[8]; } Ps1Bytes8_;
#ifdef VERSION_PC
#define PS1_SET_CAMERA_PROBE(probe, py, pz, x, y, z) do { (void)sizeof(char[1 - 2 * (sizeof((probe)[0]) != 8)]); (probe)[0].vx = (x); (probe)[0].vy = (y); (probe)[0].vz = (z); } while (0)
#define PS1_GET_HALF_PAIR_WORD(lo, hi) ((u32)*PS1_HALF_FIELD_(lo) | (u32)*PS1_HALF_FIELD_(hi) << 16)
#define PS1_GET_BYTE_QUAD_WORD(b0, b1, b2, b3) \
    ((u32)*PS1_BYTE_FIELD_(b0) | (u32)*PS1_BYTE_FIELD_(b1) << 8 | (u32)*PS1_BYTE_FIELD_(b2) << 16 | (u32)*PS1_BYTE_FIELD_(b3) << 24)
#define PS1_GET_HALF_BYTE_BYTE_WORD(h0, b2, b3) \
    ((u32)*PS1_HALF_FIELD_(h0) | (u32)*PS1_BYTE_FIELD_(b2) << 16 | (u32)*PS1_BYTE_FIELD_(b3) << 24)
static inline void ps1_or_half_pair_word_(u16 *lo, u16 *hi, u32 mask) { *lo |= (u16)mask; *hi |= (u16)(mask >> 16); }
#define PS1_OR_HALF_PAIR_WORD(lo, hi, mask) ps1_or_half_pair_word_(PS1_HALF_FIELD_(lo), PS1_HALF_FIELD_(hi), (u32)(mask))
#define PS1_GET_WORD_HI_S16(word) ((s16)((u32)(word) >> 16 + 0 * sizeof(char[1 - 2 * (sizeof(word) != 4)])))
#define PS1_GET_WORD_HI_U16(word) ((u16)((u32)(word) >> 16 + 0 * sizeof(char[1 - 2 * (sizeof(word) != 4)])))
#define PS1_AND_WORD_LO_U16(word, mask) ((word) &= (u32)(u16)(mask) | 0xFFFF0000u + 0 * sizeof(char[1 - 2 * (sizeof(word) != 4)]))
#define PS1_OR_WORD_VIA(base, off, word, mask) ((void)(base), (word) |= (u32)(mask) + 0 * sizeof(char[1 - 2 * (sizeof(word) != 4)]))
#define PS1_SET_HALF_VIA(base, off, half, value) ((void)(base), (half) = (value) + 0 * sizeof(char[1 - 2 * (sizeof(half) != 2)]))
#define PS1_COPY_BYTES8(dst, src) ((dst) = (src), (void)sizeof(char[1 - 2 * (sizeof(src) != 8)]))
#define PS1_GET_BYTES_HALF(p) ((u16)((u32)((const u8 *)(p))[0] | (u32)((const u8 *)(p))[1] << 8))
#define PS1_GET_BYTES_S16(p) ((s16)((u32)((const u8 *)(p))[0] | (u32)((const u8 *)(p))[1] << 8))
#define PS1_SET_WORD_SCALAR(word, v) ((word) = (v) + 0 * sizeof(char[1 - 2 * (sizeof(word) != 4)]))
#define PS1_GET_S8_SCALAR(field) ((s8)(field) + 0 * sizeof(char[1 - 2 * (sizeof(field) != 1)]))
static inline void ps1_copy_bytes8_(void *dst, const void *src) {
    u32 i_;
    for (i_ = 0; i_ < 8; i_++) {
        ((u8 *)dst)[i_] = ((const u8 *)src)[i_];
    }
}
#define PS1_COPY_BYTES8_VIEW(dst, src) \
    (ps1_copy_bytes8_(&(dst), &(src)), (void)sizeof(char[1 - 2 * (sizeof(dst) != 8 || sizeof(src) != 8)]))
static inline Ps1Bytes8_ ps1_copy_bytes8_words_(u32 lo, u32 hi) {
    Ps1Bytes8_ dst;
    u32 i_;
    for (i_ = 0; i_ < 4; i_++) {
        dst.b[i_] = (u8)(lo >> (i_ * 8));
        dst.b[i_ + 4] = (u8)(hi >> (i_ * 8));
    }
    return dst;
}
#define PS1_COPY_BYTES8_WORDS(dst, lo, hi) \
    ((dst) = ps1_copy_bytes8_words_((u32)(lo), (u32)(hi)), (void)sizeof(char[1 - 2 * (sizeof(lo) != 4 || sizeof(hi) != 4)]))
static inline void ps1_copy_bytes8_halves_(u16 *d0, u16 *d1, u16 *d2, u16 *d3, const u16 *s0, const u16 *s1, const u16 *s2,
                                           const u16 *s3) {
    u16 h0_ = *s0, h1_ = *s1, h2_ = *s2, h3_ = *s3;
    *d0 = h0_;
    *d1 = h1_;
    *d2 = h2_;
    *d3 = h3_;
}
#define PS1_COPY_BYTES8_HALVES(d0, d1, d2, d3, s0, s1, s2, s3) \
    ps1_copy_bytes8_halves_(PS1_HALF_FIELD_(d0), PS1_HALF_FIELD_(d1), PS1_HALF_FIELD_(d2), PS1_HALF_FIELD_(d3), PS1_HALF_FIELD_(s0), \
                            PS1_HALF_FIELD_(s1), PS1_HALF_FIELD_(s2), PS1_HALF_FIELD_(s3))
static inline void ps1_set_bytes_half_(u8 *p, u16 value) { p[0] = (u8)value; p[1] = (u8)(value >> 8); }
#define PS1_SET_BYTES_HALF(p, value) ps1_set_bytes_half_((p), (u16)(value))
#define PS1_SET_BYTE_QUAD_WORD(b0, b1, b2, b3, word) \
    ((b0) = (u8)((u32)(word) + 0 * sizeof(char[1 - 2 * (sizeof(b0) != 1 || sizeof(b1) != 1 || sizeof(b2) != 1 || sizeof(b3) != 1)])), \
     (b1) = (u8)((u32)(word) >> 8), (b2) = (u8)((u32)(word) >> 16), (b3) = (u8)((u32)(word) >> 24))
#define PS1_GET_BYTE_BYTE_HALF_WORD(b0, b1, h2) \
    ((u32)*PS1_BYTE_FIELD_(b0) | (u32)*PS1_BYTE_FIELD_(b1) << 8 | (u32)*PS1_HALF_FIELD_(h2) << 16)
#define PS1_SET_BYTE_BYTE_HALF_WORD(b0, b1, h2, word) \
    (*PS1_BYTE_FIELD_(b0) = (u8)(u32)(word), *PS1_BYTE_FIELD_(b1) = (u8)((u32)(word) >> 8), *PS1_HALF_FIELD_(h2) = (u16)((u32)(word) >> 16))
static inline u32 ps1_word_put_(u32 w, u32 shift, u32 mask, u32 v) { return (w & ~(mask << shift)) | ((v & mask) << shift); }
#define PS1_SET_WORD_HALF(word, n, v) \
    ((word) = ps1_word_put_((u32)(word), 16u * (n), 0xFFFFu, (u32)(v)) + 0 * sizeof(char[1 - 2 * (sizeof(word) != 4 || (n) > 1)]))
#define PS1_SET_WORD_BYTE(word, n, v) \
    ((word) = ps1_word_put_((u32)(word), 8u * (n), 0xFFu, (u32)(v)) + 0 * sizeof(char[1 - 2 * (sizeof(word) != 4 || (n) > 3)]))
/* the typed helper ps1_set_matrix_pad_word_ is in include/psyq/libgte.h, beside the MATRIX layout it asserts */
#define PS1_SET_MATRIX_PAD_WORD(mat, word) ps1_set_matrix_pad_word_(&(mat), (u32)(word))
#define PS1_SET_MATRIX_ROT_WORDS(mat, w0, w1, w2, w3, w4) \
    ps1_set_matrix_rot_words_(&(mat), (u32)(w0), (u32)(w1), (u32)(w2), (u32)(w3), (u32)(w4))
/* the typed helpers ps1_matrix_set_words_ and ps1_matrix_get_word_ are in include/psyq/libgte.h too */
#define PS1_CALL_MATRIX_WORDS(fn, arg, w0, w1, w2, w3, w4, w5, w6, w7) \
    do { \
        MATRIX ps1_mat_; \
        (void)sizeof(char[1 - 2 * (sizeof(w0) != 4 || sizeof(w1) != 4 || sizeof(w2) != 4 || sizeof(w3) != 4 || \
                                   sizeof(w4) != 4 || sizeof(w5) != 4 || sizeof(w6) != 4 || sizeof(w7) != 4)]); \
        ps1_matrix_set_words_(&ps1_mat_, (u32)(w0), (u32)(w1), (u32)(w2), (u32)(w3), (u32)(w4), (u32)(w5), (u32)(w6), (u32)(w7)); \
        fn((arg), &ps1_mat_); \
        (w0) = ps1_matrix_get_word_(&ps1_mat_, 0); \
        (w1) = ps1_matrix_get_word_(&ps1_mat_, 1); \
        (w2) = ps1_matrix_get_word_(&ps1_mat_, 2); \
        (w3) = ps1_matrix_get_word_(&ps1_mat_, 3); \
        (w4) = ps1_matrix_get_word_(&ps1_mat_, 4); \
        (w5) = ps1_matrix_get_word_(&ps1_mat_, 5); \
        (w6) = ps1_matrix_get_word_(&ps1_mat_, 6); \
        (w7) = ps1_matrix_get_word_(&ps1_mat_, 7); \
    } while (0)
static inline u32 ps1_get_bytes_word_(const u8 *p) { return (u32)p[0] | (u32)p[1] << 8 | (u32)p[2] << 16 | (u32)p[3] << 24; }
static inline void ps1_set_bytes_word_(u8 *p, u32 word) {
    p[0] = (u8)word;
    p[1] = (u8)(word >> 8);
    p[2] = (u8)(word >> 16);
    p[3] = (u8)(word >> 24);
}
#define PS1_GET_SCRATCH_WORD(off) \
    ((u32)(ps1_get_bytes_word_(MEMMAP_PTR(SCRATCHPAD(off))) + 0 * sizeof(char[1 - 2 * (((off) & 3) != 0)])))
#define PS1_SET_SCRATCH_WORD(off, word) \
    (ps1_set_bytes_word_(MEMMAP_PTR(SCRATCHPAD(off)), (u32)(word)), (void)sizeof(char[1 - 2 * (((off) & 3) != 0)]))
/* ps1-split macros: PS1_GET_SCRATCH_HALF (FP6-Q1 (a), user 2026-12-02) */
static inline u16 ps1_get_bytes_half_(const u8 *p) { return (u16)(p[0] | p[1] << 8); }
#define PS1_GET_SCRATCH_HALF(off) \
    ((u16)(ps1_get_bytes_half_(MEMMAP_PTR(SCRATCHPAD(off))) + 0 * sizeof(char[1 - 2 * (((off) & 1) != 0)])))
/* ps1-split macros: PS1_DRAW_TIMER_LAST ([M27] exception FP6S-Q1 (a), user 2026-12-03). The extern is spelled with the builtin type
 * behind s32 (common.h: `typedef signed int sint32`), the same type as the units' own `extern s32 Draw_timer_last[]`, so this header still
 * needs only u8, u16 and u32 from its includer (tests/test_pc_check.py, test_extern_bounds_exclusions_pass). */
extern signed int Draw_timer_last[];
#define PS1_DRAW_TIMER_LAST() (Draw_timer_last[0])
/* the typed helper ps1_get_bytes_svector_ is in include/psyq/libgte.h, beside the SVECTOR layout it reads into */
#define PS1_GET_BYTES_SVECTOR(p) ps1_get_bytes_svector_(p)
/* the typed helper ps1_set_bytes_matrix_ is in include/psyq/libgte.h, beside ps1_matrix_set_words_ */
#define PS1_SET_BYTES_MATRIX(p, w0, w1, w2, w3, w4, w5, w6, w7) \
    ps1_set_bytes_matrix_((p), (u32)(w0), (u32)(w1), (u32)(w2), (u32)(w3), (u32)(w4), (u32)(w5), (u32)(w6), (u32)(w7))
#define PS1_COPY_OVERLAP(dst, src) \
    ((void)memmove((dst), (src), sizeof *(dst) + 0 * sizeof(char[1 - 2 * (sizeof *(dst) != sizeof *(src) || sizeof *(dst) > 8)])))
#define PS1_CALL_STALE_ARG(Fn1, Fn2, v, a0, a1) (PS1_FN(Fn2, v)((a0), (a1)))
#define PS1_CALL_EXTRA_ARG(FnWide, v, a0, a1, extra, pc_call) ((void)(extra), (pc_call))
#else
#define PS1_SET_CAMERA_PROBE(probe, py, pz, x, y, z) (*PS1_P(s16, PS1_A(&(probe))) = (x), *PS1_P(s16, PS1_A(&(py))) = (y), *PS1_P(s16, PS1_A(&(pz))) = (z))
#define PS1_GET_HALF_PAIR_WORD(lo, hi) (*(u32 *)&(lo))
#define PS1_GET_BYTE_QUAD_WORD(b0, b1, b2, b3) (*(u32 *)&(b0))
#define PS1_GET_HALF_BYTE_BYTE_WORD(h0, b2, b3) (*(u32 *)&(h0))
#define PS1_OR_HALF_PAIR_WORD(lo, hi, mask) (*(u32 *)&(lo) |= (u32)(mask))
#define PS1_GET_WORD_HI_S16(word) (((s16 *)&(word))[1])
#define PS1_GET_WORD_HI_U16(word) (((u16 *)&(word))[1])
#define PS1_AND_WORD_LO_U16(word, mask) (*(u16 *)&(word) &= (mask))
#define PS1_OR_WORD_VIA(base, off, word, mask) (*(u32 *)((u8 *)(base) + (off)) |= (u32)(mask))
#define PS1_SET_HALF_VIA(base, off, half, value) (*(s16 *)((u32)(base) + (off)) = (value))
#define PS1_SET_MATRIX_PAD_WORD(mat, word) (*(u32 *)&(mat).m[2][2] = (u32)(word))
typedef struct { u32 w[5]; } Ps1MatrixRotWords_;
#define PS1_SET_MATRIX_ROT_WORDS(mat, w0, w1, w2, w3, w4) \
    (((Ps1MatrixRotWords_ *)&(mat))->w[0] = (u32)(w0), ((Ps1MatrixRotWords_ *)&(mat))->w[1] = (u32)(w1), \
     ((Ps1MatrixRotWords_ *)&(mat))->w[2] = (u32)(w2), ((Ps1MatrixRotWords_ *)&(mat))->w[3] = (u32)(w3), \
     ((Ps1MatrixRotWords_ *)&(mat))->w[4] = (u32)(w4))
#define PS1_CALL_MATRIX_WORDS(fn, arg, w0, w1, w2, w3, w4, w5, w6, w7) fn((arg), (MATRIX *)&(w0))
#define PS1_SET_WORD_HALF(word, n, v) (((u16 *)&(word))[n] = (v))
#define PS1_COPY_BYTES8(dst, src) (*(Ps1Bytes8_ *)&(dst) = *(Ps1Bytes8_ *)&(src))
#define PS1_GET_BYTES_HALF(p) (*(u16 *)(p))
#define PS1_GET_BYTES_S16(p) (*(s16 *)(p))
#define PS1_SET_WORD_SCALAR(word, v) (*(u32 *)&(word) = (u32)(v))
#define PS1_GET_S8_SCALAR(field) (*(s8 *)&(field))
#define PS1_COPY_BYTES8_VIEW(dst, src) (*(Ps1Bytes8_ *)&(dst) = *(Ps1Bytes8_ *)&(src))
#define PS1_COPY_BYTES8_WORDS(dst, lo, hi) (*(Ps1Bytes8_ *)&(dst) = *(Ps1Bytes8_ *)&(lo))
#define PS1_COPY_BYTES8_HALVES(d0, d1, d2, d3, s0, s1, s2, s3) (*(Ps1Bytes8_ *)&(d0) = *(Ps1Bytes8_ *)&(s0))
#define PS1_SET_BYTES_HALF(p, value) (*(u16 *)(p) = (value))
#define PS1_SET_BYTE_QUAD_WORD(b0, b1, b2, b3, word) (*(u32 *)&(b0) = (u32)(word))
#define PS1_SET_WORD_BYTE(word, n, v) (((u8 *)&(word))[n] = (v))
#define PS1_GET_BYTE_BYTE_HALF_WORD(b0, b1, h2) (*(u32 *)&(b0))
#define PS1_SET_BYTE_BYTE_HALF_WORD(b0, b1, h2, word) (*(u32 *)&(b0) = (u32)(word))
#define PS1_GET_SCRATCH_WORD(off) (*(u32 *)MEMMAP_PTR(SCRATCHPAD(off)))
#define PS1_SET_SCRATCH_WORD(off, word) (*(u32 *)MEMMAP_PTR(SCRATCHPAD(off)) = (u32)(word))
#define PS1_GET_SCRATCH_HALF(off) (*(u16 *)MEMMAP_PTR(SCRATCHPAD(off)))
#define PS1_DRAW_TIMER_LAST() (*(s32 *)MEMMAP_PTR(DRAW_TIMER_LAST))
#define PS1_GET_BYTES_SVECTOR(p) (*(SVECTOR *)(p))
#define PS1_SET_BYTES_MATRIX(p, w0, w1, w2, w3, w4, w5, w6, w7) \
    (((u32 *)(p))[0] = (u32)(w0), ((u32 *)(p))[1] = (u32)(w1), ((u32 *)(p))[2] = (u32)(w2), ((u32 *)(p))[3] = (u32)(w3), \
     ((u32 *)(p))[4] = (u32)(w4), ((u32 *)(p))[5] = (u32)(w5), ((u32 *)(p))[6] = (u32)(w6), ((u32 *)(p))[7] = (u32)(w7))
#define PS1_COPY_OVERLAP(dst, src) (*(dst) = *(src))
#define PS1_CALL_STALE_ARG(Fn1, Fn2, v, a0, a1) (PS1_FN(Fn1, v)(a0))
#define PS1_CALL_EXTRA_ARG(FnWide, v, a0, a1, extra, pc_call) (PS1_FN(FnWide, v)((a0), (a1), (extra)))
#endif

#if !defined(VERSION_PC) && !defined(PERMUTER) && !defined(M2CTX)
#define PS1_SP_BELOW(limit) ({ u32 ps1_below_; __asm__ volatile("sltu\t%0,$sp,%1" : "=r"(ps1_below_) : "r"(limit)); ps1_below_; })
/* `break hi, lo` (the disassembler's spelling): opcode 0, hi in bits 16-25, lo in bits 6-15, funct 0x0D */
#define PS1_BREAK(hi, lo) __asm__ volatile(".word %0" : : "i"((((hi) & 0x3FF) << 16) | (((lo) & 0x3FF) << 6) | 0x0D))
#elif defined(VERSION_PC)
#define PS1_SP_BELOW(limit) ((void)(limit), (u32)0)
#define PS1_BREAK(hi, lo) PC_HOOK(break_trap, (hi), (lo))
#else /* M2CTX or PERMUTER */
u32 ps1_sp_below_(u32 limit);
void ps1_break_(u32 hi, u32 lo);
#define PS1_SP_BELOW(limit) ps1_sp_below_((u32)(limit))
#define PS1_BREAK(hi, lo) ps1_break_((hi), (lo))
#endif

#ifdef VERSION_PC
static inline int ps1_div_(int n, int d) {
    if (d == 0) {
        PS1_BREAK(7, 0);
    }
    if (d == -1 && n == -0x7FFFFFFF - 1) {
        PS1_BREAK(6, 0);
    }
    return n / d;
}
#define PS1_DIV(n, d) ps1_div_((n), (d))
#else
#define PS1_DIV(n, d) ((n) / (d))
#endif

#endif
