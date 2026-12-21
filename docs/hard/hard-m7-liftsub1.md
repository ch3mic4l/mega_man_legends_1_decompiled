# m7-liftsub1 r1: st00 `g` leftovers, st00 `func_8010B4B0`, st13 `func_8010EFD4`

## Left FUNCTIONAL

| Unit | Function | Refused form | Honest form tried | Result |
|---|---|---|---|---|
| st13/objects_and_actors | `func_8010EFD4` | cast halfword store of `rand()` at +0x34A over the bytes `sub.f2` / `sub.cnt` | `rec->sub.f2 = rand();` | 1 differing line, sb vs sh, same size |

Only that store keeps it FUNCTIONAL: it waits on the open +0x34A halfword question (`docs/hard/hard-m7-demote3.md`). The rest of the body now goes through a file-local typed view, `StgFxTail`
(+0x348..+0x387). The typed body built as plain C with the cast store is a MATCH, which is its equivalence proof; no functest exists for it (a demotion, user 2026-10-25).

## Promoted

st00 `func_8010B4B0` (FUNCTIONAL since m7-demote2): MATCHING through `StgLiftSub`, five distinct fields (flags, timer, f08, f36, ground; 10-26 rule). Its row in `docs/hard/hard-m7-demote2.md` said no typed form existed: `StgLiftSub` has reached +0x3E since m7-demote3.
