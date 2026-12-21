#!/usr/bin/env python3
"""subreclint.py --range BASE..TIP [--root DIR] [--build-dir DIR] [--selftest]

The sub-record typing lint (m7-retrotool26, retro 2026-12-07 #1). The subrec tasks replace byte-offset views (`/* PS1-layout */` sites) with
typed fields, and their reviews kept sending them back for the same two rules. This lint checks both against the BUILT OBJECT, not a report:

  sign / width   Every typed access the range introduced (an access on an added line of a changed function that BASE's text of that function
                 does not already hold) is mapped to the load/store opcodes at its offset in the function's object code (the TIP ELF). A load must
                 agree with the field's declared type: `lb` -> s8, `lbu` -> u8, `lh` -> s16, `lhu` -> u16, `lw`/`lwl`/`lwr`/`lwc2` -> 32-bit;
                 stores are width-only. An explicit cast of the same width on the access (`(u16)r->f56`) is the access's type.
  cast-sign      A typed access that replaced a raw view at the same offset and width in the same function (`*(s32 *)((u8 *)r + 0x48)` ->
                 `r->f48`; `u8 *w = (u8 *)r + 0x14; w[8] = v` -> `area->key = v`) keeps the view's signedness, for loads AND stores of
                 every width, with no waiver (retrotool28, subrec79 #1): a load of the field elsewhere proves the FIELD's type, not that
                 this site may change its access type; the fix is to keep the access raw and tagged, never a cast to the field's type on
                 the new access. Only a replaced view whose own signedness is undecidable (plain `char`) keeps the old store waiver: a
                 load of the same field elsewhere in the file that shows the declared signedness (subrec33's `frames`). A BASE field
                 retyped to the other signedness is `cast-sign` for a word or a store (`retyped`). The access's type here is its
                 EFFECTIVE type, as for `sign`: an explicit cast of the access's own width (`(u32)g->f4C` replacing `*(u32 *)(g + 0x4C)`,
                 f4C s32) is the access's type; a cast to the field's own type changes nothing; a cast of another width is ignored
                 (m7-subreclint3).
  M33            Every NEW scalar or aggregate field (a member of a record type defined in a changed file that BASE's type of that name, or the
                 same-size type the range removed, lacks at that offset, width and signedness) needs LOADS in at least two DISTINCT functions
                 that name the field: a load at its offset with its width and signedness (any load inside an aggregate), or keep a raw view
                 of it with an explicit cast of that width and signedness (`*(u16 *)((u8 *)r + 0xC0)`, `u16 *p = (u16 *)((u8 *)r + 0xBC); p[2]`).
                 Stores, init clears and repeated reads in one function do not count. Padding (`pad*`, `unk*`, `_*`) is not a field. An
                 aggregate with fewer than two readers whose address is taken (`&r->mat` to a call) is `unproven`, not M33. A reader counts
                 only when its load's base holds the record's ABI parameter ($a0-$a3) at the access's offset from it: the parameter
                 register itself, or (m7-subreclint3) the parameter moved to a saved register in the entry block (`move $s0,$a0` before
                 the first branch or in its delay slot, $a0 not written before it, no other write to $s0 before the load and only
                 `lw $s0,N($sp)` restores after it; `Provenance`); a view local's reader (`G *g = (G *)((u8 *)r + 0x328); g->child0`)
                 is tied to `r`'s register at 0x328 + the member's offset, also when the compiler keeps the view in a saved register
                 (`addiu $s1,$s0,0x328` as that register's one entry-block write, from a parameter or a traced saved register; the
                 load at 0x50($s1) is r + 0x378; m7-subreclint3 r1). A typed reader whose matching load has another base (a local,
                 a saved register written twice) is an unproven reader: when proven + unproven readers reach two but proven ones alone
                 do not, the field is `unproven`, not M33. A `PS1_P(T, x)->f` (PC rule C1; `((T *)(x))->f` on the PS1 side; also
                 `PS1_P(T, x)[K].f` and a local `T *e = PS1_P(T, x);` never reassigned) is a typed read of T.f: with x a parameter it
                 is tied to that register; with x a u32 field of a record parameter (`((H *)p)->cb`, `h->cb`) it is tied when the
                 load's base holds the word `lw`'d from that parameter at cb's offset (`Provenance.via`: a straight line, no branch
                 target, returning call or other write in between; a saved register as `trace` rules; m7-subreclint4). A `switch`'s jump
                 table is read from the linked image for its targets (`jump_table`); a local `T *e;` whose one write is `e = PS1_P(T, x);`
                 reads like an initialised one. Readers are counted by (source file, function) (m7-subreclint3): the st09
                 and st1d copies of one function are two readers; output names a reader `dir/file.c:name` when its name is in two files.
                 Besides typed reads, these count when their PS1 load matches: a kept raw view of the record (the record variable
                 declared of the type) at the field's offset, width and signedness; a typed read through a cast of a variable of
                 the record type (`((St17SparkEmitter *)emitter)->anchor`, `emitter` a `StgFx *`) at the same offset, width and
                 signedness; and either of these, or a typed read, inside a held body: a `#ifdef NON_MATCHING` C body (FUNCTIONAL for the
                 PC build) over its INCLUDE_ASM function is read by its C text and proven by the original's asm loads (a VERSION_PC-only
                 body is not read). Files scanned for readers are those that mention the type, named field or not. Only a `*_SET_*`
                 macro's destination arguments are stores (`SET_DESTS`); its value arguments are reads; a SET macro the table lacks is
                 `unproven`.
  unproven       An access the lint cannot map to an opcode (no load or store at its offset in the function, a base whose type it cannot
                 read, a non-constant index, a pointer member followed by `->`) is a finding, never a pass (retro 2026-12-07 #3).
  rename         The subrec keep-rules (m7-subreclint5, retro 2026-12-13 #3; read from the text, no object): a parameter or local of a changed
                 function whose declaration slot (the parameter's position, or a one-for-one replacement in the locals' declaration order)
                 holds another name at TIP, the old name gone from the function, the new one absent from BASE's, both of the same
                 pointer-ness (subrec209: `u8 *slot_bytes` -> `EffectRec *rec`). A new local beside the old ones, or a retype keeping the
                 name, is no rename.
  stride         A pointer stride whose form changed between a changed function's removed and added lines: a byte offset on a byte
                 pointer (`(u8 *)quad + 0x28`, `p += 0x28` with `u8 *p`) became an element step on a typed pointer (`quad + 1`, `p++`,
                 `(T *)q + 1`), or the reverse (subrec227), whatever the bytes; unless the TIP line carries the word `stride-allowed` (the
                 tag a brief that allows the change names). A raw field view `*(T *)((u8 *)q + N)` is no stride, nor is arithmetic on a
                 non-pointer; a stride of the same form is kept.
  note           (no finding, exit unchanged) a new file-local typedef in a changed .c whose members have the
                 offsets and widths of a shared type of `include/` (subrec188: St06SceneCue vs StgCueEnt); names the shared type.
                 Printed before the findings (reportlint [X4] reads the N lines above the summary as the findings).

Accepted forms (everything else is `unproven`; the self-test holds one negative control per form, `ACCEPTED` below):
  `v->a.b[K]` / `((T *)v)->a` with `v` a parameter or local of a record pointer type, K a literal; a view local initialised once from
  `(T *)((u8 *)x + 0xN)` (its accesses may also sit at N + offset from `x`); raw views (BASE side): `*(T *)((u8 *)x + N)`, and a scalar
  pointer local (`u8`/`s8`/`u16`/`s16`/... `*`) initialised from `(T *)((u8 *)x + N)`, `(T *)x + K` (element arithmetic: offset K *
  width) or `(T *)x`, never reassigned (`p++`, `p += 4`, `&p`; a store through it, `*p = v` / `p[I] = v`, is no reassignment), indexed by a literal: `p[I]` is a raw view at offset + I * width; an argument of a `PS1_/STG_ SET_/GET_` field-pair macro
  (the pair's combined width is also accepted at the first field's offset, unsigned); an aggregate member (any load/store inside it).
  An op is "explained" for another access of the same function at the same offset and width (a kept raw view or another field), so a
  load another access needs is not charged to this one.

Reads TIP's and BASE's text from git (any checkout holding both commits; the working tree is not read), and the object code from
`--build-dir` (default `build/us`: `main.elf`, `ovl/<unit>.elf`), which must be built from TIP: the lint refuses (exit 2) when the
checkout's HEAD is not TIP. The BASE object is not read: `make check` proves both builds byte-identical to the original, so BASE's
opcodes at a site are TIP's.
Layouts: extentlint's TypeDB over the PS1 branch of the headers and of the checked .c file itself (a file-local record; the headers'
field-list regions expand inside it too; m7-subreclint3), with field-list regions expanded (also a region made only of other regions,
and through comment lines inside a region) and constant-expression dimensions evaluated; a type a header and the file both define with
different layouts has none (`unproven: type T has two layouts`, never a guess); a partial record (StgRec) is trusted when its
computed size is not larger than the asserted one and every `STATIC_ASSERT(STG_OFF(T, m) == N)` agrees. `--explain-type REV PATH TYPE`
prints a type's layout or why it has none.
Output: one line per finding `file:line field +0xOFF opcode rule: detail`, then `subreclint: N finding(s)`. Exit 0 clean, 1 findings,
2 tool error (usage, git, a missing ELF or symbol). Stdlib only; reuses extentlint's TypeDB/decl reader and tablecheck's ELF reader.
"""
import argparse
import copy
import difflib
import os
import re
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import extentlint  # noqa: E402
import fieldmacros  # noqa: E402

# --- scalar types -----------------------------------------------------------------------------------------------
SCALAR = {"u8": (1, False), "s8": (1, True), "char": (1, True), "uint8": (1, False), "sint8": (1, True),
          "u16": (2, False), "s16": (2, True), "short": (2, True), "uint16": (2, False), "sint16": (2, True),
          "u32": (4, False), "s32": (4, True), "int": (4, True), "long": (4, True), "uint32": (4, False), "sint32": (4, True),
          "ptr": (4, None)}
SIGNED_NAME = {(1, True): "s8", (1, False): "u8", (2, True): "s16", (2, False): "u16", (4, True): "s32", (4, False): "u32", (4, None): "ptr"}

# --- MIPS loads and stores ----------------------------------------------------------------------------------------
LOADS = {0x20: ("lb", 1, True), 0x21: ("lh", 2, True), 0x22: ("lwl", 4, None), 0x23: ("lw", 4, None), 0x24: ("lbu", 1, False),
         0x25: ("lhu", 2, False), 0x26: ("lwr", 4, None), 0x32: ("lwc2", 4, None)}
STORES = {0x28: ("sb", 1), 0x29: ("sh", 2), 0x2A: ("swl", 4), 0x2B: ("sw", 4), 0x2E: ("swr", 4), 0x3A: ("swc2", 4)}
SP, GP = 29, 28

ACCEPTED = [  # (form, the self-test case that proves it passes, the negative control that proves a wrong one fails)
    ("signed halfword field read by lh", "accept_lh", "neg_lhu_s16"),
    ("unsigned halfword field read by lhu", "accept_lhu", "neg_lh_u16"),
    ("byte field read by lb/lbu", "accept_lbu", "neg_lb_u8"),
    ("word field read by lw, same signedness as the replaced view", "accept_lw", "neg_cast_sign"),
    ("store width only", "accept_store", "neg_store_width"),
    ("explicit same-width cast on the access", "accept_cast", "neg_cast_other_width"),
    ("view local from (T *)((u8 *)x + 0xN)", "accept_view", "neg_view_none"),
    ("field-pair macro argument", "accept_macro", "neg_macro_width"),
    ("scalar view local by element arithmetic `u8 *w = (u8 *)r + K;` (w[N] = a raw view, strict sign)", "accept_view_elem",
     "neg_view_elem_sign"),
    ("scalar view local by a plain cast `u16 *p = (u16 *)r;` (p[N] = a raw view at N * 2, strict sign)", "accept_view_cast0",
     "neg_view_cast0_sign"),
    ("a reassigned (walking) scalar pointer is no view", "accept_view_walking", "neg_view_elem_sign"),
    ("a store THROUGH a view local (`*w = 0;`) leaves it a fixed view (retrotool28fix1)", "accept_view_deref", "neg_view_deref_sign"),
    ("a store over a view of stated signedness: no waiver by a proving load", "accept_view_elem", "neg_store_proven_strict"),
    ("a store over a plain-char view (undecidable): waived by a proving load", "accept_char_view_waived", "neg_char_view_unproven"),
    ("aggregate member", "accept_aggregate", "neg_aggregate_none"),
    ("new field with two distinct reading functions", "accept_m33", "neg_m33_store"),
    # m7-subreclint3 (subrechdr2 P2): file-local layouts, effective cast types, saved-register provenance, readers by file + function
    ("a record type defined in the changed .c itself, header regions expanded (`STG_REC_HEAD` in a file-local typedef)",
     "accept_filelocal", "neg_filelocal_conflict"),
    ("a same-width cast is the access's type for cast-sign too (`(u32)g->f4C` over `*(u32 *)(g + 0x4C)`, f4C s32)",
     "accept_cast_effective", "neg_cast_effective_field_type"),
    ("a reader through the record parameter moved to a saved register in the entry block (`move $s0,$a0`, no other write)",
     "accept_m33_saved", "neg_m33_saved_rewritten"),
    ("a view base the compiler keeps in a saved register (`move $s0,$a0; addiu $s1,$s0,0x328`, both in the entry block, one write each)",
     "accept_m33_saved_view", "neg_m33_saved_view_untied"),
    # m7-subreclint3fix1 (subreclint3 review P2 #1, #2)
    ("a record redefined in the changed .c with the header's own layout is no conflict (a local copy TypeDB cannot lay out, e.g. "
     "`u32 pad[N];`, is: unproven)", "accept_filelocal_same", "neg_filelocal_unreadable"),
    ("a parameter captured into a saved register before a call or in its delay slot (`jal h; move $s0,$a0`); after the call has "
     "returned ($a0-$a3 clobbered) it is not", "accept_m33_saved_delay_slot", "neg_m33_saved_after_call"),
    ("readers by source file + function: one function in two overlay files is two readers", "accept_m33_two_files",
     "neg_m33_two_files_one_load"),
    ("a reader through a view local of the record parameter (`G *g = (G *)((u8 *)r + 0x328); g->child0`, load at view + member)",
     "accept_m33_view", "neg_m33_view_member_off"),
    ("a reader through a cast of a record variable (`((Loc *)fx)->anchor`, `fx` of the record type, same offset/width/sign)",
     "accept_m33_castview", "neg_m33_castview_other_type"),
    # m7-subreclint4 (subrec188 review P3 #3): PC rule C1 `PS1_P(T, x)->f` (PS1: `((T *)(x))->f`)
    ("a reader through `PS1_P(T, x)->f`: x a parameter (its register), or a u32 field of a record parameter (`((H *)p)->cb`; the "
     "typed load's base holds the word `lw`'d from parameter + cb on a straight line)", "accept_m33_ps1p", "neg_m33_ps1p_other_type"),
    ("a local initialised from `PS1_P(T, ((H *)p)->cb)` and never reassigned reads like the PS1_P itself", "accept_m33_ps1p_local",
     "neg_m33_ps1p_whole_value"),
]


