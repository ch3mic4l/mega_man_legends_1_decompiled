# Hard log: m7-ps1split1 (the ps1-split FAKEMATCH class, R1/R2)

Task `mml-m7-ps1split1-r2` (lane3, 2026-11-19), BASE f769506e4. One row per pool row reached or still FUNCTIONAL; busy-file and
not-FUNCTIONAL rows are in the report's exclusions. Figure = `tools/diff.py` at the tip (MATCH = byte-identical), else the triage4
figure (`functriage4.tsv`, 2026-11-19) for a row not reached. Macros: `include/ps1ops.h` (`ps1-split macros:` registry), `PS1_RESIDUE`
(`include/ps1ptr.h`).

| function | bytes | result | figure | macro / reason |
|---|---|---|---|---|
| `main:func_8002DD1C` | 76 | not reached | MATCH (linked) (triage4) | not reached in the time box; triage4: The exact local pair copy reads an incompatible Bytes8 aggregate. Copy scheduling has its own refusal. |
| `st00:func_80112F70` | 160 | not reached | MATCH (triage4) | not reached in the time box; triage4: The exact store covers the declared MATRIX padding. The 11-10 refusal stands. |
| `st0b:func_8010179C` | 200 | FUNCTIONAL (kept) | MATCH (historical) (triage4) | f24 is a real u32 field: the +0x24 read is the alias-class cast (Small Q4), not an access-width form a split macro covers |
| `st05:func_8012B948` | 204 | FUNCTIONAL (kept) | MATCH (triage4) | the matching form reads through the mid-record extern D_800C1BA0 (D8) or indexes past Rec16[15]: scalar-extern / bound-overrun (R3, still refused) |
| `st13:func_8010103C` | 248 | FAKEMATCH(ps1-split) | MATCH; functest PASS 20,608 checks | StgRec f4F4 (stored-lane [sym]), PS1_GET_WORD_HI_S16, STG_SET_HALF_PAIR_WORD, PS1_OR_HALF_PAIR_WORD (since m7-ps1split1fix r1: PS1_OR_WORD_VIA on the declared f4F4, review finding 1); ps1-split, D7 |
| `st14:func_8010BCD8` | 248 | FAKEMATCH(ps1-split) | MATCH; functest PASS 41,400 checks | STG_SET_HALF_PAIR, PS1_OR_HALF_PAIR_WORD, PS1_GET_WORD_HI_S16; classes ps1-split, D7 |
| `st0e:func_80100BAC` | 252 | FUNCTIONAL (kept) | MATCH (triage4) | the 0x18-entry 0x4210 loop from +0x186 runs past f180[11]: bound-overrun (R3, still refused); the +0x15C/+0x22E stores alone would split |
| `st14:func_8010E0B0` | 252 | FUNCTIONAL (kept) | MATCH (triage4) | st0e func_80100BAC's twin: the same f180[11] bound-overrun (R3, still refused) |
| `st15:func_801003A0` | 256 | not reached | 17 lines (defined mask trial) (triage4) | not reached in the time box; triage4: The historical zero retains a whole-field read over f38. The typed f38 layout remains open. |
| `st0d:func_8010BB48` | 264 | FAKEMATCH(ps1-split) | MATCH; functest PASS 339 checks | PS1_GET_HALF_PAIR_WORD, PS1_RESIDUE; ps1-split, carry-temp |
| `st0b:func_8011602C` | 264 | FAKEMATCH(ps1-split) | MATCH; functest PASS 602 checks | PS1_GET_HALF_PAIR_WORD, PS1_RESIDUE; ps1-split, carry-temp |
| `st0a:func_80111680` | 264 | FAKEMATCH(ps1-split) | MATCH; functest PASS 1,755 checks | PS1_GET_WORD_HI_U16 (added), STG_SET_BYTE_PAIR_HALF; ps1-split, parked-const |
| `st14:func_8010A02C` | 268 | FAKEMATCH(ps1-split) | MATCH; functest PASS 98,400 checks | PS1_GET_BYTE_QUAD_WORD; ps1-split, D7 |
| `st1d:func_8010965C` | 268 | FAKEMATCH(ps1-split) | MATCH; functest PASS 98,400 checks | PS1_GET_BYTE_QUAD_WORD; ps1-split, D7 |
| `st13:func_80103C20` | 268 | FAKEMATCH(ps1-split) | MATCH; functest PASS 33,600 checks (a `u32 *` to fEC first: 3 differing lines) | PS1_GET_WORD_HI_S16, STG_SET_HALF_PAIR_WORD, StgSubCC f20 (stored-lane [sym]; since m7-ps1split1fix r1: PS1_OR_WORD_VIA on the declared fEC, StgSubCC f20 back to pad, review finding 1); ps1-split, D7 |
| `st17:func_8010F600` | 292 | not reached | MATCH (triage4) | not reached in the time box; triage4: The exact store covers the declared MATRIX padding. The 11-10 refusal stands. |
| `main:Stage_effect_pickup_test` | 296 | not reached | MATCH (linked as written) (triage4) | not reached in the time box; triage4: Separate byte tables and intervening address uses prevent the halfword-array model. An enclosing type needs independent layout evidence. |
| `st1d:func_80111C1C` | 304 | not reached | 24 lines (typed row) (triage4) | not reached in the time box; triage4: The exact byte-offset reads use the wrong declared width. Keep the six-row physical extent and real field types. |
| `st1b:func_80108EDC` | 332 | not reached | MATCH (historical) (triage4) | not reached in the time box; triage4: The exact body reads a halfword from a declared byte region at f4E0. Prove the actual kind and field first. |
| `st09:func_80105870` | 356 | not reached | MATCH (linked) (triage4) | not reached in the time box; triage4: Exact raw accesses include +0x38C in pad and unproven +0x384 fields. Same-kind evidence is needed for a typed split. |
| `st02:func_80105AB8` | 368 | not reached | MATCH (triage4) | not reached in the time box; triage4: The exact store covers the declared MATRIX padding. The 11-10 refusal stands. |
| `st0b:func_8010B118` | 368 | FAKEMATCH(ps1-split) | MATCH; functest PASS 426 checks | PS1_GET_BYTE_QUAD_WORD; ps1-split, D7 |
| `st05:func_8011CE1C` | 368 | FUNCTIONAL (kept) | MATCH (linked) (triage4) | the exact body views unestablished layout at +0x442/+0xC4 (no named field yet) beside its shifted readbacks; needs the layout first |
| `st19:func_801039B8` | 388 | not reached | MATCH (linked, older body) (triage4) | not reached in the time box; triage4: Named pairs replace D16 stores. The later exact candidate still stores inside a declared field. |
| `st05:func_8010B438` | 388 | not reached | MATCH (historical) (triage4) | not reached in the time box; triage4: The raw halfword reads across f2 and cnt. A split into two byte tests creates synthetic pointer uses (11-03). Use a real halfword in the proven kind a... |
| `main:func_80067E6C` | 396 | not reached | MATCH (linked) (triage4) | not reached in the time box; triage4: The exact flat u32 index crosses typed Rec16 objects. Typed fields preserve the actual record and leave the lookup schedule gap. |
| `st00:func_801164A8` | 432 | not reached | MATCH (triage4) | not reached in the time box; triage4: The exact store covers the declared MATRIX padding. The 11-10 refusal stands. |
| `st05:func_8012C344` | 432 | not reached | MATCH (triage4) | not reached in the time box; triage4: The exact routes use an interior extern or index signed rows beyond Rec16[15]. Typed timer work alone does not fix table access. |
| `st05:func_8011CC64` | 440 | FUNCTIONAL (kept) | MATCH (historical) (triage4) | the exact tail consumes an unset value and its allocation-failure path aborts on PC; not an access-width split alone |
| `main:func_8001AA8C` | 460 | not reached | 5 lines (typed D7) (triage4) | not reached in the time box; triage4: The held address is now eligible for a marker. The known exact still stores a halfword through a byte-table pointer. |
| `st05:func_8011ADB4` | 492 | not reached | MATCH (linked, older body) (triage4) | not reached in the time box; triage4: Named pair stores replace four casts. The untyped +0x440 form still carries mixed widths and needs a real subrecord. |
| `st17:func_80108668` | 508 | not reached | MATCH (triage4) | not reached in the time box; triage4: The as-written exact body contains a form the FAKEMATCH ruling excludes. See the current access and newest subject citation. |
| `st00:func_80114170` | 512 | FAKEMATCH(ps1-split) | MATCH; functest PASS 578,933 checks | PS1_AND_WORD_LO_U16, PS1_GET_WORD_HI_U16; ps1-split, D7 |
| `st09:func_80118DC0` | 512 | FAKEMATCH(ps1-split) | MATCH; functest PASS 1,073,536 checks | PS1_AND_WORD_LO_U16 (added), PS1_GET_WORD_HI_U16; ps1-split, D7 |
| `st00:Stg_entry_setup` | 524 | not reached | MATCH (linked) (triage4) | not reached in the time box; triage4: Two matching word stores cover kind, f09 and pad; the historical fixed game address is a separate style issue. |
| `shl_05:Shl05_initialize_shot` | 616 | not reached | MATCH (linked) (triage4) | not reached in the time box; triage4: Raw word spans the C8 pad and byte instead of an established kind field. Survey supports a kind-specific word candidate; no cast-free match yet. |
| `st09:func_80112E7C` | 628 | not reached | MATCH (linked) (triage4) | not reached in the time box; triage4: The exact form stores narrower values into declared s32 fields. A real kind field layout needs evidence. |
| `st00:func_8010F9F4` | 660 | not reached | MATCH (triage4) | not reached in the time box; triage4: The speed test reads f44/f46 as a word. The C also crosses subrecord fields and relies on a cross-overlay frame sibling. |
| `st19:func_8010556C` | 684 | not reached | MATCH (triage4) | not reached in the time box; triage4: Named pairs and quads would remove several remaining stores. The +0x2E8 subrecord and low-page child-read path require independent treatment. |
| `st05:func_80101420` | 712 | not reached | MATCH (historical) (triage4) | not reached in the time box; triage4: Exact body carries consumed stack residue and needs an independently established player view. |
| `shl_09:func_800D8F50` | 732 | not reached | MATCH (historical) (triage4) | not reached in the time box; triage4: The matching store includes matrix padding. Keep the real matrix members and measure the resulting word schedule. |
| `st0b:func_801045F8` | 772 | not reached | MATCH (triage4) | not reached in the time box; triage4: The as-written exact body contains a form the FAKEMATCH ruling excludes. See the current access and newest subject citation. |
| `st17:func_80106B70` | 804 | not reached | MATCH (historical cast) (triage4) | not reached in the time box; triage4: The matching PS1 code writes byte +7 inside declared SceneRec.f04. A kind split needs the other uses of f04. |
| `st09:func_80107334` | 968 | not reached | MATCH (triage4) | not reached in the time box; triage4: The as-written exact body contains a form the FAKEMATCH ruling excludes. See the current access and newest subject citation. |
| `st1d:func_80107AF0` | 968 | not reached | MATCH (triage4) | not reached in the time box; triage4: The as-written exact body contains a form the FAKEMATCH ruling excludes. See the current access and newest subject citation. |
| `st0e:func_80109DEC` | 1084 | not reached | MATCH (historical) (triage4) | not reached in the time box; triage4: The +0x18 word read remains in the exact bodies. A narrow copy and the lack of a same-file frame sibling are additional style issues. |
| `st14:func_80101F2C` | 1084 | not reached | MATCH (historical) (triage4) | not reached in the time box; triage4: The +0x18 word read remains in the exact bodies. A narrow copy and the lack of a same-file frame sibling are additional style issues. |
| `st05:Stg_init_actor_companion` | 1152 | not reached | MATCH (linked, historical) (triage4) | not reached in the time box; triage4: Named stores cover several writes. The read at +0xC spans four live byte fields and still needs a genuine same-kind representation. |
| `st06:func_8011146C` | 1232 | not reached | MATCH (historical) (triage4) | not reached in the time box; triage4: The cast observes both f364 and f366 as one value. Prove the actual kind and then use its named fields. |
| `st06:func_80105D20` | 2296 | not reached | MATCH (historical) (triage4) | not reached in the time box; triage4: The f38 read needs a real same-kind view. The unqualified pad remains separate. |
