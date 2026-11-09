# m7-st19tail1: the function that stayed FUNCTIONAL

| Function | Unit | Size | Form tried | Result | Why it stays FUNCTIONAL |
| --- | --- | --- | --- | --- | --- |
| `func_801039B8` | st19 `text.c` | 388 B | not re-typed this round; the cast form with the pair macro matched in `docs/hard-m7-retry20a.md` | not measured again | `rec->f70 = 0` is a word store, and the function later writes the byte at +0x73 inside that word (descriptor byte +0xA). The word at +0x74 is a store over `u8 f74` and its three pad bytes. A real field for the byte means a word-plus-subfield overlay at +0x70, like the +0x15C union the user refused on 2026-11-04 (D14); no ruling covers a typed view that overlaps a word this way, so it is a question for the user, not a promotion |

Its other casts (the +0x64 pair, the sub-record at +0x2C8) were not typed this round.
