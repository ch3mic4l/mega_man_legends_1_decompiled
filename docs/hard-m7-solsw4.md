# m7-solsw4 r1: bounded FUNCTIONAL to MATCHING retries

Base: `a945233aad0779534440ffa7ab14b4fd7b55d6a1`; branch `solsw4`, no merge.
51 baselines measured at the configured compiler settings: overlays -G0; main -G32,
except game_80063058.c, game_80014394.c and game_8005ECE0.c at their configured -G0.
No compiler setting changed. Two promotions (2516 B), two new-form misses, 47 without
new source forms after their histories were screened. Every unpromoted source is unchanged.
Untried below means no new form, not an omitted measurement. No permuter or farm run.

## Promotions

- st09 `func_80116104`: 220/220 B normal-build MATCH. `Stg09Reaction` is a real
  +0xCC view with the countdown at +0xD4 and the separately cleared halfword at
  +0x108, both accessed through the typed pointer. This changes the former one-use
  raw pointer into the 2026-10-26 allowed two-distinct-field case. It adds no load,
  store or early address used only once. The independent velocity stores are allowed
  by 2026-11-01. The bearing-result addition uses unsigned word arithmetic; the
  final sum of signed halfwords needs no redundant u16 casts and matches plainly.
  Original asm forms +0xCC at 80116124, clears +0x108 before the bearing call and
  writes +8 of that sub-record after it. Conversion `00968570e`; naming `03a3c9b09`.
  Names remain honest address names. No standalone fixture existed; original byte
  identity and the fresh full linked comparison are the equivalence evidence.
  Outside-pool siblings: st0e `func_80106380`, st13 `func_80103B44`, untouched.
- st06 `func_80105D20`: 2296/2296 B normal-build MATCH. Its original unused
  sp+0x10..0x1F is covered by one original same-overlay sibling alone:
  `func_8011FC94`, frame 0x48, saves only at +0x38/+0x3C/+0x40, no other sp access,
  frame-pointer alias or formed stack address. The four direct callees take 1, 4,
  1 and 2 arguments (func_8011FE3C, func_8002FEA4, func_80120368, func_80031198),
  so the complete +0x10..0x37 interval is unused. This is the 11-02 original-sibling
  rule with the 11-03 whole-gap restriction; earlier exclusions predate this evidence.
  `St06SceneRefs` reads +0x38 as an actual u32 child-address field instead of a cast
  over halfword fields, as required by 11-03. The global mode address is first used
  in its condition before any opaque call and then updated; it is not an address
  first used only after a call. A direct-global alternative was measured below.
  Conversion `f0205e3de`; naming `f3e80665f`. No identical-body family was found.
  No standalone fixture existed; historical and fresh linked byte identity remain
  the equivalence evidence. No new independent native-test claim is made.

Both NON_MATCHING copies are removed. Their separate naming commits have short
human comments and readable locals; reversing the scoped substitutions and stripping
comments proves executable-token identity. No shared field, global or function symbol
is renamed. New naming rows are in docs/naming.md; the section is at the end of
naming-log.md.

## New misses and discarded alternatives

- st0b `func_80117B14` (about 1 minute): make player-coordinate loads explicit
  before the independent row comparisons, reusing the consumed `hit` local (11-02
  read ordering and dead-value reuse). 29 lines / score 785, 308/316 B, versus
  baseline 7 / 255, 316/316 B. Rejected; original FUNCTIONAL body restored/unchanged.
  Older typed rows, signed differences, lazy gates and j422 searches were not repeated
  (hard-m7-stageasm44/48/50/55, hard-m7-stagesingle2).
- st00 `func_8010D9A8` (about 2 minutes): one immutable typed global counter pointer
  per sequence, declared at that sequence's start and fully used before any call;
  tests the 11-02 no-call global-pointer form without the older reassigned pointer.
  Legacy C89 requires a lexical scope for the second declaration. Corrected form:
  35 lines / score 2764, 316/312 B, identical to the baseline. Rejected; no production
  edit or port to func_8010E6E0. The initial mixed-declaration compile error is not a score.
