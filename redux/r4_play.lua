-- R4: load a full state before the jingle, with no debugger or scripted pad input.
-- The runner uses a private working directory and supplies the state and duration.
local function guarded(fn)
    return function()
        local ok, err = xpcall(fn, debug.traceback)
        if not ok then
            print("r4-play: FAIL " .. tostring(err))
            PCSX.quit(1)
        end
    end
end

guarded(function()
    PCSX.settings.spu.Speed = os.getenv("MML_R4_UNLIMITED") == "1" and 0 or 1
    PCSX.settings.spu.Volume = 3 -- Redux's unity gain (volume divisor 1)
    PCSX.settings.spu.Mute = false
    PCSX.settings.spu.Mono = false
    local frames = assert(tonumber(os.getenv("MML_R4_FRAMES")))
    local ram, count, last, loaded = PCSX.getMemPtr(), 0, "", false
    local space, last_key, jingle_key, tail = PCSX.getMemoryAsFile(), 0, false, false
    MML_R4 = {} -- keep the event handle alive for the whole playback
    MML_R4.vsync = PCSX.Events.createEventListener("GPU::Vsync", guarded(function()
        if not loaded then
            -- Loading during startup loses the CPU state; wait for the first running vsync.
            PCSX.loadSaveState(Support.File.open(assert(os.getenv("MML_R4_STATE"))))
            loaded = true
            print(string.format("r4-play: loaded pc=0x%08x state=%d/%d", PCSX.getRegisters().pc,
                ram[0xc1b10], ram[0xc1b11]))
            assert(ram[0xc1b10] == 9 and ram[0xc1b11] == 1, "expected R4's pre-jingle state 9/1")
            return
        end
        count = count + 1
        local key = tonumber(space:readU16At(0x1f801d88)) + 65536 * tonumber(space:readU16At(0x1f801d8a))
        if key ~= last_key then
            print(string.format("r4-play: key frame=%d mask=0x%06x", count, key))
            last_key = key
        end
        if ram[0xc1b10] == 9 and (ram[0xc1b11] == 3 or ram[0xc1b11] == 4) and key ~= 0 and not jingle_key then
            jingle_key = true
            print(string.format("r4-play: jingle-key frame=%d mask=0x%06x", count, key))
        end
        if ram[0xc1b10] == 9 and ram[0xc1b11] == 6 then tail = true end
        -- Game_work's state/sub-state bytes; a passive heartbeat, no Exec breakpoints.
        local state = string.format("%d/%d", ram[0xc1b10], ram[0xc1b11])
        if state ~= last then
            print(string.format("r4-play: frame=%d state=%s", count, state))
            last = state
        end
        if count == frames then
            assert(jingle_key, "no jingle key-on sampled")
            assert(tail, "did not reach the post-jingle state 9/6")
            print(string.format("r4-play: PASS frames=%d game_seconds=%.3f", count, count / 60))
            PCSX.quit(0)
        end
    end))
    PCSX.resumeEmulator()
end)()
