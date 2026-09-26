-- tools/trace/loader.lua
-- Headless PCSX-Redux logger for ROCK_NEO.EXE's file loader, archive chunk walker and overlay
-- first-exec (docs/boot-flow.md secs 3-6). Runs under both the headless driver
-- (`pcsx-redux -no-ui -lua_stdout -dofile tools/trace/loader.lua`, see tools/trace/README.md) and,
-- unmodified, the interactive GUI while the user plays (a later phase-B task) -- nothing here
-- assumes headless-only state.
--
-- One tab-separated line per event to a log file (never stdout-only, never bulk RAM): frame, cycles,
-- event name, then space-separated key=value pairs. `frame` comes from a real per-vblank tick
-- (trapIntrVSync, see VSYNC_TRAP_ADDR below) and stays 0 until ROCK_NEO installs that handler --
-- LOGO's own phase has no vsync tick armed here (its own vsync code, if any, lives at a different,
-- untraced address), so LOGO-era lines only order correctly against each other and against ROCK_NEO
-- lines via the always-real `cycles` column, never via `frame`. This is a known limitation, not a bug.
--
-- Must be run from the repo root (see tools/trace/README.md): LOG_PATH's default and the
-- dofile("tools/trace/overlay_windows.lua") below are both plain relative paths.

local LOG_PATH = os.getenv("MML_TRACE_LOG") or "build/trace/loader.log"
-- 0 means unlimited (phase B, GUI play session): the script never calls PCSX.quit and the user quits
-- the GUI themselves when done. The documented headless command (tools/trace/README.md) always sets
-- this explicitly to 3000, so that behavior is unchanged; 3000 is only this variable's own fallback
-- default for a run that doesn't set the env var at all.
local MAX_FRAMES = tonumber(os.getenv("MML_TRACE_MAX_FRAMES") or "3000")
local HEARTBEAT_INTERVAL = 300

