# m7-astrasw3 r1: typed +0x15C retry

2026-11-04, branch `astrasw3`, base `d351f59d9`. Four misses, no promotions,
no untried functions. All source probes were restored; the existing FUNCTIONAL
bodies and fixtures remain unchanged. Shared headers were not edited.

## Measurements

Ran `make expected`, then `tools/diff.py FUNC --unit UNIT --nonmatching` with
the project's `.venv/bin/python`. The initial sandbox compiler failure
(`FileNotFoundError: '-G0'`) was an infrastructure error, not a measurement;
the same commands succeeded outside the sandbox with unchanged compiler settings.
Each probe rebuilt its overlay ELF before comparison; no `--by-name` was used.
Order: the two baseline MATCHes, then the one-line and three-line baselines.

| Unit / function | Existing refused cast form | Plain typed fields | Reversed typed fields | Documented StgScale view | Best typed size / target |
|---|---|---|---|---|---|
| st15 `func_80101DF8` | MATCH | 2 lines, score 300 | 2 lines, score 300 | 2 lines, score 300 | 140 / 136 B |
| st18 `func_801019CC` | MATCH | 10 lines, score 720 | 10 lines, score 720 | 10 lines, score 720 | 112 / 108 B |
| st15 `func_80101B94` | 1 line, score 5 | 12 lines, score 1045 | 12 lines, score 1045 | 12 lines, score 1045 | 176 / 172 B |
| st15 `func_80101524` | 3 lines, score 15 | 13 lines, score 735 | 13 lines, score 735 | 13 lines, score 735 | 128 / 124 B |

All three candidates wrote the same values as the existing word store:

- `func_80101DF8`: `f15C = 0x200; f15E = 0;`.
- `func_801019CC` and `func_80101524`: `f15C = 0x200; f15E = 0x4210;`.
- `func_80101B94`: `((StgRec *)obj)->f15C = 0xC8;` and
  `((StgRec *)obj)->f15E = 0x4210;`.

The reversed variant changed only those two stores' order (independent-store
ruling, 2026-11-01). The view variant instead declared
`StgScale *scale = (StgScale *)((u8 *)rec + 0x158)` at the store site, after
`func_8002F9C4`, with the PS1-layout tag, and wrote `scale->z` and
`scale->colour`. This is the header-documented view with two distinct field
accesses; the pointer never spans a call. No whole-record copy, union,
cast word store, early read, frame pad or compiler-option change was added.

Every candidate still emits separate halfword stores at +0x15C and +0x15E,
where the target uses one word store. For `func_80101DF8`, the only two
differing lines are the added halfword store and replacement of the word
store; its original brightness loop was left intact. The other three also
change constant construction and scheduling. The two small baseline st15
differences involve literal-versus-symbol relocation rendering; they are
not promotion evidence. Even the two baseline MATCHes retain refused D14.

## Prior work and scope

Searched all `docs/hard*.md` for each pool symbol. The relevant earlier
`func_80101DF8` notes are `hard-m7-devsweep1`, `hard-m7-stageasm26`,
`hard-m7-stageasm46`, `hard-m7-stageasm51`, `hard-m7-stagesingle3` and
`hard-m7-retry10b`. They cover brightness-constant and loop changes, earlier
split stores, and a two-word control view. Those searches were not repeated:
the required fresh typed baseline retains the now-approved named brightness
local, and the two additional probes concern only the +0x15C pair.

`tools/families.py --json /tmp/m7-astrasw3/families.json` found no family for
any exact pool `(unit, function)` pair. The same-address st11 `func_801019CC`
is unrelated to this pool's st18 function. No out-of-pool copies were edited.
The CLI accepts no function positional argument, so its JSON was filtered
by both unit and symbol.

Each function used less than one minute of focused measurement and review
(three compiler probes took about 3.1 seconds each in total; 3.2 seconds
for `func_80101DF8`), plus shared setup and final checks. Conversion probes
ended at 17:31 PST, before the 20:00 cutoff. No permuter, farm or PC test ran.

## Question for the shared-header owner

Would a separately reviewed canonical representation of the +0x15C control
word be worth investigating? The original writes one word, while both
existing typed representations generate two halfword stores for all four
functions. Such work would need an audit of the halfword users and PC object
semantics. No local union or replacement word view is proposed: the
2026-11-04 ruling explicitly refuses those workarounds. Until an approved
representation exists, these four functions remain FUNCTIONAL.
