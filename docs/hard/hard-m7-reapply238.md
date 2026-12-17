# F238 · St1d_step_burst_then_fade (st1d/text, 520 B)

The bounded selector from 40f723eac9 matched in the linked overlay at
b77b44e77e (MJS 261217-090042-263b87). The unsigned byte masked with 7
fits in a register-only u8. The fixture passed 7,098 checks including both
source extremes and full RAM restoration.

Formlint failed because the marker above the function did not document
the measured need at the row_index declaration. Widening to either u32
or s32 changed 24 lines and shrank 520 B to 508 B. Removing the expression
cast to u16 was optional. Per the brief's stop rule, d33638e8f7 restored
FUNCTIONAL. A future retry should put those figures beside row_index.
