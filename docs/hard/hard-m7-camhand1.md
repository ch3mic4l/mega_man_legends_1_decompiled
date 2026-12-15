# m7-camhand1: Camera_build_eye (F101, main `game_8001DDE4.c`, 368 B), tailtriage2 batch B2

Lever (tailtriage2 B2): check the typed actor read on PC against BASE first (opusswarm2 w1 saw `pc_functest` fault on
`actor_words[7]`), then seed a search from the 27-line typed view, varying the three actor words around the global stores.
BASE: ce11be5ebc (merge of mml1-1.0); claim c1f842e2aa.

## 1. PC safety of the typed actor read

<!-- filled from the MJS job -->

## 2. Why every typed view schedules the actor loads early

<!-- filled from the variant job -->

## Attempts

| # | Form | Result | MJS job |
| --- | --- | --- | --- |
