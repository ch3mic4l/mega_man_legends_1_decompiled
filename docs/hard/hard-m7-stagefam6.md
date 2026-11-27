# m7-stagefam6 r1: seven stage families (164, 188, 224, 280, 312, 348, 360)

Base: master merge `08edd00d7` on branch `farmhits`. Step 0 remeasured every member with `tools/diff.py --nonmatching`
and pooled the hard-document history of all members. Figures are differing lines (score), with size when it differs. A
zero only means the assembly matches; it says nothing about whether the C is acceptable.

| Family B | Members: baseline lines (score), size when different | Closest member | Earlier rounds | Decision |
|---|---|---|---|---|
| 164 | `st0a:func_801091F0` 15 (1040)<br>`st0b:func_8010AB6C` 0<br>`st0d:func_80109324` 0<br>`st17:func_801028D0` 0<br>`st17:func_80106848` 0 | the four zeroes | `hard-m7-devsweep2.md` (l. 455-460), `famport3`, `famport4`, `stageasm12/17/44/47/55/56`, `smallasm1`, `sw29`, `swfix27` | **Excluded.** The four zeroes need the unexplained store order (devsweep2). A store-order trial on st0a reached 0 only by the same device ordering. |
| 188 | `st07:Title_disable_scene_actors` 21 (2200)<br>`st07:Title_disable_scene_actors_b` 21 (2210) | both | `families2/10`, `smallasm1`, `stageasm20/29/46/51`, `sweep88`, `hard.md` | **In.** Signed-byte view: MATCH (below). |
| 224 | `st06:func_8011C0CC` 20<br>`st0b:func_8010F3B8` 20<br>`st10:func_8010A584` 24<br>`st17:func_801105F8` 20<br>`st19:func_80109A38` 31 (1353) | st06/st0b/st17 | `smallasm1`, `stageasm2/4/6/11/14/15/23/39/44/47/55/56`, `families15`, `famport1/3`, `sweep91` | **In.** One shared device-free form, plus a permuter run (below). |
| 280 | `st06:func_8010C0F4` 0 (10)<br>`st06:func_8010DD70` 0<br>`st06:func_8010E234` 0<br>`st06:func_80112F34` 0 | all zero | `devsweep2` (l. 353), `farmhits25`, `stageasm39/47` | **Excluded.** The zeroes use an overlap device marked "never promote". Its permuter run (farmhits25) stayed at 200 → 200. |
| 312 | `st00:func_8010D9A8` 73, 392/312 B<br>`st00:func_8010E6E0` 63 (4579), 392/312 B | both | `families3/10`, `stageasm19/47/48/50`, `smallasm2` | **In.** Removed the `seq_at` guard (below). |
| 348 | `st17:func_80115274` (135)<br>`st17:func_801153D0` (150) | both | `stageasm40/47/49`, `devsweep2/3` | **In.** Natural store order: MATCH (below). |
| 360 | `st00:func_8010C6B8` 74, 392/360 B<br>`st02:func_80102ADC` 71, 396/360 B | both | `families3`, `stageasm19/45/47/51`, `swfix14`, `farmhits24`, `smallasm2` | **In.** The 312 form (below). |

## Retry results

All trials used the normal overlay pipeline at -G0. No per-function flag was changed.

| Family | Result | Trials and disposition |
|---|---|---|
| 188 | **MATCHING**, both copies (`53e250d1c`, names `17c3b70c4`). | The five title-record flag bytes are cleared through a `(s8 *)D_800BBA90` view at constant offsets. The target keeps the mask -4 in a register (`li`/`and`), which gcc emits for a signed char; `u8` gives `andi 0xfc`. The old scalar-versus-array conflict with `func_801007E0` (the `hard.md` bullet, now removed) does not arise. The functest is kept. |
| 224 | Closer FUNCTIONAL on all five (`cac8ddf54`): **8 lines** on st06/st0b/st17/st19, 12 on st10 (4 of them are objdump naming `D_80114895`), all 224 B. | One body shared by all five copies: the index is initialised in the `for` header, the u/v words are built high to low, and the +0x18 store comes last. The only difference left is the s2/s3 allocation of the table index and the record pointer. st10/st17 now read [] arrays (no `PS1_P` on `PS1_A(tab)`); st19 drops the cross-object `D_80118045` alias. Farm permuter `y8ikh9nj` on `st0b:func_8010F3B8`, 30 min: 301,417 iterations; best score 40 from base 50, reached only through `idx++; idx--;` noise. **Rejected.** |
| 312 | Closer FUNCTIONAL on both (`d6f3749ed`): **31 lines, 316/312 B**, from 73/63 lines at 392 B. | `PS1_P_LOW` replaces the cursor-0 guard of `seq_at`: on the PC it maps address 0 to the bottom of the RAM image, and on the PS1 it is a plain cast. r2: the cursor stays the stored `u32` PS1 address; the step (`c + 4`) and the jump are adds on it and `PS1_P_LOW` only reads, so a KSEG1 cursor stays in KSEG1 (r1 rebuilt it from the host pointer as a KSEG0 address). Same 31 lines. The rest needs the counter's address held in a3, i.e. an early `&counter` local (the early-address device, 22 lines/312 B). That form is refused. Beyond 8 lines, so no permuter. Functests pass (4,558 checks each; r2 adds KSEG1 cursors, KSEG0-base 0x80000000 and cursor 0 through the match, and a mutant of the r1 rebuild, rejected in 241 cases). |
| 348 | **MATCHING**, both copies (`4f5479b32`, names `e4ddb3617`). | pos and fix get x, y, z and the two zero rotation axes in one chained assignment before the heading `rot.y`. The old body stored z, x, y only to steer the scheduler (D10). Functests kept. |
| 360 | Closer FUNCTIONAL on both: **39 lines, 356/360 B** (score 3658), st00 `04e726afa` from 74 lines, st02 `e7afa055e` from 71. | The same `PS1_P_LOW` form as 312, with the r2 address arithmetic on the stored cursor. st00's `seq_at` helper is removed. st02 keeps its file-scope `extern volatile u32` cursors, which its matching siblings need. The rest is the same early counter address plus a volatile cursor: 20 lines in `hard-m7-swfix14.md`, whose 20-minute permuter found only noise. Beyond 8 lines, so no new permuter. st02's functest passes (5,027 checks; r2 adds the same alias cases, the r1 rebuild mutant rejected in 243); st00's copy has no functest. |

## Remaining ranking

| Closest lines | Family B | Remaining copies / reason |
|---|---|---|
| 0 | 164 | Four device zeroes (store order); honest st0a 15 (1040). |
| 0 | 280 | Overlap-device zeroes; "never promote". |
| 8 | 224 | Four copies at 8, st10 at 12; s2/s3 allocation only; permuter searched (noise). |
| 31 | 312 | Both 31, 316/312 B; needs the early counter address. |
| 39 | 360 | Both 39, 356/360 B; device path 20 lines (swfix14). |

All five admitted families were reached. Two (188, 348) are MATCHING.

## Tooling notes

- The farm nodes have no `cpp-12`, and `configure.CPP` picked it up from the 26.04 host (`compile.sh` names it). Fixed by a scratch shim
  `mipsel-linux-gnu-cpp` → `/usr/bin/cpp-12` on `PATH` with `MML_CPP=mipsel-linux-gnu-cpp`. The first run (`y8f2vy5i`) failed this way.
