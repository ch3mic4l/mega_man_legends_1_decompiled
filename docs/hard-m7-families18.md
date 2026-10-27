# m7-families18: families with no MATCHING copy that did not match in the time box

Task m7-families18 r1 (2026-10-26), branch `lane3`, range base `d29f42e24`.

| family | copies | what was tried | where it stops |
|---|---|---|---|
| 128 B: `st09:func_8010E248`, `st14:func_8010C39C`, `st1a:func_8010E470` | 3 (all ASM) | m2c output; `state += 1`, `state++`, `++state`, `state = state + 1`, `(u8)` cast; `f4E` stored through a cast pointer | Build is 124 B against 128 B. Branches and the `f46` stores match; cc1 hoists the `lbu state` above the `li 0x20; sh f4E` pair (`li` takes `v1`), the target keeps `li v0; sh; lbu; nop; addiu; sb`. No form kept the load after the store |
