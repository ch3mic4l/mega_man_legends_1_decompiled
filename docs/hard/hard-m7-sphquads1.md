# F215 St17_draw_sphere_quads (st17, 496 B)

## Hand trials

MJS 261215-060430-780f0a prepared the snapshot. MJS 261215-061859-a064a3
at a51b2f6319 built all 72 variants after make expected and ninja.
Each cell gives differing lines / score / built bytes from diff.diff_function
by name on the NON_MATCHING object. Each order in a row gave the same result.

After ang, initialize u8 counter i, u8 colour c, u8 zero z and signed radius r
in the indicated order. OR z into packet words 3 and 5. Keep PS1_RESIDUE(pos.w)
and use PS1_GET_HALF_PAIR_WORD for both coordinate pairs.
Suffix 0 keeps the original packet[1] expression. Suffix 1 assigns u32 hi = c << 16
immediately after c and uses hi in place of the shift. Suffix 2 uses the same hi
and groups (hi | (c << 8)) before ORing the command and then c.

| Orders | 0 | 1 | 2 |
|---|---|---|---|
| iczr icrz izcr cizr cirz czir czri criz crzi zicr zcir zcri | 25 / 2130 / 484 | 34 / 2495 / 488 | 38 / 2670 / 488 |
| izrc ircz irzc zirc zric zrci ricz rizc rciz rczi rzic rzci | 38 / 2721 / 484 | 38 / 3021 / 488 | 42 / 3136 / 488 |

The split high byte gained four bytes but cost at least nine differing lines
against the best hand form. A parked zero requires [P3] parked-const and the
pair accesses require [P4] ps1-split with the fixture retained. A first write
to zero after either use would leave iteration one undefined [P5].

## Seeded searches

Four cores and 1500 seconds per search, starting from the imported iczr forms.

| Seed | MJS preparation | MJS search | Result |
|---|---|---|---|
| iczr0 | 261215-063440-46c874 | 261215-064920-321bb7 | 1257 |
| iczr1 | 261215-063440-6cd14f | 261215-064927-83a908 | 1408 |
| iczr2 | 261215-063440-619135 | 261215-064935-2f5570 | 1553 |

Results are best permuter scores. All three searches missed zero. The best
candidate kept the initialized zero in both words but reused the vertical
offset variable for the command and middle colour byte inside packet[1].
It did not introduce a separate high-byte temporary. No linked candidate
or promotion. Keep the FUNCTIONAL body and fixture. A future trial could
name the command plus middle byte separately without reusing the offset.
