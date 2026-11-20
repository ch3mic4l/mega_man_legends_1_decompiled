# m7-gtevz1 GTE vertex-pad retries

The PC GTE now consumes two bytes for VZ0–VZ2, IR0–IR3, OTZ and SZ0–SZ3. The
[PSX-SPX GTE Registers table](https://psx-spx.consoledev.net/geometrytransformationenginegte/#gte-registers)
gives the sign- or zero-extended widths. The remaining word loads retain their
four-byte input. The GTE tests cover both a nonzero upper halfword and a
two-byte allocation whose end ASan can check. The five function fixtures
pre-fill the model stack with `0xA5` before the model's component stores.

| Function | Linked form tried | Result |
| --- | --- | --- |
| `func_8002466C` | Remove the vertex pad stores | 15 differing lines, 1,340/1,344 B, score 200. Register allocation still swaps the first copied U/V pair and the NCLIP triangle path is one instruction shorter. FUNCTIONAL. |
| `func_8002626C` | Remove the vertex pad stores and advance the index pointer after the three index reads | 17 differing lines. Residual register allocation and scheduling differences on the rendering paths. FUNCTIONAL. |
| `func_80029C18` | Write the component halfwords through a genuine halfword array and leave the pad slots alone | 218 differing lines, 1,408/1,344 B, score 14,760. Whole-word stack writes in the original also affect allocation and scheduling. FUNCTIONAL. |
| `func_8002D50C` | Remove the pad writes and keep the third vertex initialized on the line path | 71 differing lines, 1,180/1,172 B, score 1,178. RTPT transforms a third vertex on that path, so removing the component initialization would read indeterminate X/Y/Z. The existing zero model defines this input in C, while the original can see stack residue. FUNCTIONAL. |
| `Effect_draw_queued_billboard` | Remove the pads and use a typed GPU packet with a word color/command member and fixed-offset screen-word stores | MATCH, 968 B. The form that passed three member addresses to SWC2 emitted three extra address instructions (6 differing lines, 980/968 B, score 330). The raw cast over `r0` also matched and is refused by D16. |

All measurements are from linked PS1 candidates. The FUNCTIONAL rows still
use `INCLUDE_ASM` for the disc build. The queued billboard promotion uses its
C body in both builds.

The follow-up lint pass on `func_80029C18` replaced inherited signed shifts
of possibly negative coordinates in the function and in its model. The
measurements above describe the candidate before this follow-up.
