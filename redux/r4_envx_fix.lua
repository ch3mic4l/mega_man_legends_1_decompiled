-- Opt-in S20 reference correction for the SLUS-00603 cold-boot replay.
-- Reuse libsnd_probe's synchronized Redux save-state reader and key-store tap.
local ffi = require("ffi")
local FIRST_VSYNC, LAST_VSYNC = 14899, 15499
local ENVX_RESULT_PC, VOICE_BANK_PTR = 0x80072d44, 0x800908d0
local VOICE_STRIDE, VOICES = 16, 24

local function terminal_voice(voice, mask, pb_each)
    local slice = PCSX.createSaveState()
    local p = ffi.cast("const uint8_t*", slice.data)
    local spu
    pb_each(p, 0, slice.size, function(field, wire, at, size)
        if field == 6 and wire == 2 then spu = {at, at + size} end
    end)
    assert(spu, "ENVX correction: missing SPU snapshot")

    local count, endx, channel = 0, 0
    pb_each(p, spu[1], spu[2], function(field, wire, at, size)
        if field == 6 and wire == 2 then
            if count == voice then channel = {at, at + size} end
            count = count + 1
        elseif field == 19 and wire == 0 then
            endx = at
        end
    end)
    assert(count == VOICES, "ENVX correction: unexpected SPU voice count")
    if bit.band(endx, mask) == 0 then return false end

    local current, flags, envx
    pb_each(p, channel[1], channel[2], function(field, wire, at, size)
        if field == 1 and wire == 2 then
            flags = {} -- omitted protobuf scalars default to zero
            pb_each(p, at, at + size, function(number, kind, value)
                if kind == 0 then flags[number] = value end
            end)
            current = flags[8] -- decoder pointer; -1 means that decoding stopped
        elseif field == 3 and wire == 2 then
            envx = 0
            pb_each(p, at, at + size, function(number, kind, value)
                if number == 11 and kind == 0 then envx = value end
            end)
        end
    end)
    assert(flags and envx, "ENVX correction: missing channel data or envelope")
    return (current == 0xffffffff or current == 2^64) and
        (flags[1] or 0) == 0 and (flags[10] or 0) == 0 and (flags[28] or 0) == 0 and envx == 0
end

return function(P, pb_each)
    local space = PCSX.getMemoryAsFile()
    local keyed_without_koff = 0
    P.key_hook = function(on, mask)
        if on then
            keyed_without_koff = bit.bor(keyed_without_koff, mask)
        else
            keyed_without_koff = bit.band(keyed_without_koff, bit.bnot(mask))
        end
    end
    -- The LHU at 0x80072d3c has retired, including its load delay.
    P.handles[#P.handles+1] = PCSX.addBreakpoint(ENVX_RESULT_PC, "Exec", 4, "S20 terminal ENVX", P.guarded(function()
        if P.vsync < FIRST_VSYNC or P.vsync > LAST_VSYNC then return end
        local r = PCSX.getRegisters().GPR.n
        if r.v0 == 0 then return end
        local voice = (r.a0 - tonumber(space:readU32At(VOICE_BANK_PTR))) / VOICE_STRIDE
        if voice < 0 or voice >= VOICES or voice % 1 ~= 0 then return end
        local mask = bit.lshift(1, voice)
        if bit.band(keyed_without_koff, mask) == 0 or not terminal_voice(voice, mask, pb_each) then return end
        print(string.format("r4-envx-fix: vsync=%d voice=%d from=%d cycle=%d",
            P.vsync, voice, r.v0, tonumber(PCSX.getCPUCycles())))
        r.v0 = 0
    end))
end
