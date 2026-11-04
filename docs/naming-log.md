# Naming log

Per-task naming-pass notes (`docs/naming.md`, "The naming pass"); each task adds a section at the end.

## m7-retry9b r1

Two functions became MATCHING (st17 `func_8010A7E4`, st02 `func_80100B6C`). Both already had readable locals and parameters; their
comments were checked against the code. st02 `func_80100B6C`'s comment said it "starts the 0x40/0x80 effect": `func_8002EE90(0x40, 0x80)`
kills the actors of pool mask 0x40 (`include/gamehelpers.h`), so the comment now says that. **Neither is renamed**: the objects
they serve are unknown, so a `Subsys_verb_noun` would be a guess. Their globals keep `D_` for the same reason.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st17 0x8010A7E4` | same | func | kept: hit check of an unknown st17 object (takes the first 24-bit hit value of `D_80122AC8` off `f6E`) |
| `st02 0x80100B6C` | same | func | kept: first-frame setup step of an unknown st02 scene handler |

## m7-retry13c r1

st06 `func_801067CC` became MATCHING. Its locals are now `pass` and `spawn_rec`, and its comment states what the asm does and why the
loop is a goto. **It is not renamed**: it is step 0 of an st06 scene handler whose object is unknown, so a `Subsys_verb_noun` would be
a guess. `D_800BC7F0`, `D_80124434`, `D_80124484` and `D_801245B0` keep `D_` for the same reason.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st06 0x801067CC` | same | func | kept: step-0 handler of an unknown st06 scene record (spawns two actors, clears flag 0x20 in byte 6) |
