-- Read the standalone probe's RAM mailbox after its MIPS loads finish.
-- MML_ENVX_SYMBOLS names the generated symbol table (redux_vram.syms_lua).
local syms = dofile(assert(os.getenv('MML_ENVX_SYMBOLS')))
local memory = PCSX.getMemoryAsFile()

PCSX.addBreakpoint(syms.finished_spin, 'Exec', 4, 'SPU end ENVX results', function()
    local count = 0
    print('envx-end: timer_ticks endx envx')
    for address = syms.results, syms.results_end - 6, 6 do
        print(string.format('envx-end: %d %d %d',
            memory:readU16At(address),
            memory:readU16At(address + 2),
            memory:readU16At(address + 4)))
        count = count + 1
    end
    print(string.format('envx-end: %d rows', count))
    PCSX.quit(0)
end)
