# m7-codegen6 r1

The inputs are the ten rows of the `functriage4.tsv` census named in the brief. BASE is merge commit `bf9c074ba60581f3b2f547d04b654d5e8ba9a200` on swfix. The two-part branch screen found no source-file changes on decomp, lane3, lane4 or lane6 that met the brief's test. The swfix-only commits to st05 (`a0ae9795a`), st0a/st0b (`b98afa50f`) and st0d (`aefa66879`) predate the 2026-11-19 16:30 census screen.

## Linked comparisons

Stock and trial figures come from normal PS1 builds and the address-resolved `tools/diff.py --nonmatching` comparison. Lower score and fewer differing lines can rank variants differently. The last column gives built/expected bytes for the stated trial.

| Function | Census starting row | Stock differing lines | Measured form | Differing lines | Score | Bytes |
|---|---|---:|---|---:|---:|---:|
| `main:func_800329D4` | [retry38a](hard-m7-retry38a.md#farm-searches-and-linked-baselines) | 474 | Resolve first frame before second slot selection | 476 differing lines | 45,887 | 2004/1996 |
| `st00:func_80112568` | [stagerule1](hard-m7-stagerule1.md#census) | 26 | Bounded tables, guest RAM fallback, signed SVECTOR fields and tile-word copy | 45 differing lines | 2,500 | 384/372 |
| `st05:func_8011D1E0` | [remb7](hard-m7-remb7.md#id60-func_8011d1e0) | 73 | Use the named state-byte pair store | 73 differing lines | 2,210 | 920/928 |
| `st05:func_80125880` | [remb7](hard-m7-remb7.md#id74-func_80125880) | 75 | Bounded dispatch, hit-status word copy and named phase-byte address | 59 differing lines | 1,659 | 980/980 |
| `st0a:func_80110AC4` | [retry38a](hard-m7-retry38a.md#farm-searches-and-linked-baselines) | 164 | Signed SVECTOR fields, sized table and local u16 row counter | 132 differing lines | 5,422 | 684/668 |
| `st0b:func_801102A4` | [retry38a](hard-m7-retry38a.md#farm-searches-and-linked-baselines) | 164 | Signed SVECTOR fields, sized table and local u16 row counter | 132 differing lines | 5,422 | 684/668 |
| `st0b:func_80115BCC` | [cgen1f](hard-m7-cgen1f.md#m7-cgen1f-r1-lane4-codegen-census-retries-with-the-farm-permuter) | 118 | Extract coordinate halves from their declared words | 118 differing lines | 11,239 | 484/660 |
| `st0d:func_80108040` | [retry39a](hard-m7-retry39a.md#open-branch-exclusions) | 200 | Write a defined fourth camera word | 200 differing lines | 12,930 | 1000/1064 |
| `st0d:Stg_draw_slot_pair_spiral` | [solsw63](hard-m7-solsw63.md#priority-screen) | 128 | Initialize the vector and pack X/Y as values | 129 differing lines | 13,019 | 600/620 |
| `st0d:func_8010B6E8` | [solsw63](hard-m7-solsw63.md#priority-screen) | 82 | Initialize the vector and pack X/Y as values | 80 differing lines | 6,577 | 684/660 |

## Scalar extern

The linked main ELF gives `D_800988FC` one 4-byte scalar word and `D_800BE6D8` 1,024 bytes (256 words). The st00 ELF gives `D_8011C918` 16 bytes. Filling in those array extents alone yielded 26 differing lines (score 1,092, 376/372 B). That trial still directly indexes the arrays with the full queue count and record byte. The fixture drives negative counts, `0x7FFF`, the last PS1 RAM word via count `0x50649`, and table indices beyond 15.

The checked trial uses an extent-guarded array access and guest RAM translation for the out-of-table paths. It uses packed constants for the original vector's defined coordinates and retains the FUNCTIONAL body's zero for the unused high half of the second word. A temporary per-file `absolute_externs: [D_800988FC]` override produced the same 49 lines, score 3,462 and 360/372 B. The object already uses two HI16/LO16 pairs for the count symbol under this overlay's `-G0` compile. They stayed at offsets 0xF00/0xF04 and 0xF2C/0xF30 with the override. The same override has a purpose in the main unit's `-G32` appender build, documented in [the compiler rulings](../compiler.md). The earlier scalar-as-array declaration would misstate the count object's extent.

The packed-constant and signed-vector trials each passed the targeted PC fixture `pc_functest --only st00_func_80112568` with 48 checks. Using signed vector fields for the first packed word improved the linked result to 45 lines. Selecting a pointer before the bounds-checked load or store gave 59 lines with packed constants and 51 with the vector. The trials and compiler override were reverted after measurement. The linked difference keeps the row FUNCTIONAL.

## Farm searches

| Function | Job | Seed | Raw score, seed to best | Iterations | Exit |
|---|---|---|---|---:|---|
| `st0a:func_80110AC4` | `oa6qvwpa` | Signed SVECTOR fields | 6,420 → 4,435 | 59,904 | 124 at the 600 s search cap, output collected |
| `st05:func_80125880` | `oao26i3k` | Bounded dispatch and hit-status word copy | 1,780 → 1,345 | 56,475 | 124 at the 600 s search cap, output collected |
| `st05:func_8011D1E0` | `ob1u2pti` | Named state-byte pair store | 1,645 → 1,355 | 42,222 | 124 at the 420 s search cap, output collected |

The scheduler placed all three eight-core searches on big-box.

The ring result reused an unused parameter as a 16-bit row index and inserted cancelling angle updates. A local `u16` index captured the useful change. With the true 24-row declaration, both linked overlays measured 132 differing lines. Reusing the parameter without the cancelling updates gave the same linked measurement. The shared ring fixture exercised both local-counter candidates in one run and passed all 561 checks.

The st05 hit result retained the phase-byte address, reloaded cooldown for the nonzero path and held a byte view of the record across calls. The phase-byte address alone improved the bounded seed from 67 to 59 linked differing lines and passed all 9,073 targeted fixture checks. Adding the cooldown reload lowered the score to 1,459 but increased the linked difference to 72 lines. Adding the record byte view yielded 75 lines (score 1,569).

The best raw angle result recomputed `angle - heading` inside the conditional expression. In the original source that form lowered the linked score to 1,955 but raised the differing-line count from 73 to 79 (916/928 B). Spelling the magnitude with `abs` gave 84 lines (score 2,945, 900/928 B). Other low-score outputs read locals whose initializers were bypassed by switch entry.

## Remaining code generation gaps

- The two ring tables occupy 192 bytes each, from `0x80116420` to `0x801164E0` and from `0x8011B668` to `0x8011B728`, respectively. The fixed 24-row loop traverses four signed halfwords per row. Bare signed SVECTOR fields gave 146 lines in each overlay (score 7,110). An unsigned delta and earlier Z packet store gave 144, the do-loop gave 164, narrowing the radial delta gave 163, and moving the Y calculation across cosine gave 153. The local counter leaves the rebuilt frame at 0x48 against the expected 0x58.
- The st05 angle branch still differs in wanted-angle allocation and tail sharing. Reusing the gap before adding the wrap step yielded 75 lines (score 2,795). The named byte-pair trial passed its fixture's 6,067 checks. The linked fragment at `D_80131A14` is 3 bytes, while the code walks 8-byte route records. The table's full extent and the layout of the state sub-record still need proof for promotion.
- In the st05 hit branch, using a byte copy for the loaded and stored word alone gave 64 differing lines (score 1,529, 972/980 B). The bounded dispatch trial uses three words backed by a 12-byte linked symbol. It keeps the signed sound phases as guest RAM reads and the cooldown index masked to 0–7 for the eight-entry halfword table. Using the named hit-status halves with bounded dispatch gave 82 lines (score 2,621). The bounded word-copy variant passed its fixture's 9,073 checks. The coordinate and rotation views still use the inherited layout.
- The st0b/st0d packet trials still differ in packet word construction and stores. The original st0d vector word carries an unwritten high half where the guarded implementation uses a defined value. The scene case likewise still differs with an explicit fourth word and cannot use an unset value as a matching device.
- The main pose target has a 0xC8 frame and the stock build has 0x20. Copying each loaded word in the field extractor gave 566 lines (2,452/1,996 B). Taking real packed-word snapshots from the two scratchpad copies gave 497 lines (1,732/1,996 B). In the original, the decoder interleaves source loads with writes where the scratchpad input and output overlap, so a whole-stream snapshot is a diagnostic trial.
