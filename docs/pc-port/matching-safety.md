## Matching safety

The portable forms must not change PS1 codegen (docs/PLAN.md §2.7, C1 and C6). What proves it, and where:

| What | Proof | Runs |
|---|---|---|
| Real game code written with `PS1_P`/`PS1_A`/the link macros | `make check` (byte-identical rebuild) and `tools/diff.py` MATCH for every function of the touched file | per commit |
| The macro forms themselves, on synthetic snippets | `tests/test_ps1_macro_identity.py`: the real PS1 pipeline (`configure.cc_stages`: cpp, cc1, maspsx, as) at main's settings (`-G32`) and at the overlay/LOGO/loader-file settings (`-G0`; the loader's per-file `-G0` is the same pipeline as the overlays', so they are one compile), per function the bytes, the symbol size and the relocations, read from the ELF files (no disassembler text), plus every allocated data section | `pytest tests` (about a second); skipped, with a reason, when cc1, maspsx, the venv or the MIPS binutils are missing |
| The PC side compiles and follows the rules | `make pc-check` (host compile, the `addr`/`otmask`/`extern-ptr` lint), `make pc` | on demand |

The corpus has three groups of pairs (A through the header macros, B written without them):

* **C1** (`PS1_P`, `PS1_A`): a `u32` field or table entry followed with `PS1_P` against a pointer field or table; a chain
  walk; the loader's two-level table lookup; an address cursor advanced in a loop; `PS1_A` of a table element and of a
  pointer. All identical.
* **C6, classic**: every `libgpu.h` link macro (`getaddr`, `setaddr`, `getlen`, `setlen`, `getcode`, `setcode`, `isendprim`,
  `nextPrim`, `addPrim`, `addPrims`, `catPrim`, `termPrim`), a link into an ordering table that is a member of a struct, and a
  walk to the end marker, against the Psy-Q expansion written out by hand (a `P_TAG` bitfield access). All identical.
* **Initialisers and attributes** (round 2): every `set*` initialiser (`setPolyF3` … `setPolyGT4`, `setLineF2` … `setLineG4`,
  `setSprt*`, `setTile*`), `setSemiTrans`, `setShadeTex`, `setRGB0..3`, `setXY0/2/3/4`, `setUV0/3/4`, `setXYWH`, `setUVWH`,
  `setWH`, `setRECT`, `getTPage`, `getClut`, `setTPage`, `setClut` against the hand-written spelling a decompiled function
  has (the member stores, the shifts of the attribute word): all identical. The m2c mask form of the length store
  (`*(u32 *)p = (*(u32 *)p & 0xFFFFFF) | (n << 24)`) is **not** what cc1 makes of the initialisers, for the three tried
  (`setPolyFT4`, `setSprt`, `setTile`), exactly as for `setlen`; pinned the same way (`SET_MASK_DIFFERS`).
* **C6, mask**: the same against the form m2c writes (`(w & 0xFF000000) | (v & 0xFFFFFF)`). Identical for `getaddr`, `setaddr`,
  `getlen`, `getcode`, `setcode`, `isendprim`, `nextPrim`, `catPrim` and the walk; **not** for `setlen` (cc1 stores the byte,
  the mask form reads and rewrites the word), `termPrim` (one `or` against an `and` plus `or`), `addPrim`/`addPrims` (the same
  code with the two constants in swapped registers) and the member form of `addPrim`. A function decompiled with masks is
  therefore converted to the macros only when `diff.py` says MATCH, never by search and replace. The test pins this finding: the
  differing pairs must keep differing, so if cc1 or a header ever changes one, it fails and this list gets updated.

The comparison is byte identity per function, read from the ELF objects directly (`Elf` and `functions` in the test): the
bytes a function symbol covers, the symbol's size, its relocations (offset in the function, type, symbol), any `.text` bytes
no function covers, and each allocated data section. Nothing is normalised and no `objdump` text is compared (it only
appears in a failure message), because `objdump -d` hides zero runs as `...` and has no symbol sizes. Controls: one pair
(`addPrim`'s two steps in the other order) must be reported as different, so a comparator that says "same" for everything
cannot pass; and three small hand-assembled object pairs prove that zero padding moved between two functions (same total
size), a symbol size change alone, and a changed relocation symbol over identical bytes are each reported. To cover a new macro, add a row to `LINK` in the test (name, return type, parameters, macro body,
classic body, mask body), or a row to `SET` for an initialiser or attribute macro (macro body, hand-written body); a macro
that `libgpu.h` defines and no row uses fails the coverage test. A new `PS1_P`/`PS1_A` shape
is a `Pair` in `P_PAIRS`. The snippets are synthetic C; they live under `tests/`, outside the literal lint of `make pc-check`.

Real code converted so far (M6 task 4): the loader's two EXE address tables (`Cd_enqueue_4_id`, `Cd_enqueue_7_id`; `Cd_chunk_file_tables`,
`Cd_chunk_record_tables`) and the `Weapon_slot_stat_tables` table (`Weapon_get_slot_max_charge`) are `u32` tables followed with `PS1_P`: C1, because they are
initialised data in the EXE that is only read. `Map_draw_marker_frame` is the first function that builds an ordering-table link
(`addPrim`). Not converted, on purpose: pointers the game creates and moves at run time stay pointers (C2/C8, acknowledged in
`config/pc_lint_acknowledged.yaml`): the record-stack cursor `Actor_pose_stack_top`, the slot `Sound_reverb_preset_address` that holds a computed
pointer into `Sound_reverb_presets`, and the read-destination cursor `Cd_read_dest` (advanced by the read callbacks; the only enqueuer
of a destination, `Cd_enqueue_1`, has no caller in the code, so no disc/EXE origin is known), besides `Cd_cur_request`,
`Cd_request_tail`, `Cd_dispatch_routines` and `Sound_queue_tail`.
m7-sweep63 (decomp lane, r1): six title draw set-ups MATCHING; see docs/hard/hard-m7-sweep63.md.

