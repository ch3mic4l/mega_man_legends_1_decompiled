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

local function ram_u16(vaddr)
    return ffi.cast("uint16_t*", mem + ram_off(vaddr))[0]
end

-- RAM-write discipline (task warp-hover r1, updating the r1-era claim that this file only ever wrote
-- one byte): this file now writes RAM from exactly two places -- the stage-warp one-shot breakpoint
-- below (tools/trace/README.md, "Stage warp"), and the hover controls further down (same doc,
-- "Hover") -- and, in both cases, only while the user has explicitly armed a warp or turned Freeze
-- fall on. Every other function in this file remains read-only (task warp r1: "Nothing is written to
-- emulator RAM unless the user explicitly arms a warp").
local function ram_write_u8(vaddr, value)
    mem[ram_off(vaddr)] = bit.band(value, 0xFF)
end

local function ram_write_u16(vaddr, value)
    ffi.cast("uint16_t*", mem + ram_off(vaddr))[0] = bit.band(value, 0xFFFF)
end

local function ram_write_u32(vaddr, value)
    ffi.cast("uint32_t*", mem + ram_off(vaddr))[0] = bit.band(value, 0xFFFFFFFF)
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
-- The enqueue helpers (0x8001D414/40/68) and the archive dispatch site (0x8001BD68) all fall inside
-- LOGO.EXE's own loaded image (T_ADDR 0x80010000, T_SIZE 0x4a000 -> ends 0x8005a000, from this script's
-- own `EXEC:PC0(...)  T_ADDR(...)  T_SIZE(...)` stdout line) -- these addresses are only meaningful once
-- ROCK_NEO is the resident executable. Confirmed non-hypothetical: an early run of this script with
-- these breakpoints armed unconditionally logged 16 `archive_chunk` hits at 0x8001BD68 *before*
-- `exe_switch`, all with load_addr=0 and garbage type/size/path -- LOGO's own code coincidentally
-- executing at that address, not a real archive header. So these breakpoints below start disabled
-- and are enabled only in the exe_switch handler, mirroring (in reverse) how the LOGO-only
-- breakpoints are disabled there.
--
-- The stage-entry hook (0x8001F328) also falls inside LOGO's image, but is deliberately NOT in this
-- list (task warp-hover r2 review #1): an exe_switch-gated enable never fires at all if this script
-- attaches (or a gameplay save state loads) after ROCK_NEO's own crt0 already ran once, which would
-- silently and permanently disable hover's stage-entry auto-off for that whole session -- the exact
-- same "ownership bookkeeping" trap `warp_hook_is_rockneo` below was already fixed for once, on the
-- warp hook. It uses that same live-RAM-residency pattern instead; see `stage_entry_is_rockneo` further
-- down.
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

-- --- hover (task warp-hover: manual position control for the 14 warp-fall units, docs/stages.md) -----
--
-- A proper per-destination spawn table turned out not to be buildable (`.team/warp-spawn-r1-report.md`:
-- spawns come from dozens of bespoke per-transition handlers, not one parseable table), so instead of
-- landing the player correctly, this gives the user manual control of Player_work's own position: a
-- "Freeze fall" toggle that pins the player's position every ROCK_NEO vsync tick, plus buttons to nudge
-- the held position around until the user recognises the area (tools/trace/README.md, "Hover").
--
-- Field layout and the write itself are taken directly from 0x80015EE8 -- the same function the door
-- path calls to set a real spawn position (see the stage-warp comment above's own caveat about it),
-- confirmed by direct disassembly for this task (ROCK_NEO.EXE 0x80015ee8-0x80015f54): it writes the
-- position twice, as three s16 fields (x/y/z) at +0x14/+0x16/+0x18 AND again at +0x2C/+0x2E/+0x30, plus
-- each triple's own 16.16 fixed-point counterpart at +0x1C/+0x20/+0x24 and +0x34/+0x38/+0x3C. The
-- second (+0x2C.. ) triple is not merely a redundant copy: 0x8005c77c's own idle-detection code (found
-- incidentally while tracing 0x80015EE8, unrelated to this task) reads +0x14/+0x2C and +0x18/+0x30 back
-- and compares them for equality, consistent with the second triple being a previous-frame snapshot the
-- game itself advances elsewhere -- which is exactly why hover has to keep rewriting BOTH triples every
-- tick, not just the "current" one, or that comparison would see the player as constantly moving. Each
-- 16.16 field is formed, per the same disassembly, by shifting the raw 16-bit pattern left 16 bits (an
-- `lh` then plain `sll`, not a sign-extending multiply) -- a pure bit operation, so `ram_write_u32`
-- below needs no sign handling: shifting the SAME raw (unsigned) 16-bit pattern the s16 slot holds
-- reproduces it exactly, whatever sign that pattern would read as.
--
-- No separate vertical-velocity/gravity field is zeroed alongside these. One was looked for (a
-- fixed-point field accumulating into +0x20 or +0x24 every frame, the shape a gravity integrator would
-- take), but the only per-frame writes found into this field group during this task's own tracing were
-- direct, one-shot position deltas applied by movement/step code (e.g. 0x8003e5f0-0x80043d60), not an
-- accumulated velocity read from a separate field -- and a real headless run (`MML_TRACE_WARP=13:00`,
-- `MML_TRACE_HOVER=1`, see below) found Player_work's position not moving AT ALL for several thousand
-- frames after landing, hover on or off, which gave no observed "fight" to trace a culprit field for
-- in the first place. Per this task's own instruction not to guess a field that can't be justified,
-- none is zeroed; tools/trace/README.md's "Hover" section documents this as unconfirmed rather than
-- claiming the freeze is fight-proof against gravity specifically.

local PLAYER_WORK = 0x800B51B0

local PW_POS = {
    x = { s16 = PLAYER_WORK + 0x14, s16b = PLAYER_WORK + 0x2C, fix = PLAYER_WORK + 0x1C, fixb = PLAYER_WORK + 0x34 },
    y = { s16 = PLAYER_WORK + 0x16, s16b = PLAYER_WORK + 0x2E, fix = PLAYER_WORK + 0x20, fixb = PLAYER_WORK + 0x38 },
    z = { s16 = PLAYER_WORK + 0x18, s16b = PLAYER_WORK + 0x30, fix = PLAYER_WORK + 0x24, fixb = PLAYER_WORK + 0x3C },
}

local HOVER_DEFAULT_STEP = 64

-- Readout-only: turns the raw 16-bit bit pattern the position fields hold back into a signed value for
-- display, so the live-position line in the marker window reads the way the door-spawn function's own
-- `lh` (sign-extending) load would interpret it. Never used for the write path (see the comment above).
local function u16_to_s16(v)
    if v >= 0x8000 then return v - 0x10000 end
    return v
end

-- `x`/`y`/`z` below are always the raw 16-bit bit pattern `ram_u16` returns (0-65535), never a signed
-- Lua number -- so nudging is plain wraparound arithmetic (`bit.band(v, 0xFFFF)`) and writing back is a
-- pure bit shift (see the comment above), with no sign conversion needed anywhere in this state.
MML_TRACE.hover = { on = false, x = 0, y = 0, z = 0, step_text = tostring(HOVER_DEFAULT_STEP),
                     status = "idle" }

local function hover_write_position()
    local h = MML_TRACE.hover
    for _, axis in ipairs({ "x", "y", "z" }) do
        local p = PW_POS[axis]
        local v = h[axis]
        ram_write_u16(p.s16, v)
        ram_write_u16(p.s16b, v)
        ram_write_u32(p.fix, bit.lshift(v, 16))
        ram_write_u32(p.fixb, bit.lshift(v, 16))
    end
end

-- Forward decl (`warp_bp`-style, above): assigned further down once the stage-entry section defines
-- `read_rockneo_exe_word`/`STAGE_ENTRY_HOOK`, but `hover_on` below needs to call it before that section
-- exists in file order. Task warp-hover r3 review #1: hover's own invalidation (`hover_off("stage_entry")`
-- turning hover off on the next stage boundary) depends on `stage_entry_is_rockneo()` being able to
-- resolve this same word -- if the extracted EXE is missing/unreadable/short, that check is permanently
-- false, hover's auto-off silently never fires, and a stage boundary would keep the old position pinned
-- into the new stage. So hover must refuse activation up front (same discipline as `arm_warp`) rather
-- than accept it and rely on an invalidation path that may never be able to run.
local resolve_stage_entry_word

