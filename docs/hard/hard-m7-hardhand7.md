# hardhand7 • Sound_init

## B3, F020

The body in `src/main/game_80017618.c` starts at 0x80019DE0 and occupies 436 B.
The trials use the main unit at `-G0`, revision `a6e41df1ad33a0a6cd0cc19fcbb8a10df3d72093`.
The prior [hardhand3 result](hard-m7-hardhand3.md#main-sound_init)
(MJS `261214-213808-ae9fae`) fixed the slot loop. Its 12,949-form screen
already varied statement order. This retry starts the permuter at that result.

## Starting forms

`short` sets `i = 0x7F` immediately after storing `PS1_A(Sound_command_queue)`
to the queue tail. The two halfword volumes, four fade values and both levels
in `SsSetSerialVol` use `i`. The bank loop stays intact. The byte-offset loop
uses the following local setup in its own block, with only the unsigned
sentinel assignment inside F1.

```c
s16 empty;
u16 unused;

empty = -1;
do { unused = 0xFF; } while (0);
i = 0;
for (; i < 0x20; i += 8) {
    Sound_player_slot_mode[i] = empty;
    ((u8 *)&Sound_sequence_slots)[i] = unused; /* PS1-layout */
}
```

`wide` uses `s32` and `u32` for the same two sentinels. `args` uses the
short widths, initializes `s32 serial` and `s32 attr` to zero just after
`SsSetTickMode`, and passes them to `SsSetSerialAttr`. It writes the queue
tail through a `u32 queue` local and uses literal 127 for both arguments
of `SsSetSerialVol`.

MJS `261215-061037-bbbb36` (code preparation `261215-060636-b77ad5`) ran
`make expected`, built `build/us/main.elf`, and used the linked comparison
in `tools/diff.py` on the full unit with only this function's guard opened.
In the tables below, a pair is differing lines / score. All four bodies
measure 436/436 B.

| Form | Linked |
|---|---:|
| Committed FUNCTIONAL control | 25/885 |
| short | 3/65 |
| wide | 3/65 |
| args | 3/65 |

## Permuter

The three starts used `tools/permute_farm.py Sound_init --unit main/game_80017618 --time 1800s --cores 4 --mem 8G --search-mem 1G --deadline 10800 --detach --seed FILE`.
Each seed was a self-contained C file. The two focused starts used
`PERM_RANDOMIZE` from the end of `SsSetTickMode` through `SsSetSerialVol`.
The `wide` seed allowed the permuter to vary the whole body. Preparation
compares the checked-in body in two build modes. The imported score belongs
to the seed, whose linked comparison is above.

| Start | Seed SHA-256 prefix | Region | Preparation | Search | Imported |
|---|---|---|---|---|---:|
| short | `4983f9bb64fd` | focused | `261215-060449-8f7735` | `261215-062155-de84c0` | 70 |
| wide | `bdbc118dd202` | whole | `261215-060507-d71036` | `261215-062227-3870f4` | 70 |
| args | `301b58e43f7f` | focused | `261215-060510-79fcca` | `261215-062234-189478` | 70 |
| wide, 4G | `bdbc118dd202` | whole | `261215-065428-a08ed1` | `261215-070003-56055b` | 70 |

All four preparations reported 38/950 for the checked-in full
`NON_MATCHING` unit and 25/885 for the checked-in single-function build.

The focused runs both finished without a score below 70. Collection returned
no improved C. The last progress records show iteration 60,246 (502 errors)
for `short` and 59,584 (398 errors) for `args`. The counters include errors
and may include duplicate forms.

The 1G `wide` search ran out of memory after 6m52s (exit 137).
Its last record shows iteration 10,401 (342 errors). It produced no verdict.
The replacement used the same seed with `--search-mem 4G`.
It completed with no score below 70 and no improved C to collect. Its
last progress record shows iteration 62,505 (2,059 errors).

## Reusing a local

MJS `261215-062819-fd87de` (preparation `261215-061844-6fb652`) used the same
linked comparison. Each row starts with `short`. For address reuse, Q is the
command queue, R the reverb presets, L the listener. Each assignment uses
the address immediately. Chained halfword stores put the first destination on the right. The
last row uses both `D_800AD144[0] = i = 0x7F` and `i = D_800AD144[0] = 0x7F`
in the first store, including as the innermost part of a longer chain.

| Change | Linked | Bytes |
|---|---:|---:|
| short control | 3/65 | 436 |
| Unsigned index | 5/465 | 436 |
| Use `i` for both table limits, tick mode, or both calls (3) | 3/65 each | 436 |
| Unsigned index also holds Q | 8/1130 | 436 |
| Unsigned index also holds QR, QL, QRL | 35/1950, 17/1385, 43/2205 | 432, 432, 428 |
| Separate address local reused for QR, QL, QRL | 10/530, 10/220, 15/630 | 436 each |
| Use the unsigned slot sentinel local (`u32`) for Q or QR first | 22/720, 28/1135 | 432 each |
| Use `i` for the source level, sequence level or count of 4 before 127 | 10/530, 13/685, 10/530 | 436 each |
| Chain the two volumes, the four fades, both groups separately or all six | 23/825, 30/805, 23/825, 23/825 | 436, 440, 436, 436 |
| Set `i` in the first store, the pair or all six, both ways (6) | 23/825 each | 436 |

The compiler's `-da` dumps for `short` put 127 after the queue-tail store
in `combine`. The first scheduler moves it ahead of the serial argument
clears and queue address. That order survives register allocation and
the second scheduler. The QRL address local puts the address ahead of
127, but both still come before the clears. Using the same unsigned
index for Q and 127 forces the queue-tail store between them.

## Calls and loop counters

MJS `261215-065538-bd4340` (preparation `261215-064257-3ec559`) varied where
the live range starts and which consumers share it. Each change starts from
`short`. The bank and slot rows give just that loop its own index `j`.
In the pair and fade rows that index also supplies 127 to the first two
volumes or all four fades, respectively. The first measurement assigns
both indices together after the queue store. The second assigns `j` just
before its first consumer.

| Change | Linked | Bytes |
|---|---:|---:|
| Set 127 before `SsInit`, `SsSetTableSize` or `SsSetTickMode` | 29/925, 29/924, 28/919 | 436 each |
| Bank index alone or also used as unsigned Q | 3/65, 4/265 | 436 each |
| Bank index for pair (2) or fades (2) | 3/65 each | 436 each |
| Slot index alone or also used as unsigned Q | 23/825, 29/1555 | 436 each |
| Slot index for pair (2) | 3/65 each | 436 each |
| Slot index for fades (2) | 3/65, 22/755 | 436, 440 |
| Literal pair (4), plus delayed `i` with literal volume arguments | 23/825 each | 436 each |
| Literal four fades (4) | 30/805 each | 440 each |
| Literal last two fades (4) | 30/795 each | 440 each |
| Committed FUNCTIONAL control | 25/885 | 436 |

Each literal group was tried plain, with literal volume arguments, with a
different initialization point, and with chained stores. For the pair the
alternative sets `i` only after both stores. For the fades it sets `i` again
after `SsSetSerialAttr`. The bank-only trace still schedules
127 first. The literal pair moves it past the queue store and other defaults.
Assigning 127 to the slot index just before the fades produces two loads
of 127.

## Reuse before the serial calls

MJS `261215-071305-8b9e70` (preparation `261215-070517-8cf4ef`) kept the
order of the stores and changed when a local took on a new value. All 39
forms are 436/436 B. Q uses a `u32` local for the queue address, then
sets the same local immediately before the indicated stores. The two levels
are 64 and 100. Mask is the reserved-voice value 15. Previous is the zero
in `Sound_previous_reserved_voices[0]`. The three zero stores cover `D_80098788`,
`D_80098958` and previous. Attribute arguments are positions in
`SsSetSerialAttr(0, 0, 1)`. When `i` is reused after the fades, the volume
call takes literal 127 unless the row says to set `i` back to 127.

| Change from short | Linked |
|---|---:|
| Q then source, sequence, 4, or mask separately | 7/135, 15/585, 16/390, 15/385 |
| Q then both levels, both plus 4, or both plus 4 and mask | 8/140, 9/145, 10/150 |
| Q then previous or three zeros | 3/65 each |
| Q then attribute argument 1, 2, both, or 3 | 3/65 each |
| `i` then the same four argument choices, each with literal volume arguments and with `i` set back (8) | 3/65 each |
| Q then three zeros shared with argument 1, 2 or both | 3/65 each |
| `i` then previous shared with argument 1, 2 or both | 3/65 each |
| `i` then mask, previous, or both, each with literal volume arguments and with `i` set back | 38/2070, 3/65, 38/2070 for each set |
| Q then source, both levels, both plus 4, both plus 4 and mask, or three zeros, with `i` supplying arguments 1 and 2 | 7/135, 8/140, 9/145, 10/150, 3/65 |
| Q then arguments 1 and 2, `i` then mask | 38/2070 |

Q then source puts the address just before 127 in the second scheduler, but
the two argument clears now follow the queue store and the load of 64.
Giving `i` the two argument zeros as well leaves that order unchanged.

## Disposition

**F020 remains FUNCTIONAL.** The best linked result is still 3 differing
lines, score 65, 436/436 B. The seed loads 127 at +0x2c. The target first
clears the two arguments and forms the queue address, then loads 127 at
+0x3c before storing the tail. None of the three searches improved its
starting score, and no follow-up placed those operations in order while
preserving the rest of the body. The F1 slot setup alone cannot qualify
for promotion under [P1]. The production source and registered functest
are unchanged.
