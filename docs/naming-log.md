
## m7-retry11b r1

`Contact_move_target` keeps its established behaviour name. Shortened the comment and named the object part index, probe mode, target record, current/previous positions and collision result. Original sibling `func_8004BDC8` alone leaves sp+0x10..0xAF unused: its 0xC8 frame saves only at +0xB0..0xC0, forms no stack address, and calls functions with at most three arguments. It covers both complete unused intervals of `Contact_move_target`, +0x20..0x37 and +0x78..0x87. No union of siblings or artificial C frame is used. The original byte identity and the fresh normal-link MATCH (404 B) support promotion; no standalone equivalence fixture exists and no new PC-model claim is made. Reversing local/parameter names and removing comments preserves every C token.