- st06 frame evidence with original mode pointer and word-typed child reference:
  scratch MATCH, 2296 B. Replacing mode-pointer accesses with direct global accesses
  instead gives 71 lines / score 1525, 2312/2296 B; rejected. The retained scalar
  pointer reads the mode before the call and writes it after; the sibling-slot
  evidence and real word view make the retained body device-free.

## Measured pool and history boundary

Baseline columns are differing lines / score, C bytes / target bytes. These are
fresh --nonmatching compilations against the original objects with the original
linked layout. Zero lines can describe a refused device and are never promotion proof.
Untried entries received measurement and history review only; their previous forms
were not rerun. New-source elapsed times are approximate and exclude common ranking,
history review and overlapping builds (st09 about 4 minutes; st06 about 8 minutes).

| Unit | Function | Baseline lines / score; bytes | Result | Reason / prior record |
|---|---|---|---|---|
| `main/game_8002D004` | `func_8002DD1C` | 0 / 0; 76/76 B | untried | Refused two-local copy device (11-02); no new form. `hard-m7-retry11b.md` |
| `st09/text_80115014` | `func_8011661C` | 0 / 0; 168/168 B | untried | Only one distinct heading field; two reads are still one field (11-02). `hard-m7-retry2a.md` |
| `st09/text_80115014` | `func_80116104` | 0 / 0; 220/220 B | promoted | Typed two-field reaction view; normal-build MATCH. `hard-m7-retry2a.md` |
| `st00/text_8010A9C8` | `func_80110070` | 0 / 0; 244/244 B | untried | Self-store/address device; independent-store ruling does not permit self-stores. `hard-m7-retry7b.md` |
| `st09/text_80115014` | `func_801161E0` | 0 / 0; 268/268 B | untried | Only one distinct +0xCC-view field; repeated flag accesses do not satisfy D7. `hard-m7-retry2a.md` |
| `st05/text_80110214` | `func_80110214` | 0 / 0; 304/304 B | untried | Cancelling pointer increments; direct countdown form already logged. `hard-m7-retry4a.md` |
| `st05/text_8010C8A0` | `func_8010CE38` | 0 / 0; 396/396 B | untried | One-field tail pointer across calls; typed pass would need a foreign callee change. `hard-m7-retry4a.md` |
| `st06/text_80105D20` | `func_80105D20` | 0 / 0; 2296/2296 B | promoted | One original sibling covers the entire gap; actual child-address word field; normal-build MATCH. `hard-m7-retry2a.md` |
| `st03/text_8010CD68` | `func_8010D3E4` | 1 / 100; 32/28 B | untried | Overlapping entry owns the final delay-slot nop; split/ABI change is outside this task. `hard-m7-retry7c.md` |
| `st19/text_8010F628` | `func_80110630` | 1 / 200; 148/148 B | untried | jalr argument delay slot; prior closer forms require UB/devices. `hard-m7-retry2a.md` |
| `st1a/text_80113460` | `func_80116C10` | 1 / 5; 248/248 B | untried | Only one distinct field of the held +0x4E0 pointer (D7). `hard-m7-stagerule1.md` |
| `st1a/text_80113460` | `func_80117B0C` | 2 / 10; 76/76 B | untried | Post-initializer reload base differs; must preserve opaque-call clobbers. `hard-m7-stagesingle4.md` |
| `st08/text` | `func_80101604` | 3 / 65; 404/404 B | untried | Final flag reload ordering; old zero form uses empty do/while. `hard-m7-retry2a.md` |
| `main/game_80063058` | `func_80063334` | 4 / 275; 720/720 B | untried | Named hold-mode constant variants already tried in retry11a; still differ. `hard-m7-retry11b.md` |
| `main/game_80063BA8` | `func_80063BC8` | 5 / 125; 100/104 B | untried | Independent absolute active-byte store; old exact negative array subscript is UB. `hard-m7-retry11b.md` |
| `st0b/text_80116A88` | `func_80117B14` | 7 / 255; 316/316 B | miss | New explicit-coordinate-load form regressed; baseline kept. `hard-m7-retry7b.md` |
| `main/game_8002D004` | `func_8002D464` | 8 / 245; 84/84 B | untried | Never-false branch device; array/scalar declaration change would violate the shared object contract. `hard-m7-retry11b.md` |
| `st00/text_8010A9C8` | `func_8011085C` | 13 / 260; 836/836 B | untried | Two position-pointer calculations and register order; old declaration/store/call variants exhausted. `hard-m7-retry7b.md` |
| `st03/text_8010CD68` | `func_8010D400` | 16 / 494; 176/192 B | untried | Same overlapping-entry contract, including entry at +4; no split attempted. `hard-m7-retry7c.md` |
| `st11/text_801041A4` | `func_80106D00` | 16 / 1045; 276/260 B | untried | Reset loop and copy/call setup; named-byte, memset and zero-image probes already logged. `hard-m7-retry7b.md` |
| `main/game_8002D004` | `func_8002FA38` | 16 / 435; 440/444 B | untried | Save order/dead alias local; no original-slot argument for a register alias. `hard-m7-retry11b.md` |
| `st1a/text_8012B97C` | `func_8012C1C0` | 17 / 405; 104/104 B | untried | Cell/corner widths, locals and neutral reuse already tried; load/register order remains. `hard-m7-retry2a.md` |
| `st1a/text_80113460` | `func_80116874` | 21 / 1234; 304/316 B | untried | One sub-record pass plus word store; callee type disagrees with a new typed pass; foreign callee stays unchanged. `hard-m7-stagerule1.md` |
| `main/game_80014394` | `func_8001456C` | 25 / 1115; 1360/1364 B | untried | Independent packet stores already tried; CLUT branch/default layout remains. `hard-m7-retry4a.md` |
| `st11/text_801041A4` | `func_80106558` | 27 / 2745; 352/316 B | untried | Flag-word initialization and call scheduling; broad/named clears already logged. `hard-m7-retry7b.md` |
| `main/game_8005ECE0` | `func_80060618` | 29 / 358; 1256/1256 B | untried | Register swap and old do/while device; no new permitted form identified. `hard-m7-retry11b.md` |
| `main/game_80063BA8` | `func_80063C30` | 31 / 823; 704/704 B | untried | Active-byte absolute load/base sharing; old negative subscript remains UB. `hard-m7-retry11b.md` |
| `st00/text_8010A9C8` | `func_8010D9A8` | 35 / 2764; 316/312 B | miss | New immutable counter pointers tie; baseline kept. `hard-m7-retry7b.md` |
| `st00/text_8010A9C8` | `func_8010E6E0` | 35 / 2489; 316/312 B | untried | Twin of the new immutable-counter miss; no matching form to port. `hard-m7-retry7b.md` |
| `st03/text` | `func_80100BF8` | 37 / 1132; 728/724 B | untried | Register/base reload and delay slots; extra argument to no-argument callee expressly refused 11-02. `hard-m7-stagesingle1.md` |
| `st05/text_8010C8A0` | `func_8010E73C` | 38 / 704; 540/552 B | untried | One-use wait-table address survives opaque rand calls; explicitly refused 11-03. `hard-m7-retry4a.md` |
| `st00/text_8010A9C8` | `func_8010C6B8` | 40 / 3943; 356/360 B | untried | Old closest form also uses volatile cursor; no no-call-pointer-only match is established. `hard-m7-retry7b.md` |
| `main/game_8002D004` | `func_8002D320` | 44 / 2025; 232/228 B | untried | Record address order/inlined-helper frame; prior register probes exhausted. `hard-m7-retry11b.md` |
| `main/game_8005ECE0` | `func_8006227C` | 53 / 4005; 248/236 B | untried | Loop/divide constant scheduling; goto retry already tried. `hard-m7-retry11b.md` |
| `main/game_8005ECE0` | `func_80062118` | 59 / 1295; 340/356 B | untried | Packet schedule/register assignment; no new ruling angle. `hard-m7-retry11b.md` |
| `main/game_8005ECE0` | `func_80062028` | 60 / 3495; 252/240 B | untried | Digit loop constant/frame schedule; goto/hoisting variants already tried. `hard-m7-retry11b.md` |
| `main/game_8002D004` | `func_8002EA50` | 67 / 2240; 1096/1088 B | untried | GTE register/stack schedule; prior forms exhausted. `hard-m7-retry11b.md` |
| `st19/text_8010F628` | `func_8010FCD4` | 72 / 4021; 384/436 B | untried | Parked constant plus uninitialized output in old closer form; no new defined match. `hard-m7-retry2a.md` |
| `main/game_8002D004` | `func_8002D50C` | 78 / 1884; 1176/1172 B | untried | Vector work-slot halves and setup; preserve defined output domain. `hard-m7-retry11b.md` |
| `main/game_8005ECE0` | `func_80061E0C` | 90 / 3661; 552/540 B | untried | Tag/store registers and entry pointer allocation; prior variants exhausted. `hard-m7-retry11b.md` |
| `main/game_8005ECE0` | `func_80061C50` | 96 / 5235; 412/444 B | untried | Register assignment/address folding; no new ruling angle. `hard-m7-retry11b.md` |
| `main/game_8002D004` | `func_8002F420` | 99 / 973; 1124/1124 B | untried | Array extern address generation and CSE; scalar indexing is not defined storage. `hard-m7-retry11b.md` |
| `st0b/text_80116A88` | `func_80117F30` | 100 / 3053; 1204/1228 B | untried | Graphics packet/OT scheduling; old search only yielded copy-local/device variants. `hard-m7-retry7b.md` |
| `st11/text_801041A4` | `func_80106E04` | 101 / 4669; 492/456 B | untried | Pitch packing and call setup; typed read/write sub-record already tried. `hard-m7-retry7b.md` |
| `main/game_8005ECE0` | `func_80061A2C` | 111 / 7778; 528/548 B | untried | Packet bases/frame; previous plain forms already tried. `hard-m7-retry11b.md` |
| `main/game_8002D004` | `func_8002E7A8` | 117 / 6820; 548/680 B | untried | Needs shared record-array representation work in eight files, outside the pool. `hard-m7-retry11b.md` |
| `main/game_8002D004` | `func_8002D9A0` | 125 / 7712; 824/740 B | untried | GTE register/scheduling differences; sixteen earlier forms logged. `hard-m7-retry11b.md` |
| `st08/text` | `func_801018CC` | 140 / 6696; 1720/1720 B | untried | Control-flow/register schedule remains far from original; prior attempts logged. `hard-m7-retry2a.md` |
| `st11/text_801041A4` | `func_80106964` | 142 / 9750; 832/716 B | untried | Attack-vector copies/call setup; semantic-scope/copy bridge forms already tried. `hard-m7-retry7b.md` |
| `main/game_8002D004` | `func_8002EE90` | 157 / 1433; 1304/1304 B | untried | Absolute scalar versus array addressing at fixed -G32; no compiler-setting change authorized. `hard-m7-retry11b.md` |
| `main/game_8002D004` | `func_8002E3D0` | 214 / 14197; 992/984 B | untried | Hoisted constants/register schedule; no new exact permitted form identified. `hard-m7-retry11b.md` |

No new ruling question. All non-pool source files, protected functions, compiler settings, claims and fixture registrations are untouched.
