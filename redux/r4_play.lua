-- R4: saved-state playback without scripted pad input. Probes are opt-in.
-- The runner uses a private working directory and supplies the state and duration.
local ffi = require("ffi")

-- Read only selected fields from PCSX.getSaveStateProtoSchema()'s public schema.
-- No ROM, RAM, PCM or sector payload is decoded or printed.
local function message(p, lo, hi)
    local fields, i = {}, lo
    local function varint()
        local v, mul = 0, 1
        repeat
            assert(i < hi, "truncated save-state field")
            local b = p[i]
            i, v = i + 1, v + bit.band(b, 127) * mul
            if b < 128 then return v end
            mul = mul * 128
        until mul > 2^63
        error("invalid save-state varint")
    end
    while i < hi do
        local key = varint()
        local field, wire = math.floor(key / 8), key % 8
        if wire == 0 then fields[field] = varint()
        elseif wire == 2 then
            local n = varint()
            assert(i + n <= hi, "truncated save-state message")
            fields[field], i = { i, i + n }, i + n
        elseif wire == 1 then i = i + 8
        elseif wire == 5 then i = i + 4
        else error("unexpected save-state wire type") end
    end
    return fields
end

local function xa_status()
    local slice = PCSX.createSaveState()
    local p = ffi.cast("const uint8_t*", slice.data)
    local top = message(p, 0, slice.size)
    local cd = message(p, unpack(assert(top[8])))
    local spu = message(p, unpack(assert(top[6])))
    local xa = spu[3] and message(p, unpack(spu[3])) or {}
    local msf = assert(cd[10]) -- CDRom.prev: last read position, kept as raw hex bytes
    assert(msf[2] - msf[1] >= 3, "missing CD sector position")
    local position = string.format("%02x:%02x:%02x", p[msf[1]], p[msf[1]+1], p[msf[1]+2])
    return cd, xa, position
