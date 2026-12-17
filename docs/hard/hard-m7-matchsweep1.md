# m7-matchsweep1: the 32 FUNCTIONAL bodies that already build byte-identical

Lane 6, 2026-11-18. Input: m7-cgenpat1's side finding (`docs/hard/hard-m7-cgenpat1.md`, "Side finding"): 32 FUNCTIONAL functions in its 64
files whose `-DNON_MATCHING` body builds with 0 differing lines. Every one was re-measured at this task's base (57f97b2ea):
`tools/diff.py FUNC --unit UNIT --nonmatching` prints MATCH for all 32. Each body was then read and run through `tools/devicelint.py`
(a scratch copy of the tree with the 31 wrappers removed, `--tree`), and classified by the rulings in `docs/lane-rules-functions.md`.

## Result

| Kind | Functions | Bytes | Done |
|---|---|---|---|
| plain (no device) | 1 | 324 | st1d `func_8010ADCC` MATCHING (functest retired), naming pass |
| allowed device only (FAKEMATCH class), functest registered | 1 | 232 | main `func_80035508` FAKEMATCH(frame-pad), functest kept |
| allowed device only, but formlint finds a plainer form | 2 | 468 | st0e `func_8010645C` (D7) and st17 `func_8010B458` (D7): promoted, then reverted to FUNCTIONAL (**question 2**) |
| allowed device only, no functest | 1 | 628 | st13 `func_80107640` stays FUNCTIONAL: a FAKEMATCH needs a registered functest (found work below) |
| refused form | 26 | 10,556 | table below; no code change |
| skipped (another branch changed it) | 1 | 408 | st0e `Stg_actor_variant_init` (farmhits / lane1 changed its lines) |

The plain one was demoted on 2026-11-04 (f9d6305fc) only for its cast word store at +0x15C; that site has since become the allowed
`STG_SET_SCALEZ_COLOUR` macro (user 2026-11-07), and nothing else in it is a device (devicelint 0, formlint one NEEDED already
commented), so the body went back to MATCHING unchanged.

## Full linked check of the measured bodies (m7-matchsweep1fix r1)

The `tools/diff.py --nonmatching` figures above compile one scratch object. To prove the bodies in the linked build, each FUNCTIONAL
body was switched on in place (its `#ifdef NON_MATCHING` made `#if 1`, uncommitted, at 219ebb09e / d43c85ca6, which have the same
game C) and the whole `make check` was run; the configuration was then dropped (`git checkout -- src`). One configuration held all of
them: no two bodies needed separate builds.

