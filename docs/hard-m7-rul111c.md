# m7-rul111c: functions left FUNCTIONAL

## F789: st13 `func_80100CA0`, st1a `func_80116874` (r2, 2026-11-11)

Identical asm (316 B). After the call to `func_80100DDC` / `func_801169B0` the target forms the sub-record address
`rec + 0x4E0` once, in `s1`, in the delay slot of the branch on `f0C` (0x80100D40 / 0x80116914), and passes it to
`func_8003648C` in the else arm. `s1` is a callee-saved register, so the function saves and restores it (frame 0x20).

- r1 matched with `u8 *chase = rec->f4E0;` at the top of the function: the C live range of `chase` spans the call, so cc1
  gives it `s1`, and the scheduler sinks the `addiu` into the delay slot. The review read D7 R1 ("no call between the set
  and the use") in C terms and refused it.
- R1-compliant forms tried in r2, each 16 (st13) / 15 (st1a) differing lines, 304 B against 316 B:
  - `chase = rec->f4E0;` right after the call, before the `if`;
  - `u8 *chase = rec->f4E0;` declared in the else arm, just before the call of `func_8003648C`.
  In both the address goes straight to `a0` (no `s1`, frame 0x18).
- cc1 picks a callee-saved register here only for a value whose C live range crosses a call, so no form without a call
  between the set and the use can produce `s1`. The functions keep their device-free FUNCTIONAL bodies and functests.
- A MATCHING form needs the user to allow this case under D7 (the address set before the call, used once after it).