local function hover_on()
    local h = MML_TRACE.hover
    if h.on then return end
    local word, err, path = resolve_stage_entry_word()
    if word == nil then
        h.status = "error: " .. err
        emit("hover_error", { "error=" .. err, "value=" .. path })
        return
    end
    h.x = ram_u16(PW_POS.x.s16)
    h.y = ram_u16(PW_POS.y.s16)
    h.z = ram_u16(PW_POS.z.s16)
    h.on = true
    h.status = "on"
    emit("hover_on", { string.format("x=0x%04x", h.x), string.format("y=0x%04x", h.y),
                        string.format("z=0x%04x", h.z) })
    hover_write_position()
end

-- Reason is a short machine-readable token (matches `validate_warp_input`'s own error-code style), not
-- a free-form sentence, since it goes straight into a log line's `reason=` field.
local function hover_off(reason)
    local h = MML_TRACE.hover
    if not h.on then return end
    h.on = false
    h.status = "idle"
    emit("hover_off", { "reason=" .. reason })
end

local function hover_nudge(axis, delta)
    local h = MML_TRACE.hover
    if not h.on then return end
    h[axis] = bit.band(h[axis] + delta, 0xFFFF)
    hover_write_position()
    emit("hover_move", { "axis=" .. axis, string.format("delta=%d", delta),
                          string.format("x=0x%04x", h.x), string.format("y=0x%04x", h.y),
                          string.format("z=0x%04x", h.z) })
end

-- `MML_TRACE_HOVER=1` (task requirement: a way to arm hover without the GUI, for the headless dynamic
-- check in tools/trace/README.md). It can't turn on immediately at script load like `MML_TRACE_WARP`
-- does: hover captures Player_work's CURRENT position, which is only meaningful once ROCK_NEO has
-- actually run.
--
-- With `MML_TRACE_WARP` also set, arming has to wait for that warp's own landing (its
-- `stage_entry_hook` firing), not merely for the warp substitution itself to fire:
-- `hover_off("stage_entry")` below cancels hover on every stage entry, including the very one the warp
-- causes, so arming any earlier (e.g. right when `warp_fired`, tried first) gets silently cancelled
-- again a few hundred frames later when that same landing's stage-entry hook runs -- a real run with
-- `MML_TRACE_WARP=13:00` caught this: hover captured a stale pre-boot position at frame 1, then still
-- held it right through the substituted landing, at which point `stage_entry_hook` turned it off again
-- anyway, so the "freeze across a fall" it was meant to demonstrate never actually happened.
--
-- task warp-hover r2 review #2: this must be tied to the SPECIFIC env-armed warp actually firing, not
-- just "some stage entry happened while MML_TRACE_HOVER=1 and MML_TRACE_WARP were both set" -- r1's bug
-- was that a warp which failed to arm (bad input, or a missing/unreadable ROCK_NEO.EXE), or one
-- cancelled by a reset/state-load/GUI-cancel before it fired, still left the env var itself set, so
-- hover would arm on whatever unrelated stage entry happened to come along next. `hover_env_pending`
-- is set true only once `arm_warp` has actually succeeded (checked via `MML_TRACE.warp.armed`, not
-- merely "validation passed"); `warp_bp`'s own callback (below) flips it to `hover_env_awaiting_landing`
-- only once THIS warp, specifically, really fires; and `stage_entry_hook` consumes that to arm hover
-- right at the landing, in the same callback, rather than waiting for a further vsync tick. Both flags
-- are cleared unconditionally by `cancel_warp` (reset/state-load/GUI-cancel all already route through
-- it), so a cancelled-or-never-fired env warp can never leave a stale pending activation behind for a
-- later, unrelated stage entry to trigger. With no warp requested at all, there is no landing to wait
-- for, so arming falls back to the first vsync tick instead (also covers this file's own Lua-harness
-- tests, which fire the vsync breakpoint directly with no stage entry at all).
local HOVER_ENV_ON = os.getenv("MML_TRACE_HOVER") == "1"
local hover_env_armed = false -- one-shot guard for the no-warp fallback path only (see the vsync tick)
local hover_env_pending = false -- true from a successful env-arm until that warp fires or is cancelled
local hover_env_awaiting_landing = false -- true from that warp firing until its landing or a cancel

