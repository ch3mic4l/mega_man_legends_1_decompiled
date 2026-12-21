# m7-astrasw2 r1: typed scale-store retries

Base: `d351f59d9c8a7d9237ee474ba31d3d4be02ed1c9`, branch `astrasw2`.
Result: **0 promoted / 6 misses / 0 untried**. All six definitions in
`src/ovl/st07/attract_demo.c` are restored exactly to the base, including their
FUNCTIONAL guards and existing device comments. No headers, fixtures, compiler
settings or functions outside the pool changed.

## Method and rulings

Read the refused-forms checklist and the 2026-11-04 retry10d/retry13c rulings.
The starting C matches for all six under `--nonmatching`, but uses the refused
word store over `f15C/f15E`; those matches are controls, not promotions.
No earlier `docs/hard*.md` mentioned any of these six function names.

Ran `make expected` first. Each final measurement below changes just one pool
function, relinks `build/us/ovl/st07.elf`, and runs
`.venv/bin/python tools/diff.py FUNC --unit st07/attract_demo --nonmatching`.
No `--by-name` comparisons are used in the table. Initial multi-function probes
introduced additional offset differences; the isolated measurements supersede
those scores. Even the isolated scratch compile can shift subsequent local
symbols when its function changes size, so the figures are whole tool scores,
not claims that every differing line is an independent instruction-selection
problem. The actual halfword-versus-word store mismatch is present in every form.

Forms (all discarded):

- **T, direct typed:** replace each cast word store with assignments to
  `StgRec.f15C` and `f15E`, preserving both halves, including an initial zero
  colour where the old word store cleared it. Keep the existing typed `f158` word.
- **V, documented view:** T through `StgScale.z` and `.colour`, with a named
  pointer to the documented eight-byte view at record base +0x158, constructed
  after the setup calls and used for both distinct fields. This follows the
  typed-subrecord rule; it is neither a union nor a word access through a cast.
- **H, all halfwords:** V with the `f158` word assignment replaced by the
  documented view's `x` and `y` assignments too. No layout changes.
- **C, compact typed (only func_8010212C):** T without the initial zero-colour
  assignments. Both following branches overwrite the colour before any call
  or observable use; removing those dead stores leaves its final value intact.

The retry order after the typed census was `func_80102D84`, `func_80102EA8`,
`func_8010384C`, `func_8010212C`, `func_80103460`, `func_80103EDC`, starting with
the smallest measured diff. Three forms per function, plus C for `func_8010212C`;
no permuter or unruled layout experiment. Source inspection and shared setup
ran approximately 17:27–17:31 PST on 2026-11-04. Each function used less than
one minute of isolated probe wall time, well below the per-function limit;
conversion work stopped at 17:31, before the 20:00 cutoff.

## Measurements

Cells show **score / differing lines / built bytes**. Expected size is separate.

| Function | Expected bytes | T | V | H | C | Best permitted form |
|---|---:|---|---|---|---|---|
| `func_8010212C` | 176 | 300 / 2 / 180 | 415 / 5 / 184 | 1275 / 10 / 168 | 200 / 1 / 176 | C; unchanged FUNCTIONAL |
| `func_80102D84` | 292 | 200 / 1 / 292 | 200 / 1 / 292 | 825 / 7 / 288 | not tried | T; unchanged FUNCTIONAL |
| `func_80102EA8` | 292 | 200 / 1 / 292 | 200 / 1 / 292 | 825 / 7 / 288 | not tried | T; unchanged FUNCTIONAL |
| `func_80103460` | 188 | 940 / 12 / 192 | 940 / 12 / 192 | 1200 / 6 / 188 | not tried | T; unchanged FUNCTIONAL |
| `func_8010384C` | 472 | 200 / 1 / 472 | 200 / 1 / 472 | 875 / 17 / 468 | not tried | T; unchanged FUNCTIONAL |
| `func_80103EDC` | 180 | 940 / 12 / 184 | 940 / 12 / 184 | 1200 / 6 / 180 | not tried | T; unchanged FUNCTIONAL |

### func_8010212C

T retains a separate zero-colour store and grows four bytes; V grows eight.
Removing the overwritten zero stores in C recovers the original size and leaves
one mismatch: `sh` at +0x15C instead of `sw`. No device-free MATCH.

### func_80102D84

T and V each eliminate the immediately overwritten zero-colour store and leave
exactly the +0x15C `sh` versus `sw` mismatch. H also changes the x/y initialization
and loses four bytes. No device-free MATCH.

### func_80102EA8

Same measured outcomes as `func_80102D84`, with its existing animation argument
unchanged. The functions are not exact assembly-family copies because that
argument differs. No device-free MATCH.

### func_80103460

The original writes packed z/colour in one word. T and V use two halfword stores,
different immediate construction/register allocation and four additional bytes.
H reaches the original size but has a worse score; equal size is not matching.
No device-free MATCH.

### func_8010384C

T and V leave only the +0x15C store-width mismatch. The rest of the sequence
handler remains unchanged in those isolated probes. H worsens the result and
shrinks four bytes. No device-free MATCH.

### func_80103EDC

The packed z/colour store has the same obstacle as `func_80103460`: T and V grow
four bytes, while H reaches the original size with six differing lines and a
worse score. No device-free MATCH.

## Families, questions and evidence

The installed `tools/families.py` does not accept a function positional argument.
Used its documented `--json /tmp/m7-astrasw2-families.json` interface and filtered
members by **both** unit `st07` and function name. None of the six belongs to a
reported family; there are no outside-pool copies to port or list.

No layout change is proposed: the existing typed view did not merge the stores,
and reintroducing a packed word/halfword union is expressly refused. One
documentation question for the orchestrator: should `include/ovl/stgrec.h`'s
`f15C` comment be revised to mark its cast-store example as a historical,
FUNCTIONAL-only spelling? It currently shows `*(u32 *)&r->f15C` despite the
new ruling. The shared header was not edited.

The sandbox compiler initially failed with MASPSX `FileNotFoundError: '-G0'`.
The approved outside-sandbox compiler path succeeded without source or compiler
configuration workarounds. Logs remain under `/tmp/m7-astrasw2-*`; isolated
probe logs use `m7-astrasw2-isolated-FORM-FUNC.log`. This committed record contains
only measurements and conclusions, not generated assembly or game data.

All required final check results and the exact tested commit are recorded in
`.team/m7-astrasw2-report.md`. No farm test or local PC test was run, as required
by this task's explicit exception to the general lane workflow.