| Configuration | Bodies linked (29, in 19 files) | `make check` |
|---|---|---|
| A | main `func_8002DD1C`, `func_80037CD8`; st05 `func_80116668`, `func_80117380`, `func_8011ADB4`, `func_8012B948` (with its `#ifdef NON_MATCHING` declaration block for `D_800C1BA0` switched on as well); st06 `Stg_linked_slot_create`; st08 `func_80107C70`; st09 `func_80112E7C`, `func_801131FC`; st0c `Stg_entry_setup`; st0d `func_80109944`, `func_8010BB48`; st0e `func_80103710`, `func_80106380`, `func_8010645C`; st13 `func_80105A5C`, `func_80105F14`, `func_80107640`, `func_801102D4`; st14 `Stg_actor_variant_init`, `func_8010A02C`; st17 `func_80109A58`, `func_80109D18`, `func_8010B458`, `func_8010F600`; st19 `func_801039B8`; st1d `func_80100720`; support `func_801D9388` | green, rc=0: `make check: all 251 files byte-identical (EXEs, payloads, archives)`, `verify: build/us/MML.bin matches SLUS-00603 (BIN and track 1 SHA-1)`, shift census 4,523 sites all acknowledged |
| (committed tip) | st1d `func_8010ADCC` (MATCHING) and main `func_80035508` (FAKEMATCH) are C in the committed build | green (the r1 report's `make check`) |

Exception: st0e `Stg_actor_variant_init` (408 B) was not linked: it is the skipped body (another branch changed its lines), so it has
only its `--nonmatching` figure. Every other body of the 32 passed the full check; none leaves the byte-identical list.

## Refused forms (stay FUNCTIONAL)

"UB class" means a form the FAKEMATCH ruling (user 2026-11-16) excludes from FAKEMATCH, so it can never leave FUNCTIONAL as it is.

| Function | Bytes | Form | Ruling | Waits on |
|---|---|---|---|---|
| main `func_8002DD1C` | 76 | two words copied through a local pair to a stack struct, then bytewise | 11-02 (mainrule1: local-pair copy refused) | nothing open |
| main `func_80037CD8` | 648 | in-loop `roff = rec * 12` scheduling temp (+ unused `pad`, frame-pad) | 11-02 / 11-11 Frame R3 | nothing open |
| st05 `func_80116668` | 256 | whole `StgPos` copy to +0x364 through a view | 11-10 (until the per-kind record types) | post-1.0 per-kind types |
| st08 `func_80107C70` | 256 | whole `StgPos` copy to +0x364 through a view; a cast `s16` store at +0x34C | 11-10 | post-1.0 per-kind types |
| st05 `func_80117380` | 272 | cast word store at +0x15C (D14) and four cast wide stores (D16: +0x36C, +0x44, +0x48, +0xA) | 11-04 / 11-08, UB class | macro rewrite (found work) |
| st05 `func_8011ADB4` | 492 | four cast wide stores (D16: +0x64, +0xA x3); raw `(u8 *)obj + 0x440` pointer across calls (D7) | 11-08, UB class | macro rewrite (found work) |
| st0d `func_80109944` | 244 | cast word store at +0x15C (D14) and eight cast wide stores (D16) | 11-04 / 11-08, UB class | macro rewrite (found work) |
| st19 `func_801039B8` | 388 | four cast wide stores (D16: +0x64, +0x74, +0x2C8, +0x2CC) | 11-08, UB class | macro rewrite (found work) |
| st17 `func_80109A58` | 588 | cast word store at +0x15C (D14); the scene record's address held across calls (addr-across-call); raw +0x4E0 cursor passed to several calls (D7) | 11-04, UB class | macro rewrite, then FAKEMATCH(addr-across-call, D7) |
| st17 `func_80109D18` | 324 | cast word store at +0x15C (D14); +0x4E0 cursor view across calls (D7) | 11-04, UB class | macro rewrite, then FAKEMATCH(D7) |
| st14 `Stg_actor_variant_init` | 408 | cast word store at +0x15C (D14), three D16 stores, +0x348 block pointer across calls (D7) | 11-04 / 11-08, UB class | macro rewrite, then FAKEMATCH(D7) |
| st0e `func_80106380` | 220 | cast halfword store over f108/f109 (D16); raw +0xCC pointer across a call (D7) | 11-08, UB class | macro rewrite, then FAKEMATCH(D7) |
| st0e `func_80103710` | 268 | the mode test reads f08..f0B as one word through a cast (cast-read) | 11-03, UB class | nothing open |
| st14 `func_8010A02C` | 268 | the same cast word read (F301 family) | 11-03, UB class | nothing open |
| st09 `func_80112E7C` | 628 | halfword stores at +0x90/+0x92/+0x94 that write parts of the two declared `s32` fields f90/f94 through narrower casts (a partial-field cast store, not D16, which is a store wider than its field) | demoted for exactly this form: `docs/hard/hard-m7-fakematch4.md` row st05 `func_80121D68` ("as st00 `func_8010F674`"), which st09's row copies; UB class | nothing open |
| st17 `func_8010F600` | 292 | a word store over m[2][2] and the MATRIX padding (and four D16 stores in the identity matrix) | 11-10 (MATRIX padding refused) | nothing open |
| st0d `func_8010BB48` | 264 | the `StgPos` read as two words through `(u32 *)&p` (cast-read) carried across a store (D15) | 11-02 / 11-08, UB class | nothing open |
| st05 `func_8012B948` | 204 | the measured body has three refused forms: the extern `D_800C1BA0` into the middle of a Row16 element of `D_800C1B98` (D8); `unused[2]`, a frame pad justified by st03 `func_80110148`, a sibling in another overlay; and the halfword fields +0x48/+0x4A read as one word through `*(u32 *)((u8 *)rec + 0x48)` (cast-read). (The alternative form `Score_records[index * 3].zero` indexes past `Rec16[15]`: bound-overrun; it belongs to that form, not to the measured body.) | 10-28 (D8); 11-07 frame-sibling ruling (a sibling in the same source file only); 11-03 cast-read, UB class (11-16) | nothing open |
| st06 `Stg_linked_slot_create` | 276 | narrow local copies of word parameters before func_80031418 | 11-01 (narrow copy) / 11-04 (narrow param) | nothing open |
| support `func_801D9388` | 380 | `D_801DC29A` stored as `D_801DC212[0x44]` (a 2-byte object indexed past its extent: bound-overrun); also carry temp `selection` and the parked `scale` (both FAKEMATCH classes) | 11-01 / 11-04 (earlyload1 names this function) | nothing open |
| st09 `func_801131FC` | 660 | an if/else whose two arms are the same statements (D12) | 11-02 | nothing open |
| st13 `func_801102D4` | 264 | the same (D12) | 11-02 | nothing open |
| st13 `func_80105A5C` | 1,084 | narrow copy `w2` for a halfword store (+ frame-pad, addr-across-call, D7) | 11-01 | nothing open |
| st13 `func_80105F14` | 820 | `*(s8 *)&obj->f0E` signed view read and store at the field's own offset (+ raw +0x2C pointer, D7; `fix_x` carry temp) | 11-11 Small Q4 (a cast at a real field's own offset chosen for codegen) | nothing open |
| st1d `func_80100720` | 512 | `*(s8 *)&h->f0E = -1` to share the -1 register with f0D (the plain `h->f0E = 0xFF`: 11 differing lines, measured) | 11-11 Small Q4 | nothing open |
| st0c `Stg_entry_setup` | 464 | `rect_off` reused for the entry word (devsweep2 r2 kept it as a device); unused `entry` (frame-pad); `pl` taken mid-function across `Sce_flag_test` (D7) | devsweep2 r2 | **question 1** |

