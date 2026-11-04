# Naming log

## m7-retry7b r1

The free shot initializers share the established family name `Stg_shot_init`.

- st0a `func_801131C4`: short behavior comment; record, matrix, vector, rotation, and coordinate locals named for their roles. Unknown fields and globals keep their offset/address names.

- st11 `func_801076F8`: short behavior comment; record, matrix, vector, rotation, and coordinate locals named for their roles. Unknown fields and globals keep their offset/address names.
  The retained fixture calls `st11__Stg_shot_init`; its legacy test identifier and filename remain stable, so the foreign shared registry files need no edit.

- st05 `Stg_shot_init`: established function name retained; short behavior comment and readable shot, rotation, matrix, vector and coordinate locals. The independent scale-field stores cite the 11-01 ruling.

- st10 `func_8010AF9C`: renamed to the shared family name; short behavior comment and readable shot, rotation, matrix, vector and coordinate locals. The independent scale-field stores cite the 11-01 ruling.


## m7-retry7c r1

The 364-byte random-action family now uses a genuine three-field `StgChoiceTail` in all 16 free copies. Each has a short behavior comment, `action` and `countdowns` locals, and the tail fields `countdown` and `heading`. The f35E field keeps its offset name; its meaning and the actor identity are not known, so function and global address names remain. No shared record field was renamed.

Copies: st03 `func_8010885C`, st04 `func_80102E34`, st05 `func_8010E0D8`, st06 `func_8010A020`, st08 `func_8010386C`, st0a `func_801056F0`, st0b `func_80107F78`, st0c `func_80103990`, st0f `func_80101C4C`, st10 `func_80103010`, st11 `func_801022CC`, st12 `func_801027E0`, st19 `func_80101B4C`, st1a `func_8010A218`, st1b `func_801031BC`, st1c `func_801010C0`. The st0d/st13 files are busy and untouched. Existing equivalence fixtures remain registered; their stable function names need no harness edit.

## m7-retry7d r1

The three st0b spark packet writers (`func_8010AB6C`, `func_8010AC10`, `func_8010ACE0`) have short behavior comments and readable locals. The naming changes for st0b `func_80114E5C` and st0e `func_8010D7EC` were dropped with the refused packet view; both functions retain their base names and comments. The packet primitives and effect identities are not established, so function, field and global address names remain. Narrowing comments record formlint's measured alternatives. The existing two-word handler signatures remain intact; no ABI changes or fixture registration changes were needed.

The additional st0b `func_80113324` promotion has its own subsequent naming commit: a short behavior comment and readable object, coordinate-entry and corner-coordinate locals. Its genuine five-element source array and assembly-derived fixture remain intact. The owning actor is not identified, so function, field and coordinate-table names remain unchanged.
