# extentlint r8 (installed 2026-10-15): known recall gaps, accepted by the orchestrator
From m7-headers7-r2-review.md (not fixed; no such spelling exists in src/ovl or src/main):
1. `x&&&D` written without spaces: the unary `&` after `&&` is skipped (the spaced `x && &D` is caught).
2. A cast to a lowercase typedef not in SIZE (`(word_t)&D`, `(const word_t)&D`) is read as a parenthesised operand.
Fix both if a real site ever appears (tokenize operators with maximal munch; resolve typedef names from the file).

From m7-hooklint20afix1 (2026-12-22), the byte buffer mark. Four things only the mark's reason answers for:
1. What a caller passes in a byte or `void` pointer parameter, and what a byte or `void` pointer member of a project record holds.
2. What a call returns when the project shows no prototype or macro of the callee; a `u8 *` or `void *` return is taken as declared.
3. The member of a library's record (`SDL_Surface`), which no text of the project defines.
4. How large an integer offset is, and where an integer came from: `buf + n` counts as inside `buf`.

From m7-hooklint20afix2 (2026-12-22). `pointer_places` is the one reader of the writes of a pointer, for the text rule and for the mark. Beside it the older alias
scan of `byte_pointer_info` (`inits`, `is_alias`) stays as it was: it asks whether ANY value of a pointer is a table, a string or a local array, not whether
every one is, so `p = "x"; p = (char *)r;` still counts as a string there. A mark never relies on it.

From m7-hooklint20afix3 (2026-12-22). That scan gets only the seeds it always had. A byte array the file defines and a marked pointer are exempt by their own name:
a copy needs its own mark, unless its initialiser is its only write (`p++` counts as one), its address is not taken and the value is proven (`MarkSource.one_copy_of`).