## Question for the orchestrator

1. st0c `Stg_entry_setup` (464 B): its three forms are an unused local `entry` (FAKEMATCH class frame-pad), the player pointer taken
   after the +0x48 store and held across `Sce_flag_test` (class D7), and `rect_off` reused for the entry word once the corners are
   read. m7-devsweep2 r2 kept the reuse as a device, but the 11-02 mainrule1 ruling allows reusing a local for a second value when
   the first is fully used before the reassignment (here the reassignment `rect_off = STAGE_RECT_WORD(rect_off)` is the last read of the
   offset). If the reuse is allowed, it can go FAKEMATCH(frame-pad, D7) with its functest `st0c_Stg_entry_setup`, unchanged. Not done here.
2. st0e `func_8010645C` (268 B; the raw +0xCC block pointer, whose +0x20 is fEC, held across func_8004B414 and func_80048E6C) and
   st17 `func_8010B458` (200 B; the f4E0 `StgTabRec` view held across func_8001D854 and func_8005D4E8) carry only class D7, build
   byte-identical and have registered functests. Promoted as FAKEMATCH(D7) (181c9f02c, 43a1b7ccf), then `tools/formlint.py --range`
   printed PLAIN MATCHES in both (`func_8010645C`: `saved_f54` u16 -> u32, a removable `(s16)`; `func_8010B458`: a removable `(u8)`).
   Applying them edits the body, which the FAKEMATCH rule forbids; m7-retry36a met the same conflict on `func_8010B458` and its fix
   (cbf58b12a, review accepted) put it back to FUNCTIONAL, while m7-fakematch4 kept such casts in its FAKEMATCH bodies. Both promotions are
   reverted (git revert) to follow the later precedent. Choices: (a) FAKEMATCH with the formlint findings left (fakematch4's reading);
   (b) apply the plain forms to the FUNCTIONAL body first (still byte-identical), then promote; (c) leave them FUNCTIONAL.

## Found work

- **Pair-macro rewrite of 8 FUNCTIONAL bodies** (st05 `func_80117380`, `func_8011ADB4`, st0d `func_80109944`, st19 `func_801039B8`,
  st17 `func_80109A58`, `func_80109D18`, st14 `Stg_actor_variant_init`, st0e `func_80106380`; 2,936 B): their only UB-class forms are
  D14/D16 sites that `devicelint --classify` maps to the approved macros (`STG_SET_SCALEZ_COLOUR`, `STG_SET_HALF_PAIR`, `STG_SET_BYTE_PAIR`,
  `STG_SET_BYTE_QUAD`, `STG_SET_HALF_BYTE_BYTE`). After the rewrite (if still byte-identical) st19 `func_801039B8` may be plain; the
  others keep D7 / addr-across-call devices (FAKEMATCH) or need their raw `u8 *` views typed first.
- **A functest for st13 `func_80107640`** (628 B): its devices are the real member `&rec->f2C` held across up to five calls (D7; R2
  covers one) and the player pointer across calls (addr-across-call), both FAKEMATCH classes; with a registered functest it can go
  FAKEMATCH(D7, addr-across-call) unchanged.