local function hover_env_cancel_pending()
    hover_env_pending = false
    hover_env_awaiting_landing = false
end


-- --- ROCK_NEO EXE residency (shared by the stage-entry hook below and the stage warp further down) --
--
-- ROCK_NEO.EXE's own PS-X EXE header (docs, tools/exeinfo.py's own parse of the same file): a plain
-- 0x800-byte header followed by the .text blob loaded at t_addr (0x80010000, CLAUDE.md) -- so a vaddr
-- inside .text sits at file offset 0x800 + (vaddr - 0x80010000). Read straight from the extracted disc
-- file (never hardcoded, never committed as bytes -- docs/legal.md): this returns the actual
-- instruction word the real game places at a given address, to compare against whatever is currently
-- resident in RAM at that same address. Lazy and cached by each caller individually (never read at
-- script load): this file access is otherwise a new, unconditional dependency for every test/run of
-- this whole script, not just the ones that actually exercise a residency-gated hook.
-- `MML_TRACE_ROCKNEO_EXE` (same override pattern as `MML_TRACE_LOG` above) lets tests point this at a
-- small synthetic fixture instead of requiring a real `make extract` (tests/test_loader_lua_runtime.py).
--
-- Never asserts (review r4 #1, originally for the warp hook, applies equally here): a
-- missing/unreadable/short file returns `nil, err` instead of throwing, because an exception raised
-- from inside a breakpoint callback is not just an ugly log line -- Redux's native wrapper catches it
-- by deleting the breakpoint outright (bin/pcsx-redux/src/core/pcsxlua.cc:52), leaving a hook that can
-- never fire again without a script restart. So callers only ever attempt this read outside a callback
-- (`arm_warp`), or cache a permanent "never resolved" failure the first time a callback tries it
-- (`stage_entry_is_rockneo` below) -- either way, a callback itself never repeats a failing read.
local ROCKNEO_EXE_PATH = os.getenv("MML_TRACE_ROCKNEO_EXE") or "extract/us/disc/ROCK_NEO.EXE"
local ROCKNEO_HEADER_SIZE = 0x800
local ROCKNEO_LOAD_ADDR = 0x80010000

local function read_rockneo_exe_word(vaddr)
    local f = io.open(ROCKNEO_EXE_PATH, "rb")
    if f == nil then
        return nil, "rockneo_exe_open_failed"
    end
    local pos = f:seek("set", ROCKNEO_HEADER_SIZE + (vaddr - ROCKNEO_LOAD_ADDR))
    if pos == nil then
        f:close()
        return nil, "rockneo_exe_open_failed"
    end
    local bytes = f:read(4)
    f:close()
    if bytes == nil or #bytes ~= 4 then
        return nil, "rockneo_exe_short_read"
    end
    local b0, b1, b2, b3 = string.byte(bytes, 1, 4)
    return b0 + b1 * 0x100 + b2 * 0x10000 + b3 * 0x1000000, nil
end

-- --- stage-entry hook (review #8: complete the stage-entry provenance) -----------------------------
--
-- Static dataflow for the observed jalr at 0x8001F328 (direct disassembly of ROCK_NEO.EXE, this fix
-- round, not the r1 report's "wholly open" claim): 0x8001F314 `sll $v0,$s1,2` ; 0x8001F318
-- `lui $at,0x8009` ; 0x8001F31C `addu $at,$at,$v0` ; 0x8001F320 `lw $v0,-0x68EC($at)` -- i.e.
-- `$v0 = *(0x80090000 - 0x68EC + 4*$s1) = *(0x80089714 + 4*$s1)` -- then 0x8001F328 `jalr $v0`. This
-- hook logs $s1, the resolved slot address and its word, and $v0 at the jalr itself, so a subsequent
-- capture can confirm $v0 == the slot word (the report checks this against real data, not asserts
-- it blind).
--
-- ROCK_NEO-gated by LIVE RESIDENCY (task warp-hover r2 review #1), not by the exe_switch-enabled
-- `rockneo_bp` batch the rest of this section uses: 0x8001F328 sits inside LOGO's own loaded image
-- range too (see the ROCK_NEO-only gating comment above), so it needs SOME gate, but an
-- exe_switch-enabled one only ever gets flipped on by watching THIS script's own session see ROCK_NEO's
-- crt0 run -- which never happens if the script attaches to an already-running game, or a gameplay save
-- state loads directly into ROCK_NEO without crt0 executing again, permanently leaving the breakpoint
-- disabled (and hover's stage-entry auto-off silently unavailable) for that whole session despite
-- ROCK_NEO genuinely owning the CPU. So, exactly like `warp_hook_is_rockneo` below, this breakpoint
-- instead stays enabled unconditionally and decides residency from CURRENT RAM on every single hit:
-- `stage_entry_expected_word` is resolved (lazily, cached -- including a cached failure, so a missing
-- ROCK_NEO.EXE is only ever attempted once, not on every future hit) straight from the same extracted
-- disc file, and the callback ignores any hit where the live word at this address doesn't match it.
local STAGE_ENTRY_HOOK = 0x8001F328
local STAGE_ENTRY_TABLE = 0x80089714

local stage_entry_expected_word = nil
local stage_entry_word_resolve_tried = false

-- Assigns the forward decl above (task warp-hover r3 review #1): unlike `stage_entry_is_rockneo`
-- below, which is called from inside the breakpoint callback and so may only ever attempt the read
-- once (`stage_entry_word_resolve_tried`), this is called from `hover_on` -- never from inside a
-- callback -- so it retries the read every time it's asked, exactly like `arm_warp` does for the warp
-- hook's own word: a failed attempt here leaves `stage_entry_expected_word` nil without setting the
-- callback's own "tried" flag, so a later `hover_on` call (e.g. after the user fixes the extracted
-- EXE) retries and can succeed, and a success here also satisfies `stage_entry_is_rockneo` for free.
resolve_stage_entry_word = function()
    if stage_entry_expected_word == nil then
        local word, err = read_rockneo_exe_word(STAGE_ENTRY_HOOK)
        if word == nil then
            return nil, err, ROCKNEO_EXE_PATH
        end
        stage_entry_expected_word = word
    end
    return stage_entry_expected_word, nil, ROCKNEO_EXE_PATH
end

local function stage_entry_is_rockneo()
    if stage_entry_expected_word == nil and not stage_entry_word_resolve_tried then
        stage_entry_word_resolve_tried = true
        stage_entry_expected_word = read_rockneo_exe_word(STAGE_ENTRY_HOOK)
    end
    return stage_entry_expected_word ~= nil and ram_u32(STAGE_ENTRY_HOOK) == stage_entry_expected_word
end

keep(PCSX.addBreakpoint(STAGE_ENTRY_HOOK, "Exec", 4,
    "mml-trace stage entry hook", function()
        if not stage_entry_is_rockneo() then return true end -- LOGO-phase false positive; see above
        local s1 = R.GPR.n.s1
        local slot_addr = STAGE_ENTRY_TABLE + 4 * s1
        local slot_word = ram_u32(slot_addr)
        emit("stage_entry_hook", {
            "s1=" .. s1,
            string.format("slot_addr=0x%08x", slot_addr),
            string.format("slot_word=0x%08x", slot_word),
            string.format("v0=0x%08x", R.GPR.n.v0),
        })
        hover_off("stage_entry")
        if hover_env_awaiting_landing then
            hover_env_awaiting_landing = false
            hover_on()
        end
        return true
    end, "mml-trace stage entry hook"))

-- --- stage warp (task warp r1: name the 25 unvisited stage units quickly) --------------------------
--
-- Goal: let the player pick a stage/area, arm a one-shot warp, walk through any door, and land in the
-- chosen stage/area instead of the door's real destination -- so a normal mark can be placed there.
--
-- ** Revised in task warp r3 -- the r1/r2 mechanism below was WRONG. ** A real play session armed a
-- warp and then walked through three real doors; `warp_fired` never appeared even once
-- (`build/trace/loader.log` from that session, read but not modified for this fix). Direct
-- disassembly of the real door path (0x800157E0-0x80015804) shows normal doors write the *current*
-- stage/area Game_work (0x800C1B10, CLAUDE.md) +0x50/+0x51 (0x800C1B60/0x800C1B61) DIRECTLY from the
-- door record's own +0x16/+0x17 fields (plus +0x53 -> +0x52), then call the stage-entry function
-- (0x8001F23C, the function containing STAGE_ENTRY_HOOK above) -- never touching the +0x79/+0x7A
-- *pending* pair the r1/r2 design hooked at 0x8005FD38. That pending-pair path (0x8005FD30-0x8005FDA8)
-- is real, and also calls 0x8001F23C, but it turns out to be some OTHER, still-uncharacterized trigger
-- (out of scope here), not what a normal door uses -- so 0x8005FD38 was never the general commit point
-- r1 took it for, only one of (at least) two independent ways to reach 0x8001F23C.
--
-- Fixed commit mechanism: 0x8001F23C itself, not either of its callers, is the one place both paths
-- provably converge. A whole-.text-segment scan for the exact `jal 0x8001F23C` instruction word (task
-- r3, independently re-run for this fix) finds exactly two call sites in the entire executable:
-- 0x80015804 (the real door path above) and 0x8005FDA4 (the old pending-commit path). So hooking
-- 0x8001F23C's own entry, instead of either caller, catches both -- and any future third caller that
-- reaches the same function would be caught too, for free. Confirmed safe to substitute AT that entry
-- (direct disassembly, 0x8001F23C-0x8001F260): the function's own first instructions are plain
-- stack-frame setup (saving $s1/$s4/$ra/$s3 to the frame), and it does not read Game_work +0x50/+0x51
-- into $s1/$s4 until 0x8001F248/0x8001F254 respectively -- several instructions after entry -- so an
-- Exec breakpoint on the entry instruction itself fires and can overwrite both bytes before either
-- read happens, regardless of which caller got it there or what that caller already wrote.
--
-- Caveat this doesn't fix: the door path calls a separate function (0x80015EE8, args suggest
-- Player_work=0x800B51B0 as the target, the door record, and a constant 1) BEFORE it calls 0x8001F23C
-- -- almost certainly the player's actual spawn-position setup, keyed to the door's own destination,
-- not to whatever stage/area this hook substitutes afterward. This hook cannot see or change that
-- call's effect. So a warp is expected to land the player in the right STAGE/AREA but not necessarily
-- at any sensible spawn point within it -- see tools/trace/README.md's "Stage warp" section for the
-- practical implication (save state first).
--
-- Valid areas: the per-stage area-count table at 0x800896D4 (task's own lead) is read by the
-- stage-entry function itself immediately after loading $s1 (the *current* stage), as the argument to
-- a call right before it touches the per-stage table at 0x800893BC (also a task lead) -- consistent
-- with it being that stage's area count, though the callee itself (what it does with the count) was
-- not traced (out of scope/time box). Read live from RAM (never hardcoded) to show the UI a valid
-- range; treated as advisory, not proof, since the callee's exact semantics are unconfirmed -- an area
-- number past a stage's own count is not otherwise range-checked here (out of scope: whether the
-- stage-entry function itself would then index past that stage's own per-area table was not traced),
-- which is exactly why the UI's own default area stays "00" (below) rather than some arbitrary value.
--
-- One-shot and RAM-write discipline (task requirement: "nothing is written to emulator RAM unless the
-- user explicitly arms a warp"): the breakpoint below is created disabled and stays disabled except
-- for the exact span between an "Arm" click (or MML_TRACE_WARP, see below) and either it firing once
-- or a "Cancel" click -- never added to `rockneo_bp` (which force-enables the whole list as a batch at
-- exe_switch, incompatible with this breakpoint's own armed-only discipline; see `warp_hook_is_rockneo`
-- below instead, which this hook checks itself). The callback also re-checks `warp.armed` itself (belt
-- and suspenders) and disables its own breakpoint as its first act after reading the original bytes it
-- is about to overwrite, so it cannot fire twice for one arm.
--
-- LOGO-phase false-positive risk (new in r3, did not apply to the old 0x8005FD38 hook; ownership fixed
-- in r4, see review r3 #1): unlike 0x8005FD38, which sat safely outside LOGO.EXE's own loaded image,
-- 0x8001F23C falls INSIDE it (0x80010000-0x8005a000, see the ROCK_NEO-only gating comment above) --
-- the same range where that comment's own archive_dispatch hook empirically caught LOGO's own code
-- coincidentally executing at a ROCK_NEO-only address before exe_switch. `MML_TRACE_WARP` arms at
-- script load, before ROCK_NEO has necessarily loaded, so without gating an early coincidental hit
-- could consume the one-shot (or worse, write into Game_work) during LOGO's own phase.
--
-- r3's first fix was a plain `exe_switch`-set boolean, which review r3 #1 correctly rejected: it never
-- gets set at all if this script attaches (or a gameplay save state loads) after ROCK_NEO's own crt0
-- has already run once -- permanently blocking every future warp despite ROCK_NEO genuinely owning the
-- CPU -- and conversely stays stuck true forever after a reset or a LOGO-phase state restore, exactly
-- the false-positive window it was meant to close. Fixed here (r4) by deciding residency from CURRENT
-- RAM instead of tracking any state-change event at all: `warp_hook_expected_word` is read once (lazily,
-- cached on first use below), straight from `extract/us/disc/ROCK_NEO.EXE` on disk (the file this repo
-- already extracts the disc into; read at runtime only, nothing about its contents is committed here
-- beyond the address/offset math -- docs/legal.md) -- the actual instruction word the real game places
-- at 0x8001F23C. `warp_hook_is_rockneo()` then compares that fixed expectation against whatever word is
-- ACTUALLY resident at 0x8001F23C in RAM at the moment it's asked, every time the hook callback runs.
-- This needs no ownership bookkeeping at all: a gameplay save-state restore that never saw `exe_switch`
-- still has ROCK_NEO's real code sitting at that address, so the comparison is already true; a reset or
-- a LOGO-phase restore overwrites that address with LOGO's own (different) code, so the comparison is
-- already false -- both cases handled by the exact same live check, correct at every call regardless of
-- how RAM got into its current state. The callback ignores any hit where this comparison fails --
-- without disabling the breakpoint or disarming -- so an env-var arm made before ROCK_NEO has loaded
-- survives untouched, and only a hit that happens while ROCK_NEO's own code genuinely occupies this
-- address can ever fire it. (Existing-arm cancellation on reset/save-state-load, wired up in r1/r2, is
-- unrelated to this and unchanged: that still unconditionally invalidates an armed-but-unfired warp,
-- regardless of which phase the state event lands in -- this fix is only about what a FRESH arm made
-- after such an event is allowed to fire on.)

local WARP_HOOK_ADDR = 0x8001F23C
local GAME_WORK_CURRENT_STAGE = 0x800C1B60
local GAME_WORK_CURRENT_AREA = 0x800C1B61
local STAGE_AREA_COUNT_TABLE = 0x800896D4
local WARP_MAX_STAGE = 0x1E

-- `read_rockneo_exe_word` -- reads ROCK_NEO.EXE's own instruction word at a given vaddr straight off
-- the extracted disc file (never hardcoded, never committed as bytes -- docs/legal.md), to compare
-- against whatever is currently resident in RAM at that same address -- is shared with the
-- stage-entry hook's own residency check now (task warp-hover r2 review #1), so it's defined earlier
-- in this file, before both of its callers need it (see that comment for the full rationale, which
-- applies here unchanged).
local warp_hook_expected_word = nil -- resolved and cached by arm_warp below, never by the callback

-- Live residency check (review r3 #1's fix, made I/O-free by review r4 #1): true only while the word
-- ACTUALLY at WARP_HOOK_ADDR in RAM right now matches the real game's own instruction there. Reads
-- nothing and can't fail: by the time anything is armed, `arm_warp` has already resolved and cached the
-- expected word, so this is a plain RAM comparison, safe to call unconditionally from the callback.
local function warp_hook_is_rockneo()
    return warp_hook_expected_word ~= nil and ram_u32(WARP_HOOK_ADDR) == warp_hook_expected_word
end
-- The current area byte (GAME_WORK_CURRENT_AREA) is read back by the stage-entry function with a
-- SIGNED `lb`, not `lbu` (task warp r2 review #1, from the same disassembly pass as the commit
-- mechanism above -- this constraint is unchanged by the r3 hook-point move, since it's the same byte
-- either way): a value of 0x80-0xff round-trips through that byte as a NEGATIVE area index, not the
-- value the user actually asked for. 0x7f is the largest value that reads back as itself.
local WARP_MAX_AREA = 0x7F

MML_TRACE.warp = { armed = false, stage = nil, area = nil, status = "idle", fired_frame = nil,
                    error = nil, stage_text = "05", area_text = "00" }

local function warp_area_count(stage)
    if stage == nil or stage < 0 or stage > WARP_MAX_STAGE then return nil end
    return ram_u16(STAGE_AREA_COUNT_TABLE + 2 * stage)
end

-- Single validator for both arming paths (task warp r2 review #1): r1 had the GUI silently accept
-- any nonnegative area and let `ram_write_u8`'s one-byte mask truncate it (area `100` armed and
-- logged as 256, then actually wrote 0) -- diverging from the byte-representable, sign-correct range
-- this function now enforces for BOTH the GUI Arm button and `MML_TRACE_WARP` arming. Rejects
-- out-of-range/non-integer input outright rather than truncating it, returning a short machine-
-- readable error code (never a free-form sentence, so it can go straight into a `warp_error` log
-- line without needing `encode_mark_name`, which isn't in scope yet at this point in the file).
local function validate_warp_input(stage, area)
    if type(stage) ~= "number" or stage ~= math.floor(stage) or stage < 0 or stage > WARP_MAX_STAGE then
        return false, "stage_out_of_range"
    end
    if type(area) ~= "number" or area ~= math.floor(area) or area < 0 or area > WARP_MAX_AREA then
        return false, "area_out_of_range"
    end
    return true, nil
end

local warp_bp -- forward decl: the callback below closes over this to disable it on firing

-- Resolves and caches the ROCK_NEO dependency word here, not in the callback (review r4 #1): refuses to
-- arm, cleanly, if `extract/us/disc/ROCK_NEO.EXE` (or `MML_TRACE_ROCKNEO_EXE`) can't be read. A failed
-- attempt leaves the cache nil, so a later arm (e.g. after the user fixes the path) retries the read.
local function arm_warp(stage, area)
    local w = MML_TRACE.warp
    if warp_hook_expected_word == nil then
        local word, err = read_rockneo_exe_word(WARP_HOOK_ADDR)
        if word == nil then
            w.armed = false
            w.status = "error: " .. err
            w.error = err
            emit("warp_error", { "error=" .. err, "value=" .. ROCKNEO_EXE_PATH })
            return
        end
        warp_hook_expected_word = word
    end
    w.armed = true
    w.stage = stage
    w.area = area
    w.status = string.format("armed st%02x:%02x", stage, area)
    w.error = nil
    warp_bp:enable()
    emit("warp_armed", { string.format("stage=0x%02x", stage), string.format("area=0x%02x", area) })
end

local function cancel_warp()
    local w = MML_TRACE.warp
    -- Clears any pending `MML_TRACE_HOVER` activation tied to this warp unconditionally, even if
    -- nothing was armed (task warp-hover r2 review #2): reset and save-state-load both call this
    -- unconditionally too (not just when a GUI-visible warp happens to be armed), and a pending
    -- activation can exist independently of `w.armed` once the warp has already fired (it's in
    -- `hover_env_awaiting_landing` at that point, not `w.armed`) -- so this has to run before the
    -- early return below, not after it.
    hover_env_cancel_pending()
    if not w.armed then return end
    warp_bp:disable()
    w.armed = false
    w.status = "idle"
    emit("warp_cancelled", { string.format("stage=0x%02x", w.stage), string.format("area=0x%02x", w.area) })
end

warp_bp = keep(PCSX.addBreakpoint(WARP_HOOK_ADDR, "Exec", 4, "mml-trace stage warp", function()
    -- Armed checked first (review r4 #1): cheap and always safe, unlike the residency check below,
    -- which -- while itself I/O-free now -- exists only to matter once something is actually armed.
    local w = MML_TRACE.warp
    if not w.armed then return true end
    if not warp_hook_is_rockneo() then return true end -- LOGO-phase false positive; see the comment above
    -- Disable first: whatever else this callback does, the one-shot must not be able to fire twice.
    warp_bp:disable()
    w.armed = false
    local orig_stage = ram_u8(GAME_WORK_CURRENT_STAGE)
    local orig_area = ram_u8(GAME_WORK_CURRENT_AREA)
    ram_write_u8(GAME_WORK_CURRENT_STAGE, w.stage)
    ram_write_u8(GAME_WORK_CURRENT_AREA, w.area)
    w.fired_frame = MML_TRACE.state.frame_count
    w.status = string.format("fired -> st%02x:%02x at frame %d", w.stage, w.area, w.fired_frame)
    emit("warp_fired", {
        string.format("stage=0x%02x", w.stage), string.format("area=0x%02x", w.area),
        string.format("orig_stage=0x%02x", orig_stage), string.format("orig_area=0x%02x", orig_area),
        "frame=" .. w.fired_frame,
    })
    -- This warp specifically (not just "some warp") is the one `MML_TRACE_HOVER` was waiting on (task
    -- warp-hover r2 review #2): only flip to "awaiting landing" if a pending activation was still live
    -- right up to this exact fire (cancel_warp would already have cleared it otherwise).
    if hover_env_pending then
        hover_env_pending = false
        hover_env_awaiting_landing = true
    end
    return true
end, "mml-trace stage warp"))
warp_bp:disable()
-- Deliberately NOT added to `rockneo_bp`: see the discipline note above (`warp_hook_is_rockneo` covers
-- the LOGO-phase false-positive risk this hook DOES have, unlike the old 0x8005FD38 one).

-- --- MML_TRACE_WARP (task requirement: dynamic check without the GUI) ------------------------------
--
-- `MML_TRACE_WARP=SS:AA` (both hex, e.g. `05:00`) auto-arms the warp at script load, before the
-- emulator has run a single frame, so that IF the guest's execution reaches 0x8001F23C (either of its
-- two known callers, see above) before it fires, that transition's stage/area gets substituted with no
-- GUI or player input needed. See tools/trace/README.md's "Stage warp" section for what this task's
-- own headless verification runs actually observed with the fixed hook.
local env_warp = os.getenv("MML_TRACE_WARP")
if env_warp ~= nil then
    local stage_hex, area_hex = string.match(env_warp, "^(%x%x?):(%x%x?)$")
    if stage_hex == nil then
        emit("warp_error", { "error=invalid_format", "value=" .. env_warp })
    else
        local stage = tonumber(stage_hex, 16)
        local area = tonumber(area_hex, 16)
        local ok, err = validate_warp_input(stage, area)
        if ok then
            arm_warp(stage, area)
            -- Only a REAL arm success starts the pending activation (task warp-hover r2 review #2):
            -- `arm_warp` can still itself fail past validation (e.g. an unreadable ROCK_NEO.EXE), in
            -- which case `w.armed` stays false and this must not wait for a warp that was never armed.
            if HOVER_ENV_ON and MML_TRACE.warp.armed then
                hover_env_pending = true
            end
        else
            emit("warp_error", { "error=" .. err, "value=" .. env_warp })
        end
    end
end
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
    hover_off("exe_switch")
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

-- A warp still armed across a reset/state-load would fire against whatever the resumed/reset
-- execution happens to hit next -- not the door the player actually walked through when they armed
-- it (task warp r1: same reasoning as the existing "pending overlay window" invalidation below, one
-- more reason among several already documented for this file's general rule of thumb here). Cancelled
-- rather than left armed: `cancel_warp` is a no-op if nothing was armed, and its `warp_cancelled` log
-- line makes the boundary visible in the report rather than silent.

keep(PCSX.Events.createEventListener("ExecutionFlow::Reset", function(ev)
    emit("reset", { "hard=" .. tostring(ev.hard) })
    cancel_warp()
    hover_off("reset")
end))

keep(PCSX.Events.createEventListener("ExecutionFlow::SaveStateLoaded", function()
    emit("savestate_loaded", {})
    cancel_warp()
    hover_off("savestate_loaded")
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

            imgui.Separator()
            imgui.TextUnformatted("Stage warp (one-shot -- arm, then walk through any door)")
            local w = MML_TRACE.warp
            local _, stage_text = imgui.extra.InputText("Stage (hex 00-1e)", w.stage_text)
            w.stage_text = stage_text
            local _, area_text = imgui.extra.InputText("Area (hex)", w.area_text)
            w.area_text = area_text

            local stage_n = tonumber(w.stage_text, 16)
            local area_n = tonumber(w.area_text, 16)
            -- Same bounds `validate_warp_input` enforces (review #1) -- shown here only as live
            -- advisory text while typing; the actual Arm decision below always goes through that one
            -- function, for both this button and MML_TRACE_WARP, so there is exactly one place that
            -- can decide "in range."
            local stage_in_range = stage_n ~= nil and stage_n >= 0 and stage_n <= WARP_MAX_STAGE
            local area_in_range = area_n ~= nil and area_n >= 0 and area_n <= WARP_MAX_AREA

            if not stage_in_range then
                imgui.TextUnformatted(string.format("stage must be an integer 0x00-0x%02x", WARP_MAX_STAGE))
            else
                local count = warp_area_count(stage_n)
                if count == nil then
                    imgui.TextUnformatted(string.format(
                        "st%02x area table not read yet (advisory only, from 0x800896D4)", stage_n))
                else
                    imgui.TextUnformatted(string.format(
                        "st%02x valid area range (advisory, from 0x800896D4): 00-%02x", stage_n,
                        (count > 0) and (count - 1) or 0))
                    if area_in_range and area_n >= count then
                        imgui.TextUnformatted("warning: area looks out of range for this stage")
                    end
                end
            end
            if not area_in_range then
                imgui.TextUnformatted(string.format("area must be an integer 0x00-0x%02x", WARP_MAX_AREA))
            end

            if not w.armed then
                if imgui.Button("Arm warp") then
                    local ok, err = validate_warp_input(stage_n, area_n)
                    if ok then
                        arm_warp(stage_n, area_n)
                    else
                        w.status = "error: " .. err
                        w.error = err
                        emit("warp_error", { "error=" .. err,
                            "value=" .. encode_mark_name(w.stage_text .. ":" .. w.area_text) })
                    end
                end
            else
                if imgui.Button("Cancel warp") then
                    cancel_warp()
                end
            end
            imgui.TextUnformatted("warp: " .. w.status)

            imgui.Separator()
            imgui.TextUnformatted("Hover (freeze the player's position, then nudge it around)")
            local hv = MML_TRACE.hover
            local _, hover_checked = imgui.Checkbox("Freeze fall", hv.on)
            if hover_checked and not hv.on then
                hover_on()
            elseif not hover_checked and hv.on then
                hover_off("toggle_off")
            end

            local _, step_text = imgui.extra.InputText("Nudge step", hv.step_text)
            hv.step_text = step_text
            local step_n = tonumber(hv.step_text)
            local step
            if step_n == nil then
                imgui.TextUnformatted("step must be a number -- using default " .. HOVER_DEFAULT_STEP)
                step = HOVER_DEFAULT_STEP
            else
                step = math.floor(step_n)
            end

            -- PS1 games conventionally use -Y as "up" (this task's own hint), but a real fall was never
            -- observed to confirm it this round -- a headless MML_TRACE_WARP=13:00 landing didn't move
            -- AT ALL across several thousand frames, hover on or off (tools/trace/README.md's "Hover"
            -- section). So this is labeled as an assumption, not a confirmed fact: watch the live
            -- readout below while falling (hover off) to confirm which way is actually down yourself.
            if imgui.Button("Up (-Y, unconfirmed)") then hover_nudge("y", -step) end
            imgui.SameLine()
            if imgui.Button("Down (+Y, unconfirmed)") then hover_nudge("y", step) end
            if imgui.Button("+X") then hover_nudge("x", step) end
            imgui.SameLine()
            if imgui.Button("-X") then hover_nudge("x", -step) end
            imgui.SameLine()
            if imgui.Button("+Z") then hover_nudge("z", step) end
            imgui.SameLine()
            if imgui.Button("-Z") then hover_nudge("z", -step) end

            imgui.TextUnformatted(string.format("hover: %s  held x=0x%04x y=0x%04x z=0x%04x",
                hv.status, hv.x, hv.y, hv.z))
            imgui.TextUnformatted(string.format("Player_work live: x=%d y=%d z=%d",
                u16_to_s16(ram_u16(PW_POS.x.s16)), u16_to_s16(ram_u16(PW_POS.y.s16)),
                u16_to_s16(ram_u16(PW_POS.z.s16))))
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
    -- `MML_TRACE_HOVER=1`, no-warp fallback only (see the hover section above): with `MML_TRACE_WARP`
    -- also set, arming instead happens directly from `warp_bp`/the stage-entry hook, tied to that
    -- specific warp actually firing and landing (`hover_env_pending`/`hover_env_awaiting_landing`).
    if HOVER_ENV_ON and not hover_env_armed and env_warp == nil then
        hover_on()
        hover_env_armed = true
    end
    if MML_TRACE.hover.on then
        hover_write_position()
    end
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
