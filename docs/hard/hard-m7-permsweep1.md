# m7-permsweep1: farm permuter sweep of the 270 FUNCTIONAL pool functions

Task m7-permsweep1 r1 (swfix, 2026-11-19/20). `tools/permute_sweep.py --jobs 64 --seeds 2 --where any --time 25m --deadline 1800`, ledger
`.team/permsweep1-results.tsv` (one line per job, not committed). Score = the permuter's best (0 = a hit, `none` = nothing better than the
start). `not reached` = still queued or running in the sweep when this was written (the driver keeps going; the orchestrator collects).

| Function | Size | Jobs | Best score | Disposition |
|---|---|---|---|---|
| main:func_800176A4 | 56 B | okmn7e6m oklxu5ms | 180 | no hit: best 180 |
| st1a:func_80117B0C | 76 B | okly74yk oklxzywi | none | no hit: best none |
| main:func_800176DC | 88 B | oklxy7ln oklxwfx8 | 320 | no hit: best 320 |
| st1a:func_8012C1C0 | 104 B | okmn7m39 oklxw5ts | 150 | no hit: best 150 |
| main:func_800316BC | 120 B | okm3m7ig okm3lgfu | 60 | no hit: best 60 |
| st16:func_80100A7C | 168 B | okm4ud02 okm4d19j | none | no hit: best none |
| st13:Stg_actor_reaction_begin | 180 B | okm4m14g okm4tsil | 40 | no hit: best 40 |
| main:func_80012BC4 | 188 B | okmo23im okmhmktd | 365 | no hit: best 365 |
| main:func_80042094 | 192 B | okm8rvty okm8bklc | 65 | no hit: best 65 |
| st13:func_80103B44 | 220 B | okm9hsju okm9r06u | 10 | no hit: best 10 |
| main:func_8001CC7C | 228 B | okm9f514 okm9yq8y | 630 | no hit: best 630 |
| st0c:func_801083C4 | 260 B | okm9i31m old5hm32 | none | no hit: best none (seed 2 not finished) |
| st10:func_801080E8 | 260 B | okmci4hn okmcdvd1 | none | no hit: best none |
| main:func_80017B24 | 268 B | okmd0kcv okmco4yw | 30 | no hit: best 30 |
| st09:Stg_actor_init | 300 B | okmef3pz okmckyde | 690 | no hit: best 690 |
| st14:Stg_actor_init | 300 B | okmz58nd olom2i6f | 800 | no hit: best 800 (seed 2 not finished) |
| st1a:Stg_actor_init | 300 B | okmho14k okmhr8v5 | 740 | no hit: best 740 |
| st1a:func_80121ED4 | 300 B | okmd1bx8 okn3iay9 | 1200 | no hit: best 1200 |
| main:func_8005B85C | 304 B | okmie1qm okmhtupw | 590 | no hit: best 590 |
| st00:func_8010D9A8 | 312 B | olslyksg okmhrgjx | 1590 | no hit: best 1590 (seed 1 not finished) |
| st00:func_8010E6E0 | 312 B | okn7hfxt okml0bz7 | 1590 | no hit: best 1590 |
| st0b:func_80117B14 | 316 B | okmktzos okml7fjj | 30 | no hit: best 30 |
| st05:func_80116A2C | 324 B | okmm3nzp okmlcjbo | 0 | hit (not applied: ruling needed, `.team/permsweep1-hits.tsv`) |
| st02:func_80100524 | 360 B | olv6cpue olxancpn | - | not reached (#1 running job olv6cpue, #2 running job olxancpn) |
| st0b:func_80111E90 | 372 B | olydvwm2 okml0jd3 | 335 | no hit: best 335 (seed 1 not finished) |
| st0d:func_801042D0 | 372 B | okmorh2l okmorzvz | 260 | no hit: best 260 |
| st05:func_80121314 | 396 B | okmp96jw okmpf7mg | 100 | no hit: best 100 |
| st08:func_80109FBC | 396 B | okmokwib oknatfop | 200 | no hit: best 200 |
| main:func_80024BAC | 416 B | oko20l0v okmsa5ny | 3010 | no hit: best 3010 |
| main:func_800267AC | 416 B | oknffq69 okmsj835 | 3010 | no hit: best 3010 |
| st08:func_80105F1C | 420 B | okmswgxy okms8760 | 105 | no hit: best 105 |
| st03:func_8011137C | 424 B | oknebuux okms62t9 | 575 | no hit: best 575 |
| st06:func_8011FC94 | 424 B | okmvekuv okmvnrjm | 765 | no hit: best 765 |
| st0c:func_80109974 | 424 B | okmv0yk9 okni5iy1 | 580 | no hit: best 580 |
| st12:func_80106F28 | 424 B | okmv1b9v okmuzi2o | 535 | no hit: best 535 |
| st19:func_8010B64C | 424 B | olyl74yg om0n5u5a | - | not reached (#1 running job olyl74yg, #2 running job om0n5u5a) |
| st1b:func_8010A380 | 424 B | om1t80mx om6zp1su | - | not reached (#1 running job om1t80mx, #2 running job om6zp1su) |
| st1d:func_8010D27C | 424 B | oma3irza omc4nrra | - | not reached (#1 running job oma3irza, #2 running job omc4nrra) |
| main:func_80028DE0 | 432 B | omow1oa8 omtal8uo | - | not reached (#1 running job omow1oa8, #2 running job omtal8uo) |
| main:func_80019DE0 | 436 B | omudd47s omutrkw7 | - | not reached (#1 running job omudd47s, #2 running job omutrkw7) |
| st1a:func_80122DEC | 436 B | omuttf48 omwye6k8 | - | not reached (#1 running job omuttf48, #2 running job omwye6k8) |
| st1a:func_80122FA0 | 436 B | omxmf5n9 omy17m7j | - | not reached (#1 running job omxmf5n9, #2 running job omy17m7j) |
| main:func_8004B414 | 440 B | on36uof5 on6apory | - | not reached (#1 running job on36uof5, #2 running job on6apory) |
| st19:func_8010720C | 440 B | on876wtm onmwu9m5 | - | not reached (#1 running job on876wtm, #2 running job onmwu9m5) |
| main:func_80035724 | 452 B | onopul96 onp5x3by | - | not reached (#1 running job onopul96, #2 running job onp5x3by) |
| st05:func_8012114C | 456 B | onple95y onpwyx3n | - | not reached (#1 running job onple95y, #2 running job onpwyx3n) |
| st06:func_8011C890 | 456 B | onqs5o7p onqz6wfs | - | not reached (#1 running job onqs5o7p, #2 running job onqz6wfs) |
| st08:func_80109DF4 | 456 B | onsov661 ontbmj9i | - | not reached (#1 running job onsov661, #2 running job ontbmj9i) |
| st11:func_80106E04 | 456 B | onuak34u onzfmydj | - | not reached (#1 running job onuak34u, #2 running job onzfmydj) |
| main:Moji_start_slot_message | 476 B | oo1qdy05 oo4im0vh | - | not reached (#1 running job oo1qdy05, #2 running job oo4im0vh) |
| st1a:func_80122268 | 480 B | oocfm9kw ooj2gjmn | - | not reached (#1 running job oocfm9kw, #2 running job ooj2gjmn) |
| main:func_8004AC8C | 508 B | oolrubh5 oom31y8a | - | not reached (#1 running job oolrubh5, #2 running job oom31y8a) |
| st1a:func_80129EC4 | 536 B | oomx15jq oon4s2c2 | - | not reached (#1 running job oomx15jq, #2 running job oon4s2c2) |
| shl_06:func_800D8854 | 536 B | ooob7hfs oopi1vie | - | not reached (#1 running job ooob7hfs, #2 running job oopi1vie) |
| st00:func_8011917C | 540 B | ooqolsjs oovln7jo | - | not reached (#1 running job ooqolsjs, #2 running job oovln7jo) |
| st05:func_8012A16C | 572 B | ooxz4tmb op0jy41o | - | not reached (#1 running job ooxz4tmb, #2 running job op0jy41o) |
| st06:func_8011A59C | 572 B | op8kwlhf ophoxmid | - | not reached (#1 running job op8kwlhf, #2 running job ophoxmid) |
| st19:func_80106238 | 616 B | opi4g44d opj3q9zu | - | not reached (#1 running job opi4g44d, #2 running job opj3q9zu) |
| main:func_800598C8 | 636 B | opjcfvpd opkib15t | - | not reached (#1 running job opjcfvpd, #2 running job opkib15t) |
| main:func_8005B5D8 | 644 B | oplp5sqf opmzud7o | - | not reached (#1 running job oplp5sqf, #2 running job opmzud7o) |
| st17:func_80111AB8 | 668 B | opo5mrsv opu627bc | - | not reached (#1 running job opo5mrsv, #2 running job opu627bc) |
| st1a:func_801066A0 | 668 B | opwttyx3 oq4vtrc9 | - | not reached (#1 running job opwttyx3, #2 running job oq4vtrc9) |
| main:func_80019210 | 692 B | oqbuzm5u oqe01yal | - | not reached (#1 running job oqbuzm5u, #2 running job oqe01yal) |
| st13:func_80108090 | 700 B | oqefe2mq oqfafye6 | - | not reached (#1 running job oqefe2mq, #2 running job oqfafye6) |
| main:func_8003EEC0 | 712 B | - | - | not reached (#1 pending, #2 pending) |
| st05:func_801214A0 | 720 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8004FF14 | 724 B | - | - | not reached (#1 pending, #2 pending) |
| st0b:func_80105DF4 | 748 B | - | - | not reached (#1 pending, #2 pending) |
| st06:func_8011EEBC | 760 B | - | - | not reached (#1 pending, #2 pending) |
| main:StgFx_spray | 764 B | - | - | not reached (#1 pending, #2 pending) |
| st05:func_801188C0 | 784 B | - | - | not reached (#1 pending, #2 pending) |
| st02:func_80101CC0 | 792 B | - | - | not reached (#1 pending, #2 pending) |
| st00:func_8011085C | 836 B | - | - | not reached (#1 pending, #2 pending) |
| st09:func_80114A18 | 836 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80048EA4 | 872 B | - | - | not reached (#1 pending, #2 pending) |
| st05:func_8011B534 | 956 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8001AEF0 | 1024 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80050400 | 1032 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80049C54 | 1036 B | - | - | not reached (#1 pending, #2 pending) |
| st14:func_8010CDB0 | 1076 B | - | - | not reached (#1 pending, #2 pending) |
| st0a:func_8010DD20 | 1092 B | - | - | not reached (#1 pending, #2 pending) |
| st17:func_80115C24 | 1096 B | - | - | not reached (#1 pending, #2 pending) |
| st1d:func_80111D78 | 1248 B | - | - | not reached (#1 pending, #2 pending) |
| st0b:func_801058E4 | 1252 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80060618 | 1256 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8002626C | 1344 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80065384 | 1828 B | - | - | not reached (#1 pending, #2 pending) |
| st0b:func_801048FC | 2076 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80050C2C | 2256 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_800175FC | 24 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80017668 | 24 B | - | - | not reached (#1 pending, #2 pending) |
| st03:St03_step_idle | 28 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_800175D8 | 32 B | - | - | not reached (#1 pending, #2 pending) |
| st14:func_8010D9F8 | 56 B | - | - | not reached (#1 pending, #2 pending) |
| st13:func_8010D9F8 | 60 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80017618 | 80 B | - | - | not reached (#1 pending, #2 pending) |
| st14:func_8010D984 | 112 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8002DE5C | 144 B | - | - | not reached (#1 pending, #2 pending) |
| st03:func_8010D400 | 192 B | - | - | not reached (#1 pending, #2 pending) |
| st13:func_8010D928 | 208 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80037440 | 244 B | - | - | not reached (#1 pending, #2 pending) |
| st0e:func_8010E2D4 | 248 B | - | - | not reached (#1 pending, #2 pending) |
| st14:func_80105D28 | 248 B | - | - | not reached (#1 pending, #2 pending) |
| st1a:func_801292AC | 248 B | - | - | not reached (#1 pending, #2 pending) |
| st00:func_80105DEC | 576 B | - | - | not reached (#1 pending, #2 pending) |
| st09:func_80109C94 | 576 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80033F04 | 696 B | - | - | not reached (#1 pending, #2 pending) |
| st1a:func_80128F2C | 864 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8002DEEC | 1252 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8001FE38 | 1348 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80017734 | 152 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8005D6E8 | 216 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8006227C | 236 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80062028 | 240 B | - | - | not reached (#1 pending, #2 pending) |
| st1a:func_80129714 | 252 B | - | - | not reached (#1 pending, #2 pending) |
| st0a:func_8010B444 | 260 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8005D39C | 292 B | - | - | not reached (#1 pending, #2 pending) |
| st0e:func_801081AC | 300 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8005AB78 | 304 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8002C794 | 312 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80016E90 | 324 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8002C8CC | 324 B | - | - | not reached (#1 pending, #2 pending) |
| st1d:func_8010B77C | 340 B | - | - | not reached (#1 pending, #2 pending) |
| st00:func_8010C6B8 | 360 B | - | - | not reached (#1 pending, #2 pending) |
| st02:func_80102ADC | 360 B | - | - | not reached (#1 pending, #2 pending) |
| st02:func_8010348C | 360 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8001E550 | 368 B | - | - | not reached (#1 pending, #2 pending) |
| st05:func_8012B788 | 372 B | - | - | not reached (#1 pending, #2 pending) |
| st09:func_80118704 | 372 B | - | - | not reached (#1 pending, #2 pending) |
| st06:func_8011CA58 | 396 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8003450C | 416 B | - | - | not reached (#1 pending, #2 pending) |
| st05:func_80123878 | 424 B | - | - | not reached (#1 pending, #2 pending) |
| st08:func_8010B0A0 | 424 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80027BE0 | 436 B | - | - | not reached (#1 pending, #2 pending) |
| st19:func_8010FCD4 | 436 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80061C50 | 444 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8004EF90 | 448 B | - | - | not reached (#1 pending, #2 pending) |
| st0a:func_8010B548 | 456 B | - | - | not reached (#1 pending, #2 pending) |
| st0c:func_801084C8 | 456 B | - | - | not reached (#1 pending, #2 pending) |
| st10:func_801081EC | 456 B | - | - | not reached (#1 pending, #2 pending) |
| st1a:func_8011C080 | 480 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80027D94 | 484 B | - | - | not reached (#1 pending, #2 pending) |
| st17:func_80114060 | 496 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8005CCF4 | 520 B | - | - | not reached (#1 pending, #2 pending) |
| st0b:func_80115068 | 520 B | - | - | not reached (#1 pending, #2 pending) |
| st0e:func_8010D9F8 | 520 B | - | - | not reached (#1 pending, #2 pending) |
| st1d:func_80102B54 | 520 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80046F38 | 528 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_800501E8 | 536 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80061E0C | 540 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80061A2C | 548 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8003606C | 552 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8005BCE4 | 556 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8004920C | 572 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80038648 | 588 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_800441CC | 592 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_800414F0 | 604 B | - | - | not reached (#1 pending, #2 pending) |
| st0b:func_80115780 | 620 B | - | - | not reached (#1 pending, #2 pending) |
| st0d:Stg_draw_slot_pair_spiral | 620 B | - | - | not reached (#1 pending, #2 pending) |
| st0b:func_80115BCC | 660 B | - | - | not reached (#1 pending, #2 pending) |
| st0d:func_8010B6E8 | 660 B | - | - | not reached (#1 pending, #2 pending) |
| st0a:func_80110AC4 | 668 B | - | - | not reached (#1 pending, #2 pending) |
| st0b:func_801102A4 | 668 B | - | - | not reached (#1 pending, #2 pending) |
| st17:func_801114E4 | 668 B | - | - | not reached (#1 pending, #2 pending) |
| st19:func_8010A924 | 668 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8002E7A8 | 680 B | - | - | not reached (#1 pending, #2 pending) |
| st1a:func_8011BDD8 | 680 B | - | - | not reached (#1 pending, #2 pending) |
| st1a:func_80121968 | 684 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8001B89C | 688 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8004AF28 | 696 B | - | - | not reached (#1 pending, #2 pending) |
| st0e:func_8010C968 | 700 B | - | - | not reached (#1 pending, #2 pending) |
| st14:func_80104058 | 700 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8004E490 | 704 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8004EA10 | 704 B | - | - | not reached (#1 pending, #2 pending) |
| st1a:func_80121C14 | 704 B | - | - | not reached (#1 pending, #2 pending) |
| st06:func_8011CBE4 | 720 B | - | - | not reached (#1 pending, #2 pending) |
| st08:func_8010A148 | 720 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80040818 | 724 B | - | - | not reached (#1 pending, #2 pending) |
| st03:func_80100BF8 | 724 B | - | - | not reached (#1 pending, #2 pending) |
| st06:func_80103438 | 728 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8002D9A0 | 740 B | - | - | not reached (#1 pending, #2 pending) |
| st04:func_80107264 | 744 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80049470 | 764 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8004F150 | 764 B | - | - | not reached (#1 pending, #2 pending) |
| st0a:func_80110D60 | 764 B | - | - | not reached (#1 pending, #2 pending) |
| st0b:func_80110540 | 764 B | - | - | not reached (#1 pending, #2 pending) |
| st17:func_80111780 | 764 B | - | - | not reached (#1 pending, #2 pending) |
| st19:func_8010ABC0 | 764 B | - | - | not reached (#1 pending, #2 pending) |
| shl_0d:func_800D8D08 | 776 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8003A918 | 780 B | - | - | not reached (#1 pending, #2 pending) |
| st05:func_8011B0B4 | 792 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80018534 | 796 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80051BE4 | 804 B | - | - | not reached (#1 pending, #2 pending) |
| st1a:func_801226E4 | 832 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80047354 | 848 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_800238B4 | 852 B | - | - | not reached (#1 pending, #2 pending) |
| st0e:func_8010DF54 | 864 B | - | - | not reached (#1 pending, #2 pending) |
| st14:func_801059A8 | 864 B | - | - | not reached (#1 pending, #2 pending) |
| st1a:func_80103ECC | 876 B | - | - | not reached (#1 pending, #2 pending) |
| support:func_801DA7DC | 892 B | - | - | not reached (#1 pending, #2 pending) |
| st19:func_80104124 | 912 B | - | - | not reached (#1 pending, #2 pending) |
| st09:func_801196C0 | 924 B | - | - | not reached (#1 pending, #2 pending) |
| main:Moji_cmd_B8_answer_list_build | 928 B | - | - | not reached (#1 pending, #2 pending) |
| st05:func_8011D1E0 | 928 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80027F78 | 932 B | - | - | not reached (#1 pending, #2 pending) |
| st09:func_8011A09C | 932 B | - | - | not reached (#1 pending, #2 pending) |
| st0e:func_8010D448 | 932 B | - | - | not reached (#1 pending, #2 pending) |
| st13:func_80108B70 | 932 B | - | - | not reached (#1 pending, #2 pending) |
| st14:func_80104B38 | 932 B | - | - | not reached (#1 pending, #2 pending) |
| st1a:func_80125E80 | 932 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_800272D0 | 936 B | - | - | not reached (#1 pending, #2 pending) |
| st1d:func_801113A4 | 936 B | - | - | not reached (#1 pending, #2 pending) |
| st05:func_80115430 | 948 B | - | - | not reached (#1 pending, #2 pending) |
| st05:func_801157E4 | 948 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8002CBDC | 968 B | - | - | not reached (#1 pending, #2 pending) |
| st05:func_80125880 | 980 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8002E3D0 | 984 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8002AEE4 | 996 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80046B34 | 1028 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8006430C | 1040 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_800477A0 | 1064 B | - | - | not reached (#1 pending, #2 pending) |
| st0d:func_80108040 | 1064 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8003AD14 | 1068 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80029608 | 1072 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_800289A0 | 1088 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8002EA50 | 1088 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_800203A8 | 1104 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_800497CC | 1112 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8005C2B8 | 1128 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8004F44C | 1136 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_800514FC | 1140 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8002A6E8 | 1152 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8002D50C | 1172 B | - | - | not reached (#1 pending, #2 pending) |
| st00:func_80111810 | 1216 B | - | - | not reached (#1 pending, #2 pending) |
| st09:func_801179AC | 1216 B | - | - | not reached (#1 pending, #2 pending) |
| st0e:func_8010918C | 1216 B | - | - | not reached (#1 pending, #2 pending) |
| st13:func_80105088 | 1216 B | - | - | not reached (#1 pending, #2 pending) |
| st14:func_801012CC | 1216 B | - | - | not reached (#1 pending, #2 pending) |
| st1a:func_80124158 | 1216 B | - | - | not reached (#1 pending, #2 pending) |
| st1d:func_801109A4 | 1216 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8001246C | 1228 B | - | - | not reached (#1 pending, #2 pending) |
| st0b:func_80117F30 | 1228 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8004441C | 1296 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8002EE90 | 1304 B | - | - | not reached (#1 pending, #2 pending) |
| st1d:func_80100920 | 1304 B | - | - | not reached (#1 pending, #2 pending) |
| main:Moji_cmd_CE_name_entry | 1316 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80023144 | 1320 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80022A94 | 1344 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80029C18 | 1344 B | - | - | not reached (#1 pending, #2 pending) |
| st05:func_80113E6C | 1388 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80034EB8 | 1444 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80051F08 | 1568 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80052B04 | 1620 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80018BB8 | 1624 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80020BB4 | 1700 B | - | - | not reached (#1 pending, #2 pending) |
| st08:func_801018CC | 1720 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80021B14 | 1740 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8002C0C4 | 1744 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8002B644 | 1796 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8004B6AC | 1820 B | - | - | not reached (#1 pending, #2 pending) |
| main:Moji_cmd_E9_number_entry | 1828 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8002235C | 1848 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_800329D4 | 1996 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_800346AC | 2060 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80024F30 | 2072 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_80025900 | 2412 B | - | - | not reached (#1 pending, #2 pending) |
| support:func_801D9C74 | 2920 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8004A060 | 3116 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8001BB4C | 3236 B | - | - | not reached (#1 pending, #2 pending) |
| main:func_8004BDC8 | 9532 B | - | - | not reached (#1 pending, #2 pending) |
