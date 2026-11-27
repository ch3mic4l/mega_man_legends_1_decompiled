# m7-ovlbig2: large overlay controllers (2026-10-29)

All four mandatory functions are FUNCTIONAL: `NON_MATCHING` builds use the new C, and the byte-identical PS1 build retains `INCLUDE_ASM`. Each test calls the production symbol through its exact prototype and compares an independent model of the assembly with synthetic edge cases and seeded random cases. No MATCHING promotion or stretch conversion is claimed.

| Overlay/function | Expected bytes | C bytes | Differing lines | Permuter score | Tier/test cases |
|---|---:|---:|---:|---:|---|
| st0b `func_80117F30` | 1228 | 1180 | 120 | 6131 | FUNCTIONAL; 5000 |
| st05 `func_80113E6C` | 1388 | 1164 | 240 | 14953 | FUNCTIONAL; 1400 |
| st0b `func_801048FC` | 2076 | 1968 | 276 | 8047 | FUNCTIONAL; 1600 |
| st08 `func_801018CC` | 1720 | 1720 | 140 | 6696 | FUNCTIONAL; 3200 |

Figures are from `tools/diff.py --nonmatching --unit ...` with the configured overlay compiler at -G0. Scores are the diff tool's permuter metric, not results from a permuter search. The current defined C forms are not near matches; no permuter run was launched. Earlier 6-line st0b and 95-line VRAM drafts were not present as recoverable source in the branch. Retaining the FUNCTIONAL implementations and their tests takes priority over reproducing those historical drafts.

- `80117F30`: four ordered VRAM strip packet sequences, signed versus unsigned scroll bytes, zero/wrap boundaries, ordering-table links and scratchpad cursor. Test compares the full packet area and object, including untouched bytes.
- `80113E6C`: frame/cooldown gating, three pairs, modulo-32-bit squared distance, duplicate actor indices, full-width timers, transition cases, and callee changes to state/flags. Full synthetic RAM and call events are compared.
- `801048FC`: transforms and brightness, all dispatch tables, sine phase, flags/timers, companion updates, effects and message cascades. Full synthetic RAM, scratchpad and ordered call arguments/state hashes are compared, including callee changes observed by subsequent loads.
- `801018CC`: all 15 states and invalid state values, gate/wait combinations, signed wrapping motion boundaries, rank/reward paths and final score updates. Full synthetic RAM and ordered call events are compared; callees mutate later-read rank, level, player state and score.

Each conversion has a separate naming pass in `docs/naming.md`. Address/offset names remain where ownership or a field's wider meaning is unknown; descriptive function names are proposals, avoiding changes to other lanes' callers.

Hand-mutant controls (each changed production C, rebuilt, failed, then was restored and passed):

| Function | Mutant | Failed assertions | Restored assertions |
|---|---|---:|---:|
| st0b `80117F30` | interpret signed scroll byte as unsigned | 2434 / 20001 | 20001 passed |
| st05 `80113E6C` | distance cutoff `0x7FFFFF` to `0x7FFF` | 666 / 4249 | 4249 passed |
| st0b `801048FC` | phase mask `0x3F` to `0x1F` | 1600 / 6401 | 6401 passed |
| st08 `801018CC` | motion stop `<= 0` to `< 0` | 15 / 9601 | 9601 passed |

The st08 score counter's declarations in two sibling units now agree with its actual scalar definition; their accesses use the scalar directly. The score-update helper declaration also agrees with its signed argument definition. These are declaration/portability corrections supporting the new controller, not additional conversions.
