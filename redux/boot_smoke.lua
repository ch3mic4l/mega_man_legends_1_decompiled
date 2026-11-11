-- redux/boot_smoke.lua
-- Boot smoke test for PCSX-Redux (M5; docs/emulator.md, "Boot smoke"). Plays the game from the disc image
-- Redux was started with and checks it reaches, in order:
--   LOGO  -> TITLE  -> MENU  -> STAGE -> LIVE
-- by predicates on RAM (never by fixed frame numbers), each state with its own frame deadline. A state is named by what
-- it is waiting for the *end* of, so a FAIL names the step that never happened:
--   LOGO    LOGO.EXE's movie, then ROCK_NEO.EXE up: ends when the stage-window word (0x80100000) is 0x14
--           (the title/opening overlay is loaded)
--   TITLE   the opening plays by itself: ends when Game_stage == 1 and the window word == 0x14 ("PRESS START")
--   MENU    tap START every 120 frames until Game_stage == 0 and the window word == 0x14 (New Game menu)
--   STAGE   tap CROSS every 120 frames until the window word == 0x13 (the first stage overlay)
--   LIVE    N more frames with the window word unchanged (any with MML_SMOKE_LIVE_ANY_WINDOW), the main loop's frame-end store
--           seen in every window of HB_WINDOW frames, one non-uniform screenshot
-- Game_stage is a signed byte in main (Game_work+0x50); Frame_vsync_count is the word the VSync callback increments
-- and the main loop zeroes once per game frame (the heartbeat is that zeroing store, see HB_WINDOW below). Main moves
-- in a shifted build, so their addresses (and the main loop function's extent) come from the generated
-- smoke_syms.lua (tools/smoke.py writes it from the build's ELF), never from a literal here.
-- The window word lives in the overlay window, which does not move.
--
-- Run (tools/smoke.py does all of this): from the repo root,
--   MML_SMOKE_RESULT=... MML_SMOKE_SYMS=... bin/pcsx-redux/pcsx-redux -no-ui -lua_stdout -interpreter -debugger \
--       -iso build/us/MML.cue -run -dofile redux/boot_smoke.lua
-- Environment: MML_SMOKE_RESULT (required, the result file), MML_SMOKE_SYMS (required, smoke_syms.lua),
-- MML_SMOKE_LIVE_FRAMES (default 450), MML_SMOKE_SHOTS (optional directory: raw PPM screenshots of the frames the
-- script looks at; they are game frames, keep them under build/), MML_SMOKE_VERBOSE=1 (a status line every 60 frames),
-- MML_SMOKE_NO_INPUT=1 (optional, default off: the pad taps are never made, so the game gets no input at all; tools/pc/redux_frame.py
-- compares frames of the attract sequence and a tap would change it; no state has a deadline then, the probe ends the run itself through
-- MML_SMOKE.finish and the runner's wall-clock timeout is the only other end),
-- MML_SMOKE_MENU_DWELL (optional, vsyncs, default 0 = off: when the New Game menu is up, hold it that long with no input in an
-- extra state DWELL before STAGE; tools/pc/redux_fncov.py --menu-dwell uses it to tell the menu's own work from the stage load),
-- MML_SMOKE_LIVE_ANY_WINDOW=1 (optional, default off: LIVE does not fail when the window word leaves the stage, and asks for the
-- heartbeat only while it is the stage's; tools/pc/redux_libsnd.py --live-any-window sets it for a scripted route that leaves the stage,
-- D9 R5's soft reset; the frame probe's end pass and the runner's timeout bound the run).
--
-- Result file (one line, rewritten every 60 frames and at every state change, so a run killed from outside still
-- leaves its last state behind):
--   RUNNING <state> frame=N pc=0x.. ra=0x.. [title=N menu=N stage=N]
--   PASS title=N menu=N stage=N live=N beat_gap=N
--   FAIL <state> frame=N pc=0x.. ra=0x.. reason=<text>
-- and PCSX.quit(0) after PASS, PCSX.quit(1) after FAIL.
--
-- Redux rules this file follows (docs/emulator.md): every listener lives in the global MML_SMOKE (an unreferenced
-- one is garbage-collected and Redux then spins in Debug::checkBP); every handler body runs under pcall (a Lua error
-- in a handler core-dumps Redux); pad.setOverride is a dot call; a button is held for at least 4 frames.

local ffi = require("ffi")

local RESULT_PATH = assert(os.getenv("MML_SMOKE_RESULT"), "MML_SMOKE_RESULT not set")
local SYMS_PATH = assert(os.getenv("MML_SMOKE_SYMS"), "MML_SMOKE_SYMS not set")
local LIVE_FRAMES = tonumber(os.getenv("MML_SMOKE_LIVE_FRAMES") or "450")
local SHOTS_DIR = os.getenv("MML_SMOKE_SHOTS")
local VERBOSE = os.getenv("MML_SMOKE_VERBOSE") == "1"
local MENU_DWELL = tonumber(os.getenv("MML_SMOKE_MENU_DWELL") or "0") or 0
local NO_INPUT = os.getenv("MML_SMOKE_NO_INPUT") == "1"
local LIVE_ANY_WINDOW = os.getenv("MML_SMOKE_LIVE_ANY_WINDOW") == "1"

-- Frame deadlines, in vsyncs spent in the state (not since boot). Measured on the original disc (interpreter, no input
-- until the menu): the title overlay and Game_stage 1 at ~1,800 vsyncs from boot, the menu ~500 later (START taps
-- are ignored until the prompt is up), the stage ~50 after CROSS; each limit is at least twice that.
local DEADLINE = { LOGO = 4000, TITLE = 2000, MENU = 1500, STAGE = 1500 }
if NO_INPUT then DEADLINE = {} end      -- no input: the game waits for a tap in MENU, so the state's deadline would only cut the probe off
local TAP_EVERY = 120        -- frames between taps while waiting for a predicate
local TAP_HOLD = 6           -- frames a button stays down (>= 4)
local WINDOW_ADDR = 0x80100000
local TITLE_WORD, STAGE_WORD = 0x14, 0x13
local REPORT_EVERY = 60

-- LIVE liveness: the main loop's frame-end store. Frame_vsync_count is incremented by the VSync callback (one per
-- vsync, an interrupt: it keeps counting while the main loop is hung, as does every other word an interrupt handler
-- touches, and the emulator delivers vsyncs whatever the guest does) and set to 0 by the main loop once per game
-- frame, after it waited for the count to reach the frame-skip byte. So the value says nothing about the main loop,
-- but *who writes it* does: a Write breakpoint on the word counts the stores whose pc lies inside the main loop's
-- function (smoke_syms.lua: Main_loop_lo/_hi, from the ELF). That store executes only when main-loop code runs, so a
-- frozen guest (interrupts off, stuck in a handler, `j .` anywhere) cannot produce it. At each vsync in LIVE the
-- number of such stores is compared with the previous vsync's: more is a beat. A beat must come in every window of
-- HB_WINDOW vsyncs. Measured on the original disc: a beat every 1-2 vsyncs in the first stage, a worst gap of 14 over
-- the first 300 LIVE frames (the stage opening); 60 (one second) leaves four times that, and a hang that starts in
-- the last HB_WINDOW frames of LIVE is the only one this cannot see.
local HB_WINDOW = 60

-- --- generated symbols: SMOKE_SYMS = { Game_stage = 0x800C1B60, ... } ----------------------------------------------
local SYMS = assert(dofile(SYMS_PATH), SYMS_PATH .. " returned nothing")
local GAME_STAGE = assert(SYMS.Game_stage, "smoke_syms.lua has no Game_stage")
local FRAME_VSYNC_COUNT = assert(SYMS.Frame_vsync_count, "smoke_syms.lua has no Frame_vsync_count")
local MAIN_LOOP_LO = assert(SYMS.Main_loop_lo, "smoke_syms.lua has no Main_loop_lo")
local MAIN_LOOP_HI = assert(SYMS.Main_loop_hi, "smoke_syms.lua has no Main_loop_hi")

-- --- global root for everything that must not be collected --------------------------------------------------------
MML_SMOKE = { handles = {}, frame = 0, state = "LOGO", state_frame = 0, seen = {}, done = false }
local S = MML_SMOKE

local function keep(h)
    S.handles[#S.handles + 1] = h
    return h
end

-- --- GPU::Vsync listeners that survive more than 32,000 frames ------------------------------------------------------
-- Redux leaks two Lua stack slots per event on a listener's coroutine and the listener dies of "stack overflow" at vsync ~32,750;
-- redux/vsync_rotate.lua defines MML_SMOKE.vsync_listener(fn) and MML_SMOKE.vsync_rotate() (called from the main-loop store
-- breakpoint's handler, on_count_store), which replace the listeners with fresh ones every 8,192 events. Every GPU::Vsync listener of a long run goes through it.
do
    local src = debug.getinfo(1, "S").source
    local dir = src:sub(1, 1) == "@" and src:sub(2):match("^(.*)/[^/]*$") or "redux"
    dofile(dir .. "/vsync_rotate.lua")(S)
end

-- --- RAM ----------------------------------------------------------------------------------------------------------
local mem = ffi.cast("uint8_t*", PCSX.getMemPtr())
local function ram_off(vaddr) return bit.band(vaddr, 0x1FFFFF) end
local function ram_u32(vaddr) return ffi.cast("uint32_t*", mem + ram_off(vaddr))[0] end
local function ram_s8(vaddr)
    local b = mem[ram_off(vaddr)]
    return b >= 128 and b - 256 or b
end
local R = PCSX.getRegisters()

-- --- the main loop's frame-end store -----------------------------------------------------------------------------
-- Redux calls the invoker just before a 32-bit store to Frame_vsync_count executes; R.pc is then the store itself or
-- the next instruction, so a store by the main loop's function has pc in (LO, HI]. The invoker returns true: a false
-- would delete the breakpoint, and nothing here pauses the emulator or prints (only the default invoker pauses).
-- The breakpoint object stays in MML_SMOKE: its finalizer removes the breakpoint and its ffi callback with it.
local main_loop_stores = 0
local function on_count_store()
    local pc = R.pc
    if pc > MAIN_LOOP_LO and pc <= MAIN_LOOP_HI then main_loop_stores = main_loop_stores + 1 end
    S.vsync_rotate()        -- a CPU-side handler, never inside an event: the place to swap the vsync listeners (vsync_rotate.lua)
    return true
end

-- --- result file --------------------------------------------------------------------------------------------------
local function regs_text()
    return string.format("pc=0x%08x ra=0x%08x", R.pc, R.GPR.n.ra)
end

local function progress_text()
    local t = {}
    for _, k in ipairs({ "logo", "title", "menu", "stage" }) do
        if S.seen[k] then t[#t + 1] = k .. "=" .. S.seen[k] end
    end
    return table.concat(t, " ")
end

local function write_result(text)
    local f = io.open(RESULT_PATH, "w")
    if f then
        f:write(text, "\n")
        f:close()
    end
end

local function report_running()
    write_result(string.format("RUNNING %s frame=%d %s %s", S.state, S.frame, regs_text(), progress_text()))
end

local function finish(ok, text)
    if S.done then return end
    S.done = true
    write_result(text)
    print("boot_smoke: " .. text)
    if S.on_finish then pcall(S.on_finish) end    -- the optional probe's final dump (MML_SMOKE_PROBE)
    PCSX.quit(ok and 0 or 1)
end

S.finish = finish        -- for a probe that ends the run itself (MML_SMOKE_PROBE): finish(ok, result text)

local function fail(reason)
    finish(false, string.format("FAIL %s frame=%d %s reason=%s", S.state, S.frame, regs_text(), reason))
end

-- --- screenshots --------------------------------------------------------------------------------------------------
-- Returns the screenshot's pixels as a Lua string plus its geometry; nil on failure.
local function take_shot()
    local ss = PCSX.GPU.takeScreenShot()
    local w, h, bpp = ss.width, ss.height, ss.bpp
    if w == 0 or h == 0 then return nil end
    return tostring(ss.data), w, h, bpp
end

local function save_shot(name, data, w, h, bpp)
    if not SHOTS_DIR or not data then return end
    -- Raw frame as a P6 PPM when it is 24 bpp; tools/smoke.py converts it. 16 bpp (1555) is expanded here.
    local f = io.open(SHOTS_DIR .. "/" .. name .. ".ppm", "wb")
    if not f then return end
    f:write(string.format("P6\n%d %d\n255\n", w, h))
    if bpp == 24 then
        f:write(data)
    else
        local out = {}
        for i = 1, #data - 1, 2 do
            local v = data:byte(i) + data:byte(i + 1) * 256
            out[#out + 1] = string.char(bit.band(v, 31) * 8, bit.band(bit.rshift(v, 5), 31) * 8,
                                        bit.band(bit.rshift(v, 10), 31) * 8)
        end
        f:write(table.concat(out))
    end
    f:close()
end

-- Not (nearly) uniform: sampled pixels fall into several colours and no single colour is almost all of them.
local function shot_is_varied(data, w, h, bpp)
    local px = bpp == 24 and 3 or 2
    if not data or #data < w * h * px then return false, "no screenshot data" end
    local hist, total, distinct, best = {}, 0, 0, 0
    for i = 1, w * h, 7 do
        local o = (i - 1) * px + 1
        local key = px == 3 and (bit.band(data:byte(o), 0xF8) * 65536 + bit.band(data:byte(o + 1), 0xF8) * 256
                                 + bit.band(data:byte(o + 2), 0xF8))
                              or (data:byte(o) + data:byte(o + 1) * 256)
        local n = (hist[key] or 0) + 1
        if n == 1 then distinct = distinct + 1 end
        hist[key] = n
        if n > best then best = n end
        total = total + 1
    end
    if distinct < 8 or best > total * 0.95 then
        return false, string.format("screenshot is uniform (%d colours, modal share %.3f)", distinct, best / total)
    end
    return true
end

-- --- pad ----------------------------------------------------------------------------------------------------------
local pad = PCSX.SIO0.slots[1].pads[1]
local BUTTON = PCSX.CONSTS.PAD.BUTTON
local held = nil             -- button being held, and the frame it is released at
local release_at = 0

local function tap(button)
    if held or NO_INPUT then return end
    pad.setOverride(button)
    held = button
    release_at = S.frame + TAP_HOLD
end

local function pad_tick()
    if held and S.frame >= release_at then
        pad.clearOverride(held)
        held = nil
    end
end

-- --- predicates ---------------------------------------------------------------------------------------------------
local function window_word() return ram_u32(WINDOW_ADDR) end
local function game_stage() return ram_s8(GAME_STAGE) end

local function enter(state)
    S.state = state
    S.state_frame = 0
    report_running()
end

-- --- the state machine --------------------------------------------------------------------------------------------
local live = { word = nil, stores = 0, last_beat = 0, max_gap = 0 }

local STEP = {}

function STEP.LOGO()
    -- LOGO.EXE plays the movie, ROCK_NEO.EXE starts and loads the first overlay (the title/opening overlay): the
    -- window word becomes the title overlay's. No input here.
    if window_word() == TITLE_WORD then
        S.seen.logo = S.frame
        enter("TITLE")
    end
end

function STEP.TITLE()
    -- The opening plays and ends in the title screen on its own: Game_stage 1. Still no input.
    if game_stage() == 1 and window_word() == TITLE_WORD then
        S.seen.title = S.frame
        enter("MENU")
    end
end

function STEP.MENU()
    -- START on the title opens the New Game menu: Game_stage 0 with the same overlay. Tap until it holds.
    if game_stage() == 0 and window_word() == TITLE_WORD then
        S.seen.menu = S.frame
        enter(MENU_DWELL > 0 and "DWELL" or "STAGE")
        return
    end
    if S.state_frame % TAP_EVERY == 30 then tap(BUTTON.START) end
end

function STEP.DWELL()
    -- Only with MML_SMOKE_MENU_DWELL: the menu stays up for that many vsyncs, no input, then the STAGE taps start as usual.
    if S.state_frame >= MENU_DWELL then enter("STAGE") end
end

function STEP.STAGE()
    if window_word() == STAGE_WORD then
        S.seen.stage = S.frame
        live.word = STAGE_WORD
        live.stores = main_loop_stores
        enter("LIVE")
        return
    end
    if S.state_frame % TAP_EVERY == 30 then tap(BUTTON.CROSS) end
end

function STEP.LIVE()
    if window_word() ~= live.word and not LIVE_ANY_WINDOW then
        return fail(string.format("window word changed to 0x%08x during LIVE", window_word()))
    end
    if window_word() ~= live.word then     -- only with LIVE_ANY_WINDOW: out of the stage (a reset, its loads) the heartbeat is not asked for
        live.last_beat = S.state_frame
        live.stores = main_loop_stores
    elseif main_loop_stores ~= live.stores then
        live.max_gap = math.max(live.max_gap, S.state_frame - live.last_beat)
        live.last_beat = S.state_frame
        live.stores = main_loop_stores
    end
    if S.state_frame - live.last_beat > HB_WINDOW then
        return fail(string.format("main loop stopped: no frame ended for %d vsyncs (Frame_vsync_count=%d)",
                                  S.state_frame - live.last_beat, ram_u32(FRAME_VSYNC_COUNT)))
    end
    if S.state_frame == math.floor(LIVE_FRAMES / 2) then
        local d, w, h, bpp = take_shot()
        save_shot("live-mid", d, w, h, bpp)
    end
    if S.state_frame >= LIVE_FRAMES then
        local d, w, h, bpp = take_shot()
        save_shot("live-end", d, w, h, bpp)
        local ok, why = shot_is_varied(d, w, h, bpp)
        if not ok then return fail(why) end
        live.max_gap = math.max(live.max_gap, S.state_frame - live.last_beat)
        return finish(true, string.format("PASS title=%d menu=%d stage=%d live=%d beat_gap=%d", S.seen.title,
                                          S.seen.menu, S.seen.stage, S.state_frame, live.max_gap))
    end
end

local function on_vsync()
    if S.done then return end
    S.frame = S.frame + 1
    S.state_frame = S.state_frame + 1
    pad_tick()
    if VERBOSE and S.frame % REPORT_EVERY == 0 then
        print(string.format("boot_smoke: %s frame=%d state_frame=%d stage=%d window=0x%08x %s", S.state, S.frame,
                            S.state_frame, game_stage(), window_word(), regs_text()))
    end
    if S.frame % REPORT_EVERY == 0 then report_running() end
    local limit = DEADLINE[S.state]
    if limit and S.state_frame > limit then
        return fail("deadline of " .. limit .. " frames missed")
    end
    STEP[S.state]()
end

S.vsync_listener(function()
    local ok, err = pcall(on_vsync)
    if not ok then
        -- Never let an error escape the handler; report from here (finish only writes a file and quits).
        pcall(function() fail("lua error: " .. tostring(err)) end)
    end
end)

-- A CPU exception pauses the emulator ("First chance exception"): vsyncs stop, so report it from here.
keep(PCSX.Events.createEventListener("ExecutionFlow::Pause", function()
    local ok, err = pcall(function()
        if not S.done then fail("emulator paused (CPU exception?)") end
    end)
    if not ok then print("boot_smoke: pause handler error: " .. tostring(err)) end
end))

keep(PCSX.addBreakpoint(FRAME_VSYNC_COUNT, "Write", 4, "smoke: main-loop frame end", function()
    pcall(on_count_store)
    return true
end))

-- An optional passive probe (MML_SMOKE_PROBE = a Lua file, e.g. redux/otmap_probe.lua, run by tools/pc/redux_otmap.py) is loaded
-- here, after the state machine is set up; it reads MML_SMOKE (state, frame) and drives nothing. Unset: nothing changes.
local PROBE = os.getenv("MML_SMOKE_PROBE")
if PROBE then dofile(PROBE) end

report_running()
print("boot_smoke: started, result file " .. RESULT_PATH)
