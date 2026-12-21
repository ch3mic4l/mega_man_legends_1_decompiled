# m7-st19tail1: the functions that stayed FUNCTIONAL

| Function | Unit | Size | Form tried | Result | Why it stays FUNCTIONAL |
| --- | --- | --- | --- | --- | --- |
| `Stg_init_animated_object` | st08 `text_801077AC.c` | | macro, `St08Words70` two-word view | matched (r1) | r1 review: the view over `f74` + `pad75` has no ruling. Evidence looked for in r2 and not found: all of st08 only clears +0x74 as a word (`sw zero`, 9 sites) or writes it as a byte (`sb`, 4 sites), never reads it as a word, and never touches +0x75..0x77. So no real layout exists. Waits for a ruling on the view |
| `func_801055A4` | st08 `text_80102498.c` | | as above, plus `StgSub348` `f2`/`f4`, `St08Helper.parent` | matched (r1) | the same view |
| `func_80105C2C` | st08 `text_80102498.c` | | as above, 8-byte copies as `StgMove` | matched (r1) | the same view |
| `Stg_init_inward_slide` | st08 `text_80102498.c` | | as above | matched (r1) | the same view |
| `func_801078B8` | st00 `interactive_objects.c` | | macro, plain typed stores, `*(s8 *)&obj->pad101[6] = -1` | matched (r1) | the +0x107 store is a hand-written cast (11-08 refusal). It waits for an `s8` field at +0x107, which means splitting `pad101` in `include/ovl/stgrec.h` (lane6 is changing that header; `src/ovl/st00/scene_actors.c` and st06 `text_8010C698.c` also use those bytes). A plain `obj->pad101[6] = -1` on the `u8` pad is not the asm's store |
| `func_801039B8` | st19 `text.c` | 388 B | not re-typed this round; the cast form with the pair macro matched in `docs/hard/hard-m7-retry20a.md` | not measured again | `rec->f70 = 0` is a word store, and the function later writes the byte at +0x73 inside that word (descriptor byte +0xA). A real field for that byte means a word-plus-subfield overlay at +0x70, like the +0x15C union the user refused on 2026-11-04 (D14). No ruling covers a typed view that overlaps a word this way, so it is a question for the user, not a promotion |

Only the +0x73 byte stops it. The word at +0x74 could take the two-word view of the st08 rows above if that form is ever accepted. Its other casts (the +0x64 pair, the sub-record at +0x2C8) were not typed this round.