-- --- breakpoint handle retention (review r1 #1 / r2 #1, P1) -------------------------------------------
--
-- Redux's Lua breakpoint wrapper frees the underlying breakpoint (and its callback) once the Lua
-- table `addBreakpoint` returns is garbage-collected (`bin/pcsx-redux/src/core/pcsxffi.lua`,
-- `addBreakpoint`'s `debug.setmetatable(bp._proxy, { __gc = ... removeBreakpoint(bp) ... })`, and
-- `removeBreakpoint` zeroes `bp._wrapper`/frees `bp._invokercb`). A discarded return value has no
-- other live reference once its own installing loop/call finishes, so LuaJIT is free to collect it
-- mid-run -- silently losing that breakpoint with no error.
--
-- r1's fix rooted every handle in `ALL_HANDLES`, but that table was itself only a `local` of this
-- setup chunk: once `dofile` returns to its caller, nothing else references `ALL_HANDLES` (no
-- breakpoint callback closure captures it as an upvalue -- only `keep` does, and nothing keeps `keep`
-- itself alive either), so it becomes unreachable and collectible in turn, taking every handle in it
-- down with it. r1's own GC check ran before that return, while the chunk (and so `ALL_HANDLES`) was
-- still necessarily on the stack, so it could never have caught this (review r2 #1). Fixed here by
-- rooting in `MML_TRACE`, a genuine GLOBAL (no `local`): globals live in `_G`, which is itself always
-- a GC root, so this survives `dofile` returning regardless of what happens to this chunk's own
-- locals. `tests/test_loader_lua_retains_breakpoints.py` statically checks every `addBreakpoint` call
-- is wrapped in `keep(...)` and that the root is a real global. The regression check itself (see the
-- vsync-tick hook below) now runs from the FIRST hook to fire after setup has already returned --
-- not before -- and is also exercised by a real, non-mocked LuaJIT harness in
-- `tests/test_loader_lua_runtime.py` (drives this exact file, unmodified, plus Redux's actual
-- `pcsxffi.lua` wrapper, under the installed `libluajit-5.1.so.2` via Python ctypes, with a small
-- mocked native shim in place of the real emulator -- see that test file's own module docstring for
-- why this route is practical here without installing anything).

MML_TRACE = { handles = {}, state = { frame_count = 0, gc_checked = false } }

local function keep(bp)
    local handles = MML_TRACE.handles
    handles[#handles + 1] = bp
    return bp
end

-- --- log file setup ------------------------------------------------------------------------------

local function ensure_dir(path)
    local parts = {}
    for part in string.gmatch(path, "[^/]+") do parts[#parts + 1] = part end
    local acc = (string.sub(path, 1, 1) == "/") and "" or "."
    for i = 1, #parts - 1 do
        acc = acc .. "/" .. parts[i]
        pcall(function() lfs.mkdir(acc) end)
    end
end

ensure_dir(LOG_PATH)
local logfile = assert(io.open(LOG_PATH, "w"))

local function emit(event, parts)
    logfile:write(string.format("%d\t%d\t%s\t%s\n", MML_TRACE.state.frame_count, PCSX.getCPUCycles(),
                                 event, table.concat(parts, " ")))
    logfile:flush()
end

-- --- RAM access (KUSEG vaddr -> WRAM offset; never logs bulk bytes, only decoded fields) ----------

local mem = ffi.cast("uint8_t*", PCSX.getMemPtr())

local function ram_off(vaddr) return bit.band(vaddr, 0x1FFFFF) end

local function ram_u32(vaddr)
    return ffi.cast("uint32_t*", mem + ram_off(vaddr))[0]
end

local function ram_u8(vaddr)
    return mem[ram_off(vaddr)]
end

-- Printable-ASCII-only, capped at maxlen bytes; non-printable/space bytes are hex-escaped so the
-- result is always a single space-free token (this log is space-separated key=value pairs).
local function ram_string(vaddr, maxlen)
    maxlen = maxlen or 64
    local off = ram_off(vaddr)
    local out = {}
    for i = 0, maxlen - 1 do
        local b = mem[off + i]
        if b == 0 then break end
        if b > 0x20 and b < 0x7f then
            out[#out + 1] = string.char(b)
        else
            out[#out + 1] = string.format("\\x%02x", b)
        end
    end
    return table.concat(out)
end

local R = PCSX.getRegisters()

-- --- overlay-code-chunk qualification (review r1 #2/#8, task loader-trace r2 item D) ----------------
--
-- CODE-vs-DATA rule, mirroring tools/inventory.py's `is_progbin_path` (the same rule
-- config/overlays.us.yaml's own generator uses, docs/formats/archive.md): a chunk is CODE iff its
-- header path (+0x40) has a `PROGBIN`/`progbin` directory component and a `.BIN`/`.bin` extension.
-- Duplicated here, not imported, because tools/inventory.py imports `rabbitizer` at module scope (a
-- disassembler dependency this simple string predicate doesn't need) and Lua can't import Python or
-- read YAML at runtime either way. Equivalence with the authoritative Python implementation is
-- checked by tests/test_trace_report.py's own copy (see there) against `tools.inventory.
-- is_progbin_path` directly -- this Lua copy can't be exercised by that test (no Lua interpreter
-- available in this environment, see the breakpoint-retention comment above), so it is instead kept
-- textually identical in spirit and exercised for real by the actual headless capture run.
local function is_progbin_path(path)
    local lower = string.lower(path)
    if string.sub(lower, -4) ~= ".bin" then return false end
    for part in string.gmatch(lower, "([^\\]+)\\") do
        if part == "progbin" then return true end
    end
    return false
end

-- The "expected base" half of the qualification: a real code chunk's load address always equals its
-- kind's one shared VRAM base exactly (never merely "somewhere in the window") -- verified directly
-- against every archive on disc for this fix (51 chunks load at one of these 3 bases; all 51 pass
-- is_progbin_path; 0 counterexamples either way), not assumed. Generated from
-- config/overlays.us.yaml so this stays a single source with the Python side -- see
-- tools/gen_overlay_windows.py and tests/test_gen_overlay_windows.py.
local OVERLAY_CODE_BASE = dofile("tools/trace/overlay_windows.lua")

-- --- file table lookup (CLAUDE.md: 248 x {lba, size, first4}, 12 bytes/entry) ---------------------

local FILE_TABLE_BASE = 0x80082CD0
local FILE_TABLE_COUNT = 248

local function file_lookup_parts(index)
    if index == nil or index < 0 or index >= FILE_TABLE_COUNT then
        return { "index=" .. tostring(index), "index_out_of_range=true" }
    end
    local base = FILE_TABLE_BASE + 12 * index
    local lba = ram_u32(base)
    local size = ram_u32(base + 4)
    local first4 = ram_u32(base + 8)
    return {
        "index=" .. index,
        "lba=" .. lba,
        "size=" .. size,
        string.format("first4=0x%08x", first4),
    }
end

-- --- ROCK_NEO-only breakpoint gating ---------------------------------------------------------------
--
-- The enqueue helpers (0x8001D414/40/68), the archive dispatch site (0x8001BD68) and the stage-entry
-- hook (0x8001F328, added below for review #8) all fall inside LOGO.EXE's own loaded image (T_ADDR
-- 0x80010000, T_SIZE 0x4a000 -> ends 0x8005a000, from this script's own
-- `EXEC:PC0(...)  T_ADDR(...)  T_SIZE(...)` stdout line) -- these addresses are only meaningful once
-- ROCK_NEO is the resident executable. Confirmed non-hypothetical: an early run of this script with
-- these breakpoints armed unconditionally logged 16 `archive_chunk` hits at 0x8001BD68 *before*
-- `exe_switch`, all with load_addr=0 and garbage type/size/path -- LOGO's own code coincidentally
-- executing at that address, not a real archive header. So these breakpoints below start disabled
-- and are enabled only in the exe_switch handler, mirroring (in reverse) how the LOGO-only
-- breakpoints are disabled there.
local rockneo_bp = {}

-- --- enqueue helpers (docs/boot-flow.md sec 3, request_dispatch_trace) -----------------------------
--
-- Every helper's node layout is {selector@+0, a0@+4, a1@+8} (node_size 0x10), decoded straight off
-- the disassembly (tools/bootflow.py's EnqueueHelper only counts arg-store fields, it does not name
-- them). The node's +4 field -- always the enqueue call's own $a0 argument -- is the file-table
-- index for all three helpers; this is not assumed, it is traced through each helper's own consumer:
--   * 0x8001D414 (selector 4): `sw $a0,0x4($v0)` at 0x8001D424. Consumed at 0x8001B9CC
--     (`lw $v1,0x4($a2)`) inside the sync reader (0x8001B89C): $v1 is multiplied by 12
--     (`sll`+`addu`+`sll` at 0x8001B9D4-0x8001B9DC) and added to 0x80082CD0 at 0x8001B9E4/0x8001B9EC
--     -- the file-table index arithmetic.
--   * 0x8001D440 (selector 6): `sw $a0,0x4($v0)` at 0x8001D450, the *only* argument stored.
--     docs/boot-flow.md's own NESTED_ENQUEUE_INNER_CALL_SITE evidence (its inner call at 0x80053790)
--     already shows this exact call's delay-slot `addiu` supplying the file index directly into $a0.
--   * 0x8001D468 (selector 1): `sw $a0,0x4($v0)` at 0x8001D478. Consumed at 0x8001B59C
--     (`lw $a0,0x4($v0)` where $v0 is the request pointer loaded from 0x80098A84 two lines above) then
--     forwarded, unchanged, as the async reader's (0x8001CC7C) own $a0 -- multiplied by 12 and added
--     to 0x80082CD0 at 0x8001CCA4/0x8001CCAC.
-- The node's +8 field ($a1, stored only by selectors 1 and 4) is consumed at 0x8001BA24 (inside the
-- sync reader) as a sector/LBA offset: masked with a fixed bitmask, then added directly onto the
-- file-table's own `lba` field before the CD-position call (review #5: not "a byte offset", which
-- overstated what its consumer actually does with it). All four argument registers ($a0-$a3) are
-- logged raw regardless of which fields a given helper actually stores (review #5) -- $a2/$a3 are
-- not otherwise interpreted here, out of this task's scope.

local ENQUEUE_HELPERS = {
    { addr = 0x8001D414, selector = 4 },
    { addr = 0x8001D440, selector = 6 },
    { addr = 0x8001D468, selector = 1 },
}

for _, h in ipairs(ENQUEUE_HELPERS) do
    local bp = keep(PCSX.addBreakpoint(h.addr, "Exec", 4, "mml-trace enqueue", function()
        local a0 = R.GPR.n.a0
        local parts = {
            "helper=0x" .. string.format("%08x", h.addr),
            "selector=" .. h.selector,
            "ra=0x" .. string.format("%08x", R.GPR.n.ra),
            "a0=" .. a0,
            "a1=" .. R.GPR.n.a1,
            "a2=" .. R.GPR.n.a2,
            "a3=" .. R.GPR.n.a3,
        }
        for _, p in ipairs(file_lookup_parts(a0)) do parts[#parts + 1] = p end
        emit("enqueue", parts)
        return true
    end, "mml-trace enqueue " .. string.format("0x%08x", h.addr)))
    bp:disable()
    rockneo_bp[#rockneo_bp + 1] = bp
end

-- --- archive chunk header (docs/boot-flow.md sec 5: archive_dispatch, dispatch site 0x8001BD68) ---
--
-- At 0x8001BD68 (the resolved indirect jump through the 11-entry chunk-type table at 0x80010284,
-- already anchored in docs/boot-flow.md), $a2 holds the current chunk header pointer: formed at
-- 0x8001BD24 and read from at 0x8001BD28 (+0x0, type) and 0x8001BD40/0x8001BD4C (+0x4/+0x8) without
-- any intervening redefinition of $a2 -- confirmed by direct disassembly for this task, not assumed.
-- Every chunk is still logged unconditionally (task requirement); only the *re-arm* decision below
-- is qualified (review #2).

local ARCHIVE_DISPATCH_SITE = 0x8001BD68

local OVERLAY_WINDOWS = {
    stage = { base = OVERLAY_CODE_BASE.stage, size = 0x3A000 }, -- docs/memory-map.md: max stage payload 0x39800
    shl = { base = OVERLAY_CODE_BASE.shl, size = 0x1100 },     -- max shl payload 0x1000
    support = { base = OVERLAY_CODE_BASE.support, size = 0x4900 }, -- max support payload 0x4800
}

local overlay_bp = {}

local function window_for(addr)
    for name, w in pairs(OVERLAY_WINDOWS) do
        if addr >= w.base and addr < w.base + w.size then return name end
    end
    return nil
end

local archive_dispatch_bp = keep(PCSX.addBreakpoint(ARCHIVE_DISPATCH_SITE, "Exec", 4,
    "mml-trace archive chunk", function()
    local a2 = R.GPR.n.a2
    local ctype = ram_u32(a2)
    local size = ram_u32(a2 + 4)
    local sectors = ram_u32(a2 + 8)
    local load_addr = ram_u32(a2 + 0xC)
    local path = ram_string(a2 + 0x40, 64)
    local fields = {
        "type=" .. ctype,
        "size=" .. size,
        "sectors=" .. sectors,
        string.format("load_addr=0x%08x", load_addr),
        "path=" .. path,
    }
    local win = window_for(load_addr)
    if win ~= nil and overlay_bp[win] ~= nil
       and load_addr == OVERLAY_WINDOWS[win].base and is_progbin_path(path) then
        local rec = overlay_bp[win]
        -- Latest-load-wins (review r2 #3): this window has exactly one pending slot, just like the
        -- real re-arm logic below has exactly one `armed_by_*` triple -- a second qualifying chunk
        -- here overwrites it outright, it does not queue. The generation id lets
        -- tools/trace_report.py recover this same "which load is this exec really for" answer
        -- without re-deriving it from log line order (review r2 #3's FIFO bug).
        local gen = rec.next_generation
        rec.next_generation = gen + 1
        rec.armed_by_load_addr = load_addr
        rec.armed_by_sectors = sectors
        rec.armed_by_generation = gen
        rec.bp:enable()
        fields[#fields + 1] = "generation=" .. gen
    end
    emit("archive_chunk", fields)
    return true
end, "mml-trace archive chunk"))
archive_dispatch_bp:disable()
rockneo_bp[#rockneo_bp + 1] = archive_dispatch_bp

-- --- overlay first-exec (docs/boot-flow.md sec 6: real entry mechanism left open by static
-- analysis) -- one range Exec breakpoint per window, disabled by default and re-armed by the
-- archive-chunk handler above each time a *qualifying* code chunk's load address lands exactly on
-- that window's base (review #2). PCSX-Redux's Exec breakpoints do honor a width:
-- `Debug::addBreakpoint` inserts into an interval tree keyed by `[address, address+width-1]`
-- (bin/pcsx-redux/src/core/debug.h), and `checkBP` looks up the *current* PC in that tree on every
-- retired instruction regardless of whether a breakpoint there is enabled -- so a wide, mostly-
-- disabled range breakpoint costs only that already-paid lookup, not an extra invoker call, while
-- it's disabled. Re-arming means: enable while a fresh qualifying chunk is inbound, disable again the
-- instant it fires, so the invoker only actually runs once per load, not once per instruction inside
-- the (possibly large, stage-sized) window.

for name, w in pairs(OVERLAY_WINDOWS) do
    local rec = { bp = nil, armed_by_load_addr = nil, armed_by_sectors = nil,
                  armed_by_generation = nil, next_generation = 1 }
    rec.bp = keep(PCSX.addBreakpoint(w.base, "Exec", w.size, "mml-trace overlay first-exec " .. name,
        function(address)
            local ra = R.GPR.n.ra
            local call_word = ram_u32(ra - 8)
            emit("overlay_first_exec", {
                "window=" .. name,
                string.format("pc=0x%08x", address),
                string.format("ra=0x%08x", ra),
                string.format("call_word=0x%08x", call_word),
                "armed_by_load_addr=" .. (rec.armed_by_load_addr and
                    string.format("0x%08x", rec.armed_by_load_addr) or "?"),
                "armed_by_sectors=" .. tostring(rec.armed_by_sectors),
                "generation=" .. tostring(rec.armed_by_generation),
            })
            rec.bp:disable()
            return true
        end, "mml-trace overlay first-exec " .. name))
    rec.bp:disable()
    overlay_bp[name] = rec
end

-- --- stage-entry hook (review #8: complete the stage-entry provenance) -----------------------------
--
-- Static dataflow for the observed jalr at 0x8001F328 (direct disassembly of ROCK_NEO.EXE, this fix
-- round, not the r1 report's "wholly open" claim): 0x8001F314 `sll $v0,$s1,2` ; 0x8001F318
-- `lui $at,0x8009` ; 0x8001F31C `addu $at,$at,$v0` ; 0x8001F320 `lw $v0,-0x68EC($at)` -- i.e.
-- `$v0 = *(0x80090000 - 0x68EC + 4*$s1) = *(0x80089714 + 4*$s1)` -- then 0x8001F328 `jalr $v0`. This
-- hook logs $s1, the resolved slot address and its word, and $v0 at the jalr itself, so a subsequent
-- capture can confirm $v0 == the slot word (the report checks this against real data, not asserts
-- it blind). ROCK_NEO-gated: 0x8001F328 sits inside LOGO's own loaded image range too (see the
-- ROCK_NEO-only gating comment above).

local STAGE_ENTRY_HOOK = 0x8001F328
local STAGE_ENTRY_TABLE = 0x80089714

local stage_entry_bp = keep(PCSX.addBreakpoint(STAGE_ENTRY_HOOK, "Exec", 4,
    "mml-trace stage entry hook", function()
        local s1 = R.GPR.n.s1
        local slot_addr = STAGE_ENTRY_TABLE + 4 * s1
        local slot_word = ram_u32(slot_addr)
        emit("stage_entry_hook", {
            "s1=" .. s1,
            string.format("slot_addr=0x%08x", slot_addr),
            string.format("slot_word=0x%08x", slot_word),
            string.format("v0=0x%08x", R.GPR.n.v0),
        })
        return true
    end, "mml-trace stage entry hook"))
stage_entry_bp:disable()
rockneo_bp[#rockneo_bp + 1] = stage_entry_bp

-- --- FlushCache: Psy-Q stub (config/symbols.us.main.psyq.txt) ---------------------------------------

local FLUSH_CACHE_ADDR = 0x8007FE80

keep(PCSX.addBreakpoint(FLUSH_CACHE_ADDR, "Exec", 4, "mml-trace FlushCache", function()
    emit("flush_cache", { string.format("ra=0x%08x", R.GPR.n.ra) })
    return true
end, "mml-trace FlushCache"))

-- --- FlushCache: direct BIOS A0-vector calls (task item A) ------------------------------------------
--
-- The A0 vector (KUSEG 0x000000A0) is the real syscall dispatch every A0-style BIOS call reaches,
-- selecting the function via $t1 (0x44 = FlushCache). Direct disassembly of the Psy-Q stub itself
-- (ROCK_NEO.EXE 0x8007FE80-0x8007FE8C) confirms how it gets there, and that it can't double-fire this
-- hook and the stub hook above as two independent events: `addiu $t2,$zero,0xA0` / `jr $t2` /
-- `addiu $t1,$zero,0x44` (delay slot). `jr` does not write $ra, so $ra at this hook, when reached via
-- that stub, is unchanged from -- i.e. identical to -- the original game caller's $ra the stub hook
-- above already logged, moments earlier. So a stub-routed call is never a second, independent flush;
-- it is de-duplicated in tools/trace_report.py (build_flush_events), by matching $ra against the
-- immediately preceding flush_cache event within a tight cycle window, not here. This hook also
-- catches direct BIOS FlushCache calls that bypass the Psy-Q stub entirely -- e.g. from overlay/stage
-- code, never census'd by docs/boot-flow.md's FlushCache call-site scan, which only covers the
-- resident EXE.

local BIOS_A0_VECTOR = 0x000000A0
local BIOS_FLUSHCACHE_T1 = 0x44

keep(PCSX.addBreakpoint(BIOS_A0_VECTOR, "Exec", 4, "mml-trace BIOS FlushCache", function()
    if R.GPR.n.t1 == BIOS_FLUSHCACHE_T1 then
        emit("bios_flush_cache", { string.format("ra=0x%08x", R.GPR.n.ra) })
    end
    return true
end, "mml-trace BIOS FlushCache"))

-- --- SetDrawMode (LOGO.EXE only) ---------------------------------------------------------------------
--
-- 0x80017A34 is SetDrawMode (config/symbols.us.logo.psyq.txt:158,
-- `SetDrawMode = 0x80017a34; // type:func size:0x58`) -- a real Psy-Q LIBGPU primitive-field builder,
-- named from the symbol file, not from log proximity (review #7 flagged the r1 report for that).
-- Only ever lives inside LOGO.EXE's own loaded image (0x80010000-0x8005a000, this script's own
-- stdout T_ADDR/T_SIZE line), so disarmed at exe_switch like the rest of LOGO's own hooks, not by a
-- $gp check.
--
-- Direct disassembly of 0x80017A34-0x80017A84 (correcting the r1 report's proximity-based guess,
-- review #7):
--   0x80017a44  addiu $v0,$zero,0x2       -- a plain constant, set BEFORE either call below
--   0x80017a5c  jal   get_mode (0x80017F34)
--   0x80017a60  sb    $v0,0x3($s0)         -- delay slot: still the pre-call constant 0x2 (a tag/
--                                             length byte) -- NOT get_mode's return value
--   0x80017a64  sw    $v0,0x4($s0)         -- after the call: this IS get_mode's real return value
--   0x80017a68  jal   get_tw (0x80018168)
--   0x80017a70  sw    $v0,0x8($s0)         -- after the call: get_tw's real return value
-- So: struct+3 = the constant 2 (not get_mode's result); struct+4 = get_mode()'s return; struct+8 =
-- get_tw()'s return. `struct` is $a0 on entry (renamed $s0).
--
-- $ra is logged directly at this hook (review #7/#8): the caller comes straight off the register at
-- each hit, not inferred from a0/a3 argument-value coincidence with a static call-site table the way
-- the r1 report did for its last two (of twelve) hits, leaving the other ten's callers unestablished.
--
-- r2 added one-shot `get_mode`/`get_tw` hooks that armed on every SetDrawMode hit and disarmed on
-- whichever call reached them next -- but with no return-address check, an unrelated intervening
-- call to either function (by any other caller) could consume the one-shot hook and be misreported
-- as SetDrawMode's own call (review r2 #5). Removed rather than hardened (task r3 decision: cut scope
-- rather than harden a feature that isn't earning its keep) -- SetDrawMode's two calls to
-- `get_mode`/`get_tw` are already established STATICALLY, with certainty, from the disassembly two
-- paragraphs up (`jal` at `0x80017a5c`/`0x80017a68`); a dynamic hook here would only ever reconfirm a
-- fact already known, and could not do so soundly without call-site instrumentation this task didn't
-- add. No dynamic claim is made about those two calls; only the static citation stands.

local SET_DRAW_MODE = 0x80017A34

local set_draw_mode_bp = keep(PCSX.addBreakpoint(SET_DRAW_MODE, "Exec", 4,
    "mml-trace SetDrawMode", function()
        emit("set_draw_mode", {
            string.format("ra=0x%08x", R.GPR.n.ra),
            string.format("a0=0x%08x", R.GPR.n.a0),
            string.format("a1=0x%08x", R.GPR.n.a1),
            string.format("a2=0x%08x", R.GPR.n.a2),
            string.format("a3=0x%08x", R.GPR.n.a3),
        })
        return true
    end, "mml-trace SetDrawMode"))

-- --- exe switch (ROCK_NEO.EXE's own crt0 entry) -----------------------------------------------------

local ROCKNEO_ENTRY = 0x80068000

keep(PCSX.addBreakpoint(ROCKNEO_ENTRY, "Exec", 4, "mml-trace exe switch", function()
    emit("exe_switch", { string.format("pc=0x%08x", ROCKNEO_ENTRY) })
    set_draw_mode_bp:disable()
    for _, bp in ipairs(rockneo_bp) do bp:enable() end
    return true
end, "mml-trace exe switch"))

-- --- save state and reset listeners (task loader-trace-marker item A.3) ----------------------------
--
-- `PCSX.Events.createEventListener` (name, fn) supports "ExecutionFlow::Reset" and
-- "ExecutionFlow::SaveStateLoaded" (`bin/pcsx-redux/src/core/eventslua.cc:196-199`), registered from
-- core emulator setup (`psxemulator.cc:114`, unconditional on GUI vs `-no-ui`), so both fire the same
-- way headless and in the GUI. The handle `createEventListener` returns carries its own `_proxy`
-- userdata with an `__gc` metamethod that unrefs the Lua callback and deletes the underlying
-- `EventBus::Listener` when collected (`eventslua.cc:132-140`) -- the same discard risk as a
-- breakpoint handle (see this file's own header comment), so it is rooted through the same `keep()`
-- rather than assumed safe to leave bare.
--
-- `Events::ExecutionFlow::Reset` has a `pushEvent` specialization carrying a `hard` bool
-- (`eventslua.cc:41-45`); `Events::ExecutionFlow::SaveStateLoaded` has no specialization at all, so it
-- falls through to the generic template (`eventslua.cc:27-30`), which pushes an empty table -- no
-- slot or file name is available from this event, so none is logged (task instruction: don't invent
-- what the hook can't tell you).
--
-- Loading a save state swaps RAM without going through any of this script's own load/exec
-- breakpoints, but does NOT touch this script's own Lua-side state (the `armed_by_*`/`generation`/
-- `current` bookkeeping above, or `tools/trace_report.py`'s mirror of it) -- that state is script-
-- local, not part of the swapped RAM. So a window still "armed" (waiting for a first-exec) at the
-- moment of a save-state load or reset can misfire on whatever the resumed/reset execution happens to
-- pass through next, with no real load behind it. `tools/trace_report.py`'s `build_overlay_loads` and
-- `build_marks` both treat this `reset`/`savestate_loaded` line as invalidating every window's
-- pending state for exactly this reason (see that file).

keep(PCSX.Events.createEventListener("ExecutionFlow::Reset", function(ev)
    emit("reset", { "hard=" .. tostring(ev.hard) })
end))

keep(PCSX.Events.createEventListener("ExecutionFlow::SaveStateLoaded", function()
    emit("savestate_loaded", {})
end))

-- --- marker window (task loader-trace-marker item A.2, GUI phase B only) ----------------------------
--
-- `DrawImguiFrame`, called every GUI frame if it exists (`bin/pcsx-redux/src/gui/gui.cc:2095`) --
-- never under `-no-ui` (see tools/trace/README.md). Its own call is already inside Redux's `L.pcall()`
-- (`gui.cc:2098`), but a Lua-level error escaping that pcall makes Redux's C++ `catch (...)`
-- (`gui.cc:2104-2107`) set this very global to `nil`, silently killing the window for the rest of the
-- session -- so the body below is wrapped in its own internal `pcall`, and any error is logged as
-- `marker_error` (with the window otherwise idle for that one frame) instead of ever reaching Redux's
-- own handler.
--
-- `imgui.safe.Begin(name, open, fn)` matches
-- `src/mips/psyqo/examples/pcsxlua/pcsxlua.lua:33`'s own usage; `fn` only runs while the window is
-- actually shown, and `imgui.safe.End` is always paired for us (`gui/imguisafe.lua`'s
-- `imgui.safe.builder`), even if `fn` itself errors (that error is what our own outer `pcall` below
-- catches). `imgui.extra.InputText(label, str[, flags])` returns `(changed, newstr)`
-- (`src/gui/luaimguiextra.cc:122`, confirmed directly from its implementation); with
-- `imgui.constant.InputTextFlags.EnterReturnsTrue` (generated by
-- `third_party/imgui_lua_bindings/imgui_lua_bindings.cpp`'s `PushImguiEnums`, table `constant`, from
-- `imgui_iterator.inl`'s `MAKE_ENUM(ImGuiInputTextFlags_EnterReturnsTrue,EnterReturnsTrue)`), `changed`
-- is true only when Enter is pressed -- but `newstr` still reflects live typed text every frame
-- regardless (ImGui's own InputText widget state, not gated by that flag), so the buffer is always
-- taken from `newstr` and only *submitted* when `changed` (Enter) or the Mark button fires. There is
-- no bare `imgui.Text`/`imgui.Button`-with-a-varargs-format binding (`Text` itself isn't in the
-- generated bindings, only `TextUnformatted`/`TextLink`/...), so plain lines use
-- `imgui.TextUnformatted`, matching `gui.cc`'s own usage elsewhere.
--
-- Name encoding: percent-encodes space, `%`, `=`, tab, newline and any byte outside printable ASCII
-- (0x21-0x7E), so the emitted `mark` event's `name=<token>` field is always exactly one space-free
-- token with no literal `=` to confuse this log's own `key=value` split, and always round-trips
-- exactly. `tools/trace_report.py`'s `decode_mark_name` is the documented inverse.

local MARKER_MAX_RECENT = 5

MML_TRACE.marker = { seq = 0, name_buf = "", recent = {} }

local function encode_mark_name(name)
    local out = {}
    for i = 1, #name do
        local b = string.byte(name, i)
        if b == 0x20 or b == 0x25 or b == 0x3D or b == 0x09 or b == 0x0A or b < 0x20 or b > 0x7E then
            out[#out + 1] = string.format("%%%02X", b)
        else
            out[#out + 1] = string.char(b)
        end
    end
    return table.concat(out)
end

local function submit_mark(raw_name)
    local trimmed = string.match(raw_name, "^%s*(.-)%s*$")
    if trimmed == "" then return end
    local marker = MML_TRACE.marker
    marker.seq = marker.seq + 1
    emit("mark", { "seq=" .. marker.seq, "name=" .. encode_mark_name(trimmed) })
    marker.recent[#marker.recent + 1] = "#" .. marker.seq .. " " .. trimmed
    while #marker.recent > MARKER_MAX_RECENT do table.remove(marker.recent, 1) end
    marker.name_buf = ""
end

-- --- marker_error rate limiting (review r1 #3, P2) --------------------------------------------------
--
-- A persistent binding/widget failure would otherwise `emit` (and flush) one `marker_error` line on
-- EVERY call to `DrawImguiFrame` -- Redux calls it once per rendered GUI frame (`gui.cc:2095`), so an
-- hour at a typical 60 Hz draw rate would write roughly 216,000 near-identical lines (the review's own
-- estimate). LuaJIT does provide a wall clock (`os.time()`, `os.clock()` for CPU time) -- this file just
-- doesn't reach for one here: `MML_TRACE.marker_error.draws` increments once per `DrawImguiFrame`
-- invocation (success or failure alike) instead, and `MARKER_ERROR_MIN_DRAWS` is a deliberate
-- approximation of "about once a second" as 60 draws, matching a typical 60 Hz display refresh rate --
-- simpler than reading `os.time()` every draw for a throttle that only needs to be roughly right.
--
-- Only REPEATS of the same still-failing message are throttled: the first time a distinct message
-- appears (including the very first failure of a session, or a different message replacing the one
-- being tracked) is always logged immediately, and so is recovery (a draw that stops failing) -- both
-- are one-time transitions, not a repeat, and losing either would make the log misleading about when a
-- problem started or ended. Recovery logs the final `count` for the streak that just ended, then clears
-- the tracked state so a later, fresh failure starts its own new streak at `count=1`.

local MARKER_ERROR_MIN_DRAWS = 60

MML_TRACE.marker_error = { message = nil, count = 0, draws = 0, last_logged_draw = 0 }

local function report_marker_error(err)
    local me = MML_TRACE.marker_error
    me.draws = me.draws + 1
    local msg = tostring(err)
    if msg ~= me.message then
        me.message = msg
        me.count = 1
        me.last_logged_draw = me.draws
        emit("marker_error", { "error=" .. encode_mark_name(msg), "count=1" })
        return
    end
    me.count = me.count + 1
    if me.draws - me.last_logged_draw >= MARKER_ERROR_MIN_DRAWS then
        me.last_logged_draw = me.draws
        emit("marker_error", { "error=" .. encode_mark_name(msg), "count=" .. me.count })
    end
end

local function report_marker_recovered()
    local me = MML_TRACE.marker_error
    me.draws = me.draws + 1
    if me.message ~= nil then
        emit("marker_error", { "error=" .. encode_mark_name(me.message), "count=" .. me.count,
                                "recovered=true" })
        me.message = nil
        me.count = 0
        me.last_logged_draw = me.draws
    end
end

function DrawImguiFrame()
    local ok, err = pcall(function()
        imgui.safe.Begin("MML trace marker", true, function()
            local marker = MML_TRACE.marker
            local changed, newbuf = imgui.extra.InputText("Area name", marker.name_buf,
                imgui.constant.InputTextFlags.EnterReturnsTrue)
            marker.name_buf = newbuf
            if changed then
                submit_mark(newbuf)
            end
            if imgui.Button("Mark") then
                submit_mark(marker.name_buf)
            end
            imgui.TextUnformatted("frame=" .. MML_TRACE.state.frame_count .. "  log=" .. LOG_PATH)
            for _, line in ipairs(marker.recent) do
                imgui.TextUnformatted(line)
            end
        end)
    end)
    if ok then
        report_marker_recovered()
    else
        report_marker_error(err)
    end
end

-- --- breakpoint-retention GC regression check (review r1 #1 / r2 #1, P1) ----------------------------
--
-- Runs once, from inside the FIRST hook callback to fire -- i.e. strictly after `dofile` (this whole
-- setup chunk) has already returned to its caller, which is exactly the window r2's placement (at the
-- bottom of the setup chunk, still on the stack) failed to cover (review r2 #1). Forces two full GC
-- passes (the review's own repro needed two), then asserts every handle rooted in `MML_TRACE.handles`
-- is still live (`bp._wrapper` is only ever zeroed by `removeBreakpoint`, which the GC finalizer
-- calls -- checking it is a safe, non-invasive read, not a call into freed C++ state) *and* that hooks
-- still fire: the very fact that this callback is running at all, post-GC, on a live emulated vsync,
-- is itself that evidence, and every other hook's continued operation for the rest of the capture
-- (visible in the resulting log) reinforces it further. See `tests/test_loader_lua_runtime.py` for
-- the real (non-mocked-by-necessity) LuaJIT-harness proof that this specific placement, unlike r2's,
-- actually detects the bug it's meant to catch.
-- Extended (task loader-trace-marker, item A.4) to also cover the `PCSX.Events.createEventListener`
-- handles kept below: those don't have a `_wrapper` field at all (only a breakpoint handle,
-- `bin/pcsx-redux/src/core/pcsxffi.lua`'s `addBreakpoint` wrapper, ever sets one -- an event listener
-- handle from `bin/pcsx-redux/src/core/eventslua.cc`'s `createEventListener` only ever has `_proxy`),
-- so `bp._wrapper ~= nil` is exactly the discriminator between the two handle shapes; the `else`
-- branch's `_proxy ~= nil` check is the listener-handle equivalent of "still has its own live GC
-- anchor", less specific than the breakpoint check (there's no listener-side field an `__gc`
-- finalizer zeroes the way `removeBreakpoint` zeroes `_wrapper`) but still real: it fails loudly on
-- any future handle shape this script starts keeping that is neither of the two known kinds.
local function run_gc_regression_check_once()
    if MML_TRACE.state.gc_checked then return end
    MML_TRACE.state.gc_checked = true
    collectgarbage("collect")
    collectgarbage("collect")
    for i, bp in ipairs(MML_TRACE.handles) do
        if bp._wrapper ~= nil then
            assert(bp._wrapper ~= ffi.cast("Breakpoint*", 0),
                   "mml-trace: breakpoint handle " .. i .. " was GC'd/finalized after setup returned")
        else
            assert(bp._proxy ~= nil,
                   "mml-trace: handle " .. i .. " is neither a live breakpoint nor a live event listener")
        end
    end
    print("mml-trace: post-setup GC regression check passed, " .. #MML_TRACE.handles ..
          " handles retained")
end

-- --- frame heartbeat (real vblank tick: trapIntrVSync, config/symbols.us.main.psyq.txt) -----------
--
-- ROCK_NEO-only (LOGO's own phase logs `frame=0` throughout, see file header comment). The shell
-- `timeout` wrapping the documented headless command is the only quit backstop besides `MAX_FRAMES`
-- (review r2 #2 removed the in-script cycle watchdog -- see tools/trace/README.md).

local VSYNC_TRAP_ADDR = 0x800773D0

keep(PCSX.addBreakpoint(VSYNC_TRAP_ADDR, "Exec", 4, "mml-trace vsync tick", function()
    run_gc_regression_check_once()
    local state = MML_TRACE.state
    state.frame_count = state.frame_count + 1
    if state.frame_count % HEARTBEAT_INTERVAL == 0 then
        emit("frame", { "heartbeat=true" })
    end
    if MAX_FRAMES > 0 and state.frame_count >= MAX_FRAMES then
        emit("quit", { "reason=max_frames", "frame_count=" .. state.frame_count })
        PCSX.quit(0)
    end
    return true
end, "mml-trace vsync tick"))

print("mml-trace: logging to " .. LOG_PATH .. " (max_frames=" ..
      (MAX_FRAMES > 0 and tostring(MAX_FRAMES) or "unlimited") .. ")")
