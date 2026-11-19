# m7-ubmisc1 r1: census MATCH rows held by the smaller UB classes (lane6)

Base `43c6db655` (master merged). Pool: the ten `docs/hard-m7-functriage4.md` rows (farmhits census, "UB or excluded access
forms") whose recorded MATCH body is held by unset-local, bound-overrun, incompatible-call, overlap or unprototyped-args.
Branch-change test per file (`git diff master <b>` non-empty and `git log --no-merges master..<b>` lists a commit; decomp, lane3,
lane4, swfix; lane1 has no branch).

| unit | function | B | class | result | evidence / reason |
| --- | --- | ---: | --- | --- | --- |
| st1a | `func_80103CB8` | 532 | overlap | MATCHING (`177275114`) | The whole `StgPos` copy is defined for every game input: the effect is a 0x48-byte record of the pool at `D_800A3B40` (`func_80031618`), the owner `f24` a 0x5A4-byte record of the pool at `D_800C3580` (`func_8003187C` releases it in case 2), two distinct arrays (0x800A3B40..0x800A4D40 and from 0x800C3580), so source and destination never overlap. The functest's two partial-overlap placements (UB inputs, no game input) are dropped; allocator-full, separate and exact-alias rows kept. diff.py linked MATCH; functest PASS 238,356 checks. |
| st05 | `func_8012BD2C` | 584 | bound-overrun | MATCHING (`f6ff721ba`) | Count read as `D_800C1B94[f0F * 3].zero`: the real table is `Rec16 D_800C1B94[15]` (main `func_80064060` fills exactly 15 records and `func_800176A4(..., 0xF)` copies them), five groups of three. f0F comes only from `D_801378BD`'s rows (four 5-byte rows from `D_801378BC`: entries 0, 1, 2, then 0xFF), so f0F is 0..2 and `f0F * 3 <= 6`. +0x48 is `St05TrialRec.timer` (u32, record-kinds form 2; m7-union1 R1). diff.py linked MATCH; functest PASS 24,654 checks (f0F 0..2 where the counts are read; the f0F decoy keeps 0..2); mutant `f0F * 3 + 1` FAIL 384. |
| st05 | `func_8012BF74` | 640 | bound-overrun | MATCHING (`f6ff721ba`) | Same table and kind; `D_801379E4` has three rows (`St05Row`, 0x34 each), consistent with f0F 0..2. diff.py linked MATCH; functest PASS 1,123,647 checks (entry indexes 0..2); mutant `timer >` FAIL 15,984. |
| st05 | `func_8012C6A0` | 400 | bound-overrun | MATCHING (`f6ff721ba`) | Same table (`D_800C1B94[f0F * 3].zero`, read and stored). diff.py linked MATCH; functest PASS 42,880 checks (f0F 0, 1, 2, 4 for this function; the shared `func_8012C344` run unchanged); mutant `count <= 3` FAIL 128. |
| main | `func_80057A24` | 112 | incompatible-call | FUNCTIONAL | Measured with the shared `void func_8001DA8C(u32)` and the plain `slot->stack2[slot->hC0++]` push: five forms (plain; a `u8` selector reload after the call; a `next` local; the depth split into read/store; the table read as `*(D_8008CBA4 + sel)`) all 4 lines, 116 / 112 B, score 175: the table word goes to v0 and `li v0,1` follows, where the original loads into v1 and puts `li v0,1` in the load slot. Only a non-void callee type gives that (calleetype1: 0 reads of its result over 591 calls). No permuter run (earlier runs: retry33a, retry34d). |
| st02 | `func_80103704` | 132 | unprototyped-args | FUNCTIONAL (triage, no form measured) | The callee `func_8002F9C4(u8 *rec, u8 *key)` overwrites a2 itself (`func_8002FA38(rec, ENTRY_TABLE_STAGE, key)`), so it consumes two arguments. Of the 406 asm files that call it, only st02's passes a2 = 0 (`addu a2,zero,zero` in the delay slot); the others pass two. A shared three-parameter declaration would make the other callers' calls incompatible, and an extra argument through any declaration is refused (11-02). No defined declaration gives the third argument. |
| main | `Moji_cmd_A5_aim_camera` | 528 | unset-local | FUNCTIONAL | The unset `look[3]` is one device; the body also needs the dead store `distance = (yaw = ...)`, which is no allowed FAKEMATCH class. Measured: `yaw = X & 0xFFFF; distance = yaw;` (the 11-02 local reuse) 59 lines, 536 / 528 B, score 1308. Without a defined form for the yaw, proving the fourth camera word (Camera_move_start's 16-byte copy to camera block +0x88, word +0x94) is never read would not promote it; not hunted. |
| st05 | `func_80101420` | 712 | unset-local | FUNCTIONAL (census question 5) | Besides the residue word (`func_80039C54` copies 16 bytes to `D_800A39C0`; a reader of +0xC was not found by symbol, base-register reads not hunted), the MATCH body uses the pad-prefixed views `PlSavedMotionArr` / `StgMotionArr` for `func_80030150`'s indexed arguments and an interior pointer `&PL->f09` stepped back by 9. Needs a layout not yet established (PL_WORK's `savedFix`/`savedPos` and `fix`/`pos` as arrays or a union), so not forced. |
| st05 | `func_8011CC64` | 440 | unset-local | excluded: branch-changed | `src/ovl/st05/text_8011A194.c` changed by swfix (5 commits in `master..swfix`). |
| support | `func_801D9388` | 380 | bound-overrun | excluded: not-functional | Already FAKEMATCH on BASE (`FAKEMATCH(parked-const, carry-temp, F1, edited body)`); `src/ovl/support/text.c` is also changed by lane3 (`d1fc9abf0`). |

## Census question 5 (layouts not established)

- st05 `func_80101420`: PL_WORK's saved and current motion (`savedFix` +0x428 / `savedPos` +0x438, `fix` / `pos` in the motion head)
  as arrays that `func_80030150(s32 *fix, s16 *pos)` may index [0..2]. Today `PlSavedMotionArr` (`u8 pad0[0x428]`) and `StgMotionArr`
  (`u8 pad0[0x14]`) are pad-prefixed views, refused in matching C. A union of the `StgPos32` / `s32[3]` spellings in PL_WORK (and the
  stage record's motion block) is the likely form; it is struct work across many units, not forced here.

## Found work

- st05 `func_8012C344` (same file, not in this pool) reads the same count through the `D_800C1BA0` view; the `D_800C1B94[f0F * 3]`
  form and the f0F 0..2 domain established here may promote it the same way (its functest run shares `st05_func_8012C6A0.c`).