class ToolError(Exception):
    pass


class Op:
    __slots__ = ("addr", "name", "width", "signed", "load", "base", "off", "origin", "delta", "via")

    def __init__(self, addr, name, width, signed, load, base, off, origin=None, delta=0, via=None):
        self.addr, self.name, self.width, self.signed, self.load, self.base, self.off = addr, name, width, signed, load, base, off
        self.origin, self.delta = origin, delta                # base register = parameter `origin` + `delta` bytes (Provenance.trace)
        self.via = via                                         # base register = the word at parameter + offset (Provenance.via)


SAVED = set(range(16, 24)) | {30}                        # $s0-$s7, $fp/$s8: kept across calls


def gpr_written(w):
    """The general register instruction `w` writes, else None ($zero writes are None)."""
    opc, rs, rt, rd, fn = w >> 26, (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31, w & 63
    r = None
    if opc == 0:
        if fn not in (0x08, 0x0C, 0x0D, 0x11, 0x13, 0x18, 0x19, 0x1A, 0x1B):   # jr, syscall, break, mthi, mtlo, mult(u), div(u)
            r = rd
    elif opc == 1:
        r = 31 if rt in (0x10, 0x11) else None             # bltzal, bgezal
    elif opc == 3:
        r = 31                                             # jal
    elif 0x08 <= opc <= 0x0F or (opc in LOADS and opc != 0x32):
        r = rt
    elif 0x10 <= opc <= 0x13 and rs in (0, 2):
        r = rt                                             # mfcN, cfcN
    return r or None


def is_branch(w):
    """A branch or a register jump (control leaves the straight line); `jal`/`jalr` return and are not."""
    opc, rs, fn = w >> 26, (w >> 21) & 31, w & 63
    return opc in (1, 2, 4, 5, 6, 7) or (opc == 0 and fn == 0x08) or (0x10 <= opc <= 0x13 and rs == 8)


def is_call(w):
    """`jal`, `jalr`, `bltzal`/`bgezal`: control returns after the delay slot with $a0-$a3 (caller-saved) clobbered."""
    opc, rt, fn = w >> 26, (w >> 16) & 31, w & 63
    return opc == 3 or (opc == 0 and fn == 0x09) or (opc == 1 and rt in (0x10, 0x11))


def param_move(w, reg):
    """K (4..7) when `w` is `move reg, $aK` (addu/add/or with $zero), else None."""
    opc, rs, rt, rd, fn = w >> 26, (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31, w & 63
    if opc != 0 or fn not in (0x20, 0x21, 0x25) or rd != reg:
        return None
    src = rs if rt == 0 else rt if rs == 0 else None
    return src if src is not None and 4 <= src <= 7 else None


class Provenance:
    """`origin(i, reg)`: the ABI parameter register ($a0-$a3) the base register `reg` of instruction `i` holds, else None (m7-subreclint3).
    `reg` itself a parameter register: that register (as before). A saved register ($s0-$s7, $fp): proven only when the function's ONE
    write to it before `i` is `move reg, $aK` in the entry block (before the first branch or in its delay slot, so it dominates every
    path; $aK not written before it) and every write to it after `i` is a restore `lw reg, N($sp)` (no loop rewrites it). Anything else
    (another write before `i`, a move past the first branch, a later non-restore write) is None: unproven, never a guess.
    `trace(i, reg)`: (parameter, delta) when `reg` holds the parameter plus a constant: as above, or (m7-subreclint3 r1, the st09/st1d
    `Stg_actor_with_children_defeat` view base) the ONE write is `addiu reg, src, N` in the entry block with `src` a parameter register
    not written before it (delta N) or a saved register that itself traces at that point (delta its own + N).
    m7-subreclint3fix1: a capture of a parameter register ($a0-$a3: `move reg,$aK` or `addiu reg,$aK,N`) after a call has returned is
    None: the callee may have clobbered the caller-saved argument registers. A capture BEFORE the call, or IN the call's delay slot
    (it executes before control reaches the callee, so it still reads the caller's $aK), keeps its provenance; the saved register
    itself survives later calls."""

    def __init__(self, words, addr=0, mem=None):
        self.words = words
        self.first_branch = next((j for j, w in enumerate(words) if is_branch(w)), len(words))
        self.calls = [j for j, w in enumerate(words) if is_call(w)]
        self.writes = {}
        for j, w in enumerate(words):
            r = gpr_written(w)
            if r is not None:
                self.writes.setdefault(r, []).append(j)
        self.cache = {}
        self.targets, self.unknown_targets = branch_targets(words, addr, mem)

    def arg_live(self, m, k):
        """$aK at instruction `m` still holds the caller's argument: not written before `m`, and no call returned before `m` (a call
        at `c` returns after its delay slot `c + 1`; a capture at `c + 1` is still before the callee)."""
        return not any(j < m for j in self.writes.get(k, [])) and not any(c + 1 < m for c in self.calls)

    def origin(self, i, reg):
        t = self.trace(i, reg)
        return None if t is None else t[0]

    def trace(self, i, reg, depth=0):
        if 4 <= reg <= 7:
            return (reg, 0)
        if reg not in SAVED or depth > 7:
            return None
        ws = self.writes.get(reg, [])
        before = [j for j in ws if j < i]
        if len(before) != 1 or before[0] > self.first_branch + 1:
            return None
        m = before[0]
        for j in ws:
            if j > i and not (self.words[j] >> 26 == 0x23 and (self.words[j] >> 21) & 31 == SP):
                return None
        w = self.words[m]
        k = param_move(w, reg)
        if k is not None:
            return (k, 0) if self.arg_live(m, k) else None
        if w >> 26 == 9 and (w >> 16) & 31 == reg:                         # addiu reg, src, N
            src, imm = (w >> 21) & 31, w & 0xFFFF
            imm = imm - 0x10000 if imm & 0x8000 else imm
            if 4 <= src <= 7:
                return (src, imm) if self.arg_live(m, src) else None
            if src != reg:
                t = self.trace(m, src, depth + 1)
                return None if t is None else (t[0], t[1] + imm)
        return None

    def via(self, i, reg):
        """(parameter, offset) when the base register `reg` of instruction `i` holds the WORD loaded from the parameter plus `offset`
        (m7-subreclint4, PC rule C1 `PS1_P(T, rec->cb)->f`: `lw $v0, cb($a0)` then `lw $v1, f($v0)`), else None. The register's
        last write before `i` must be `lw reg, K(src)` with `src` tracing to (parameter, d) at that point (`trace`; a parameter
        register only while it still holds the caller's argument): offset = d + K. A saved register ($s0-$s7, $fp) needs `trace`'s
        rule (that `lw` its ONE write before `i`, in the entry block, later writes only restores); any other register needs a
        straight line from the `lw` to `i`: no branch target in between (a join may bring another value), no call returning in
        between (it clobbers the register), and no register jump in the function (a jump table's targets are unknown)."""
        if self.unknown_targets or reg in (0, SP, GP) or 4 <= reg <= 7:
            return None
        ws = self.writes.get(reg, [])
        before = [j for j in ws if j < i]
        if not before:
            return None
        m = before[-1]
        if reg in SAVED:
            if len(before) != 1 or m > self.first_branch + 1:
                return None
            if any(j > i and not (self.words[j] >> 26 == 0x23 and (self.words[j] >> 21) & 31 == SP) for j in ws):
                return None
        else:
            if any(m < t <= i for t in self.targets):
                return None
            if any(m <= c + 1 < i for c in self.calls):
                return None
        w = self.words[m]
        if w >> 26 != 0x23 or (w >> 16) & 31 != reg:
            return None
        src, imm = (w >> 21) & 31, w & 0xFFFF
        imm = imm - 0x10000 if imm & 0x8000 else imm
        if src in (0, SP, GP) or src == reg:
            return None
        if 4 <= src <= 7 and not self.arg_live(m, src):
            return None
        t = self.trace(m, src)
        return None if t is None else (t[0], t[1] + imm)


def jump_table(words, j, addr, mem):
    """The instruction indexes a `jr $rX` at index `j` may land on, read from its jump table (m7-subreclint4), else None. The
    compiler's form: `lui $rB, %hi(T)` ... `lw $rX, %lo(T)($rB)` (with `addu $rB, $rB, $index` between) just before the `jr`; the
    table's words are read from the linked image (`mem`) while they are code addresses inside this function. Reading past the
    table's end only adds targets (stricter, never looser); anything not in this form is None (targets unknown)."""
    if mem is None:
        return None
    rx, lo, rb = (words[j] >> 21) & 31, None, None
    for k in range(j - 1, max(j - 4, -1), -1):
        w = words[k]
        if w >> 26 == 0x23 and (w >> 16) & 31 == rx:
            lo, rb = w & 0xFFFF, (w >> 21) & 31
            lo = lo - 0x10000 if lo & 0x8000 else lo
            break
        if gpr_written(w) == rx or is_branch(w) or is_call(w):
            return None
    if lo is None or rb in (0, SP, GP):
        return None
    hi = None
    for w in reversed(words[max(k - 6, 0):k]):
        if w >> 26 == 0x0F and (w >> 16) & 31 == rb:
            hi = (w & 0xFFFF) << 16
            break
        if is_branch(w) or is_call(w):
            return None
        if gpr_written(w) == rb and not (w >> 26 == 0 and w & 63 == 0x21 and rb in ((w >> 21) & 31, (w >> 16) & 31)):
            return None                                          # only `addu $rB, $rB, $index` may sit between
    if hi is None:
        return None
    table, out, end = (hi + lo) & 0xFFFFFFFF, set(), addr + 4 * len(words)
    for i in range(4096):                                        # the entry index, not len(out): cases may share a label
        v = mem(table + 4 * i)
        if v is None or not (addr <= v < end) or v & 3:
            break
        out.add((v - addr) // 4)
    else:
        return None                                              # no end found: targets unknown (stricter)
    return out or None


def branch_targets(words, addr, mem=None):
    """({instruction index a branch or jump of the function lands on}, True when a register jump other than `jr $ra` makes the
    targets unknown). Calls (`jal`, `jalr`, `bltzal`/`bgezal`) return after their delay slot and are no join here. A `switch`'s
    `jr` through a jump table adds the table's targets when `mem` reads it (`jump_table`), else the targets are unknown."""
    targets, unknown = set(), False
    n = len(words)
    for j, w in enumerate(words):
        opc, rs, fn = w >> 26, (w >> 21) & 31, w & 63
        imm = w & 0xFFFF
        imm = imm - 0x10000 if imm & 0x8000 else imm
        if opc in (4, 5, 6, 7) or 0x14 <= opc <= 0x17 or opc == 1 or (0x10 <= opc <= 0x13 and rs == 8):
            targets.add(j + 1 + imm)
        elif opc == 2:
            t = (((addr + 4 * j + 4) & 0xF0000000) | ((w & 0x3FFFFFF) << 2)) - addr
            if 0 <= t < 4 * n:
                targets.add(t // 4)
        elif opc == 0 and fn == 0x08 and rs != 31:
            jt = jump_table(words, j, addr, mem)
            if jt is None:
                unknown = True
            else:
                targets |= jt
    return targets, unknown


def decode_ops(code, addr, mem=None):
    """The record loads and stores of a function's code (not $sp/$gp based); `lwl` normalised to the word's first byte; each op's
    `origin` is the parameter register its base holds (`Provenance`), else None."""
    out = []
    words = [struct.unpack_from("<I", code, i)[0] for i in range(0, len(code) - 3, 4)]
    prov = Provenance(words, addr, mem)
    org = lambda n, r: prov.trace(n, r) or (None, 0)          # noqa: E731
    for n, w in enumerate(words):
        i = 4 * n
        opc, rs = w >> 26, (w >> 21) & 31
        imm = w & 0xFFFF
        imm = imm - 0x10000 if imm & 0x8000 else imm
        if rs in (SP, GP):
            continue
        if opc in LOADS:
            nm, wd, sg = LOADS[opc]
            t = org(n, rs)
            out.append(Op(addr + i, nm, wd, sg, True, rs, imm - 3 if nm == "lwl" else imm, *t, via=None if t[0] is not None else prov.via(n, rs)))
        elif opc in STORES:
            nm, wd = STORES[opc]
            out.append(Op(addr + i, nm, wd, None, False, rs, imm - 3 if nm == "swl" else imm, *org(n, rs)))
    return out


class Objects:
    """Function name -> its ops, per ELF (tablecheck's reader)."""

    def __init__(self, build_dir):
        self.build_dir, self.cache = build_dir, {}

    def elf_path(self, path):
        parts = path.split("/")
        if parts[:2] == ["src", "main"]:
            return os.path.join(self.build_dir, "main.elf")
        if parts[:2] == ["src", "ovl"] and len(parts) > 3:
            return os.path.join(self.build_dir, "ovl", parts[2] + ".elf")
        return None

    def funcs(self, path):
        elf = self.elf_path(path)
        if elf is None:
            return None
        if elf not in self.cache:
            if not os.path.isfile(elf):
                raise ToolError(f"{elf}: missing (build TIP first)")
            import tablecheck
            e = tablecheck.Elf(elf)
            syms = sorted((v, s, n) for n, v, s, t, b, sh in e.symbols if t == tablecheck.STT_FUNC and v)
            table, data = {}, [(x[1], x[2], x[4]) for x in e.sections if x[4] is not None and x[1]]

            def mem(a):
                for base, size, blob in data:
                    if base <= a and a + 4 <= base + min(size, len(blob)):
                        return struct.unpack_from("<I", blob, a - base)[0]
                return None
            for k, (v, s, n) in enumerate(syms):
                sec = next((x for x in e.sections if x[4] is not None and x[1] <= v < x[1] + x[2] and x[3] & 4), None)
                if sec is None:
                    continue
                end = v + s if s else (syms[k + 1][0] if k + 1 < len(syms) else sec[1] + sec[2])
                end = min(end, sec[1] + sec[2])
                table[n] = decode_ops(sec[4][v - sec[1]: end - sec[1]], v, mem)
            self.cache[elf] = table
        return self.cache[elf]


# --- git ------------------------------------------------------------------------------------------------------------
class Git:
    def __init__(self, root):
        self.root = root

    def run(self, *args, ok=False):
        r = subprocess.run(["git", "-C", self.root, *args], capture_output=True, text=True, errors="replace")
        if r.returncode and not ok:
            raise ToolError(f"git {' '.join(args)}: {r.stderr.strip()}")
        return r.stdout if r.returncode == 0 else None

    def show(self, rev, path):
        return self.run("show", f"{rev}:{path}", ok=True)

    def ls(self, rev, *paths):
        return [p for p in self.run("ls-tree", "-r", "--name-only", rev, "--", *paths).split("\n") if p]


# --- C text ---------------------------------------------------------------------------------------------------------
def strip(text):
    return extentlint.strip_comments(text)


def ps1_branch(text):
    """`text` with the VERSION_PC side of each `#if(n)def VERSION_PC` / `#if defined(VERSION_PC) ...` block blanked (newlines kept): the PS1 layout."""
    out, stack = [], []                                   # stack: (mentions VERSION_PC, keep the current branch)
    for ln in text.split("\n"):
        d = re.match(r"\s*#\s*(ifn?def|if|elif|else|endif)\b(.*)", ln)
        if d:
            kw, rest = d.group(1), d.group(2)
            if kw in ("ifdef", "ifndef", "if"):
                pc = "VERSION_PC" in rest
                keep = not pc or kw == "ifndef" or (kw == "if" and re.match(r"\s*!\s*defined", rest) is not None)
                stack.append((pc, keep))
            elif kw in ("else", "elif") and stack and stack[-1][0]:
                stack[-1] = (True, not stack[-1][1])
            elif kw == "endif" and stack:
                stack.pop()
            out.append("")
            continue
        out.append(ln if all(k for _, k in stack) else "")
    return "\n".join(out)


def _blank_comments(text):
    # comments blanked, but a `\` that ends a line inside a comment stays: a multi-line macro body continues through its comment lines
    return re.sub(r"/\*.*?\*/|//[^\n]*", lambda m: re.sub(r"\\\n|[^\n]", lambda c: c.group(0) if c.group(0) == "\\\n" else " ", m.group(0)),
                  text, flags=re.S)


def field_defs(text):
    """{name: body} of the multi-line `#define`s of a text's PS1 branch (the field-list region candidates `expand_fields` expands)."""
    return {m.group(1): m.group(2).replace("\\\n", "\n") for m in fieldmacros.DEF.finditer(ps1_branch(_blank_comments(text)))}


_EXPANDED = {}
_HDB = {}                                                # header texts -> the header-only TypeDB, laid out once per run


def expand_fields(text, extra_defs=None):
    """Comments gone, the PS1 branch kept, and every field-list macro use replaced by its body (`fieldmacros`' rule, plus a region made only of
    other regions, `#define STG_REC_HEAD_TAIL STG_REC_010 ...`, which `fieldmacros.expand` leaves alone), array dimensions that are a constant
    expression (`[0x40 - 0x2C]`) evaluated. `extra_defs` (`field_defs` of the headers) are the regions a .c file uses but does not define
    (m7-subreclint3: a file-local record `typedef struct { STG_REC_HEAD ... } St05Kind9Rec;`); the file's own `#define`s win."""
    if extra_defs is None and text in _EXPANDED:
        return _EXPANDED[text]
    s = ps1_branch(_blank_comments(text))
    defs = dict(extra_defs or {})
    defs.update({m.group(1): m.group(2).replace("\\\n", "\n") for m in fieldmacros.DEF.finditer(s)})
    fields = {k for k, b in defs.items() if ";" in b}
    grew = True
    while grew:
        grew = False
        for k, b in defs.items():
            if k not in fields and b.split() and all(t in fields for t in b.split()):
                fields.add(k)
                grew = True
    if fields:
        s = fieldmacros.DEF.sub(lambda m: "\n" * m.group(0).count("\n") if m.group(1) in fields else m.group(0), s)
        use = re.compile(r"^[ \t]*(%s)[ \t]*$" % "|".join(map(re.escape, sorted(fields, key=len, reverse=True))), re.M)
        for _ in range(12):
            new = use.sub(lambda m: defs[m.group(1)], s)
            if new == s:
                break
            s = new

    def dim(m):
        e = m.group(1)
        if not re.search(r"[-+*/]", e):
            return m.group(0)
        try:
            return "[%d]" % eval(re.sub(r"(?<![/])/(?!/)", "//", re.sub(r"[uUlL]+\b", "", e)), {"__builtins__": {}}, {})
        except Exception:
            return m.group(0)
    out = re.sub(r"\[([0-9a-fA-FxX\s+\-*/()uUlL]+)\]", dim, s)
    if extra_defs is None:
        _EXPANDED[text] = out
    return out


OFF_ASSERT = re.compile(r"\bSTATIC_ASSERT\s*\(\s*(?:STG_OFF|offsetof|__builtin_offsetof)\s*\(\s*(\w+)\s*,\s*([\w.]+)\s*\)\s*==\s*("
                        r"0[xX][0-9A-Fa-f]+|\d+)")


def typedb(header_texts, file_text):
    """extentlint's TypeDB over the PS1 layout. A type whose computed size disagrees with its asserted size (`bad`) is trusted again when the
    computed size is not larger and every `STATIC_ASSERT(STG_OFF(T, m) == N)` of it agrees (a partial record such as StgRec lays out its known
    prefix); `checked` counts those offset asserts. The object check still has to find an opcode at every offset it uses."""
    key = tuple(map(id, header_texts))
    cached = _HDB.get(key)
    if cached is None or len(cached[0]) != len(header_texts) or any(a is not b for a, b in zip(cached[0], header_texts)):
        hdb = extentlint.TypeDB()
        hdefs = {}
        for t in header_texts:
            hdefs.update(field_defs(t))
        htexts = [expand_fields(t) for t in header_texts]
        for _ in range(2):                               # a second pass lays out the types that use a later header's type
            for t in htexts:
                hdb.add_text(t)
        header_layouts = {n: (r["size"], r.get("bad"), dict(r["members"])) for n, r in hdb.t.items()}
        cached = _HDB[key] = (list(header_texts), hdb, hdefs, htexts, header_layouts)
    _, hdb, hdefs, htexts, header_layouts = cached
    db = copy.deepcopy(hdb)
    texts = htexts + [expand_fields(file_text, hdefs)]
    db.add_text(texts[-1])
    # a record defined in a header AND in the file with another layout: neither is trusted (m7-subreclint3: `unproven`, never a guess).
    # m7-subreclint3fix1: each local copy is laid out ON ITS OWN first; `add_text` keeps the header's entry when a local copy does not lay
    # out (a symbolic dimension `pad[N]`, an unknown type), so a copy that cannot be laid out, or whose members differ, is a conflict too
    # (fail closed) before the merged entry is compared.
    db.conflict = set()
    local = extentlint.strip_comments(texts[-1])
    for m in re.finditer(r"\btypedef\s+(struct|union)(?:\s+\w+)?\s*\{", local):
        close = extentlint._bclose(local, m.end() - 1)
        nm = re.match(r"\s*(\w+)\s*;", local[close + 1:]) if close >= 0 else None
        if not nm or nm.group(1) not in header_layouts:
            continue
        rec = db.t.get(nm.group(1))
        own = db.layout(local[m.end():close], m.group(1) == "union")
        if (own is None or dict(own["members"]) != header_layouts[nm.group(1)][2] or rec is None
                or (rec["size"], rec.get("bad"), rec["members"]) != header_layouts[nm.group(1)]):
            db.conflict.add(nm.group(1))
            if rec is not None:
                rec["bad"] = True
    asserts = {}
    for t in texts:
        for m in OFF_ASSERT.finditer(t):
            asserts.setdefault(m.group(1), []).append((m.group(2), int(m.group(3), 0)))
    for name, rec in db.t.items():
        if not rec.get("bad") or name in db.conflict:
            continue
        computed = next((c for n, c, a in reversed(db.mismatch) if n == name), None)
        if computed is None or computed > rec["size"]:
            continue
        disagree = []
        for member, off in asserts.get(name, []):
            if "." in member:
                continue                                 # a nested path: not checked here
            mem = rec["members"].get(member)
            if mem is None or mem[2] != off:
                disagree.append(f"{member} asserted {off:#x}, computed {'none' if mem is None else hex(mem[2])}")
        rec["disagree"] = disagree
        if not disagree:
            rec["bad"] = False
            rec["checked"] = len(asserts.get(name, []))
    return db


def type_blocks(text):
    """{type name: (first line, body text)} of the `typedef struct/union {...} Name;` blocks of a file (line numbers 1-based)."""
    out = {}
    s = expand_fields(text)
    for m in re.finditer(r"\btypedef\s+(struct|union)(?:\s+\w+)?\s*\{", s):
        close = extentlint._bclose(s, m.end() - 1)
        if close < 0:
            continue
        nm = re.match(r"\s*(\w+)\s*;", s[close + 1:])
        if nm:
            out[nm.group(1)] = (s.count("\n", 0, m.start()) + 1, s[m.end():close], s.count("\n", 0, m.end()))
    return out


def member_line(text, tname, member):
    blk = type_blocks(text).get(tname)
    if not blk:
        return 0
    first, body, body_start = blk
    m = re.search(r"\b" + re.escape(member) + r"\b", body)
    return body_start + 1 + body.count("\n", 0, m.start()) if m else first


NUM = r"(?:0[xX][0-9A-Fa-f]+|\d+)[uUlL]*"
MACRO = re.compile(r"\b(?:PS1|STG)_(SET|GET)_(\w+)\s*\(")
# The destination arguments (0-based) of each `PS1_SET_*`/`STG_SET_*` macro (include/ps1ops.h, include/ovl/stgrec.h,
# include/psyq/libgpu.h): only those are stores; every other argument is a value, read. A SET macro missing here is `unproven`.
SET_DESTS = {
    "HALF_PAIR": (0, 1), "BYTE_PAIR": (0, 1), "BYTE_PAIR_HALF": (0, 1), "HALF_PAIR_WORD": (0, 1),
    "BYTE_QUAD": (0, 1, 2, 3), "BYTE_QUAD_WORD": (0, 1, 2, 3),
    "BYTE_BYTE_HALF": (0, 1, 2), "BYTE_BYTE_HALF_WORD": (0, 1, 2), "HALF_BYTE_BYTE": (0, 1, 2), "HALF_BYTE_BYTE_WORD": (0, 1, 2),
    "CAMERA_PROBE": (0, 1, 2), "HALF_VIA": (2,), "SCALEZ_COLOUR": (0,), "WORD_SCALAR": (0,), "WORD_HALF": (0,), "WORD_BYTE": (0,),
    "TAG_WORD": (0,), "MATRIX_PAD_WORD": (0,), "MATRIX_ROT_WORDS": (0,), "BYTES_HALF": (0,), "BYTES_MATRIX": (0,), "SCRATCH_WORD": (),
}


def macro_args(line, open_):
    """[(start, end)] of the top-level arguments of the call whose `(` is at `open_` (nested parentheses skipped with
    extentlint.match_close); an unclosed call's last span runs to the line end (a later line of the call is outside every span)."""
    close = extentlint.match_close(line, open_)
    end = close if close >= 0 else len(line)
    spans, start, i = [], open_ + 1, open_ + 1
    while i < end:
        c = line[i]
        if c == "(":
            j = extentlint.match_close(line, i)
            if j < 0 or j > end:
                break
            i = j + 1
            continue
        if c == ",":
            spans.append((start, i))
            start = i + 1
        i += 1
    spans.append((start, end))
    return spans


CAST_BASE = re.compile(r"\(\s*\(\s*(\w+)\s*\*\s*\)\s*([A-Za-z_]\w*)\s*\)")
CHAIN = r"((?:\s*(?:->|\.)\s*[A-Za-z_]\w*(?:\s*\[[^\[\]]*\])*)+)"
TYPED = re.compile(r"(?:" + CAST_BASE.pattern + r"|(?<![\w.>])([A-Za-z_]\w*))" + CHAIN)
PS1P = re.compile(r"(?<![\w.>])PS1_P\s*\(")              # PC rule C1: `PS1_P(T, v)` is `((T *)(v))` on the PS1 side
CHAIN_AT = re.compile(CHAIN)
LEAD_INDEX = re.compile(r"\s*\[\s*(" + NUM + r")\s*\]")
STEP = re.compile(r"\s*(->|\.)\s*([A-Za-z_]\w*)((?:\s*\[[^\[\]]*\])*)")
RAW = [  # (pattern, groups: type, var, offset) of the byte-offset views
    re.compile(r"\*\s*\(\s*(\w+)\s*\*\s*\)\s*\(\s*\(\s*[us]8\s*\*\s*\)\s*([A-Za-z_]\w*)\s*\+\s*(" + NUM + r")\s*\)"),
    re.compile(r"\*\s*\(\s*(\w+)\s*\*\s*\)\s*\(\s*([A-Za-z_]\w*)\s*\+\s*(" + NUM + r")\s*\)"),
    re.compile(r"\*\s*\(\s*(\w+)\s*\*\s*\)\s*&\s*\(\s*\(\s*[us]8\s*\*\s*\)\s*([A-Za-z_]\w*)\s*\)\s*\[\s*(" + NUM + r")\s*\]"),
]
RAW_INDEX = re.compile(r"(?<![\w.>\]])(?:\(\s*\(\s*([us]8)\s*\*\s*\)\s*([A-Za-z_]\w*)\s*\)|([A-Za-z_]\w*))\s*\[\s*(" + NUM + r")\s*\]")
VIEW_INIT = re.compile(r"^\(\s*(\w+)\s*\*\s*\)\s*\(\s*\(\s*[us]8\s*\*\s*\)\s*([A-Za-z_]\w*)\s*\+\s*(" + NUM + r")\s*\)$")
# A scalar pointer local cut from a record by element arithmetic (`u8 *w = (u8 *)rec + 0x14;`, `u16 *p = (u16 *)rec + 2;`) or by a plain
# cast (`s8 *b = (s8 *)rec;`): its literal-indexed elements are raw views of that width and signedness (retrotool28, subrec79 #1).
SCALAR_VIEW_INIT = re.compile(r"^\(\s*(\w+)\s*\*\s*\)\s*([A-Za-z_]\w*)\s*(?:\+\s*(" + NUM + r"))?$")


DEREF_KEYWORDS = {"return", "else", "case", "do", "sizeof", "goto"}
DECL_LIST = re.compile(r"\s*(?:(?:const|volatile|static|register|unsigned|signed|struct|union|enum)\s+)*(?!return\b|else\b|case\b|do\b|goto\b)"
                       r"[A-Za-z_]\w*[\s*]+[A-Za-z_]\w*")    # `u8 *a` / `struct S *a`: the statement opens a declaration


def deref_operand(body, at):
    """The name at `at` is the operand of a unary `*` (`*w = 0;`, `*w += 1;`, `**w = 0;`, `return *w = 0;`): a write THROUGH the
    pointer, not to it. A declarator's `*` (`u8 *w = ...`, `u8 **w = ...`) follows a type word instead."""
    i = at - 1
    while i >= 0 and body[i].isspace():
        i -= 1
    if i < 0 or body[i] != "*":
        return False
    while i >= 0 and (body[i] == "*" or body[i].isspace()):
        i -= 1
    if i >= 0 and body[i] == ",":                                 # `u8 *a, *w = ...;` is a declarator; `x = 1, *w = 0;` a deref
        start = max(body.rfind(c, 0, i) for c in ";{}") + 1
        return not DECL_LIST.match(body[start:i])
    if i < 0 or not (body[i].isalnum() or body[i] == "_"):
        return True                                               # after `;`, `{`, `(`, `=`, ...: a unary `*`
    j = i
    while j >= 0 and (body[j].isalnum() or body[j] == "_"):
        j -= 1
    return body[j + 1:i + 1] in DEREF_KEYWORDS


def reassigned(text, v):
    """`v` itself is written after its declaration (`v = ...`, `v += N`, `v++`, `--v`) or its address is taken. A write THROUGH it
    (`*v = ...`, `*v += 1`, `v[i] = ...`, `*(v + i) = ...`, `v->f = ...`) leaves the pointer fixed (retrotool28fix1)."""
    body = strip(text)
    pat = (r"(?<![\w.>])(" + re.escape(v) + r")\s*(?:[-+*/%&|^]|<<|>>)?=(?!=)|(?:\+\+|--)\s*" + re.escape(v) + r"\b|(?<![\w.>])"
           + re.escape(v) + r"\s*(?:\+\+|--)|&\s*" + re.escape(v) + r"\b(?!\s*\[)")
    writes = [m for m in re.finditer(pat, body) if not (m.group(1) and deref_operand(body, m.start(1)))]
    return len(writes) > 1


def raw_sign(ty):
    """The signedness a raw view's cast type states: plain `char` leaves it to the ABI, so the view's is undecidable (None)."""
    return None if ty == "char" else SCALAR[ty][1]


def view_init(init):
    """(cast type, record variable, byte offset) of a view local's initialiser, else None."""
    init = re.sub(r"\s+", " ", init.strip())
    m = VIEW_INIT.match(init)
    if m:
        return m.group(1), m.group(2), num(m.group(3))
    m = SCALAR_VIEW_INIT.match(init)
    if m and m.group(1) in SCALAR and m.group(1) != "ptr":
        return m.group(1), m.group(2), num(m.group(3) or "0") * SCALAR[m.group(1)][0]
    return None


def ps1p_init(init):
    """(T, inner expression) of a `PS1_P(T, inner)` initialiser, else None."""
    init = init.strip()
    m = re.match(r"PS1_P\s*\(", init)
    if not m:
        return None
    args = macro_args(init, m.end() - 1)
    if extentlint.match_close(init, m.end() - 1) != len(init) - 1 or len(args) != 2:
        return None
    tname = init[args[0][0]:args[0][1]].strip()
    return (tname, init[args[1][0]:args[1][1]].strip()) if re.fullmatch(r"[A-Za-z_]\w*", tname) else None


def ps1p_assigned(text, types, inits):
    """{v: `PS1_P(T, inner)`} for a local `T *v;` declared without an initialiser whose ONE write in the body is the statement
    `v = PS1_P(T, inner);` (m7-subreclint4: St04_step_scene_script_table's `entry`); it then reads like an initialised one."""
    body, out = strip(text), {}
    for v, ty in types.items():
        if v in inits or reassigned(text, v):
            continue
        ms = list(re.finditer(r"(?<![\w.>])" + re.escape(v) + r"\s*=(?!=)\s*(?=PS1_P\s*\()", body))
        if len(ms) != 1:
            continue
        o = body.index("(", ms[0].end())
        c = extentlint.match_close(body, o)
        if c < 0 or not re.match(r"\s*;", body[c + 1:]):
            continue
        init = body[ms[0].end():c + 1]
        pm = ps1p_init(init)
        if pm and pm[0] == ty:
            out[v] = init
    return out


def num(s):
    return int(re.sub(r"[uUlL]+$", "", s), 0)


class Access:
    __slots__ = ("key", "path", "tname", "member", "off", "width", "signed", "aggregate", "size", "cast", "macro", "view", "line", "why",
                 "raw", "owner", "store", "base", "offs", "rmw", "register", "abs_off", "via")

    def __init__(self, **kw):
        for k in self.__slots__:
            setattr(self, k, kw.get(k))


class Func:
    """One function's text with its declarations, for resolving accesses."""

    def __init__(self, name, text, first_line, db, globals_text=""):
        self.name, self.text, self.first, self.db = name, text, first_line, db
        self.types = global_types(globals_text)
        local_types, inits = extentlint.decl_info(text)
        self.types.update(local_types)
        # Only a direct ABI parameter has a register identity we can establish
        # without data-flow analysis. Other bases make an unproven reader in M33 (typed) or none (raw).
        signature = text[:text.find("{")]
        params = signature[signature.find("(") + 1:signature.rfind(")")].split(",")
        self.registers = {}
        for i, param in enumerate(params[:4]):
            m = re.search(r"\b(\w+)\s*(?:\[[^]]*\])?\s*$", param)
            if m:
                self.registers[m.group(1)] = 4 + i
        self.views, self.scalar_views, self.ps1p_views = {}, {}, {}
        inits = {**ps1p_assigned(text, local_types, inits), **inits}
        for v, init in inits.items():
            pm = ps1p_init(init)
            if pm and pm[0] == self.types.get(v) and not reassigned(text, v):
                self.ps1p_views[v] = pm[1]                # `T *e = PS1_P(T, rec->cb);`: e->f reads like PS1_P(T, rec->cb)->f
                continue
            m = view_init(init)
            if m and m[0] == self.types.get(v):
                if m[0] in SCALAR and m[0] != "ptr":
                    if reassigned(text, v):
                        continue                                  # a walking pointer (`p++`, `p += 4`): its p[K] is no fixed view
                    self.scalar_views[v] = (m[0], m[2])      # `u16 *p = (u16 *)((u8 *)rec + 0xBC);`, `u8 *w = (u8 *)rec + 0x14;`: p[K] is a raw view
                else:
                    self.views[v] = m[2]
        self.lines = strip(text).split("\n")

    def raw_base(self, v):
        """The record a view local was cut from (`s = (T *)((u8 *)x + N)` -> x), else the variable itself."""
        m = view_init(extentlint.decl_info(self.text)[1].get(v, ""))
        return m[1] if m else v

    def chain(self, tname, chain_text, first_is_ptr):
        """(member type, count, offset, size, member name, path, owner type) of a member chain from record type `tname`, or a reason string."""
        off, ty, cnt, size, path, last, owner = 0, tname, None, None, tname, None, tname
        steps = list(STEP.finditer(chain_text))
        for k, st in enumerate(steps):
            op, name, idx = st.group(1), st.group(2), st.group(3)
            if k == 0 and (op == "->") != first_is_ptr:
                return "not a record pointer access"
            if k > 0 and op == "->":
                return f"pointer member followed by -> ({path})"
            rec = self.db.t.get(ty)
            if ty in getattr(self.db, "conflict", ()):
                return f"type {ty} has two layouts (a header's and this file's differ)"
            if rec is None or rec.get("bad"):
                return f"type {ty} has no layout"
            mem = rec["members"].get(name)
            if mem is None:
                return f"{ty} has no member {name}"
            owner = ty
            ty, cnt, moff, size = mem
            off += moff
            path += "." + name
            last = name
            idxs = re.findall(r"\[([^\[\]]*)\]", idx)
            for i in idxs:
                i = i.strip()
                if not re.fullmatch(NUM, i):
                    return f"non-constant index [{i}]"
                if not cnt:
                    return f"index on a non-array member {name}"
                esz = size // cnt
                off += num(i) * esz
                size, cnt = esz, None
                path += f"[{i}]"
        return ty, cnt, off, size, last, path, owner

    def ps1p_matches(self, line):
        """The `PS1_P(T, <expr>)` member accesses of a line (m7-subreclint4), as TYPED match tuples (start, end, type, base text, None,
        chain, inner expression, leading index offset): `PS1_P(T, x)->a.b[K]`, or `PS1_P(T, x)[K].f` (element K of T: offset
        K * sizeof(T); `lead` None marks the `->` form). The inner expression is matched balanced (nested casts, calls and `->`).
        A `PS1_P` used as a whole value (no member after it) or of a scalar/void type is no record access."""
        out = []
        for m in PS1P.finditer(line):
            args = macro_args(line, m.end() - 1)
            close = extentlint.match_close(line, m.end() - 1)
            if close < 0 or len(args) != 2:
                continue
            tname = line[args[0][0]:args[0][1]].strip()
            inner = line[args[1][0]:args[1][1]].strip()
            if not re.fullmatch(r"[A-Za-z_]\w*", tname) or tname in SCALAR or tname == "void":
                continue
            pos, lead = close + 1, None
            li = LEAD_INDEX.match(line, pos)
            if li:
                rec = self.db.t.get(tname)
                if rec is None or rec.get("bad"):
                    continue
                lead, pos = num(li.group(1)) * rec["size"], li.end()
            c = CHAIN_AT.match(line, pos)
            if not c or (lead is None) != c.group(1).lstrip().startswith("->"):
                continue
            base = inner if re.fullmatch(r"[A-Za-z_]\w*", inner) else "PS1_P(" + tname + "," + re.sub(r"\s+", "", inner) + ")"
            out.append((m.start(), c.end(), tname, base, None, c.group(1), inner, lead))
        return out

    def ps1p_base(self, line_no, inner):
        """(register, via) of a `PS1_P(T, inner)` base: a bare parameter is its own register (the address arrived in $aK); a typed
        u32 field of a record parameter (`((H *)p)->cb`, `h->cb`, a view local's member) is via (its parameter, its offset): the
        reader's load base must hold the word loaded from there (`Provenance.via`). Anything else (a local, a call, a nested
        PS1_P, arithmetic) is (None, None): an unproven reader, never a proven one."""
        if re.fullmatch(r"[A-Za-z_]\w*", inner):
            return self.registers.get(inner), None
        if not TYPED.fullmatch(inner):
            return None, None
        acc = [a for a in self.accesses(line_no, inner, with_raw=False)]
        if len(acc) != 1 or acc[0].why or acc[0].aggregate or acc[0].width != 4 or acc[0].register is None or acc[0].via:
            return None, None
        return None, (acc[0].register, acc[0].abs_off)

    def accesses(self, line_no, line, with_raw=True):
        """The typed (and raw) accesses of one stripped line."""
        out = []
        macro_spans = []                                         # (start, end, role spans): role "get" (a GET argument), "dest"
        for m in MACRO.finditer(line):                           # (a SET destination), "value" (a SET value, read) or a reason
            args = macro_args(line, m.end() - 1)
            roles = []
            if m.group(1) == "GET":
                roles = [(a, b, "get") for a, b in args]
            elif m.group(2) not in SET_DESTS:
                roles = [(a, b, f"argument roles of the SET macro {m.group(0)[:-1].strip()} unknown") for a, b in args]
            else:
                dests = SET_DESTS[m.group(2)]
                roles = [(a, b, "dest" if k in dests else "value") for k, (a, b) in enumerate(args)]
            macro_spans.append((m.end(), args[-1][1], roles))
        matches = [(m.start(), m.end(), m.group(1), m.group(2), m.group(3), m.group(4), None, None) for m in TYPED.finditer(line)]
        matches += self.ps1p_matches(line)
        for start, end, ctype, cvar, var, chain, inner, lead in matches:
            if inner is None and var in self.ps1p_views:
                inner = self.ps1p_views[var]                     # a local initialised from PS1_P(T, inner)
            before = line[:start].rstrip()
            if before.endswith("&") and not before.endswith("&&"):
                continue                                         # an address, not an access
            if var and (var in extentlint.KEYWORDS or var in SCALAR):
                continue
            tname = ctype or self.types.get(var)
            base = cvar or var
            cm = re.search(r"\(\s*(\w+)\s*\)\s*$", before)
            cast = cm.group(1) if cm and cm.group(1) in SCALAR else None
            role = None                                          # the innermost macro argument holding the access decides
            for a, b, roles in macro_spans:
                for ra, rb, r in roles:
                    if ra <= start < rb:
                        role = r
            in_macro = role in ("get", "dest")
            macro_why = role if role not in (None, "get", "dest", "value") else None
            if not ctype and tname in SCALAR:
                continue
            r = self.chain(tname, chain, lead is None)          # `PS1_P(T, x)[K].f`: element K, then `.`
            if lead and not isinstance(r, str):
                r = (*r[:2], r[2] + lead, *r[3:])
            if macro_why and not isinstance(r, str):
                r = macro_why
            if isinstance(r, str):
                if r == "not a record pointer access":
                    continue                                     # `local.member`: a stack aggregate, not a record view
                out.append(Access(key=f"{tname}:{chain.replace(' ', '')}", path=f"{base}{chain.strip()}", why=r, line=line_no, cast=cast,
                                  macro=in_macro))
                continue
            ty, cnt, off, size, member, path, owner = r
            if cnt or ty not in SCALAR:
                agg, w, sg = True, size, None
            else:
                agg, (w, sg) = False, SCALAR[ty]
            view = self.views.get(base) if not ctype else None
            after, pre = line[end:], before
            rmw = bool(re.match(r"\s*(?:\+\+|--|(?:<<|>>|[+*/%&|^\-])=)", after)
                       or re.search(r"(?:\+\+|--)\s*$", pre))
            store = re.match(r"\s*=(?!=)", after) is not None and not re.search(r"(\+\+|--)\s*$", pre)
            if in_macro:
                store = role == "dest"                           # a SET macro's destination argument; a GET argument is a read
            vbase = base if view is None else f"{self.raw_base(base)}"
            voff = off if view is None else view + off
            register, via = self.registers.get(base if view is None else self.raw_base(base)), None
            if inner is not None:
                register, via = self.ps1p_base(line_no, inner)
            out.append(Access(key=f"{vbase}:{voff:#x}:{w}:{sg}:{cast}:{'rw' if rmw else 's' if store else 'l'}", store=store, base=base, path=path, tname=tname, member=member, off=off, width=w, signed=sg,
                              aggregate=agg, size=size, cast=cast, macro=in_macro, view=view, line=line_no, raw=False, owner=owner,
                              rmw=rmw, register=register, abs_off=voff, via=via))
        if with_raw:
            for pat in RAW:
                for m in pat.finditer(line):
                    if m.group(1) in SCALAR:
                        w, sg = SCALAR[m.group(1)][0], raw_sign(m.group(1))
                        store = re.match(r"\s*=(?!=)", line[m.end():]) is not None
                        out.append(Access(key=f"raw:{m.group(1)}:{m.group(2)}+{num(m.group(3)):#x}", path=m.group(0), off=num(m.group(3)),
                                          width=w, signed=sg, line=line_no, raw=True, aggregate=False, store=store,
                                          base=m.group(2), owner=self.types.get(m.group(2)), register=self.registers.get(m.group(2)),
                                          abs_off=num(m.group(3))))
            for v, (ty, base_off) in self.scalar_views.items():
                for m in re.finditer(r"(?<![\w.>])" + re.escape(v) + r"\s*\[\s*(" + NUM + r")\s*\]", line):
                    w, sg = SCALAR[ty][0], raw_sign(ty)
                    k = num(m.group(1)) * w
                    store = re.match(r"\s*=(?!=)", line[m.end():]) is not None
                    out.append(Access(key=f"raw:{ty}:{v}[{k:#x}]", path=m.group(0), off=base_off + k, offs=(k, base_off + k), width=w, signed=sg,
                                      line=line_no, raw=True, aggregate=False, store=store, base=self.raw_base(v),
                                      owner=self.types.get(self.raw_base(v)), register=self.registers.get(self.raw_base(v)),
                                      abs_off=base_off + k))
            for m in RAW_INDEX.finditer(line):
                if m.group(3) in self.scalar_views:
                    continue
                ty = m.group(1) or self.types.get(m.group(3))
                if ty in ("u8", "s8"):
                    w, sg = SCALAR[ty]
                    out.append(Access(key=f"raw:{ty}:{m.group(2) or m.group(3)}[{num(m.group(4)):#x}]", path=m.group(0), off=num(m.group(4)),
                                      width=w, signed=sg, line=line_no, raw=True, aggregate=False, why="byte index"))
        return out

    def all_accesses(self):
        out = []
        for i, ln in enumerate(self.lines):
            out += self.accesses(self.first + i, ln)
        return out


def functions(text, db):
    import tablecheck
    lines = text.split("\n")
    out = {}
    spans = list(tablecheck._function_spans(lines))
    global_lines = list(lines)
    for _, i, k in spans:
        global_lines[i:k + 1] = [""] * (k + 1 - i)
    globals_text = "\n".join(global_lines)
    for name, i, k in spans:
        out.setdefault(name, Func(name, "\n".join(lines[i:k + 1]) + "\n", i + 1, db, globals_text))
    return out


# --- the checks -----------------------------------------------------------------------------------------------------
_GLOBAL_TYPES = {}                                        # text -> its top-level pointer declarations, read once per run


def global_types(text):
    """Read top-level declarations, excluding record members and function bodies. One read per distinct TEXT (m7-orchtools1): every
    function of a file asks for the same file-scope text and every file for the same headers, and the character walk over them was
    the whole cost of keepname's hook on a many-file commit. The caller gets its own dict."""
    cached = _GLOBAL_TYPES.pop(text, None)
    if cached is None:
        if len(_GLOBAL_TYPES) >= 16:                      # a file's two revisions and the headers' two: a handful live at a time
            _GLOBAL_TYPES.pop(next(iter(_GLOBAL_TYPES)))  # the least recently asked (a hit moves its text to the end)
        cached = _read_global_types(text)
    _GLOBAL_TYPES[text] = cached
    return dict(cached)


def _read_global_types(text):
    text = re.sub(r"^\s*#.*$", "", strip(ps1_branch(text)), flags=re.M)
    depth, chunk, types = 0, "", {}
    for char in text:
        if char == "{":
            depth += 1
            chunk = ""
        elif char == "}":
            depth -= 1
            chunk = ""
        elif depth == 0:
            if char == ";":
                declaration = extentlint.read_decl(chunk.strip())
                if declaration:
                    ty, variables = declaration
                    types.update((name, ty) for name, stars, _, _ in variables if stars)
                chunk = ""
            else:
                chunk += char
    return types


def functions_with_headers(text, db, headers):
    """Resolve file-scope and shared-header declarations before local shadowing."""
    fs = functions(text, db)
    declarations = "\n".join(headers.values())
    header_types = global_types(declarations)
    for f in fs.values():
        f.types = {**header_types, **f.types}
    return fs


def candidates(a):
    if a.offs:
        return set(a.offs)
    offs = {a.off}
    if a.view is not None:
        offs.add(a.view + a.off)
    return offs


def explains(acc, op):
    """Another access `acc` of the function accounts for `op` (same offset already checked by the caller)."""
    if acc.aggregate or acc.width is None:
        return False
    w, sg = acc.width, acc.signed
    if acc.cast in SCALAR and SCALAR[acc.cast][0] == w:
        sg = SCALAR[acc.cast][1]
    if op.width != w:
        return False
    return not op.load or op.signed is None or sg is None or op.signed == sg


def check_access(a, ops, others):
    """None when the opcodes at the access's offset prove it, else (opcode, rule, detail)."""
    if a.why:
        return ("-", "unproven", a.why)
    offs = candidates(a)
    if a.aggregate:
        hit = [o for o in ops if any(c <= o.off < c + (a.size or 0) for c in offs)]
        return None if hit else ("-", "unproven", f"no load or store inside the {a.size:#x}-byte member")
    at = [o for o in ops if o.off in offs]
    if a.macro:                                                    # a pair macro's combined access may start at an earlier field
        at += [o for o in ops if o not in at and any(o.off < c and c + (a.width or 1) <= o.off + o.width for c in offs)]
    if not at:
        return ("-", "unproven", "no load or store at this offset in the function's object code")
    w, sg = a.width, a.signed
    if a.cast in SCALAR and SCALAR[a.cast][0] == w:
        sg = SCALAR[a.cast][1]
    if a.macro:
        same = [o for o in at if o.width >= w]                     # the field's own access or the pair's combined one (width only)
    else:
        same = [o for o in at if o.width == w]
    if not same:
        return (",".join(sorted({o.name for o in at})), "width", f"declared {SIGNED_NAME.get((w, sg), w)}, no {w}-byte access at the offset")
    required = (True, False) if a.rmw else (not a.store,)
    for load in required:
        if not any(o.load == load for o in same):
            return (",".join(sorted({o.name for o in same})), "unproven",
                    "no matching " + ("load" if load else "store") + " for the source access")
    for o in same:
        if a.store or not o.load or o.signed is None or sg is None:
            continue
        if o.width != w or o.off not in offs:
            continue                                               # a macro's combined access: width only
        if o.signed != sg and not any(explains(x, o) for x in others):
            return (o.name, "sign", f"declared {SIGNED_NAME.get((w, sg))}, the object loads it with {o.name}")
    return None


def effective_signed(x):
    """The signedness the access is read with: an explicit cast of the access's own width (`(u16)r->f04` on an s16 field) is its type,
    the same rule `sign` uses (check_access); a cast of another width leaves the declared type (m7-subreclint3)."""
    if x.cast in SCALAR and SCALAR[x.cast][0] == x.width:
        return SCALAR[x.cast][1]
    return x.signed


def replaced_view_sign(x, base_raw, proven):
    """(opcode, detail) of a `cast-sign` finding for the typed access `x` over the BASE raw views `base_raw` of its function, else None.
    `proven()` says whether a load of x's field elsewhere in the file shows its declared signedness. x's type is its effective type
    (`effective_signed`): `(u32)g->f4C` replacing `*(u32 *)(g + 0x4C)` keeps the view's signedness although f4C is s32."""
    paired = [y for y in base_raw if y.off in candidates(x) and y.width == x.width and not y.why]
    decided = [y for y in paired if y.signed is not None]
    sg = effective_signed(x)
    name = SIGNED_NAME[(x.width, sg)] + (f" (cast; field {SIGNED_NAME[(x.width, x.signed)]})" if sg != x.signed else "")
    if decided and not any(y.signed == sg for y in decided):
        # strict (retrotool28, subrec79 #1): the replaced view states a signedness and the field declares the other one; for loads and
        # stores alike, no waiver (a load of the field elsewhere proves the FIELD's type, not that this site may change its access)
        op = "lw" if x.width == 4 else ("sb" if x.width == 1 else "sh") if x.store else "-"
        return (op, f"declared {name}, replaced {decided[0].path} (BASE {SIGNED_NAME[(decided[0].width, decided[0].signed)]}): keep the "
                    f"access raw and /* PS1-layout */-tagged (a cast to the field's type on the new access is no fix)")
    if paired and not decided and x.store and x.width < 4 and not proven():
        # the replaced view's own signedness is undecidable (plain `char`): a pure store needs a load of the same field elsewhere in
        # the file that shows the declared signedness (the subrec33 waiver, kept for this case only)
        return ("sb" if x.width == 1 else "sh", f"declared {name}, replaced {paired[0].path} (signedness undecidable) and no load of "
                                                 f"the field elsewhere in the file shows {name}")
    return None


def removed_added(base_text, tip_text):
    a, b = base_text.split("\n"), tip_text.split("\n")
    rem, add = set(), set()
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes():
        if tag in ("replace", "delete"):
            rem.update(range(i1, i2))
        if tag in ("replace", "insert"):
            add.update(range(j1, j2))
    return rem, add


# --- the subrec keep-rules (m7-subreclint5, retro 2026-12-13 #3): text checks, no object needed ---------------------------
STRIDE_TAG = "stride-allowed"                            # a line carrying this word may change a stride's form (a brief allows it)
BYTE_TYPES = {"u8", "s8", "char", "uint8", "sint8"}
STRIDE = re.compile(r"(?:\(\s*(?:const\s+)?([A-Za-z_]\w*)\s*\*\s*\)\s*)?(?<![\w.>])([A-Za-z_]\w*)\s*(?:([+-])=?\s*(" + NUM
                    + r")(?![\w.\[])|(\+\+|--))|(\+\+|--)\s*([A-Za-z_]\w*)(?![\w\[(.]|\s*->)")
DEREF_VIEW = re.compile(r"\*\s*\(\s*(?:const\s+)?\w+\s*\*\s*\)\s*\(\s*$")


def decl_order(text):
    """([(name, type, stars)] of a function's parameters, [(name, type, stars)] of its locals), in declaration order."""
    n = extentlint.normalize(text).n
    brace = n.find("{")
    head = n[:brace] if brace >= 0 else n
    pm = re.search(r"\((.*)\)\s*$", head, re.S)
    params, locs = [], []
    for prm in extentlint.split_top(pm.group(1)) if pm else []:
        d = extentlint.read_decl(prm)
        if d:
            params += [(nm, d[0], st) for nm, st, _, _ in d[1]]
    for chunk in re.split(r"[;{}]", n[brace + 1:] if brace >= 0 else ""):
        d = extentlint.read_decl(chunk)
        if d:
            locs += [(nm, d[0], st) for nm, st, _, _ in d[1]]
    return params, locs


def first_line(f, name):
    rx = re.compile(r"(?<![\w.>])" + re.escape(name) + r"\b")
    return next((f.first + i for i, ln in enumerate(f.lines) if rx.search(ln)), f.first)


def renames(b, f):
    """[(kind, position, BASE name, TIP name)]: a parameter or local of BASE's function whose declaration slot holds another name at TIP
    (same position: the parameter index, or a one-for-one replacement in the locals' declaration order), the old name gone from the
    TIP function, the new one absent from BASE's, both of the same pointer-ness. A new local added beside the old ones is no rename."""
    bp, bl = decl_order(b.text)
    tp, tl = decl_order(f.text)
    bids = {d[0] for d in bp + bl}
    tids = {d[0] for d in tp + tl}
    pairs = [("parameter", k, x, y) for k, (x, y) in enumerate(zip(bp, tp)) if x[0] != y[0]]
    sm = difflib.SequenceMatcher(None, [x[0] for x in bl], [y[0] for y in tl], autojunk=False)
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == "replace":
            pairs += [("local", i1 + k, x, y) for k, (x, y) in enumerate(zip(bl[i1:i2], tl[j1:j2]))]
    return [(kind, k, x[0], y[0]) for kind, k, x, y in pairs
            if x[0] not in tids and y[0] not in bids and bool(x[2]) == bool(y[2])]


def stride_sites(f, line_idx, decls):
    """{var: [(form, bytes, text)]} of the pointer-stride expressions of the function's lines `line_idx`: form "byte" for a byte offset on a
    byte pointer (`(u8 *)q + 0x28`, `p += 0x28` with `u8 *p`), "typed" for an element step on a typed pointer (`q + 1`, `q++`, `(T *)q + 1`).
    A raw field view `*(T *)((u8 *)q + N)` is no stride; neither is arithmetic on a variable that is not a pointer."""
    out = {}
    for i in line_idx:
        if i >= len(f.lines):
            continue
        ln = f.lines[i]
        for m in STRIDE.finditer(ln):
            cast, var = m.group(1), m.group(2) or m.group(7)
            if var in extentlint.KEYWORDS:
                continue
            if not cast and re.search(r"\)\s*$" if not m.group(4) else r"[*)]\s*$", ln[:m.start()]):
                continue                                 # `*p + 1` (a value) or `(u32)p + 1` (an integer): no pointer step (`*p++` is one)
            if cast and DEREF_VIEW.search(ln[:m.start()]):
                continue                                 # `*(T *)((u8 *)q + N)`: a field view, not a stride
            ty, stars = (cast, 1) if cast else decls.get(var, (None, 0))
            if not stars or ty is None or ty == "void":
                continue
            step = (-1 if m.group(3) == "-" else 1) * num(m.group(4)) if m.group(4) else (-1 if "-" in (m.group(5) or m.group(6)) else 1)
            if ty in BYTE_TYPES and stars == 1:
                out.setdefault(var, []).append(("byte", step, m.group(0).strip()))
            else:
                size = SCALAR[ty][0] if ty in SCALAR else (f.db.t.get(ty) or {}).get("size") if stars == 1 else 4
                out.setdefault(var, []).append(("typed", step * size if size else None, m.group(0).strip()))
    return out


def stride_changes(b, f, rem, add):
    """[(TIP line index, var, bytes, BASE text, TIP text)]: a stride of `var` whose form changed between BASE's removed lines and TIP's added
    lines (byte offset -> element step, or the reverse), unless the TIP line carries `STRIDE_TAG`. A stride of the same form and bytes is kept."""
    bd = {n: (t, s) for n, t, s in sum(decl_order(b.text), [])}
    td = {n: (t, s) for n, t, s in sum(decl_order(f.text), [])}
    before = stride_sites(b, sorted(rem), bd)
    raw = f.text.split("\n")
    # Cancel retained forms first. A line can use both byte and element arithmetic on the same pointer.
    unmatched = []
    for i in sorted(add):
        for var, sites in stride_sites(f, [i], td).items():
            for form, nbytes, text in sites:
                olds = before.get(var, [])
                same = next((s for s in olds if s[0] == form), None)
                if same:
                    olds.remove(same)
                else:
                    unmatched.append((i, var, nbytes, text))
    out = []
    for i, var, nbytes, text in unmatched:
        if before.get(var):
            oform, oldbytes, oldtext = before[var].pop(0)
            if not re.search(r"(?<![\w-])" + STRIDE_TAG + r"(?![\w-])", raw[i]):
                out.append((i, var, nbytes if nbytes is not None else oldbytes, oldtext, text, oform))
    return out


def shared_twins(tname, tdb, header_types):
    """Compare all declared members, including explicit padding and repeated union offsets."""
    def sig(rec):
        return sorted((moff, msz) for _, _, moff, msz in rec["members"].values())
    rec = tdb.t.get(tname)
    if rec is None or rec.get("bad"):
        return []
    mine = sig(rec)
    if not mine:
        return []
    out = []
    for hname, hpath in header_types.items():
        hrec = tdb.t.get(hname)
        if hname == tname or hrec is None or hrec.get("bad") or hname in getattr(tdb, "conflict", ()):
            continue
        if sig(hrec) == mine:
            out.append((hname, hpath))
    return out


def range_findings(git, base, tip, objects, out, notes=None):
    changed = [p for p in git.run("diff", "--name-only", base, tip, "--").split("\n") if p]
    headers = {}
    for rev in (base, tip):
        hs = git.ls(rev, "include")
        headers[rev] = {p: git.show(rev, p) or "" for p in hs if p.endswith(".h")}
    cfiles = [p for p in changed if p.startswith("src/") and p.endswith(".c") and not p.startswith("src/pc/")]
    hdrs = [p for p in changed if p.startswith("include/") and p.endswith(".h")]
    if hdrs:
        cfiles = [p for p in git.ls(tip, "src") if p.endswith(".c") and not p.startswith("src/pc/")]
    findings = []

    def emit(path, line, field, off, opcode, rule, detail):
        findings.append(f"{path}:{line} {field} {('+%#x' % off) if off is not None else '+?'} {opcode} {rule}: {detail}")

    dbs = {}
    proven = {}

    def proven_sign(path, x):
        """A typed load of x's field (same owner and member) somewhere in the file whose opcode shows x's declared signedness."""
        key = (path, x.owner, x.member)
        if key not in proven:
            proven[key] = False
            fobj = objects.funcs(path) or {}
            for name, f in tip_funcs.get(path, {}).items():
                for y in f.all_accesses():
                    if y.raw or y.why or y.store or y.owner != x.owner or y.member != x.member or name not in fobj:
                        continue
                    if any(o.load and o.off in candidates(y) and o.width == x.width and o.signed == x.signed for o in fobj[name]):
                        proven[key] = True
            proven[key] = proven[key]
        return proven[key]
    tip_funcs = {}

    def db_for(rev, path, text):
        k = (rev, path)
        if k not in dbs:
            dbs[k] = typedb(list(headers[rev].values()), text or "")
        return dbs[k]

    # 1. sites: every typed access a changed function gained
    for path in cfiles:
        tip_text = git.show(tip, path)
        base_text = git.show(base, path) or ""
        if tip_text is None:
            continue
        tdb, bdb = db_for(tip, path, tip_text), db_for(base, path, base_text)
        tf = functions_with_headers(tip_text, tdb, headers[tip])
        bf = functions_with_headers(base_text, bdb, headers[base])
        tip_funcs[path] = tf
        fobj = objects.funcs(path)
        for name, f in tf.items():
            b = bf.get(name)
            rem, add = removed_added(strip(b.text) if b else "", strip(f.text))
            if b and strip(b.text) != strip(f.text):          # the subrec keep-rules (m7-subreclint5)
                for kind, k, oldn, newn in renames(b, f):
                    emit(path, first_line(f, newn), newn, None, "-", "rename",
                         f"{kind} {k + 1} of {name} is `{oldn}` at BASE and `{newn}` at TIP: keep the existing name")
                for i, var, nbytes, otext, ntext, oform in stride_changes(b, f, rem, add):
                    emit(path, f.first + i, var, abs(nbytes) if nbytes is not None else None, "-", "stride",
                         f"`{otext}` ({'byte offset' if oform == 'byte' else 'element step'}) became `{ntext}` "
                         f"({'element step' if oform == 'byte' else 'byte offset'}) in {name}: a pointer stride is not a field, keep its "
                         f"form (or tag the line `{STRIDE_TAG}` where the brief allows it)")
            base_keys = {}
            if b:
                for x in b.all_accesses():
                    base_keys[x.key] = base_keys.get(x.key, 0) + 1
            base_raw = [x for i, ln in enumerate(b.lines) if i in rem for x in b.accesses(i, ln) if x.raw] if b else []
            tip_all = f.all_accesses()
            base_all = b.all_accesses() if b else []
            def prior_access(x):
                return next((y for y in base_all if not y.raw and not y.why and not x.why
                             and y.base == x.base and y.path == x.path), None)
            def retyped(x):
                y = prior_access(x)
                return y is not None and (y.off, y.width, y.signed, y.size) != (x.off, x.width, x.signed, x.size)
            seen = {}
            new = []
            for x in tip_all:
                seen[x.key] = seen.get(x.key, 0) + 1
                if x.raw:
                    continue
                if not retyped(x) and ((x.line - f.first) not in add or seen[x.key] <= base_keys.get(x.key, 0)):
                    continue
                new.append(x)
            if not new:
                continue
            if fobj is None:
                for x in new:
                    emit(path, x.line, x.path, x.off, "-", "unproven", "no object for this file")
                continue
            ops = fobj.get(name)
            if ops is None:
                for x in new:
                    emit(path, x.line, x.path, x.off, "-", "unproven", f"no symbol {name} in the object")
                continue
            for x in new:
                others = [y for y in tip_all if y is not x and (y.raw or not y.why) and y.off is not None
                          and candidates(y) & candidates(x) and y.key != x.key]
                r = check_access(x, ops, others)
                if r:
                    emit(path, x.line, x.path, x.off, r[0], r[1], r[2])
                    continue
                if x.aggregate or x.signed is None:
                    continue
                prior = prior_access(x)
                if retyped(x) and prior.width == x.width and prior.signed != effective_signed(x) and (x.width == 4 or x.store):
                    emit(path, x.line, x.path, x.off, "lw" if x.width == 4 else "-", "cast-sign",
                         f"declared {SIGNED_NAME[(x.width, x.signed)]}, BASE field was {SIGNED_NAME.get((prior.width, prior.signed))}")
                r = replaced_view_sign(x, base_raw, lambda: x.owner and proven_sign(path, x))
                if r:
                    emit(path, x.line, x.path, x.off, r[0], "cast-sign", r[1])

    # 2. [M33]: new fields need two distinct reading functions; a new file-local type that twins a shared one is a note (m7-subreclint5)
    header_types = None
    for path in cfiles + hdrs:
        tip_text, base_text = git.show(tip, path), git.show(base, path) or ""
        if tip_text is None:
            continue
        tdb = db_for(tip, path, tip_text if path.endswith(".c") else "")
        bdb = db_for(base, path, base_text if path.endswith(".c") else "")
        tblocks, bblocks = type_blocks(tip_text), type_blocks(base_text)
        removed = [t for t in bblocks if t not in tblocks]
        if notes is not None and path.endswith(".c"):
            if header_types is None:
                header_types = {n: h for h, t in sorted(headers[tip].items()) for n in type_blocks(t)}
            for tname in tblocks:
                if tname in bblocks:
                    continue
                for hname, hpath in shared_twins(tname, tdb, header_types):
                    notes.append(f"{path}:{tblocks[tname][0]} {tname} +0x0 - note: a new file-local type with the member offsets and "
                                 f"widths of the shared type {hname} ({hpath}): use the shared type where it fits")
        for tname in tblocks:
            rec = tdb.t.get(tname)
            if rec is None or rec.get("bad"):
                if tname not in bblocks or strip(bblocks[tname][1]) != strip(tblocks[tname][1]):
                    emit(path, tblocks[tname][0], tname, None, "-", "unproven", "the type has no layout the lint can read")
                continue
            if tname in bblocks and strip(bblocks[tname][1]) == strip(tblocks[tname][1]):
                continue
            old = bdb.t.get(tname)
            if old is None:
                old = next((bdb.t[r] for r in removed if r in bdb.t and bdb.t[r]["size"] == rec["size"]), None)
            old_slots = set()
            if old:
                for mty, mcnt, moff, msz in old["members"].values():
                    old_slots.add((moff, msz, None if mcnt or mty not in SCALAR else SCALAR[mty][1]))
            for mname, (mty, mcnt, moff, msz) in rec["members"].items():
                if re.match(r"_|pad|unk|unused|reserved", mname, re.I):
                    continue
                sg = None if mcnt or mty not in SCALAR else SCALAR[mty][1]
                if (moff, msz, sg) in old_slots:
                    continue                                       # the slot existed (a rename or an unchanged member): not new
                readers, addressed, unproven = m33_readers(git, tip, tname, mname, moff, msz, sg, mcnt or mty not in SCALAR, path, objects,
                                                           headers[tip])
                every = readers | addressed | unproven
                if len(readers) < 2 and len(readers) + len(unproven) >= 2:
                    emit(path, member_line(tip_text, tname, mname), f"{tname}.{mname}", moff, "-", "unproven",
                         f"{len(readers)} proven reading function(s) ({', '.join(reader_names(readers, every)) or 'none'}); {len(unproven)} reader(s) whose "
                         f"object loads cannot be tied to the record: {', '.join(reader_names(unproven, every))}")
                elif len(readers) < 2 and addressed:
                    emit(path, member_line(tip_text, tname, mname), f"{tname}.{mname}", moff, "-", "unproven",
                         f"{len(readers)} reading function(s) ({', '.join(reader_names(readers, every)) or 'none'}); its address is taken in "
                         f"{', '.join(reader_names(addressed, every))}: reads through the address are not visible")
                elif len(readers) < 2:
                    op = {1: "lb/lbu", 2: "lh/lhu", 4: "lw"}.get(msz, "load")
                    if sg is not None and msz < 4:
                        op = LOADS[[k for k, v in LOADS.items() if v[1] == msz and v[2] == sg][0]][0]
                    emit(path, member_line(tip_text, tname, mname), f"{tname}.{mname}", moff, op, "M33",
                         f"{len(readers)} reading function(s) ({', '.join(reader_names(readers, every)) or 'none'}); two distinct readers needed")
    out.extend(dict.fromkeys(findings))
    if notes is not None:
        notes[:] = list(dict.fromkeys(notes))


def reader_id(path, name):
    """A reader's identity: its source file and function (m7-subreclint3): the st09 and st1d copies of one function are two readers,
    one source file's function is one however many overlays its object lands in."""
    return (path, name)


def reader_names(ids, context=None):
    """Sorted display names: the bare function name, `<dir>/<file>:name` when one name comes from two files of `context` (default `ids`)."""
    count = {}
    for _, n in set(context or ids):
        count[n] = count.get(n, 0) + 1
    return sorted(n if count[n] == 1 else "/".join(p.split("/")[-2:]) + ":" + n for p, n in ids)


def m33_hit(x, f, tname, mname, moff, msz, sg, aggregate, named):
    """How the access `x` of function `f` reads `tname.mname`: "typed" (a typed read of the member), "view" (a kept raw view of the
    record at the field's offset, width and signedness, or a typed read through a cast of a record variable,
    `((St17SparkEmitter *)emitter)->anchor` with `emitter` a `StgFx *`, at the same offset, width and signedness), else None."""
    if x.why or x.store:
        return None
    if named and not x.raw and x.owner == tname and x.member == mname:
        return "typed"
    if aggregate:
        return None
    if x.raw and x.owner == tname and moff in candidates(x) and x.width == msz and x.signed == sg:
        return "view"
    if (not x.raw and x.view is None and x.owner != tname and f.types.get(x.base) == tname and x.abs_off == moff and x.width == msz
            and not x.aggregate and effective_signed(x) == sg):
        return "view"
    return None


def m33_readers(git, tip, tname, mname, moff, msz, sg, aggregate, path, objects, tip_headers):
    """(readers, addressed, unproven): the distinct readers (`reader_id`: source file + function) of `tname.mname` (`m33_hit`: a typed
    read, a kept raw view or a cast view of the record at its offset, width and signedness) whose object code holds the matching load
    at the access's offset from the record's ABI parameter register: the parameter itself, a view local's record parameter (offset =
    the view's + the member's), or the parameter moved to a saved register in the entry block, or such a register plus a constant
    (`addiu $s1,$s0,N`: the load's offset from the parameter is N + its own; `Provenance.trace`); the readers that take its
    address; the typed readers with a matching load whose base cannot be tied to the record (a local, a pointer loaded from memory, a
    saved register written more than once: not proven, not absent). Held bodies count like any other: a `#ifdef NON_MATCHING` C body
    (FUNCTIONAL for the PC build) over its INCLUDE_ASM function is read by its C text and proven by the original's asm loads; the
    C text of a body only the PC build compiles (VERSION_PC) is not read. Files are those that mention `tname` (a kept raw reader
    need not name the field)."""
    files = [path] if path.endswith(".c") else [p for p in git.ls(tip, "src") if p.endswith(".c") and not p.startswith("src/pc/")]
    readers, addressed, unproven = set(), set(), set()
    addr = re.compile(r"&\s*\(?\s*(?:\(\s*\w+\s*\*\s*\)\s*)?\w+\s*\)?\s*(?:(?:->|\.)\s*\w+\s*)*(?:->|\.)\s*" + re.escape(mname) + r"\b(?!\s*[\[.])")
    for p in files:
        text = git.show(tip, p)
        if text is None or (p != path and not re.search(r"\b" + re.escape(tname) + r"\b", text)):
            continue
        db = typedb(list(tip_headers.values()), text)
        fobj = objects.funcs(p)
        for name, f in functions_with_headers(ps1_branch(text), db, tip_headers).items():
            rid = reader_id(p, name)
            named = re.search(r"\b" + re.escape(mname) + r"\b", f.text) is not None
            if named and addr.search(strip(f.text)) and tname in f.text:
                addressed.add(rid)
            hits = [x for x in f.all_accesses() if m33_hit(x, f, tname, mname, moff, msz, sg, aggregate, named)]
            if not hits or fobj is None or name not in fobj:
                continue
            for x in hits:
                offs = candidates(x)
                for o in fobj[name]:
                    if not o.load:
                        continue
                    eff = o.off + o.delta                              # offset from the parameter (a view base `addiu $s1,$s0,N`)
                    if aggregate:
                        ok = any(c <= o.off < c + msz or c <= eff < c + msz for c in offs)
                        tied = x.abs_off is not None and x.abs_off <= eff < x.abs_off + msz
                    else:
                        ok = (o.off in offs or eff in offs) and o.width == msz and (o.signed is None or sg is None or o.signed == sg)
                        tied = eff == x.abs_off
                    if not ok:
                        continue
                    if tied and ((x.register is not None and o.origin == x.register) or (x.via is not None and o.via == x.via)):
                        readers.add(rid)
                        break
                    if not x.raw:
                        # a typed reader whose matching load's base cannot be tied to its record parameter: neither a proven reader
                        # nor proven absent
                        unproven.add(rid)
                if rid in readers:
                    break
    return readers, addressed, unproven - readers


# --- self-test (synthetic snippets only: no game bytes) ---------------------------------------------------------------
def _enc(name, rt, base, off):
    opc = {v[0]: k for k, v in LOADS.items()}
    opc.update({v[0]: k for k, v in STORES.items()})
    return struct.pack("<I", (opc[name] << 26) | (base << 21) | (rt << 16) | (off & 0xFFFF))


def selftest():
    hdr = ("typedef struct { u8 kind; u8 f1; s16 cnt; u16 ucnt; u8 b6; s8 b7; s32 w8; u32 wC; s16 pos[3]; s16 f16; } Rec;\n"
           "PS1_LAYOUT(Rec, 0x18);\n"
           "typedef struct { s16 a; s16 b; } Sub;\n")
    db = typedb([hdr], "")
    cases = {
        # name: (function text, ops [(name, off)], expected rules)
        "accept_lh": ("void f(Rec *r) {\n    r->cnt--;\n}", [("lh", 2), ("sh", 2)], []),
        "neg_lhu_s16": ("void f(Rec *r) {\n    r->cnt--;\n}", [("lhu", 2), ("sh", 2)], ["sign"]),
        "accept_lhu": ("void f(Rec *r) {\n    g(r->ucnt);\n}", [("lhu", 4)], []),
        "neg_lh_u16": ("void f(Rec *r) {\n    g(r->ucnt);\n}", [("lh", 4)], ["sign"]),
        "accept_lbu": ("void f(Rec *r) {\n    g(r->b6, r->b7);\n}", [("lbu", 6), ("lb", 7)], []),
        "neg_lb_u8": ("void f(Rec *r) {\n    g(r->b6);\n}", [("lb", 6)], ["sign"]),
        "accept_lw": ("void f(Rec *r) {\n    g(r->w8);\n}", [("lw", 8)], []),
        "neg_cast_sign": ("void f(Rec *r) {\n    g(r->wC);\n}", [("lw", 0xC)], ["cast-sign"]),
        "accept_store": ("void f(Rec *r) {\n    r->cnt = 0;\n}", [("sh", 2)], []),
        "neg_store_width": ("void f(Rec *r) {\n    r->cnt = 0;\n}", [("sw", 2)], ["width"]),
        "accept_cast": ("void f(Rec *r) {\n    g((u16)r->cnt);\n}", [("lhu", 2)], []),
        "neg_cast_other_width": ("void f(Rec *r) {\n    g((u32)r->cnt);\n}", [("lhu", 2)], ["sign"]),
        "accept_view": ("void f(u8 *o) {\n    Sub *s = (Sub *)((u8 *)o + 0x40);\n    g(s->b);\n}", [("lh", 0x42)], []),
        "neg_view_none": ("void f(u8 *o) {\n    Sub *s = (Sub *)((u8 *)o + 0x40);\n    g(s->b);\n}", [("lh", 0x50)], ["unproven"]),
        "accept_macro": ("void f(Rec *r) {\n    STG_SET_HALF_PAIR_WORD(r->cnt, r->ucnt, 1);\n}", [("sw", 2)], []),
        "neg_macro_width": ("void f(Rec *r) {\n    STG_SET_HALF_PAIR_WORD(r->cnt, r->ucnt, 1);\n}", [("sb", 2), ("sb", 4)], ["width", "width"]),
        "accept_aggregate": ("void f(Rec *r) {\n    h(r->pos);\n}", [("lh", 0x12)], []),
        "neg_aggregate_none": ("void f(Rec *r) {\n    h(r->pos);\n}", [("lh", 0x30)], ["unproven"]),
        "neg_index_var": ("void f(Rec *r, int i) {\n    g(r->pos[i]);\n}", [("lh", 0x10)], ["unproven"]),
        # retrotool28: scalar view locals by element arithmetic or a plain cast, replaced by fields (BASE text in `base_text` below)
        "accept_view_elem": ("void f(Rec *r) {\n    r->b6 = 1;\n}", [("sb", 6)], []),
        "neg_view_elem_sign": ("void f(Rec *r) {\n    r->b7 = 1;\n}", [("sb", 7)], ["cast-sign"]),
        "accept_view_cast0": ("void f(Rec *r) {\n    g(r->ucnt);\n}", [("lhu", 4)], []),
        "neg_view_cast0_sign": ("void f(Rec *r) {\n    g(r->cnt);\n}", [("lh", 2)], ["cast-sign"]),
        "accept_view_walking": ("void f(Rec *r) {\n    r->b7 = 1;\n}", [("sb", 7)], []),
        "accept_view_deref": ("void f(Rec *r) {\n    r->b6 = 1;\n}", [("sb", 6)], []),
        "neg_view_deref_sign": ("void f(Rec *r) {\n    r->b7 = 1;\n}", [("sb", 7)], ["cast-sign"]),
        "neg_store_proven_strict": ("void f(Rec *r) {\n    r->b7 = 1;\n}", [("sb", 7)], ["cast-sign"]),
        "accept_char_view_waived": ("void f(Rec *r) {\n    r->b7 = 1;\n}", [("sb", 7)], []),
        "neg_char_view_unproven": ("void f(Rec *r) {\n    r->b7 = 1;\n}", [("sb", 7)], ["cast-sign"]),
    }
    base_raw = {"neg_cast_sign": [Access(off=0xC, width=4, signed=True, raw=True, path="*(s32 *)((u8 *)r + 0xC)")]}
    base_text = {
        "accept_view_elem": "void f(Rec *r) {\n    u8 *w = (u8 *)r + 4;\n    w[2] = 1;\n}",
        "neg_view_elem_sign": "void f(Rec *r) {\n    u8 *w = (u8 *)r + 4;\n    w[3] = 1;\n}",
        "accept_view_cast0": "void f(Rec *r) {\n    u16 *p = (u16 *)r;\n    g(p[2]);\n}",
        "neg_view_cast0_sign": "void f(Rec *r) {\n    u16 *p = (u16 *)r;\n    g(p[1]);\n}",
        "accept_view_walking": "void f(Rec *r) {\n    u8 *w = (u8 *)r;\n    w++;\n    w[7] = 1;\n}",
        "accept_view_deref": "void f(Rec *r) {\n    u8 *w = (u8 *)r + 4;\n    *w = 0;\n    w[2] = 1;\n}",
        "neg_view_deref_sign": "void f(Rec *r) {\n    u8 *w = (u8 *)r + 4;\n    *w = 0;\n    w[3] = 1;\n}",
        "neg_store_proven_strict": "void f(Rec *r) {\n    *(u8 *)((u8 *)r + 7) = 1;\n}",
        "accept_char_view_waived": "void f(Rec *r) {\n    *(char *)((u8 *)r + 7) = 1;\n}",
        "neg_char_view_unproven": "void f(Rec *r) {\n    *(char *)((u8 *)r + 7) = 1;\n}",
    }
    proven = {"neg_store_proven_strict": True, "accept_char_view_waived": True}
    for name, text in base_text.items():
        base_raw[name] = [x for x in Func("f", text, 1, db).all_accesses() if x.raw]
    bad = []
    for name, (text, ops, want) in cases.items():
        f = Func("f", text, 1, db)
        code = b"".join(_enc(n, 2, 4, o) for n, o in ops)
        objs = decode_ops(code, 0)
        acc = [x for x in f.all_accesses() if not x.raw]
        got = []
        for x in acc:
            others = [y for y in acc if y is not x and y.key != x.key and y.off is not None and candidates(y) & candidates(x)]
            r = check_access(x, objs, others)
            if r:
                got.append(r[1])
                continue
            if x.signed is not None and replaced_view_sign(x, base_raw.get(name, []), lambda: proven.get(name, False)):
                got.append("cast-sign")
        if sorted(got) != sorted(want):
            bad.append(f"{name}: want {want}, got {got}")
    # [M33]: two functions with loads count, a store and a repeat in one function do not
    m33_text = ("void r1(Rec *r) {\n    g(r->f16);\n}\nvoid r2(Rec *r) {\n    g(r->f16 + r->f16);\n}\nvoid s1(Rec *r) {\n    r->f16 = 0;\n}\n")
    fs = functions(m33_text, db)
    obj = {"r1": decode_ops(_enc("lh", 2, 4, 0x16), 0), "r2": decode_ops(_enc("lh", 2, 4, 0x16) + _enc("lh", 3, 4, 0x16), 0),
           "s1": decode_ops(_enc("sh", 0, 4, 0x16), 0)}

    def readers(names):
        n = set()
        for k in names:
            for x in fs[k].all_accesses():
                if x.member == "f16" and any(o.load and o.off == 0x16 and o.width == 2 and o.signed for o in obj[k]):
                    n.add(k)
        return n
    if len(readers(["r1", "r2", "s1"])) != 2:
        bad.append("accept_m33: want 2 readers")
    if len(readers(["r2", "s1"])) != 1:
        bad.append("neg_m33_store: want 1 reader (store and repeat do not count)")
    done = {"accept_m33", "neg_m33_store"}
    bad += _selftest_subreclint3(db, done)
    names = {c for _, a, b in ACCEPTED for c in (a, b)}
    missing = [n for n in names if n not in cases and n not in done]
    if missing:
        bad.append(f"ACCEPTED cases without a test: {missing}")
    for b in bad:
        print("selftest FAIL " + b)
    print(f"subreclint selftest: {len(cases) + len(done) - len(bad)} pass, {len(bad)} fail")
    return 1 if bad else 0


def _word(op, rs=0, rt=0, rd=0, fn=0, imm=0):
    return struct.pack("<I", (op << 26) | (rs << 21) | (rt << 16) | (rd << 11) | fn | (imm & 0xFFFF))


MOVE_S0_A0 = _word(0, rs=4, rd=16, fn=0x21)                                  # addu $s0, $a0, $zero
NOP = _word(0)
JAL = _word(3)                                                               # jal (a call: $s0 survives it)
BEQ = _word(4, rs=2, imm=2)                                                  # beq $v0, $zero, +2
ADDIU_S0 = _word(9, rs=16, rt=16, imm=4)                                     # addiu $s0, $s0, 4
RESTORE_S0 = _word(0x23, rs=SP, rt=16, imm=0x10)                             # lw $s0, 0x10($sp)
ADDIU_S1_S0 = _word(9, rs=16, rt=17, imm=0x20)                               # addiu $s1, $s0, 0x20 (a view base)
ADDIU_S1_S2 = _word(9, rs=18, rt=17, imm=0x20)                               # addiu $s1, $s2, 0x20 ($s2 untraced)
ADDIU_S1_A0 = _word(9, rs=4, rt=17, imm=0x20)                                # addiu $s1, $a0, 0x20 (a view base from $a0)


class _SelfGit:
    def __init__(self, files):
        self.files = files

    def show(self, rev, path):
        return self.files.get(path)

    def ls(self, rev, *paths):
        return sorted(p for p in self.files if any(p.startswith(x) for x in paths))


class _SelfObjects:
    def __init__(self, table):
        self.table = {p: {n: decode_ops(code, 0) for n, code in fs.items()} for p, fs in table.items()}

    def funcs(self, path):
        return self.table.get(path)


def _selftest_subreclint3(db, done):
    """The m7-subreclint3 accept paths and their near misses (synthetic text and opcodes only)."""
    bad = []
    hdr = ("#define REC_HEAD \\\n    u8 kind; \\\n    u8 f1; \\\n    s16 cnt;\n"
           "typedef struct {\n    REC_HEAD\n    s32 w4;\n} HRec;\nPS1_LAYOUT(HRec, 8);\n"
           )
    local = "typedef struct {\n    REC_HEAD\n    u8 pad4[4];\n    u32 link;\n} Loc;\nPS1_LAYOUT(Loc, 0xC);\n"
    ldb = typedb([hdr], local)
    f = Func("f", "void f(Loc *r) {\n    g(r->link);\n}", 1, ldb)
    acc = [x for x in f.all_accesses() if not x.raw]
    if not (len(acc) == 1 and not acc[0].why and acc[0].off == 8):
        bad.append(f"accept_filelocal: want Loc.link at 0x8, got {[(x.why, x.off) for x in acc]}")
    cdb = typedb([hdr], "typedef struct {\n    u8 kind;\n    u8 pad1[7];\n} HRec;\nPS1_LAYOUT(HRec, 8);\n")
    f = Func("f", "void f(HRec *r) {\n    g(r->w4);\n}", 1, cdb)
    acc = [x for x in f.all_accesses() if not x.raw]
    if not (len(acc) == 1 and acc[0].why and "two layouts" in acc[0].why):
        bad.append(f"neg_filelocal_conflict: want unproven (two layouts), got {[x.why for x in acc]}")
    # fix1 P2 #1: the header's layout again in the file is no conflict; a local copy that does not lay out (symbolic dimension) is one
    sdb = typedb([hdr], "typedef struct {\n    REC_HEAD\n    s32 w4;\n} HRec;\n")
    acc = [x for x in Func("f", "void f(HRec *r) {\n    g(r->w4);\n}", 1, sdb).all_accesses() if not x.raw]
    if not (sdb.conflict == set() and len(acc) == 1 and not acc[0].why and acc[0].off == 4):
        bad.append(f"accept_filelocal_same: want HRec.w4 at 0x4, no conflict, got {sdb.conflict} {[(x.why, x.off) for x in acc]}")
    udb = typedb([hdr], "#define N 2\ntypedef struct {\n    u8 pad0[N];\n    s16 cnt;\n    s32 w4;\n} HRec;\n")
    acc = [x for x in Func("f", "void f(HRec *r) {\n    g(r->w4);\n}", 1, udb).all_accesses() if not x.raw]
    if not ("HRec" in udb.conflict and len(acc) == 1 and acc[0].why and "two layouts" in acc[0].why):
        bad.append(f"neg_filelocal_unreadable: want unproven (two layouts), got {udb.conflict} {[x.why for x in acc]}")
    # effective cast type: (u32) over an s32 field replacing a u32 view is no cast-sign; a cast to the field's type (s32) is
    view = [Access(off=8, width=4, signed=False, raw=True, path="*(u32 *)((u8 *)r + 8)")]
    for name, text, want in (("accept_cast_effective", "void f(Rec *r) {\n    g((u32)r->w8);\n}", False),
                             ("neg_cast_effective_field_type", "void f(Rec *r) {\n    g((s32)r->w8);\n}", True)):
        x = [a for a in Func("f", text, 1, db).all_accesses() if not a.raw][0]
        if bool(replaced_view_sign(x, view, lambda: False)) != want:
            bad.append(f"{name}: want cast-sign {want}")
    # M33 readers: saved-register provenance, file + function identity, view locals, cast views
    lh = lambda off, base=4: _enc("lh", 2, base, off)                         # noqa: E731
    nr = "typedef struct { s16 cnt; s16 val; } NewRec;\n"
    two = "void a(NewRec *r) {\n    h();\n    g(r->val);\n}\nvoid b(NewRec *r) {\n    h();\n    g(r->val);\n}\n"
    m33 = [
        ("accept_m33_saved", {"src/ovl/zz/n.c": nr + two},
         {"src/ovl/zz/n.c": {"a": MOVE_S0_A0 + JAL + lh(2, 16) + RESTORE_S0, "b": MOVE_S0_A0 + BEQ + lh(2, 16)}}, 2),
        ("neg_m33_saved_rewritten", {"src/ovl/zz/n.c": nr + two},
         {"src/ovl/zz/n.c": {"a": MOVE_S0_A0 + ADDIU_S0 + lh(2, 16), "b": BEQ + NOP + MOVE_S0_A0 + lh(2, 16)}}, 0),
        ("accept_m33_two_files", {"src/ovl/zz/n.c": nr + two.split("void b")[0], "src/ovl/yy/n.c": nr + two.split("void b")[0]},
         {"src/ovl/zz/n.c": {"a": lh(2)}, "src/ovl/yy/n.c": {"a": lh(2)}}, 2),
        ("neg_m33_two_files_one_load", {"src/ovl/zz/n.c": nr + two.split("void b")[0], "src/ovl/yy/n.c": nr + two.split("void b")[0]},
         {"src/ovl/zz/n.c": {"a": lh(2)}, "src/ovl/yy/n.c": {"a": lh(0x10)}}, 1),
    ]
    vtext = ("void a(u8 *r) {\n    NewRec *v = (NewRec *)((u8 *)r + 0x20);\n    g(v->val);\n}\n"
             "void b(u8 *r) {\n    NewRec *v = (NewRec *)((u8 *)r + 0x20);\n    g(v->val);\n}\n")
    m33 += [("accept_m33_view", {"src/ovl/zz/n.c": nr + vtext}, {"src/ovl/zz/n.c": {"a": lh(0x22), "b": MOVE_S0_A0 + lh(0x22, 16)}}, 2),
            ("neg_m33_view_member_off", {"src/ovl/zz/n.c": nr + vtext}, {"src/ovl/zz/n.c": {"a": lh(0x22), "b": lh(2)}}, 1),
            # the view base in $s1 = $s0 + 0x20, $s0 = $a0: a load at 2($s1) is r + 0x22; past the first branch or from an untraced
            # register it is not tied
            ("accept_m33_saved_view", {"src/ovl/zz/n.c": nr + vtext},
             {"src/ovl/zz/n.c": {"a": MOVE_S0_A0 + ADDIU_S1_S0 + JAL + lh(2, 17), "b": MOVE_S0_A0 + ADDIU_S1_S0 + BEQ + lh(2, 17)}}, 2),
            ("neg_m33_saved_view_untied", {"src/ovl/zz/n.c": nr + vtext},
             {"src/ovl/zz/n.c": {"a": MOVE_S0_A0 + BEQ + NOP + ADDIU_S1_S0 + lh(2, 17), "b": MOVE_S0_A0 + ADDIU_S1_S2 + lh(2, 17)}}, 0)]
    # fix1 P2 #2: a capture in a call's delay slot still reads the caller's $a0; one after the call has returned does not
    m33 += [("accept_m33_saved_delay_slot", {"src/ovl/zz/n.c": nr + two},
             {"src/ovl/zz/n.c": {"a": JAL + MOVE_S0_A0 + lh(2, 16), "b": MOVE_S0_A0 + JAL + NOP + lh(2, 16)}}, 2),
            ("neg_m33_saved_after_call", {"src/ovl/zz/n.c": nr + vtext},
             {"src/ovl/zz/n.c": {"a": JAL + NOP + MOVE_S0_A0 + lh(0x22, 16), "b": JAL + NOP + ADDIU_S1_A0 + lh(2, 17)}}, 0)]
    ctext = ("typedef struct { u8 pad0[2]; s16 val; } Cast;\n"
             "void a(NewRec *fx) {\n    g(((Cast *)fx)->val);\n}\nvoid b(%s *fx) {\n    g(((Cast *)fx)->val);\n}\n")
    m33 += [("accept_m33_castview", {"src/ovl/zz/n.c": nr + ctext % "NewRec"}, {"src/ovl/zz/n.c": {"a": lh(2), "b": lh(2)}}, 2),
            ("neg_m33_castview_other_type", {"src/ovl/zz/n.c": nr + ctext % "u8"}, {"src/ovl/zz/n.c": {"a": lh(2), "b": lh(2)}}, 1)]
    for name, files, table, want in m33:
        r, _, _ = m33_readers(_SelfGit(files), "TIP", "NewRec", "val", 2, 2, True, False, "include/n.h", _SelfObjects(table), {})
        if len(r) != want:
            bad.append(f"{name}: want {want} proven reader(s), got {reader_names(r)}")
    done.update(n for n, *_ in m33)
    bad += _selftest_ps1p(done)
    done.update(("accept_filelocal", "neg_filelocal_conflict", "accept_cast_effective", "neg_cast_effective_field_type",
                 "accept_filelocal_same", "neg_filelocal_unreadable"))
    return bad


def _selftest_ps1p(done):
    """The m7-subreclint4 `PS1_P(T, x)->f` reader paths and their near misses (synthetic text and opcodes only)."""
    bad = []
    head = ("typedef struct { s16 cnt; s16 val; } NewRec;\ntypedef struct { s16 cnt; s16 val; } Oth;\n"
            "typedef struct { u8 pad0[8]; u32 cb; } H;\n")
    a = "void a(u8 *p) {\n    g(PS1_P(NewRec, ((H *)p)->cb)->val);\n}\n"
    a_local = "void a(u8 *p) {\n    NewRec *e = PS1_P(NewRec, ((H *)p)->cb);\n    g(e->val);\n}\n"
    b = "void b(u32 q) {\n    g(PS1_P(%s, q)->val);\n}\n"
    obj = {"src/ovl/zz/n.c": {"a": _enc("lw", 2, 4, 8) + NOP + _enc("lh", 3, 2, 2), "b": _enc("lh", 2, 4, 2)}}
    cases = [("accept_m33_ps1p", head + a + b % "NewRec", 2),
             ("neg_m33_ps1p_other_type", head + a + b % "Oth", 1),
             ("accept_m33_ps1p_local", head + a_local + b % "NewRec", 2),
             ("neg_m33_ps1p_whole_value", head + a + "void b(u32 q) {\n    use(PS1_P(NewRec, q));\n}\n", 1)]
    for name, text, want in cases:
        r, _, _ = m33_readers(_SelfGit({"src/ovl/zz/n.c": text}), "TIP", "NewRec", "val", 2, 2, True, False, "include/n.h",
                              _SelfObjects(obj), {})
        if len(r) != want:
            bad.append(f"{name}: want {want} proven reader(s), got {reader_names(r)}")
    done.update(n for n, *_ in cases)
    return bad


def explain_type(git, rev, path, tname):
    """Why `tname` (as `path` at `rev` sees it) has no layout: the first member statement TypeDB cannot lay out, or the size mismatch."""
    headers = [git.show(rev, p) or "" for p in git.ls(rev, "include") if p.endswith(".h")]
    text = git.show(rev, path) or "" if path else ""
    db = typedb(headers, text)
    rec = db.t.get(tname)
    if tname in db.conflict:
        print(f"{tname}: two layouts: a header and {path} define it differently (unproven)")
        return 1
    if rec is not None:
        print(f"{tname}: size {rec['size']:#x}" + (" BAD (computed size disagrees with its assert)" if rec.get("bad") else "")
              + f", {len(rec['members'])} member(s)" + (" partial" if tname in db.partial else ""))
        for name, mismatch_c, mismatch_a in dict.fromkeys(db.mismatch):
            if name == tname:
                print(f"  computed {mismatch_c:#x}, asserted {mismatch_a:#x}; {rec.get('checked', 0)} offset assert(s) agree"
                      + (f"; disagree: {'; '.join(rec.get('disagree', [])[:3])}" if rec.get("disagree") else ""))
        for k, (ty, cnt, off, size) in sorted(rec["members"].items(), key=lambda kv: kv[1][2]):
            print(f"  +{off:#05x} {size:#x} {ty}{'[%d]' % cnt if cnt else ''} {k}")
        return 0
    for t in headers + [text]:
        blk = type_blocks(t).get(tname)
        if not blk:
            continue
        stmts = [x for x in extentlint.split_top(blk[1], ";") if x.strip()]
        for k in range(1, len(stmts) + 1):
            if db.layout(";".join(stmts[:k]) + ";", False) is None:
                print(f"{tname}: no layout: member statement {k} `{' '.join(stmts[k - 1].split())}` (an unknown type size or a declarator form)")
                return 1
        print(f"{tname}: every member lays out alone; the type is missing for another reason")
        return 1
    print(f"{tname}: no typedef found")
    return 1


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0], formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--range", dest="rng")
    ap.add_argument("--root", default=os.getcwd(), help="the checkout (git and build), default the current directory")
    ap.add_argument("--build-dir", default=None, help="default ROOT/build/us")
    ap.add_argument("--selftest", action="store_true")
    ap.add_argument("--explain-type", nargs=3, metavar=("REV", "PATH", "TYPE"), help="print TYPE's layout as PATH at REV sees it, or why it has none")
    a = ap.parse_args(argv)
    if a.selftest:
        return selftest()
    if a.explain_type:
        try:
            return explain_type(Git(a.root), *a.explain_type)
        except ToolError as e:
            print(f"subreclint: error: {e}", file=sys.stderr)
            return 2
    if not a.rng or ".." not in a.rng:
        print("subreclint: error: --range BASE..TIP is required", file=sys.stderr)
        return 2
    try:
        git = Git(a.root)
        base, tip = (git.run("rev-parse", "--verify", x + "^{commit}").strip() for x in a.rng.split("..", 1))
        head = git.run("rev-parse", "HEAD").strip()
        if head != tip:
            raise ToolError(f"the checkout's HEAD {head[:10]} is not TIP {tip[:10]}: build TIP and run there (the object must be TIP's)")
        objects = Objects(a.build_dir or os.path.join(a.root, "build", "us"))
        out, notes = [], []
        from rangebase import comparison_base
        base = comparison_base(git.root, base, tip)
        range_findings(git, base, tip, objects, out, notes)
    except ToolError as e:
        print(f"subreclint: error: {e}", file=sys.stderr)
        return 2
    for line in notes:                                   # notes first: reportlint [X4] reads the N lines above the summary as its findings
        print(line)
    for line in out:
        print(line)
    print(f"subreclint: {len(out)} finding(s)")
    return 1 if out else 0


if __name__ == "__main__":
    sys.exit(main())
