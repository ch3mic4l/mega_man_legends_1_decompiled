# hard.md continued: m7-farmhits25

(`docs/hard-*.md` continue `docs/hard.md` to stay under the 512 KB cap of `tools/check_hygiene.py`; this one continues
`docs/hard-m7-farmhits24.md`.)

## m7-farmhits25 (farmhits lane, r1): farm permuter on FUNCTIONAL near misses with no run logged

Scope: `src/ovl` FUNCTIONAL functions whose newest plain figure is 12 differing lines or fewer and whose hard-log rows mention no farm
permuter run. 49 candidates (a few names exist in two units); the others were skipped because the unmerged lane3 branch edits those functions (naming and
comment edits), so five got one 45 min farm permuter run each (`tools/permute_farm.py --time 45m`, from the best plain C). One matched; the rest are below.

| Function (unit) | State | Figure | Hard-log row |
|---|---|---|---|
| `func_8010B064` (st0c/text_80109B1C) | MATCHING | plain form was 11 differing lines; the permuter's hit is the `(char)` cast on the `f24` store with plain `Tri3` locals. r1 kept two store orders it explained only as "the original's" (case 1 `f14` last, case 2 `f18` mid-run); the r1fix review (P2) rejected that. r1fix (grid of orders, measured): case 1 matches with `f14` right after `f09`, before the size stores (the order of cases 0 and 3); case 2 matches with `f14` first (as cases 0 and 3) and the colour word `f18` followed by its `f26` (the pair of cases 1 and 3) after `f08`. Case 2 with `f14` and `f18` adjacent does not match (best 4 lines, score 80): `f18` has to follow `f08` or come later. No scheduling comment is left | `docs/hard-m7-devsweep2.md` (old row) |
| `func_80114E5C` (st0b/text_8010A110) | FUNCTIONAL | base 4 lines; the hit (score 0) has the swapped `packet[4]` / `packet[3]` store order of the existing FUNCTIONAL C plus two junk locals (`&r->f38`, `-0x3C`); a store order that nothing in the logic explains is a scheduling device, so it does not count | `docs/hard-m7-devsweep2.md` |
| `func_8011925C` (st1a/text_80117BCC) | FUNCTIONAL | base 12 lines, 188 vs 196 B, score 449; the hit (score 0) is the existing FUNCTIONAL C: `sub = (u8 *)h + 0x440` taken before the handler call and used after it only to land in a saved register (D7); the device-free form stays at 12 lines | `docs/hard-m7-devsweep3.md` |
| `func_80116A2C` (st05/text_80113E6C) | FUNCTIONAL | base 1 line (score 200); best of the 45 min run 115, no hit | `docs/hard-m7-devsweep2.md` |
| `func_801D8490` (support/text) | FUNCTIONAL | base 8 lines (score 250); best of the 45 min run 115, no hit | `docs/hard-m7-swfix15.md` |

### Not run: changed on the lane3 branch (re-queue after lane3 merges)

Newest plain figure in brackets: `func_8010B21C` (1), `func_8010C0F4` (1), `func_8010DD70` (1), `func_8010E234` (1), `func_80112C9C` (1),
`func_80112F34` (1), `func_80103810` (2), `func_8010B6D0` (2), `func_8012ABE0` (2), `func_801076F8` (3), `func_801128C4` (3),
`func_80103710` (4), `func_8010965C` (4), `func_8010D118` (4), `func_8010E278` (4), `func_8010B6D8` (5), `func_8010A9EC` (6),
`func_8011C260` (6), `func_801076F0` (8), `func_80118DC0` (8), and 9-12: `func_801003D8`, `func_8010693C`, `func_80106E4C`,
`func_80114DC4`, `func_8011BC80`, `func_80103858`, `func_80104344`, `func_80104364`, `func_8010CE38`, `func_80100B6C`, `func_80101218`,
`func_80101F5C`, `func_801028DC`, `func_801029CC`, `func_8010787C`, `func_80108F6C`, `func_8010B438`, `func_8010E03C`, `func_8010EB64`,
`func_800D8D14`, `func_80100694`, `func_80105DD8`, `func_80113460`.