end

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
    local part = os.getenv("MML_R4_PART") or "jingle"
    assert(part == "jingle" or part == "door-xa" or part == "bgm", "unknown R4 part")
    local verify_xa = os.getenv("MML_R4_VERIFY_XA") == "1"
    local ram, count, last, loaded = PCSX.getMemPtr(), 0, "", false
    local space, last_key, jingle_key, tail = PCSX.getMemoryAsFile(), 0, false, false
    local bgm_key, xa_reads, last_sector, last_gains = false, 0, nil, ""
    MML_R4 = {} -- keep the event handle alive for the whole playback
    if os.getenv("MML_R4_XA_MARKERS") == "1" then
        -- Passive MMIO observer, before the store; mirrors libcd_probe's access decoding.
        MML_R4.command = PCSX.addBreakpoint(0x1f801801, "Write", 1, "R4 CD command", guarded(function()
            if not loaded then return end
            local regs = PCSX.getRegisters()
            for _, pc in ipairs({regs.pc, regs.pc - 4}) do
                local insn = tonumber(space:readU32At(pc))
                local rs, rt = bit.band(bit.rshift(insn, 21), 31), bit.band(bit.rshift(insn, 16), 31)
                local imm = bit.band(insn, 65535)
                if imm >= 32768 then imm = imm - 65536 end
                if bit.rshift(insn, 26) == 40 and bit.band(regs.GPR.r[rs] + imm, 0x1fffffff) == 0x1f801801 then
                    -- Port 1 is a command only with CD index zero.
                    if bit.band(tonumber(space:readU8At(0x1f801800)), 3) == 0 then
                        print(string.format("r4-xa: command=0x%02x cycle=%d frame=%d pc=0x%08x",
                            bit.band(regs.GPR.r[rt], 255), PCSX.getCPUCycles(), count, pc))
                    end
                    return
                end
            end
            error("CD command store instruction not found")
        end))
    end
    local alloc_script = os.getenv("MML_R4_ALLOC_SCRIPT")
    if alloc_script and alloc_script ~= "" then
        MML_R4.alloc = dofile(alloc_script)(space, function() return loaded and count or -1 end, guarded)
    end
    if os.getenv("MML_R4_SUBTICK") == "1" then
        local script_dir = assert(debug.getinfo(1, "S").source:match("^@(.*/)"))
        MML_R4.subtick = dofile(script_dir .. "r4_subtick_clock.lua")(
            function() return loaded and count or -1 end, guarded, true)
    end
    MML_R4.vsync = PCSX.Events.createEventListener("GPU::Vsync", guarded(function()
        if not loaded then
            -- Loading during startup loses the CPU state; wait for the first running vsync.
            PCSX.loadSaveState(Support.File.open(assert(os.getenv("MML_R4_STATE"))))
            loaded = true
            print(string.format("r4-play: loaded pc=0x%08x state=%d/%d", PCSX.getRegisters().pc,
                ram[0xc1b10], ram[0xc1b11]))
            if part == "jingle" then
                assert(ram[0xc1b10] == 9 and ram[0xc1b11] == 1, "expected R4's pre-jingle state 9/1")
            elseif part == "bgm" then
                assert(ram[0xc1b10] == 3 and ram[0xc1b11] == 2, "expected R4's pre-stage state 3/2")
            else
                assert(ram[0xc1b10] == 1 and ram[0xc1b11] == 0, "expected R4's pre-door state 1/0")
            end
            return
        end
        count = count + 1
        if MML_R4.subtick then MML_R4.subtick.vsync() end
        local gains = string.format("main=0x%04x,0x%04x wet=0x%04x,0x%04x cd=0x%04x,0x%04x ctrl=0x%04x",
            tonumber(space:readU16At(0x1f801d80)), tonumber(space:readU16At(0x1f801d82)),
            tonumber(space:readU16At(0x1f801d84)), tonumber(space:readU16At(0x1f801d86)),
            tonumber(space:readU16At(0x1f801db0)), tonumber(space:readU16At(0x1f801db2)),
            tonumber(space:readU16At(0x1f801daa)))
        if gains ~= last_gains then
            print(string.format("r4-play: gains frame=%d %s", count, gains))
            last_gains = gains
        end
        if part == "door-xa" then
            if verify_xa and xa_reads < 2 and count % 60 == 0 then
                local cd, xa, sector = xa_status()
                if bit.band(cd[31] or 0, 0x40) ~= 0 and (cd[21] or 0) ~= 0
                    and (xa[1] or 0) > 0 and (xa[4] or 0) > 0 and sector ~= last_sector then
                    xa_reads = xa_reads + 1
                    print(string.format("r4-play: xa-sector frame=%d prev_hex=%s mode=0x%x file=%d channel=%d hz=%d samples=%d mix=%d,%d,%d,%d cdvol=0x%x,0x%x",
                        count, sector, cd[31], cd[32] or 0, cd[33] or 0, xa[1], xa[4],
                        cd[44] or 0, cd[45] or 0, cd[46] or 0, cd[47] or 0,
                        tonumber(space:readU16At(0x1f801db0)), tonumber(space:readU16At(0x1f801db2))))
                    last_sector = sector
                end
            end
        end
        local key = tonumber(space:readU16At(0x1f801d88)) + 65536 * tonumber(space:readU16At(0x1f801d8a))
        local key_changed = key ~= last_key
        if key ~= last_key then
            print(string.format("r4-play: key frame=%d mask=0x%06x", count, key))
            last_key = key
        end
        if ram[0xc1b10] == 9 and (ram[0xc1b11] == 3 or ram[0xc1b11] == 4) and key ~= 0 and not jingle_key then
            jingle_key = true
            print(string.format("r4-play: jingle-key frame=%d mask=0x%06x", count, key))
        end
        if ram[0xc1b10] == 9 and ram[0xc1b11] == 6 then tail = true end
        if part == "bgm" and count > 1 and bit.band(key, 0x7fff) ~= 0 and key_changed and not bgm_key then
            bgm_key = true
            print(string.format("r4-play: bgm-key frame=%d mask=0x%06x", count, key))
        end
        -- Game_work's state/sub-state bytes; a passive heartbeat, no Exec breakpoints.
        local state = string.format("%d/%d", ram[0xc1b10], ram[0xc1b11])
        if state ~= last then
            print(string.format("r4-play: frame=%d state=%s", count, state))
            last = state
        end
        if count == frames then
            if part == "jingle" then
                assert(jingle_key, "no jingle key-on sampled")
                assert(tail, "did not reach the post-jingle state 9/6")
            elseif part == "bgm" then assert(bgm_key, "no stage-BGM key-on sampled")
            elseif verify_xa then assert(xa_reads >= 2, "no advancing XA sector reads with decoded audio") end
            print(string.format("r4-play: PASS frames=%d game_seconds=%.3f", count, count / 60))
            PCSX.quit(0)
        end
    end))
    PCSX.resumeEmulator()
end)()
