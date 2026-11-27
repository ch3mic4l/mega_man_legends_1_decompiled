# m7-retry8d: typed StgChase348 tail for the func_8010B840 family

Answer to question 1 of `docs/hard/hard-m7-retry8c.md` (the 10-26 typed sub-record ruling with distinct fields, 11-02 clarification).

| Function | Result | Note |
| --- | --- | --- |
| st14 `func_8010B840` | MATCHING | `StgChase348 *tail` at +0x348: `tail->chase` goes to `func_8003648C`, its result lands in `tail->hit`; two distinct field uses. No other device. |
| st09 `func_8010D6EC` | MATCHING | Same asm (tools/families.py), same form; replaces the `StgSub *` view. |
| st1a `func_8010D914` | MATCHING (form changed) | Was MATCHING with a raw `u8 *` tail; now uses the same typed form. |
| st14 `func_8010BCD8` (and st09 `func_8010DB84`, st1a `func_8010DDAC`) | unchanged, FUNCTIONAL | Its +0x348 pointer is used only for the word at +0x35C (`|= 2`), outside `StgChase348` (0x14 bytes); one field, so the pointer held in a saved register is still the D7 device. The type change alone does not make it MATCHING. |
