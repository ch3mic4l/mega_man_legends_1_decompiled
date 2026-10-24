# extentlint r8 (installed 2026-10-15): known recall gaps, accepted by the orchestrator
From m7-headers7-r2-review.md (not fixed; no such spelling exists in src/ovl or src/main):
1. `x&&&D` written without spaces: the unary `&` after `&&` is skipped (the spaced `x && &D` is caught).
2. A cast to a lowercase typedef not in SIZE (`(word_t)&D`, `(const word_t)&D`) is read as a parenthesised operand.
Fix both if a real site ever appears (tokenize operators with maximal munch; resolve typedef names from the file).
