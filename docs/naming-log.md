
## m7-retry11b r1

`Contact_move_target` keeps its established behaviour name. Shortened the comment and named the object part index, probe mode, target record, current/previous positions and collision result. Original sibling `func_8004BDC8` alone leaves sp+0x10..0xAF unused: its 0xC8 frame saves only at +0xB0..0xC0, forms no stack address, and calls functions with at most three arguments. It covers both complete unused intervals of `Contact_move_target`, +0x18..0x37 and +0x78..0x87. No union of siblings or artificial C frame is used. The original byte identity and the fresh normal-link MATCH (404 B) support promotion; no standalone equivalence fixture exists and no new PC-model claim is made. Reversing local/parameter names and removing comments preserves every C token.

`func_80030D30` retains its symbol because the proposed name would reach other lanes' callers. Named the positional/calculation work array and frame gap, and shortened the human comment. The original 0x40 frame uses +0x10..0x1B and saves +0x28..0x3F; its entire +0x1C..0x27 unused interval is covered by `func_8003EEC0` alone (original 0x50 frame, saves +0x40..0x4F, no formed stack address, calls of at most four arguments). The unsigned low-word products and subtraction preserve the existing defined-output domain; the independent 64-bit instruction-model fixture remains registered, including endpoint/product-wrap cases and excluding the original divide trap. Normal-link MATCH: 440 B. Reversing local names and stripping comments preserves every C token.

## m7-retry11c r1

No functions were promoted or changed. The shl_04 matching scratch form needs a ruling on whether the different shl_06 shot initializer counts as a sibling for its unused frame slot; it is not retained. No naming-table rows or source naming pass are warranted. The complete census, new rejected component/store orders, family ownership and frame evidence are in `docs/hard-m7-retry11c.md`.

## m7-retry13a r1

All eight assigned stage functions remain unchanged FUNCTIONAL. No newly allowed, unlogged form was found, so there is no conversion or naming pass and no new names-table row. Fresh measurements, the applicable refusals, earlier attempts and free/busy family members are recorded in `docs/hard-m7-retry13a.md`. Existing behavior names, comments, locals and fixtures remain intact.
