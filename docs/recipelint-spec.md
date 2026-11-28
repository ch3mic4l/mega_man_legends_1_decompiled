# Recipe lint spec ([L1]/[L2], for the follow-up task)

`tools/reportlint.py` had two release-recipe checks, [L1] and [L2], from m7-retrotool9 r1 to m7-retrotool9fix r3
(last code at `353891c8af`: `l_recipe`, `l_commands`, `_l_sh_scan`, `_l_sh_eval`, `_l_sh_cmd` and the `L_*` patterns; read
them there with `git show 353891c8af:tools/reportlint.py`). Four reviews in a row asked for changes, each one finding a
new shell case the hand-written shell model missed. m7-retrotool9fix r4 took both checks out (orchestrator 2026-11-27);
[O1]-[O9] stayed. This file lists what a new design must do. No new design is chosen here.

## The rule

Retro 2026-11-27, proposal 2 (Tier A); m7-retrotool9 r1 brief, Do 3: "For release recipes: the acceptance table must
declare its environment and exact pinned commands; flag a missing one."

- **Trigger.** The brief asks for a recipe: "prepare ... (exact) commands", "release recipe(s)", or "user check(s)" within
  about 100 characters of commands, recipe or prepare(d). A brief that only names a doc's "Release listening check" item
  is not a trigger (m7-reverbpar1).
- **Section.** A heading with `For the user` (but not "For the user's ruling"), `user check`, `release recipe`,
  `release listening` or `acceptance`.
- **[L1]** The section declares an environment (host, display, sound, settings and data folders, env vars), pins a full
  40-hex revision, and gives at least one exact command. A bare sha, a bare path or a metadata value is not a command.
- **[L2]** No recipe command runs while an `export` still points into a folder that an earlier command removed
  (`rm -r`, `mv`) and nothing has repaired it since.
- **Fail safe (r3 idea).** If the lint is not sure an entry is a command, or meets a shell construct it does not
  model, it gives an *unchecked note*, never a silent pass. The cases the r3 review found broke this rule.

## Cases

Unless a case says otherwise, every case uses a brief that says `Prepare release recipes` and this report prefix:

```markdown
## For the user
Environment: `desktop`.
Revision: `aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa`
```

"Finding" means a reportlint finding. "Note or finding" means at least an unchecked note. Silence is wrong in both.

### m7-retrotool9 r1 review (P2 #3)

| # | Input (after the prefix) | Expected |
|---|---|---|
| 1 | `No commands supplied.` (no backticked environment value; the revision alone is backticked) | L1: no command |
| 2 | ` ```sh ` fence: `export XDG_CONFIG_HOME="$T/config"`, `rm -rf "$T"`, `pc_game` | L2 |
| 3 | Same as 2 as inline steps | L2 (already caught at r1) |

### m7-retrotool9fix r1 review

| # | Input | Expected |
|---|---|---|
| 4 | Case 1 with `Environment: \`desktop\`.` backticked (the prefix as given) | L1: a metadata span is no command |
| 5 | `sh` fence: `export XDG_CONFIG_HOME="$T/config"`, `rm -rf "$T"`, `build/pc/pc_game` (no arguments) | L2 |
| 6 | Case 5 with `unset XDG_CONFIG_HOME` before the last line | clean |

### m7-retrotool9fix r2 review

| # | Input | Expected |
|---|---|---|
| 7 | `sh` fence: `export XDG_CONFIG_HOME="$T/config"`, `rm -rf "$T"`, `(`, `  build/pc/pc_game --listen`, `)` | L2 (a subshell inherits the exports) |
| 8 | Case 7 without `--listen` | L2 |
| 9 | Export, `rm` and run all inside one subshell | L2 |
| 10 | Case 7 with `unset XDG_CONFIG_HOME` before the `(` | clean |
| 11 | Table `\| Expected command output \| Revision \|` with the row `` \| `desktop` \| `aaaaaaa` \| `` | L1 (an output column is no command column) |
| 12 | Case 11 with the header `Command` and the cell `` `make pc` `` | clean |

### m7-retrotool9fix r3 review

| # | Input (`sh` fence) | Expected |
|---|---|---|
| 13 | `export XDG_CONFIG_HOME="$T/config"`, `rm -rf "$T"`, `false && unset XDG_CONFIG_HOME`, `build/pc/pc_game` | L2, or an unchecked L2 note (the `unset` is skipped) |
| 14 | Case 13 with `true \|\| unset XDG_CONFIG_HOME` | L2, or a note |
| 15 | `export XDG_CONFIG_HOME="$T/config"`, `rm -rf "$T"`, `export XDG_CONFIG_HOME="$T/config"`, `build/pc/pc_game` | L2 (exporting the same path again restores nothing) |
| 16 | Case 15 with a plain `XDG_CONFIG_HOME="$T/config"` assignment | L2 |
| 17 | Case 15 with the second export set to a different path that was not removed | clean |
| 18 | `export XDG_CONFIG_HOME="$T/config"`, `(rm -rf "$T")`, `build/pc/pc_game` | L2 (a removal inside a subshell still happens on disk) |
| 19 | Case 18 with `$(rm -rf "$T")` | L2, or a note |

### Controls kept from r3 (these must stay as they are)

- Clean: the r2 safe-subshell fixture, an export inside a subshell that ends with it, a `VAR=... cmd` override, `env -u VAR cmd`.
- L2: `${T}`, `rm -rf "$X"` where `X` names the folder, `mv` of the folder, a `~/t/` path.
- An unchecked note and no finding: `source`, `eval`, a shell function, a here-doc, `cd` followed by a relative `rm`,
  `find -delete`, `set -a`, an unclosed `(`.
- A non-shell fence (`powershell`), a `Command to paste` column, or a single word in a step alone in the recipe section
  produces an [L1] finding for the missing `recipe` block
  and an [L1] unchecked note that its free-form commands are not checked; it is not a passing recipe.
- Recall on the old reports: m7-reldry3 r1 gives L1 (no environment) and L2 (`"$R/build/pc/pc_game"` runs with
  `XDG_CONFIG_HOME`, `XDG_DATA_HOME` still exported into `$T`). The 10-merged-report sweep (m7-retrotool9fix r3) gives
  0 findings and 0 notes.

## Design notes for the follow-up

- All four reviews found the same kind of gap: a shell feature the model did not cover (conditional lists, reassignment,
  subshell effects on disk). A new design should make "not modelled" the default and only check a small, fixed set of
  forms, giving an unchecked note for anything else. It should not try to model more of the shell.
- Keep removed folders separate from variable state: a removal changes the disk for every shell level, while an export
  only lives in its own shell and the shells it starts.
