# m7-smallasm1 r1: overlay asm functions under 300 B (coder2, 2026-10-27)

Two of the 78 listed functions became MATCHING (`func_80100ACC` st17, `func_8011C790` st1a); `func_80101DFC` st1d matched only with a D7 device and went back to ASM (r3, see below). The other 72 were triaged
against their recorded blockers in `docs/hard*.md` and the swarm logs; each is below with the reason it was not retried (a retry needs a
pointer/struct-shape blocker that D7 or a real type now allows, or no figure at all). Entries "left for" another lane were skipped on purpose.

## Forms that matched

- **Typed pointer to a record member** (`func_80100ACC`): `u16 *grp = &obj->f328;` reaches two fields through one named pointer.
- **Typed sub-record pointer taken after a call** (`func_8011C790`): `sub = (StgSub440 *)((u8 *)rec + 0x440); /* PS1-layout */` assigned after the
  dispatch call and used for four fields (`f98/f9A/f9B/f9C`). cc1 then hoists `addiu s1,s0,0x440` into the `blez` delay slot as the target does;
  taken before the call it is parked in a saved register and the frame differs. `StgSub440` gained `f9C`.

## Skipped: device needed (the recorded form is a D7 device)

| Function | Unit | Recorded blocker |
|---|---|---|
| `func_80100A7C` | st1e | mask kept in a local |
| `func_80100AE8` | st1e | constant 0x4210 parked in a local |
| `func_80100E5C` | st1e | constant 0x02000000 parked in a local |
| `func_80100ED0`, `func_80101810` | st1e/st17 | `new_var` parking |
| `func_80100D84` | st1e | write-only `StgPos` pad |
| `func_80101CE8` | st18 | padding words |
| `func_8010402C` | st0e | 26 differing lines |
| `func_80102104` | st0e | the honest form matches but ends with a call through a table handler; backed out pending a ruling |
| `func_801067CC`, `func_8010E248`, `func_8010C39C`, `func_8010E470`, `func_8011061C`, `func_8011070C` | various | `do { } while (0)` or `volatile` to schedule |
| `func_8010A7E4` | st1d | constant or `new_var` |
| `func_8010B68C` | st17 | constant -8 in a local, cursor view, in-test increment (2 lines differ) |
| `func_80110630` | st19 | uninitialised `new_var` read (UB, FUNCTIONAL only) |
| `func_80111458` | st19 | 11 lines; the `f10` read needs a word view at +0x10 |
| `func_80111B1C` | st19 | scheduling devices, 21 lines |
| `func_80114A14` | st0b | 9 lines plain; farm permuter best 110 only by storing `f40` twice |
| `func_80114BC8` | st13 | hoisted halfword, 14 lines |
| `func_80114DAC` | st13 | parked temporaries |
| `func_8011696C`, `func_80118578` | st1a/st19 | constant in a local |
| `func_80117B0C` | st1a | UB cast call |
| `func_80119B78` | st1a | permuter best 60 is a device |
| `func_801254E8`, `func_80129714` | st05/st1a | parked constants |
| `func_80125F34` | st05 | 30 min farm permuter, no hit |
| `func_8012B948` | st1a | pad local; declaration conflicts with `func_8005C224` |
| `func_801071D0` | st0b | UB: 5th stack argument and untouched `a3`; best 196-216 B |
| `func_8010CF78` | st17 | frame shape |
| `func_801091F0` | st13 | FUNCTIONAL kept: early read/address plus store order |

## Skipped: families, shared figures and symbol problems

| Function(s) | Reason |
|---|---|
| `func_80106FCC`, `func_80107024`, `func_80108690`, `func_801086E8` | 88 B family, 8 lines, score 140; same figure as the family rows; MATCHING in m7-famport3 (see hard-m7-famport3.md) |
| `func_801083B4`/`func_8010840C`, `func_8010B710`/`func_8010B768` | 88 B pairs, same family figure; st0c/st10/st11 copies MATCHING in m7-famport3 (see hard-m7-famport3.md) |
| `func_80105D28`, `func_8010E2D4`, `func_801292AC` | 248 B x 3: 42 lines, score 3228 |
| `func_8010C7F4` | 200 B x 6 family |
| `func_8010C8BC`, `func_801040F4`, `func_8010AA10`, `func_8010E30C` | 236 B x 6 colour-fade family |
| `func_80109A38`, `func_8010A584`, `func_8010F3B8`, `func_801105F8`, `func_8011C0CC`, `func_80113324` | textured-quad family (23 lines, score 990; `func_80113324` 36 lines plain, permuter best 480) |
| `func_8010B444`, `func_801083C4`, `func_801080E8`, `func_80106D00` | 260 B x 4: 6 lines, score 30, only with a device |
| `func_80109F78`, `func_8010A948`, `func_8010EB88` | st13 `func_8010E244` family, 26 lines (`func_8010E244` stays FUNCTIONAL) |
| `func_8010A040`, `func_8010EC50` | `Ffae2abc5` family |
| `func_8010D928` | st13: the symbol split cuts the function in two; a splat fix has to come first |
| `func_8010D984`, `func_8010D9F8` | `D9F8` is the tail fragment of the previous function; merged, m2c fails |
| `func_80110090`, `func_8010B988`, `func_8010EA34` | the name exists in two units; left alone |
| `func_80118270`, `func_801129D4` | left for coder3 |

## Back to ASM after review (r3)

| Function | Unit | Figure | Why it stays ASM |
|---|---|---|---|
| `func_80101DFC` | st1d | `cfg = rec + 0x3E0` computed after `func_800322A8` in the else arm, 0xFF store as a direct `0x43A` byte store: 14 lines differ, 248 vs 268 B | the target holds the config address in s1 across the call. Matching needs `cfg` before the call: one field (`f5A`) is stored through it on three paths, so it is the D7 early-address device (2+ distinct fields are not reached) |
