-- GPU::Vsync listeners that survive more than 32,000 frames (m7-jevtools). Loaded by boot_smoke.lua: `dofile("redux/vsync_rotate.lua")(MML_SMOKE)`.
-- Redux's event glue (bin/pcsx-redux/src/core/eventslua.cc, createListener) runs every event on the listener's own coroutine:
-- it pushes the EVENT_LISTENERS table and the listener's info table, calls L.pcall(1), and never pops them (Lua::pcall
-- returns the result count and leaves the stack to the caller). Two slots leak per event, and LuaJIT's stack ends at
-- LUAI_MAXSTACK = 65,500 slots: the listener dies with the bare message "stack overflow" at about event 32,750, then Redux
-- aborts ("terminate called without an active exception"). Seen at vsync 32,723 and 32,760 of long replays (m7-jevtools).
-- Breakpoint handlers (FFI callbacks) do not leak. The workaround: each listener owns its coroutine, so a fresh listener
-- starts with an empty stack. MML_SMOKE.vsync_listener(fn) registers fn; after VSYNC_ROTATE events all of them are removed
-- and created again in the same order, from a breakpoint handler (never from inside an event, where removing the listener
-- that is running would free it under Redux's loop). 8,192 events leave 16,384 of the 65,500 slots used.
return function(S)
    local VSYNC_ROTATE = tonumber(os.getenv("MML_SMOKE_VSYNC_ROTATE") or "8192")
    S.vsync_fns, S.vsync_handles, S.vsync_events, S.vsync_rotations = {}, {}, 0, 0

    local function vsync_attach(i)
        local fn = S.vsync_fns[i]
        S.vsync_handles[i] = PCSX.Events.createEventListener("GPU::Vsync", function()
            if i == 1 then S.vsync_events = S.vsync_events + 1 end
            return fn()
        end)
    end

    function S.vsync_listener(fn)
        S.vsync_fns[#S.vsync_fns + 1] = fn
        vsync_attach(#S.vsync_fns)
    end

    -- Called from breakpoint handlers: swap the listeners for fresh ones when the old ones have seen VSYNC_ROTATE events.
    function S.vsync_rotate()
        if S.vsync_events < VSYNC_ROTATE then return end
        for i = 1, #S.vsync_fns do
            local old = S.vsync_handles[i]
            S.vsync_handles[i] = nil
            old:remove()
        end
        for i = 1, #S.vsync_fns do vsync_attach(i) end
        S.vsync_events = 0
        S.vsync_rotations = S.vsync_rotations + 1
        if S.vsync_rotations == 1 then print("boot_smoke: GPU::Vsync listeners replaced after " .. VSYNC_ROTATE .. " events (the first of many; Redux leaks 2 stack slots an event)") end
    end
end
