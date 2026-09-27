# Boot and load flow (static analysis)

Traces the chain from disc boot through the retail CD file/archive loader to overlay entry, for the
US release (`SLUS_006.03` = `LOGO.EXE`, `ROCK_NEO.EXE` = the main game). Primarily static analysis —
where a fact could not be pinned down from the binary alone, it is marked **open** rather than
guessed — supplemented, where noted inline, by the dynamic, headless 3,000-frame capture
(`tools/trace/README.md`) that settled some of those open items; every such item cites the capture
explicitly and marks which evidence is static vs. dynamic. Builds on `docs/exe-layout.md`,
`docs/psyq.md`, `docs/memory-map.md`, `docs/formats/archive.md` — none of those docs' claims were
disproved by this pass, and none of `CLAUDE.md`'s "Key facts" needed correcting.

**Checking:** every fact block below (`<!-- bootflow:begin NAME -->` / `end`) is generated —
`tools/bootflow.py --check` re-derives it fresh from `extract/us/disc/` and diffs it against the
block's committed text in this file, so editing or deleting a block is a real, detected failure.
`tools/bootflow.py --md` rewrites the blocks in place when a derivation change needs to land. Run
twice back-to-back to confirm the derivation is deterministic.

**Coverage key**, used throughout instead of repeating this each time: **checked** = inside a
generated block, decoded fresh from the cited address(es) every run; **manual** = prose around a
block that goes further than what its derivation function actually checks — read once, not
re-derived, even when it cites a real address; **open** = this pass could not resolve the fact at
all, left for a dynamic trace rather than guessed.

## 1. LOGO → ROCK_NEO handoff

LOGO's `main` (`0x800107E8`) plays `CAPCOM20.STR` via LIBPRESS (already covered by `docs/psyq.md`).
Its teardown/handoff to `LoadExec` is **not** a fixed linear sequence: it is one function, entered
repeatedly (once per call/frame) as a small state machine, and only one call in some invocation
actually reaches `LoadExec`. `find_logo_teardown` locates the *enclosing* function generically — by
scanning backward from the resolved `LoadExec` call for the nearest `jr $ra` (a previous function's
return) and taking the instruction right after its delay slot. It then splits every `jal` call in
that function into two buckets with `calls_reaching`, a small backward-reachability pass over the
function's own branch/jump graph: calls that can actually execute on a control-flow path reaching
the `LoadExec` call, and calls that cannot (they only run on some *other* invocation of this same
state machine):

<!-- bootflow:begin logo_teardown -->
- enclosing_function = 0x80012300
- loadexec_call = 0x8001252c

**path_to_loadexec**

| caller | target | a0 | a1 | a2 | a3 |
|---|---|---|---|---|---|
| 0x800124fc | 0x80016b28 | 0x0 | - | - | - |
| 0x80012504 | 0x8001b6e8 | - | - | - | - |
| 0x8001250c | 0x8001a4ac | - | - | - | - |
| 0x80012514 | 0x8001a274 | - | - | - | - |
| 0x8001252c | 0x8001a264 | 0x80059b24 | 0x801fff00 | 0x0 | - |

**other_calls_same_function_not_on_that_path**

| caller | target | a0 | a1 | a2 | a3 |
|---|---|---|---|---|---|
| 0x80012350 | 0x800109f8 | 0x0 | - | - | - |
| 0x80012380 | 0x80016dec | - | - | - | - |
| 0x800123ac | 0x80016dec | - | - | - | - |
| 0x800124a4 | 0x80017a34 | 0x80059b40 | 0x0 | 0x0 | 0x1a |
| 0x800124c0 | 0x80017a34 | 0x80059b4c | 0x0 | 0x0 | 0x1a |
<!-- bootflow:end logo_teardown -->

