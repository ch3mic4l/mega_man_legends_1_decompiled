# m7-demote3 r1: st00 +0x4E0 raw pointers, rand() cast-store sites

Continues `docs/hard/hard-m7-demote2.md`. A demotion of this kind keeps the C as the PC body and needs no new functest (user 2026-10-25);
its byte identity at commit `6011cbf0b` is the equivalence proof.

## Demoted to FUNCTIONAL

| Unit | Function | Refused form | Honest form tried | Result |
|---|---|---|---|---|
| st03/forest_script_dialog | `func_8010A788` | cast halfword store of `rand()` at +0x34A over the bytes `sub.f2` / `sub.cnt` | `rec->sub.f2 = rand();` | 1 differing line, sb vs sh, same size |
| st03/talk_npcs | `func_8010C7E8` | same | same | same |
| st03/forest_dialog_lead | `func_8010D268` | same | same | same |
| st03/forest_dialog_lead | `func_8010DAE8` | same | same | same |
| st13/text_80104F90 | `func_8010EFD4` | same | same | same |
| st09/text_80115014 | `func_80115A0C` | cast halfword store of `rand()` at +0xCE over the upper half of `s32 fCC` | no halfword field exists (`fCC` is a shared word) | not tried: no field |

No permuter run: the miss is the store width itself (one `sb` against the target's `sh`), not register or order noise.

Open question (report): the +0x34A halfword is read as a halfword in st03 (`*(u16 *)&sub->f2 & 0x1FF`, `& 0xF`). A view with `u16` at +2 matches (measured on `func_8010A788`) but
is an overlapping view over the named bytes, which the rulings do not cover, so it was not committed.

## Kept MATCHING, for the record

The seven st00 `g` functions: typed `StgLiftSub` (extended; +0x4E0..+0x51F, a file-local view because other overlays view `StgRec.f4E0` differently), `make check` green.
`func_8010FE24` (`fBE`), `func_80111D54` (`StgDrift.f2`), `func_8010C880` (`StgSubWords.f16`).
