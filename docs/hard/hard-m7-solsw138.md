# m7-solsw138 r1: FUNCTIONAL-to-MATCHING retries

Base: `960e701b6389819d53523704c39fe2bbc4871270`; branch `solsw138`.
Screened all nine owned functions on 2026-11-06 before the 17:30 PST cutoff.
Outcome: 0 promoted, 9 misses (one excluded from fresh probes by history), 0 untried.
All production sources and existing fixtures remain byte-for-byte unchanged.

## Measurements

Ran `make expected`, then `tools/diff.py FUNC --unit UNIT --nonmatching` for
every pool entry. The configured overlay compiler is GCC 2.7.2-psx, `-O2 -G0`.
The initial sandbox run gave MASPSX `FileNotFoundError: '-G0'`; successful
measurements used the same configured compiler outside the sandbox. No settings changed.

Every body contains the refused cast word store at +0x15C. Inspected the
original stores and the halfword fields `StgRec.f15C` / `f15E`. Seven current
bodies match in the scratch compile, but the 2026-11-04 D14 ruling excludes
all nine from MATCHING. The overlapping word/halfword union is also refused.

Worked through score-zero candidates first, then scores 5 and 10. Eight fresh
probes replaced only the cast word store with typed halfword assignments. An
immediately following colour assignment was retained; otherwise the packed
constant was split into its two fields. No read or call observes the omitted
intermediate zero colour. These probes remove D14, without asserting that the
remaining code has passed a complete MATCHING review. Each source file was
restored from its original bytes immediately after measurement.

| Unit | Function | Current lines / score | Fresh halfword lines / score | Fresh / expected size | Result |
|---|---|---|---|---|---|
| st0a/woods_scenes_and_hopper | `func_80101DF4` | 0 / 0 | 1 / 200 | 396 / 396 B | required word store becomes halfword; unchanged FUNCTIONAL |
| st17/stage_entry_and_health_hits | `func_80100828` | 0 / 0 | 1 / 200 | 276 / 276 B | required word store becomes halfword; unchanged FUNCTIONAL |
| st17/stage_entry_and_health_hits | `func_80100978` | 0 / 0 | 13 / 1190 | 344 / 340 B | two halfword stores replace one word; unchanged FUNCTIONAL |
| st17/stage_entry_and_health_hits | `func_80100BD0` | 0 / 0 | 10 / 725 | 288 / 284 B | split constant changes stores and scheduling; unchanged FUNCTIONAL |
| st1b/facing_dialogue | `func_80106A54` | 0 / 0 | not repeated | historical 96 / 92 B | retry15d already logged 8 differing lines for this halfword form; unchanged FUNCTIONAL |
| st1b/leash_obj | `func_8010706C` | 0 / 0 | 1 / 200 | 168 / 168 B | required word store becomes halfword; unchanged FUNCTIONAL |
| st1b/leash_obj | `func_80107334` | 0 / 0 | 1 / 200 | 256 / 256 B | required word store becomes halfword; unchanged FUNCTIONAL |
| st0a/woods_scenes_and_hopper | `func_80102E8C` | 1 / 5 | 2 / 205 | 204 / 204 B | D14 plus existing jump difference; unchanged FUNCTIONAL |
| st0a/woods_scenes_and_hopper | `func_80102F58` | 2 / 10 | 3 / 210 | 208 / 208 B | D14 plus existing jump differences; unchanged FUNCTIONAL |

Current scores are address-resolved nonmatching scratch results. Fresh probes
use `--nonmatching --by-name` because changing a source makes its linked ELF
stale. These results establish misses, never normal linked promotion evidence.
Exclusive measurement time was below one minute per function (fresh compiles
0.37-0.53 seconds each); history, asm, layout and family screening were shared.
No permuter was run. Logs and probe details are under `.team/m7-solsw138-*`.

## Prior attempts avoided

- `docs/hard/hard-m7-retry15d.md`: `func_80106A54` already tried
  `f15C = 0x200; f15E = 0x4210;` (8 differing lines, 96 vs 92 B).
  This exact form was not measured again.
- `docs/hard/hard-m7-retry15a.md`: `func_80101DF4` already has a byte match
  that remains refused under D14.
- `docs/hard/hard-m7-retry15b.md`: st1b `func_80107334` already has a D14
  exclusion. Same-address st09 references describe a different function.
- `docs/hard/hard-m7-cast15c.md`: all nine functions appear in the census,
  including the nested-cast spelling of st17 `func_80100828`.
- `docs/hard/hard-m7-sweep89.md` and `docs/hard/hard-m7-sweep90.md`: st17
  `func_80100BD0` has earlier loop retries with early-address and pad forms.
  Those refused forms were not retried.

The early-load, mask-local, independent-store and frame-gap permissions do
not change the store width. No fake view, overlapping union, shared-header
change, compiler setting or scheduling device was introduced.

## Family copies outside the pool

`tools/families.py --json` identified these copies; none was edited:

| Owned function | Other family members |
|---|---|
| st0a `func_80101DF4` | st05 `func_8010A860`; st06 `func_80108394`; st0c `func_80101D04`; st10 `func_80101384`; st11 `func_80100640` |
| st1b `func_80106A54` | st1b `func_80106228` |
| st1b `func_8010706C` | st03 `func_8010E300` |
| st1b `func_80107334` | st03 `func_8010E5C8`; st05 `func_80116668`; st06 `func_80115BAC`; st08 `func_80107C70`; st0a `func_8010B938`; st0c `func_801088B8`; st10 `func_801085DC`; st12 `func_80105308` |

The other five owned functions have no family returned by the tool. There
is no successful form to port and no new ruling question. Existing tiers and
fixtures are retained; no promotion triggers a naming pass.