Read as: on the invocation that reaches `LoadExec`, the function calls (in order) `DrawSync`
(`0x80016B28`, `a0=0`), `SendPAD` (`0x8001B6E8`), `StopPAD` (`0x8001A4AC`), `_96_init`
(`0x8001A274`), then `LoadExec` (`0x8001A264`) with `$a0` = the fixed exec-path string address
(`0x80059B24`, already public via `CLAUDE.md`'s "Key facts", `cdrom:\ROCK_NEO.EXE;1`), `$a1` =
`0x801FFF00` (a stack-top hint passed to the loader — see §2 for why this is *not* ROCK_NEO's actual
crt0 stack top), `$a2 = 0`. All four are attested Psy-Q names (`config/symbols.us.logo.psyq.txt`).

`resolve_arg_value` invalidates every argument register at the point immediately after any
intervening call's own delay slot (a callee is free to clobber any caller-saved register there) and
requires a single reaching definition — not "no local instruction happens to overwrite it". Given
that: `$a3` is unresolved (`-`) for *every* call on the `LoadExec`-reaching path above, since each of
them has at least one earlier call between it and wherever `$a3` was last set. Both calls to
`SetDrawMode` (`0x80017A34`, attested, `config/symbols.us.logo.psyq.txt`), in
`other_calls_same_function_not_on_that_path` below, resolve `a3 = 0x1A` instead — `0x1A` is the last
constant `$a3` was set to, with no intervening call between that definition and either of these two
calls. Both run on an *earlier* invocation of this state machine — the one that does the two resets
and increments the state variable — not "before `LoadExec`" in the same pass. `SetDrawMode`'s own
purpose is settled: it is the libgpu primitive-attribute setter (draw mode / texture window), and it
statically calls `get_mode`/`get_tw` internally at `0x80017a5c`/`0x80017a68` (direct disassembly).
Keep the two kinds of evidence separate, per review r3 #2: the dynamic, headless 3,000-frame capture
(`tools/trace/README.md`) observed exactly two `SetDrawMode` hits during this same LOGO-teardown
invocation, at frame 0, with `$ra = 0x800124ac`/`0x800124c8` and `a3=0x1a` — those `$ra` values
identify `SetDrawMode`'s own two *callers* here (matching the two call sites above), a wholly
separate call-graph edge from its own internal calls to `get_mode`/`get_tw`; no correspondence
between the two is claimed. Whether either invocation touches shared hardware state that could
matter to the handoff remains **open** — the capture confirms the calls happen and their arguments,
not what `SetDrawMode` does with them at the hardware level. Everything else in `other_calls`:
`0x800109F8` (unnamed; only unresolved symbol among this function's calls, per
`config/symbols.us.logo.psyq.txt`) and two calls to `LoadImage` (`0x80016DEC`, attested) are this
function's other early-state setup, also not part of the `LoadExec`-reaching path.

## 2. ROCK_NEO crt0

Entry `0x80068000`. **crt0 is code embedded in each EXE itself** (BSS clear, gp/stack setup,
`InitHeap`, then `jal main`) — distinct from the PS-X EXE loader (the BIOS/`LoadExec` machinery that
maps the `.text` segment into RAM and jumps to the header's entry point, `pc0`). Attributing crt0's
own work to "the loader" conflates the two; this section is about crt0, which runs *after* the
loader has already handed off. LOGO and ROCK_NEO share crt0's **structure**, not its bytes: the
address operands each copy embeds (heap-reserve location, stack table, `InitHeap`/`main` targets)
differ per EXE, as the block below shows.

<!-- bootflow:begin crt0 -->
| fact | address |
|---|---|
| logo_main | 0x800107e8 |
| logo_init_heap_target | 0x8001a244 |
| logo_load_exec_call | 0x8001252c |
| logo_load_exec_target | 0x8001a264 |
| rockneo_main | 0x80011c90 |
| rockneo_init_heap_target | 0x8007fe70 |
<!-- bootflow:end crt0 -->

There are **two distinct stack phases**, not one contradictory value: `LoadExec`'s own `$a1`
argument (`0x801FFF00`, §1 — a hint the BIOS loader phase uses, 256 bytes below the top of RAM) is
overwritten once ROCK_NEO's own crt0 runs its stack-setup sequence, which reads `$sp` from a small
in-image table (the index into it computed by earlier crt0 code) and ORs it with `0x80000000`. Both
EXEs' crt0 resolve the *same* final value for phase two, `0x80200000` — the literal top of the 2 MiB
PS1 RAM map:

<!-- bootflow:begin heap_stack -->
| fact | value |
|---|---|
| logo_heap_base | 0x8005da44 |
| logo_heap_reserve_value | 0x8000 |
| rockneo_heap_base | 0x800c568c |
| rockneo_heap_reserve_value | 0x8000 |
| logo_stack_top | 0x80200000 |
| rockneo_stack_top | 0x80200000 |
<!-- bootflow:end heap_stack -->

**Heap:** `InitHeap(base, size)` is called with `base = bss_clear.end + 4` and
`size = sp - reserve - bss_clear.end`, where `reserve` is a fixed `0x8000`-byte (32 KiB) constant
crt0 reads from a fixed data word via a self-referencing `lui`/`lw` pair (same idiom, same value, in
both EXEs). The BSS-clear loop's own clear interval is the half-open range `[bss_clear.start,
bss_clear.end)`; the word at `bss_clear.end` itself is in neither the cleared interval nor the heap
— `InitHeap`'s `base` is one word past it (`bss_clear.end + 4`, the two heap bases above). `InitHeap`
itself: `0x8007FE70` for ROCK_NEO, `0x8001A244` for LOGO (Psy-Q library, named in
`config/symbols.us.{main,logo}.psyq.txt`). Then `jal main` (`rockneo_main`/`logo_main` above),
followed by a `break 0,1` safety trap if `main` ever returns. Both `main`s begin with a
compiler-inserted `jal __main` (GCC 2.x's static-constructor bootstrap, not user code) before any
game logic runs.

## 3. Early `main()`: execution order and static reachability

`main` calls a single helper, `0x80011F04`, once, near the top of its body (before most of the
display/GPU setup sequence runs), and that helper is what calls `ResetCallback` and the CD-init
wrapper in turn — address order is not execution order here: `0x80011F04` is a *different* function
from whatever the linker happened to place right after `main`, already called earlier from within
`main` at `0x80011CC0`.

<!-- bootflow:begin cd_init -->
| fact | address |
|---|---|
| rockneo_cd_init_helper | 0x8001b3e4 |
| rockneo_cd_init_target | 0x80077770 |
<!-- bootflow:end cd_init -->

**Where does the first real file-read request come from, and where does its index originate?** A
plain `jal`/`j` reachability BFS misses statically identifiable table dispatches entirely.
`find_table_dispatch_calls` follows both idioms this binary uses for "load a function pointer out of
a table, then call it" (verified against the real request dispatcher and the real thread-entry
table), and `find_main_reachability` adds every resolved table entry as a graph edge from the
dispatch site's own enclosing function, not just resolved direct calls. A second edge closes a
separate gap: the function pointer `main` passes to `OpenTh` for its second kernel thread is never
itself the direct target of a call instruction, so no call-graph/table-dispatch scan alone would
ever see it — this pass adds that edge only once it has independently confirmed the argument
formation, the register's preservation across an intervening call, and its forwarding into
`OpenTh`'s own `$a0`, all against the real `OpenTh` symbol:

<!-- bootflow:begin main_reachability -->
| fact | value |
|---|---|
| total_functions | 1150 |
| reachable_from_main | 612 |
| reader_sync_reachable | True |
| reader_async_reachable | True |
| resolved_indirect_calls_in_reachable (not already a followed table dispatch) | 0 |
| table_dispatch_count_total (whole-scan, not filtered by reachability) | 160 |
| table_dispatch_count_reachable (subset whose call site is in this BFS's reachable set) | 91 |

`OpenTh` thread-registration edge (the function pointer `main` passes to `OpenTh` is
never itself the direct target of a call instruction, so it's invisible to call-graph/
table-dispatch scans alone; this edge is added to the reachability graph only once every
step below checks out):

| fact | value |
|---|---|
| arg_formation_site | 0x80011cc8 |
| registered_entry | 0x800131fc |
| formation_dest_is_a1 | True |
| call_site | 0x80011cd0 |
| call_target | 0x80012e10 |
| call_target_is_wrapper | True |
| preserve_site | 0x80012e20 |
| preserves_across_call | True |
| openth_call_site | 0x80012e58 |
| openth_target | 0x8007ff10 |
| forwards_into_a0 | True |
| matches_openth_symbol | True |
<!-- bootflow:end main_reachability -->

With both classes of edge included, both file-table reader functions (§4's `0x8001B89C` and
`0x8001CC7C`) are statically reachable from `main`, and the registered second thread's own entry
(`0x800131FC`) is too — reachable function count rises accordingly, and `table_dispatch_count_
reachable` (the subset of all `table_dispatch_count_total` whole-scan table dispatches whose call
site is actually in this reachable set) reports the same split: most of a per-frame game-logic
thread's own further table dispatches only become reachable once this one edge is added (manual —
"per-frame game logic" is this pass's own reading, not something `--check` derives). The concrete
request-queue mechanism:

<!-- bootflow:begin request_dispatch_trace -->
The dispatcher and its readers:

| fact | value |
|---|---|
| dispatcher_call_site (in main) | 0x80011e80 |
| dispatcher_addr | 0x8001c95c |
| dispatch_table_addr | 0x80087680 |
| reader_slots | [1]=0x8001b4cc, [4]=0x8001b89c, [6]=0x8001bb4c |
| thread_entry_table_addr | 0x80080894 |

The request queue itself -- CD init clears it and sets its own head/tail pointers; it does
not itself enqueue anything (see the file-requests table below for what does):

| fact | value |
|---|---|
| request_ptr_addr | 0x80098a84 |
| request_ptr_loaded_value (in the loaded image) | 0x0 |
| request_ptr_store_site (the completing sw, not the address-forming lui) | 0x8001b480 |
| request_ptr_store_enclosing_fn | 0x8001b3e4 |
| queue_tail_addr | 0x800989a4 |
| queue_tail_store_site (the completing sw) | 0x8001b488 |

Enqueue helpers -- every function this scan found (not a hardcoded list) that loads the
current queue tail and writes a resolved constant selector into the new node, an argument
field or more (arg_stores), then advances and writes the tail back -- every column chained
through the same node register, not independently scanned:

| helper_addr | selector | tail_load_site | arg_stores | tail_store_site | node_size |
|---|---|---|---|---|---|
| 0x8001d414 | 4 | 0x8001d418 | 2 | 0x8001d434 | 16 |
| 0x8001d440 | 6 | 0x8001d444 | 1 | 0x8001d45c | 16 |
| 0x8001d468 | 1 | 0x8001d46c | 2 | 0x8001d488 | 16 |

Anchored check for the initial task's earlier, nested enqueue call -- an intermediate
callee the task calls before its own direct enqueue:

| fact | value |
|---|---|
| call_site | 0x80013318 |
| call_target | 0x80053788 |
| inner_call_site | 0x80053790 |
| inner_call_target | 0x8001d440 |
| file_index (inner call's own delay slot) | 30 |

File requests, in program-execution order -- as far as constants allow this pass to
anchor them (the nested call above executes first, before the task's own direct enqueue):

| order | call site | index | file table lba | file name |
|---|---|---|---|---|
| 1 | 0x80053790 | 30 | 1888 | KAIFONT.BIN |
| 2 | 0x80013328 | 29 | 1788 | INIT_DAT.BIN |

The archive-read path (dispatcher slot 6):

| fact | value |
|---|---|
| reader_addr | 0x8001bb4c |
| field_load_site | 0x8001bc34 |
| field_offset | 4 |
| forward_call_site | 0x8001bc38 |
| forward_target | 0x8001cf98 |
<!-- bootflow:end request_dispatch_trace -->

`main` calls the request dispatcher directly (`dispatcher_call_site` → `dispatcher_addr`, an
ordinary resolved `jal`). The dispatcher itself picks one of its readers through the resolved table
dispatch at `dispatch_table_addr` — slot 1 is `0x8001B4CC` (a thin wrapper that itself calls the
async reader, `0x8001CC7C`, at `0x8001B5A4`), slot 4 is `0x8001B89C` (the sync reader, dispatched to
directly), and slot 6 is `0x8001BB4C`, a large multi-state-machine reader whose own request-forward
code (`field_load_site`/`forward_call_site` above) sits well past its own internal state dispatch —
this is the archive-read path, forwarding request+4 into `0x8001CF98`.

CD init does **not** enqueue anything itself: it clears the queue and initializes its own head/tail
pointers, storing the fresh (empty) addresses into `request_ptr_addr` and `queue_tail_addr` at the
sites above (the completing `sw`s, not the address-forming `lui`s). Three enqueue helpers write
constant selectors through the tail pointer (table above) — found by scanning the binary for the
tail-load idiom itself, not a hardcoded address list. The initial task's own first two requests, in
program order, are in the generated block's file-requests table: a nested enqueue reached through an
intermediate helper executes *before* the task's own direct enqueue call. Dispatcher slot 6's reader
then forwards request+4 from `0x8001BB4C` to `0x8001CF98`.

Beyond these two requests, tracing the *next* requests along the initial task's own body would need
either deeper cross-referencing of its remaining calls or the dynamic trace. The dynamic, headless
3,000-frame capture (`tools/trace/README.md`) settles this **for this run's path only** (not a
general claim about every possible boot path): after `INIT_DAT.BIN`, the next four requests observed
are `DEMO_DAT.BIN` (index 20, frame 188, caller `$ra = 0x80013474`), then `ST01.BIN` (index 44, frame
422), `HEAD01.BIN` (index 28, frame 506) and `LEG00.BIN` (index 31, frame 506) — the latter three all
called from the `0x8001f2xx`–`0x8001f66x` cluster (`0x8001f2d4`, `0x8001f624`, `0x8001f66c`
respectively), a different, later caller region from the two static requests above. Which code lives
in that cluster, and whether it is this same reachable task or a different one, is not established by
this pass — left **open**.

`resolved_indirect_calls_in_reachable` (calls this pass could not already attribute to a followed
table dispatch) is `0` in the reachable set — not "no indirect calls exist": `psyq_detect.find_calls`
only ever reports an indirect (`jalr_indirect`/`jr_indirect`) call when it can trace the register to
a resolved constant, so this remains "none this tool can additionally resolve", not a proof of
absence. `ResetCallback` and `VSyncCallback`, both reachable from `main`, are hardware-invoked
(vblank) callbacks a direct- or table-dispatch call graph would never show either way.

## 4. File loader (`0x80082CD0`)

The file table (`CLAUDE.md`: 248 × `{lba, size, first4}`, 12 bytes/entry) is reached everywhere by
the same idiom: `lui $at,hi(table)`, then `addu $at,$at,<index*12>` (the index is a runtime value,
computed from a small integer field a couple of instructions earlier — not a compile-time constant),
then `lw $reg,lo(table)($at)`. Nine call sites reference the table this way:

<!-- bootflow:begin file_table_refs -->
- 0x8001b9e4
- 0x8001ba08
- 0x8001cca4
- 0x8001ccf0
- 0x8001ce30
- 0x8001cfd4
- 0x8001d028
- 0x8001d6b0
- 0x8001d7c0
<!-- bootflow:end file_table_refs -->

Two distinct reader functions were identified around these sites: **`0x8001B89C`** (a request-struct
based, state-machine-dispatched **synchronous** path) and **`0x8001CC7C`** (a plain-index,
`CdReadyCallback`-based **asynchronous** path), both funneling into a shared low-level `CdSync`/
`CdControlB` command-issue helper at `0x8001D2BC`. `0x8001B89C`'s structure is consistent with TCRF's
published `Cd_read_comb` (a combined sync/async CD-read dispatcher), but this is **not certain** — no
attested-name source in this repo confirms it, so it is a plausible, moderate-confidence candidate
name only.

The runtime index reaches a table entry's `lba` field, but that LBA is never itself the command's
parameter — every path converts it through the symbol-identified `CdIntToPos`
(`config/symbols.us.main.psyq.txt`) first, into a `CdlLOC`-shaped position buffer that the low-level
command helper then passes on:

<!-- bootflow:begin cd_int_to_pos -->
| call site | classification |
|---|---|
| 0x8001ba24 | table_lba_plus_masked_offset |
| 0x8001c8cc | unresolved |
| 0x8001cce8 | table_lba |
| 0x8001d020 | table_lba |
<!-- bootflow:end cd_int_to_pos -->

**Classified by dataflow, not by mask presence:** `classify_cd_int_to_pos_calls` traces `$a0`'s
actual reaching definition (`_find_reaching_def`, CFG-aware, a join with disagreeing incoming values
is unresolved, same discipline as `resolve_arg_value`, and any definition is invalidated across an
intervening call): `table_lba` is a definition that is itself the unmodified table-`lba` load;
`table_lba_plus_masked_offset` is an `addu` combining that same table-`lba` load with an
`and`-masked operand (traced one level further back on both of the `addu`'s own operands); anything
else is honestly `unresolved` — including a join, a missing definition, or (the real, verified case
at `0x8001C8CC`) a request-struct field read through the runtime-loaded pointer at `0x80098A84`
(§3's `request_ptr_addr`), whose own value this static pass does not establish. `0x8001BA24` (inside
the sync reader, `0x8001B89C`) is `table_lba_plus_masked_offset` — it masks a request-struct field
with a fixed bitmask and adds it to the table's `lba` field before the call. `0x8001CCE8`/
`0x8001D020` (async) are plain `table_lba`. `0x8001C8CC` is `unresolved`: it reads the value back out
of a persistent per-request state struct, and this pass does not establish that field's own
provenance. So: **index → table `lba` (+ request offset, sync path only, where resolved) →
`CdIntToPos` → position buffer → `CdControlB` seek/read command**, with one call site's input
honestly left open rather than assumed.

**Still open** (this pass did not resolve it): where callers' file indices ultimately come from for
requests beyond the first — fixed constants vs. small lookup tables elsewhere in overlay/stage data —
needs either deeper cross-referencing of each call site's own callers, or the dynamic trace.

### File table ↔ `disc.xml` join

<!-- bootflow:begin disc_xml_join -->
- total = 248
- matched = 247

| index | lba | size |
|---|---|---|
| 247 | 207295 | 37044000 |
<!-- bootflow:end disc_xml_join -->

All but the last of the 248 file-table entries join cleanly to a `disc.xml` (`make extract`'s own
`mkpsxiso`-project output) file by `offs` (LBA) — for example, index 3 maps to LBA 584 /
`CDDATA/DAT/ARM00L.BIN`, and index 4 to LBA 593 / `CDDATA/DAT/ARM00R.BIN`. The one unmatched entry,
index 247 (the table's last), is `CLAUDE.md`'s already-documented `ZNULL.DAT` trailing padding:

<!-- bootflow:begin znull_reconciliation -->
No coordinate-convention story: `dumpsxiso`'s `WriteXMLGap` writes its `<dummy offs=...>`
attribute as the real start sector directly, the same raw coordinate its file entries use
(`tools/mkpsxiso/src/dumpsxiso/xmlwriter.cpp`) -- there is no deliberate pregap subtraction
to explain. What's checked below is the size identity and the raw numbers only; the file
table entry's own `lba` (207295) is not explained by anything this pass establishes.

| fact | value | checked |
|---|---|---|
| sector_size | 2352 | |
| pregap_sectors | 150 | |
| entry_lba | 207295 | |
| entry_size_bytes | 37044000 | |
| entry_size_sectors (bytes // sector_size) | 15750 | |
| track1_sectors | 207145 | |
| bin_sectors | 222895 | |
| dummy_offs | 206995 | |
| dummy_sectors | 15900 | |
| entry_size_bytes % sector_size == 0 | | True |
| track1_sectors + entry_size_sectors == bin_sectors | | True |
| entry_size_sectors + pregap_sectors == dummy_sectors | | True |
| dummy_offs + dummy_sectors == bin_sectors | | True |
| entry_lba_minus_track1_sectors (unresolved -- see prose) | 150 | |
<!-- bootflow:end znull_reconciliation -->

`dumpsxiso`'s own extractor (`tools/mkpsxiso/src/dumpsxiso/xmlwriter.cpp`, `WriteXMLGap`) writes its
`<dummy offs=...>` attribute as the real start sector directly, the same raw coordinate its `<file>`
entries use — there is no deliberate pregap subtraction anywhere in the extractor to explain a
"coordinate convention". What the block above checks instead: the entry's own size divides evenly
into whole 2,352-byte raw sectors (`entry_size_sectors`, 15,750 — not disc.xml's 15,900), and
`track1_sectors + entry_size_sectors == bin_sectors` holds exactly (207,145 + 15,750 == 222,895) —
track 1 plus this entry's own zero-padding accounts for the entire BIN, with no pregap term needed.
`entry_plus_pregap_equals_dummy_sectors` (15,750 + 150 == 15,900) and `dummy_spans_to_end_of_bin`
are both true, checked equalities using disc.xml's own reported numbers. `entry_lba_minus_track1_
sectors` is reported as a bare number (150) with no interpretation attached: this pass does not
establish why the file table's own `lba` sits exactly one pregap past `track1_sectors` — **open**
unless disc metadata proves an actual semantics for that address. `dumpsxiso` does not extract the
padding as a real file, so it has no `disc.xml` `<file>` entry to join against — this is why the join
leaves it unmatched, not because its identity is in doubt. The full 248-row mapping is not duplicated
here (it would make this doc unwieldy) — `tools/bootflow.py --files` prints it in full; file names
and LBAs are fine per `docs/legal.md`.

A short sample of the join (illustrative of the mechanism, **not** a proven boot-sequence order —
§3 leaves later file-index provenance open, so which of these files the boot path itself touches
first beyond the initial request is not established by this pass):

| index | LBA | name |
|---|---|---|
| 0 | 23 | `SLUS_006.03` |
| 1 | 172 | `ROCK_NEO.EXE` |
| 2 | 575 | `SYSTEM.CNF` |
| 3 | 584 | `CDDATA/DAT/ARM00L.BIN` |
| 4 | 593 | `CDDATA/DAT/ARM00R.BIN` |

Indices 0 and 1 are loaded by the BIOS/`LoadExec` mechanism directly (by path, from `SYSTEM.CNF` and
LOGO's own `LoadExec` call, §1) — before ROCK_NEO's own file-table reader ever runs — so they are not
examples of the runtime index → table lookup this section otherwise describes.

## 5. Chunk walker

The archive chunk-header format (`docs/formats/archive.md`: `+0x0` type, `+0x4` size, `+0x8` sector
count including the header, `+0xC` load address, `+0x40` path) is dispatched by a fixed, 11-entry
jump table at `0x80010284` (one entry per chunk type 0–10), used at the dispatch site `0x8001BD68`
(bounds check `< 11`, indirect jump through the table):

<!-- bootflow:begin archive_dispatch -->
| slot | handler |
|---|---|
| 0 | 0x8001bd80 |
| 1 | 0x8001bd98 |
| 2 | 0x8001c28c |
| 3 | 0x8001bef8 |
| 4 | 0x8001bf44 |
| 5 | 0x8001c064 |
| 6 | 0x8001c28c |
| 7 | 0x8001c194 |
| 8 | 0x8001c208 |
| 9 | 0x8001bf44 |
| 10 | 0x8001bf44 |
<!-- bootflow:end archive_dispatch -->

Type 0's handler is `0x8001BD80`. It captures the header's `+0xC` load address into per-archive
state and decrements a remaining-sector counter, then falls into a shared tail — traced generically
by following each hop's own unconditional `j` (not hardcoded past the entry address, which itself is
read straight out of the table above):

<!-- bootflow:begin type0_handler -->
0x8001bd80 -> 0x8001c28c -> 0x8001c740
<!-- bootflow:end type0_handler -->

`0x8001C28C` (shared with the dispatch table's entry `[6]`, a different chunk type reusing the same
handler — entries `[2]` and `[6]` both happen to be `0x8001C28C`, but that is two dispatch slots
sharing one handler, a fact about the 11-entry *type* table above, unrelated to the ring below)
advances a running header/sector count and falls into `0x8001C740`.

**A ring of per-slot sector-slot status flags, kept separate from the 11-entry chunk-*type* table
above** — these are two different tables of two different sizes, not one 11-entry-per-type array:

<!-- bootflow:begin chunk_tail_ring -->
Separate from the 11-entry chunk-*type* dispatch table (`archive_dispatch` above): a ring
of per-slot **status flags** (payload sectors included, not only chunk headers) -- never a
next header's own chunk-type byte (that comes from the archive header itself and drives the
unrelated 11-entry table). Evidence: a resident consumer zeroes a slot after consuming it
(`slot_cleared_before_advance`) and another resident consumer reads a slot and branches on
it as a plain boolean (`slot_tested_as_boolean`); a separate resident producer writes a
nonzero status back (`producer.writes_status`: ring base -> address add -> status store,
chained through the same registers) -- neither side ever uses a ring byte as a
dispatch/table index. That the clear/set each happen once per buffered sector, and that the
producer shares a function boundary with the boolean consumer, are both manual, not checked
by `--check`.

| fact | value |
|---|---|
| ring_index_addr | 0x800987a8 |
| ring_bytes_addr | 0x80098b38 |
| ring_size | 10 |
| slot_cleared_before_advance | True |
| slot_tested_as_boolean | True |
| producer.base_matches_ring | True |
| producer.index_addr (decoded independently -- not verified to be the address-add's other operand, manual) | 0x80098998 |
| producer.status_value | 1 |
| producer.writes_status (ring base -> address add -> status store only, see index_addr) | True |
| producer.wrap_check_immediate (decoded independently; that the index is incremented, stored and wrapped by it is manual) | 10 |
| s6_value | 1 |
| compare_site | 0x8001c79c |
| loop_back_target (equal) | 0x8001bce4 |
| fallthrough_target (not equal) | 0x8001c7a4 |
| other_predecessor_call_target (unrelated path, not this comparison's other outcome) | 0x8001caac |
| transfer_state_start (manual, see coverage key) | 0x8001c2ac |
| transfer_bulk_call | 0x8001c2d0 |
| transfer_bulk_target | 0x800176dc |
| transfer_byte_copy_start (manual, see coverage key) | 0x8001c30c |
<!-- bootflow:end chunk_tail_ring -->

`ring_index_addr`/`ring_bytes_addr`/`ring_size` are decoded fresh from their own sites each time
(a `lui`/`lw` fold, a `lui`/`addiu` self-fold, and the wrap-check's own `addiu $x,$zero,N`
immediate, respectively) — not returned as bare constants. `0x8001C740` clears the just-processed
sector's slot status in the ring at `ring_bytes_addr`, selected by the persistent index at
`ring_index_addr` (wrapping modulo `ring_size`), then reads that same slot's status back and
compares it against `$s6` (set once, earlier, to the constant shown above) at `compare_site`. Equal
branches back to `loop_back_target` — re-entering the buffered-sector loop for another slot, not
returning on an archive sentinel; not-equal falls through to `fallthrough_target`, the shared
epilogue. `other_predecessor_call_target` is a genuinely different, unrelated predecessor of that
same epilogue (a separate call site that also reaches it) — not the comparison's other branch
outcome.

**Why a status flag, not a chunk-type byte:** the consumer side (`slot_cleared_before_advance`)
zeroes a slot, and a separate resident consumer (`slot_tested_as_boolean`) loads a slot and
immediately branches on it as a boolean; a separate resident **producer** writes a nonzero status
back (`producer.writes_status` in the generated block above: ring base -> address add -> status
store, chained through the same registers). That the address add's other operand is the producer's
own loaded index (`producer.index_addr`), and that this index is incremented, stored back, and
wrapped modulo the independently-decoded `producer.wrap_check_immediate`, are both manual (not
themselves chained into `writes_status`). Likewise manual: that the producer shares a function
boundary with `slot_tested_as_boolean`'s own consumer, and that the clear/set each happen once per
buffered sector rather than some other cadence. Neither the consumer nor the producer side
ever uses a ring byte as an index into any jump/dispatch table, unlike the real chunk-*type* byte
(which comes from the archive header itself and drives the unrelated 11-entry table above) — a
slot's status is not "the next header's own type byte."

The actual payload-**transfer** state is a separate mechanism from this ring, documented here only
because both live in the same handler: it begins at `transfer_state_start`, includes a bulk-transfer
call at `transfer_bulk_call` (`transfer_bulk_target` is that call's own resolved `jal` target), and a
byte-copy tail at `transfer_byte_copy_start` (both named sites are manual, see coverage key). A full
type-by-type walk of all 11 handlers is out of scope for this pass.

**Cache conclusion, kept strictly scoped:** `FlushCache` (`config/symbols.us.main.psyq.txt`) has no
call site inside the CD archive-loader region (`0x8001B800`–`0x8001D900`, both reader functions plus
the chunk dispatcher and its traced tail). Across the whole EXE there are exactly 7 call sites:

<!-- bootflow:begin flush_cache -->
- in_loader: (none)
- dev_link: 0x80013090, 0x80013160
- library_internal: 0x8007c16c, 0x8007fdb4, 0x8008058c, 0x80080624, 0x800806a0
<!-- bootflow:end flush_cache -->

Two belong to a separate PCDRV dev-link loader (`PCopen`/`PCread`/`PCclose`-based, development-only);
five fall inside the PsyQ library `.text` envelope (`0x80067FF8`–`0x800806C8`, `docs/psyq.md`) —
library-internal uses. **This establishes only** that no direct call from within the scanned loader
region reaches `FlushCache` — it does **not** establish that I-cache coherency for loaded code is
handled some other way, is unnecessary, or that these library-internal/dev-link sites are unrelated
to the loader: an indirect or transitive path (e.g. a flush issued once, elsewhere, right before
jumping into freshly-loaded overlay code rather than right after copying it) is not ruled out by a
census of direct call sites.

The dynamic, headless 3,000-frame capture (`tools/trace/README.md`) hooks both the Psy-Q `FlushCache`
stub (`0x8007FE80`) and the direct BIOS A(0x44) vector (catching calls that bypass the stub entirely,
including from overlay/stage code this static scan doesn't cover). The dynamic claim is limited to
this: neither hook fired again after the last frame-7 hit, through frame 3000 (`quit`,
`reason=max_frames`) — a window spanning this run's one observed overlay code load and entry (§6: the
`ST01.BIN` stage chunk at frame 424 and its first-exec at frame 504). That is **not proof of an
absence**, and this pass does not claim to know which cache lines were or weren't stale during that
load.

**Static inspection of PCSX-Redux** (not the dynamic capture) shows why an in-guest `FlushCache` call
isn't the whole story here: the interpreter *does* model an instruction cache (`readICache`,
`r3000a.h:474`). The mapped-memory branches of `Memory::write8`/`16`/`32` (`psxmem.cc`) call
`Clear`, but `flushICacheLine` (`r3000a.h:453`) only invalidates when the address's top byte is `0x00`
or `0x80` — a mapped RAM store through, e.g., the `0xa0` uncached alias still reaches `Clear` but
fails that bank check and leaves the corresponding line un-invalidated. Separately, the CD DMA path
that actually delivers chunk payloads explicitly calls `m_cpu->Clear(madr, cdsize / 4)` after
transfer (`cdrom.cc:1481`), which `InterpretedCPU::Clear` (`psxinterpreter.cc:1601`) turns into
`flushICacheLine` over the whole transferred range — so this DMA path's own writes are covered by the
same bank-gated invalidation, independent of whether the game ever calls `FlushCache` itself. Whether
the model's invalidation-on-write (bank-gated as shown) matches real R3000 hardware behavior, and
hardware I-cache coherency for loaded code in general, both stay **open**.

## 6. Overlay entry

`overlay_entry_calls` only ever finds a *resolved constant* call target — it does not follow reads of
overlay headers/tables into indirect calls. A data-held base table this pass followed to its real
consumers, rather than stopping at "an unconfirmed call happens to follow the store":

<!-- bootflow:begin support_table -->
- consumer_site = 0x80011e40
- table_addr = 0x800806ec
- entries: 0x801b8000, 0x801d8000, 0x801b8000, 0x801c5000, 0x801b8000, 0x801c8000
- support_index = 1

Buffer choice, not an overlay entry: every row shares the same column-0 value; the
selected pointer is stashed at a widely shared scratchpad slot, not a table dedicated to
this one selection.

| fact | value |
|---|---|
| scratch_addr | 0x1f800070 |
| scratch_store_addr | 0x80011e68 |
| scratch_total_refs (whole binary) | 76 |
| scratch_loadstore_refs (subset, real accesses) | 23 |
| scratch_example_consumer (illustrative, not proven) | 0x80014588 |
<!-- bootflow:end support_table -->

`table_addr` (`0x800806EC`) is a 6-entry (3 row × 2 column) table of plausible VRAM base addresses —
read as a run of words in `0x80000000`–`0x80200000` and stopped exactly at its real length (the 7th
word is the start of an embedded ASCII string, not a pointer). `main()` itself (not a callee —
`consumer_site` falls inside `main`'s own body) forms this table's address at `0x80011E40`. Row
selection reads a persistent state word (`0x80098864`); column selection reads a persistent
scratchpad byte (`0x1F800000`, confirmed as the register's own source by tracing it back through
`main`'s prologue). Entry `[row 0][col 1]` (`support_index`) is `0x801D8000`, the SUPPORT overlay
base.

**A buffer choice, not an overlay-entry mechanism:** every one of the table's three rows shares the
identical column-0 value (`0x801B8000`) — the table is choosing *which of three secondary buffers*
accompanies a fixed primary one, not selecting between distinct overlay-entry targets. The selected
pointer is stashed at `scratch_addr` (`0x1F800070`), but that address is **not** dedicated to this
one selection: `scratch_total_refs` above counts every absolute-reference completion to it anywhere
in ROCK_NEO's resident code, across a huge address range — most of them just forming the address to
pass elsewhere; `scratch_loadstore_refs` is the much smaller subset that are real loads/stores. This
is consistent with a widely shared scratchpad slot, not a table built specifically for this one
selection — address equality with the SUPPORT base does not by itself make this an overlay-entry
table. `scratch_example_consumer` (`0x8001458C`) is one real, nearby read that looks plausible
(feeding graphics-packet-shaped field writes, `sb`, never a `jalr`/`jr` target) — reported as one
illustrative site, not a proven consumer: it sits in a *different* function from `main()`'s own
store, with at least one other store to the same slot in between, so which write it actually
observes at runtime needs the dynamic trace, not more static scanning of a heavily reused fixed
address.

**Bounded search for the real stage/SHL/SUPPORT entry mechanism**, using the same resolved
table-dispatch following as §3's request-dispatch trace, plus `psyq_detect.find_resolved_loads`
(reused verbatim, not reimplemented) for reads of an overlay base or first words through data-held
pointers, and resolved indirect calls whose target lands in `OVERLAY_RANGES` directly:

<!-- bootflow:begin overlay_entry_search -->
Bounded search for a real stage/SHL/SUPPORT entry (see docs/boot-flow.md): resolved
loads/address-formations into OVERLAY_RANGES, table-dispatch entries into
OVERLAY_RANGES, and resolved indirect calls targeting OVERLAY_RANGES directly. The
resolved-load hits split into two groups by one checked fact only -- proximity to a
handler's own entry address -- not by a write/dataflow check (manual reading below):

**Address formations near handler entries** (within 16 bytes of a type-7/type-8 chunk-dispatch handler's own entry address):

| site | resolved address | range |
|---|---|---|
| 0x8001c198 | 0x8013b000 | stage |
| 0x8001c20c | 0x8013b000 | stage |

**Other range hits** (not shown to be related to those two handlers):

| site | resolved address | range |
|---|---|---|
| 0x8003a67c | 0x8013a004 | stage |
| 0x8003a694 | 0x8013a004 | stage |
| 0x8003a698 | 0x8013a004 | stage |
| 0x8003ac28 | 0x8013a004 | stage |
| 0x8003ac40 | 0x8013a000 | stage |

- table_dispatch_entries_in_range: 0
- resolved_indirect_calls_in_range: 0
<!-- bootflow:end overlay_entry_search -->

The resolved-load hits split into two groups by one checked fact only — proximity to a handler's own
entry address, not a write/dataflow check. Two hits
(**address formations near handler entries**) sit within `HANDLER_HIT_WINDOW` bytes of the
type-7/type-8 chunk-dispatch handlers' own entry addresses (§5, `0x8001C194`/`0x8001C208`), both
resolving to `0x8013B000` — each is exactly that handler's own second instruction, consistent with
the chunk loader computing a write address into the stage VRAM window right after entry, though this
pass only confirms the address formation, not that either instruction actually writes memory
(manual). The other five hits (**other range hits**) are near `0x8003A67C` and `0x8003AC28`,
resolving to `0x8013A000`/`0x8013A004`; reading them as pointer traversal is consistent with
`0x8003A67C` loading a word there and `0x8003A698` feeding it onward, but a different read or address
formation in that same window would be labeled identically (manual). `0x8013A000` is
`docs/memory-map.md`'s stage-range `HED` data-chunk load address. This pass proves no
producer/consumer link between the two groups — they are simply the two clusters `OVERLAY_RANGES`
catches, described separately rather than lumped into one claimed-uniform set. Zero of the real
table dispatches §3 follows land in `OVERLAY_RANGES`, and zero resolved indirect calls target
`OVERLAY_RANGES` directly. This is a scoped negative result, not a proof: `find_calls`/`find_
resolved_loads` only ever report a *resolved* constant, so an unresolved indirect call elsewhere
(this reachable set's own unresolved calls, an overlay payload's own code, or anything outside
`main` entirely) remains genuinely open.

Direct call sites, for completeness:

<!-- bootflow:begin overlay_entry -->
| range | caller | target | unit |
|---|---|---|---|
| stage | 0x800688a4 | 0x80101d94 | main |
| shl | (none) | | |
| support | 0x800162d0 | 0x801d8130 | main |
| support | 0x80016318 | 0x801d816c | main |
<!-- bootflow:end overlay_entry -->

The single stage-range call site (`0x800688A4 → 0x80101D94`) does not "single out" that one stage
unit among the 30 `pointer_table`-classified units: every stage unit loads at the same shared VRAM
window (`0x80100000`), so a call to an address inside that window is a call into *whichever* stage
happens to be resident, not evidence that this specific target's owning unit is special. SHL has
**zero** direct call sites anywhere (resident code or any of the 44 overlay payloads), despite
`docs/memory-map.md` classifying all 12 SHL units' entry mechanism as `header_word_then_code`.

**Stage entry, settled by the dynamic trace:** the doc's earlier hypothesis here — a function pointer
read from *each overlay's own* header/table at load time — is corrected. Static: at `0x8001F320`
(inside the resolved `jalr` site `0x8001F328`), ROCK_NEO computes `$v0 = *(0x80089714 + 4*$s1)` — a
table that lives in ROCK_NEO's own resident data, not in any overlay payload. Dynamic: the headless
3,000-frame capture (`tools/trace/README.md`), at frame 504, observed `s1=1`, the resolved slot
address `0x80089718` (`= 0x80089714 + 4*1`), and `slot_word = v0 = 0x80100030` — matching this run's
`st01` first-exec `pc` exactly, confirming the static dataflow above against real register state. So
the pointer comes from a fixed table in ROCK_NEO, indexed by `$s1` — which was `1` when `st01` was
entered — not from the overlay's own header. **Only that much is shown**: whether `$s1` is a stage id
in general (rather than just this run's observed value) is not established and stays **open**, along
with the table's own full length. SHL and SUPPORT entry stay **open** too: this headless run never
reached either (§3's request trace only shows stage-window files being loaded/entered), so neither
hook in `tools/trace/loader.lua` fired.

**Update, a later GUI play session:** a 30-minute phase-B capture (`tools/trace/README.md`) raised the
stage-entry-hook observation count from 1 to 10, covering `s1` ∈ {0, 1, 2, 3, 4, 9} — every one
matches, still only confirming the mechanism for the stage units actually visited, not `st18` (whose
`entry_table: unknown` classification is unchanged). The same session observed SUPPORT's real entry
(`pc = 0x801D8130`), matching the static direct-call site above, and one SHL load (`shl_0b` /
`ARM12R.BIN`) with no observed entry (flagged `load_without_observed_entry`) — SHL's entry mechanism
is still open. Full detail: `docs/stages.md`.

**Update, a warp session:** `tools/trace`'s stage-warp feature (task warp r3, commit 68f90e9) lets a
single session force the stage-entry hook to fire for any stage unit on demand, not just the ones a
normal walkthrough reaches in the time available. One such session (`docs/stages.md`, "Warp session")
added 52 more stage-entry-hook observations, covering `s1` ∈ {1, 3, 5–8, 10–30} — 27 distinct values, on top
of the earlier 6 — for a combined 62 observations spanning **all 31 distinct `s1` values, 0 through
30**, `st18` included (`s1 = 0x18`, twice, `slot_addr = 0x80089774`, `slot_word = 0x80100004`, matching
`st18`'s own first-exec `pc` exactly). Every single one matches the same `slot_word`-equals-`$v0`-
equals-first-exec-`pc` pattern verified above. This settles the "general across every stage index"
question this section left open: the mechanism itself — a fixed table in ROCK_NEO's resident data,
indexed by `$s1` — is now confirmed general for every one of the 31 stage units without exception. It
does **not** by itself change `st18`'s `entry_table: unknown` classification in
`config/overlays.us.yaml` (a config classification, left for a future pass); it only confirms that
`st18` is entered through the same dynamic mechanism as every other stage unit. SHL and SUPPORT
generality are unaffected — the warp session only exercises the stage range. Full detail:
`docs/stages.md`.

**Open question, the other two kinds:** the SUPPORT-shaped table is settled as a buffer choice, not
an overlay-entry mechanism, and the bounded search above rules out the specific overlay-VRAM reads/
table-dispatch-entries/indirect-calls it could check — but it is a scoped negative result, not a
proof of absence. SHL's own real entry mechanism remains unresolved, and is not established to be a
resident table shaped like stage's rather than per-overlay header data — the gap a future dynamic run
that actually reaches SHL entry would need to fill (SUPPORT's entry is now confirmed dynamically,
above; `docs/stages.md`). `st18`'s `entry_table: unknown` **config classification** is unchanged (this
task deliberately leaves `config/overlays.us.yaml` alone) — but the warp session above did confirm the
*mechanism* behind it dynamically: `st18` reads the same shared table, indexed by `$s1` the same way as
every other stage unit, resolving correctly to its own first-exec `pc`. No evidence found that any
existing classification, `st18`'s or otherwise, is *wrong* — only that the config-level label hasn't
been revisited to match what's now known dynamically.

## Coverage summary

Every named block above is **checked** (see the coverage key near the top for what checked/manual/
open mean; this section only adds what's not already stated next to each fact, not a restatement of
all of it). Confirmed by direct disassembly during this pass but not re-derived by a named
`--check` function: the SUPPORT table's row-index word (`0x80098864`) and column-index scratchpad
byte (`0x1F800000`); the chunk-ring's `transfer_state_start`/`transfer_byte_copy_start` sites.

**Not certain**: `0x8001B89C` as `Cd_read_comb` (moderate confidence, no attested-name source); that
the library-internal/dev-link `FlushCache` calls are unrelated to the boot/load chain (plausible from
location only); that the SUPPORT table's illustrative scratch consumer (`0x8001458C`) is the real one
(plausible from adjacency only — a different function from `main()`'s own store, with an intervening
store to the same slot).

**Open, for the dynamic trace** (see each section for the evidence): whether `SetDrawMode`'s two
calls in LOGO's earlier-state teardown invocation touch shared hardware state (§1); requests beyond
this run's own observed path (§3); I-cache coherency for loaded code on real hardware (§5); and, from
§6: `st18`'s `config/overlays.us.yaml` `kind: stage`/`entry_table: unknown` **config classification**
(unchanged by this pass, though the warp session confirmed the mechanism behind it dynamically — see
above and `docs/stages.md`); and SHL's entry mechanism, not reached by any run (SUPPORT's is now
confirmed; see §6 and `docs/stages.md`). **Resolved by the warp session**: the resident table's own
general indexing — whether `$s1` is a stage id in general — is no longer open; it is now backed by 62
observations spanning all 31 distinct stage `s1` values, `st18` included (`docs/stages.md`, "$s1 as a
stage index"). The table's full length beyond those 31 slots is not separately established.
