## The self-test

`build/pc/pc_selftest` (`src/pc/selftest/selftest.c`) checks: the round trips and range errors of both translation
functions (the error path through the hook, and the default `abort()` in a forked child with the message on stderr); that
`Game_stage` and `D_800C3560` (two symbols from `syms.ld`) are at `ps1ram` plus their PS1 offset and `PS1_P`/`PS1_A`
agree with them; that a `PRIM_BUF` lands in the arena behind `ps1ram` and the arena is within 16 MiB; and that SDL3 is
linked and `SDL_Init` works headless (SDL's `dummy` video and audio drivers, no window). The test program must not define
a game data symbol (it is not an input of `gen_syms.py`).

