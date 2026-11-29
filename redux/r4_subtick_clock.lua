-- Passive NTSC-U instruction clocks for the R4a subtick study.
-- KON and EON bus cycles come from Redux's SPU store tap.
return function(frame, guarded, measure_path)
    local handles = {}
    local function record(kind, frame_number, extra)
        -- Share the SPU tap's stderr stream and write the whole line under its lock.
        io.stderr:write(string.format("r4-subtick: %s %d %d%s\n", kind, frame_number, PCSX.getCPUCycles(), extra or ""))
    end
    local function exec(address, kind, details)
        handles[#handles + 1] = PCSX.addBreakpoint(address, "Exec", 4, "R4 subtick " .. kind, guarded(function()
            local current = frame()
            if current >= 0 then record(kind, current, details and details()) end
            return true
        end))
    end
    exec(0x8006ed3c, "tick")
    exec(0x8006a8f8, "off-low", function()
        return string.format(" %d", bit.band(PCSX.getRegisters().GPR.n.a2, 0xffff))
    end)
    exec(0x8006a8fc, "off-high", function()
        return string.format(" %d", bit.band(PCSX.getRegisters().GPR.n.a3, 0xffff))
    end)
    if measure_path then
        exec(0x800725e0, "sweep")
        exec(0x8007276c, "history")
        exec(0x80072818, "dirty")
        exec(0x80072940, "attribute", function()
            local r = PCSX.getRegisters().GPR.n
            return string.format(" %d %d", r.s1, r.v0)
        end)
        exec(0x80072970, "flush")
    end
    return {
        handles = handles,
        vsync = function() record("vblank", frame()) end,
    }
end
