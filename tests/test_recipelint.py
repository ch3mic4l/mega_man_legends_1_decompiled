"""tools/recipelint.py (m7-recipelint1): the 19 cases and the controls of docs/recipelint-spec.md (lane4 3991f91531).

The lint takes design (A): the recipe is a ```recipe block of plain lines. Each spec case is checked three ways: its
translation into the format gives the spec's result; its original free-form input (a `sh` fence, inline steps, a table) is
never silent (the brief asks for a recipe, the section has no ```recipe block: an [L1] finding); and where the original uses a
construct outside the format (a subshell, `&&`, `||`, `$( )`), the same lines inside a ```recipe block are an [L1] "not a
recipe line" finding."""
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import recipelint  # noqa: E402

SHA = "a" * 40
BRIEF = "# Task m7-x\n## Do\n1. Prepare release recipes for the two checks.\n"
HEAD = f"## For the user\nEnvironment: `desktop`.\nRevision: `{SHA}`\n"
STALE = ['export XDG_CONFIG_HOME="$T/config"', 'rm -rf "$T"']


def recipe(*lines, env="desktop session, sound on", rev=SHA):
    head = ([f"# env: {env}"] if env is not None else []) + ([f"# rev: {rev}"] if rev is not None else [])
    return "```recipe\n" + "\n".join(head + list(lines)) + "\n```\n"


def lint(body, brief=BRIEF, head=HEAD):
    return recipelint.lint_text(head + body, brief)


def rules(found):
    return sorted(r for r, _, _ in found)


def has(found, rule, words):
    return any(r == rule and words in t for r, _, t in found)


def sh_fence(*lines, lang="sh"):
    return f"```{lang}\n" + "\n".join(lines) + "\n```\n"


NO_BLOCK = "no ```recipe block"
NOT_LINE = "not a recipe line"


def assert_free_form_not_silent(body):
    """the original free-form input: an [L1] finding (no recipe block), never silence."""
    found, notes = lint(body)
    assert has(found, "L1", NO_BLOCK), (body, found)


# ---------------------------------------------------------------- the 19 cases
# (number, translation into the format, expected rules of the translation, original free-form body, original lines that
# hold a construct outside the format or None)
CASES = [
    (1, [], ["L1"], "No commands supplied.\n", None),
    (2, STALE + ["pc_game"], ["L2"], sh_fence(*STALE, "pc_game"), None),
    (3, STALE + ["pc_game"], ["L2"], '1. `export XDG_CONFIG_HOME="$T/config"`\n2. `rm -rf "$T"`\n3. `pc_game`\n', None),
    (4, ["aaaaaaa"], ["L1", "L1"], "No commands supplied.\n", None),
    (5, STALE + ["build/pc/pc_game"], ["L2"], sh_fence(*STALE, "build/pc/pc_game"), None),
    (6, STALE + ["unset XDG_CONFIG_HOME", "build/pc/pc_game"], [],
     sh_fence(*STALE, "unset XDG_CONFIG_HOME", "build/pc/pc_game"), None),
    (7, STALE + ["build/pc/pc_game --listen"], ["L2"], sh_fence(*STALE, "(", "  build/pc/pc_game --listen", ")"),
     STALE + ["(", "  build/pc/pc_game --listen", ")"]),
    (8, STALE + ["build/pc/pc_game"], ["L2"], sh_fence(*STALE, "(", "  build/pc/pc_game", ")"),
     STALE + ["(", "  build/pc/pc_game", ")"]),
    (9, ['export X="$T/c"', 'rm -rf "$T"', "build/pc/pc_game"], ["L2"],
     sh_fence('(export X="$T/c"; rm -rf "$T"; build/pc/pc_game)'), ['(export X="$T/c"; rm -rf "$T"; build/pc/pc_game)']),
    (10, ['export XDG_CONFIG_HOME="$T/config"', 'rm -rf "$T"', "unset XDG_CONFIG_HOME", "build/pc/pc_game --listen"], [],
     sh_fence(*STALE, "unset XDG_CONFIG_HOME", "(", "  build/pc/pc_game --listen", ")"),
     STALE + ["unset XDG_CONFIG_HOME", "(", "  build/pc/pc_game --listen", ")"]),
    (11, [], ["L1"], "| Expected command output | Revision |\n|---|---|\n| `desktop` | `aaaaaaa` |\n", None),
    (12, ["make pc"], [], "| Check | Command |\n|---|---|\n| listen | `make pc` |\n", None),
    (13, STALE + ["build/pc/pc_game"], ["L2"], sh_fence(*STALE, "false && unset XDG_CONFIG_HOME", "build/pc/pc_game"),
     STALE + ["false && unset XDG_CONFIG_HOME", "build/pc/pc_game"]),
    (14, STALE + ["build/pc/pc_game"], ["L2"], sh_fence(*STALE, "true || unset XDG_CONFIG_HOME", "build/pc/pc_game"),
     STALE + ["true || unset XDG_CONFIG_HOME", "build/pc/pc_game"]),
    (15, STALE + ['export XDG_CONFIG_HOME="$T/config"', "build/pc/pc_game"], ["L2"],
     sh_fence(*STALE, 'export XDG_CONFIG_HOME="$T/config"', "build/pc/pc_game"), None),
    (16, STALE + ['XDG_CONFIG_HOME="$T/config"', "build/pc/pc_game"], ["L2"],
     sh_fence(*STALE, 'XDG_CONFIG_HOME="$T/config"', "build/pc/pc_game"), None),
    (17, STALE + ['export XDG_CONFIG_HOME="$HOME/.config"', "build/pc/pc_game"], [],
     sh_fence(*STALE, 'export XDG_CONFIG_HOME="$HOME/.config"', "build/pc/pc_game"), None),
    (18, ['export XDG_CONFIG_HOME="$T/config"', 'rm -rf "$T"', "build/pc/pc_game"], ["L2"],
     sh_fence('export XDG_CONFIG_HOME="$T/config"', '(rm -rf "$T")', "build/pc/pc_game"),
     ['export XDG_CONFIG_HOME="$T/config"', '(rm -rf "$T")', "build/pc/pc_game"]),
    (19, ['export XDG_CONFIG_HOME="$T/config"', 'rm -rf "$T"', "build/pc/pc_game"], ["L2"],
     sh_fence('export XDG_CONFIG_HOME="$T/config"', '$(rm -rf "$T")', "build/pc/pc_game"),
     ['export XDG_CONFIG_HOME="$T/config"', '$(rm -rf "$T")', "build/pc/pc_game"]),
]


def test_cases_cover_the_spec():
    assert [c[0] for c in CASES] == list(range(1, 20))


@pytest.mark.parametrize("case", CASES, ids=[f"case{c[0]}" for c in CASES])
def test_spec_case_translated(case):
    n, lines, want, _, _ = case
    found, notes = lint(recipe(*lines))
    assert rules(found) == want, (n, found)
    if not want:
        assert notes == [], (n, notes)
    if "L2" in want:
        assert has(found, "L2", "still exported into a removed folder"), found


@pytest.mark.parametrize("case", CASES, ids=[f"case{c[0]}" for c in CASES])
def test_spec_case_original_free_form_is_never_silent(case):
    n, _, _, original, _ = case
    head = HEAD if n != 1 else f"## For the user\nEnvironment: desktop.\nRevision: `{SHA}`\n"
    found, notes = lint(original, head=head)
    assert has(found, "L1", NO_BLOCK), (n, found)
    if "```sh" in original or "`" in original.replace("```", ""):
        assert notes, (n, "the free-form entries get an unchecked note")


@pytest.mark.parametrize("case", [c for c in CASES if c[4]], ids=[f"case{c[0]}" for c in CASES if c[4]])
def test_spec_case_construct_inside_a_recipe_is_not_a_recipe_line(case):
    n, _, _, _, original_lines = case
    found, _ = lint(recipe(*original_lines))
    assert has(found, "L1", NOT_LINE), (n, found)


def test_case1_and_4_messages():
    found, _ = lint(recipe())
    assert has(found, "L1", "gives no command")
    found, _ = lint(recipe("aaaaaaa"))
    assert has(found, "L1", "is a value, not a command") and has(found, "L1", "gives no command")
    found, _ = lint(recipe('"$T"'))
    assert has(found, "L1", NOT_LINE)


def test_case13_construct_also_keeps_l2():
    """the skipped conditional `unset` is no repair: the line is a finding and the stale run after it still is."""
    found, _ = lint(recipe(*STALE, "false && unset XDG_CONFIG_HOME", "build/pc/pc_game"))
    assert rules(found) == ["L1", "L2"]


# ---------------------------------------------------------------- controls kept from r3
@pytest.mark.parametrize("lines", [
    # the r2 safe-subshell fixture and an export inside a subshell that ends with it, as a per-command environment
    ['X="$T/c" build/pc/pc_game', 'rm -rf "$T"', "build/pc/pc_game"],
    ['env X="$T/c" build/pc/pc_game', 'rm -rf "$T"', "build/pc/pc_game"],
    # a `VAR=... cmd` override, `env -u VAR cmd`, `env -i`
    STALE + ['XDG_CONFIG_HOME="$HOME/.c" build/pc/pc_game'],
    STALE + ["env -u XDG_CONFIG_HOME build/pc/pc_game"],
    # `mkdir -p` makes the folder again
    STALE + ['mkdir -p "$T/config"', "build/pc/pc_game"],
    # an export beside the removed folder, not in it
    ['export X="$T.keep/c"', 'rm -rf "$T"', "build/pc/pc_game"],
    ['export X="$T"', 'rm -rf "$T/sub"', "build/pc/pc_game"],
    # the folder shapes act on their own paths: no run check while the export is stale
    STALE + ['rm -f "$HOME/other"', 'mkdir -p "$HOME/x"', 'mv a b', "T2=$(mktemp -d)", "unset XDG_CONFIG_HOME", "make pc"],
], ids=["subshell-as-prefix", "subshell-as-env", "override", "env-u", "mkdir-p", "sibling", "parent", "folder-shapes"])
def test_controls_clean(lines):
    assert lint(recipe(*lines)) == ([], [])


@pytest.mark.parametrize("lines", [
    ['export X="${T}/c"', 'rm -rf "$T"', "build/pc/pc_game"],
    ['export X="$T/c"', 'rm -rf "$X"', "build/pc/pc_game"],
    ['export X="$T/c"', 'mv "$T" "$T.old"', "build/pc/pc_game"],
    ['export X="$HOME/t/c"', "rm -rf ~/t/", "build/pc/pc_game"],
    ['T="$HOME/t"', 'export X="$T/c"', 'rm -rf "$HOME/t"', "build/pc/pc_game"],
    ["T=$(mktemp -d)", 'export X="$T/c"', 'rm -rf "$T"', "build/pc/pc_game"],
    ['T="$(mktemp -d -t mml.XXXX)"', 'export X="$T/c"', 'rm -rf -- "$T"', "build/pc/pc_game"],
    # a removal through `env`, `rmdir`, `unlink`, `git worktree remove`
    ['export X="$T/c"', 'env -u Y rm -rf "$T"', "build/pc/pc_game"],
    ['export X="$T/c"', 'rmdir "$T/c"', "build/pc/pc_game"],
    ['export X="$T/c"', 'unlink "$T/c"', "build/pc/pc_game"],
    ['export X="$T/c"', 'git -C /home/u/repo worktree remove --force "$T"', "build/pc/pc_game"],
    # self-break (m7-recipelint1 r1): a relative export without a `/`
    ["export X=cfg", 'rm -rf "$PWD/cfg"', "build/pc/pc_game"],
    ["export X=c", "rm -rf c", "build/pc/pc_game"],
    # a resolved `cd`: relative paths follow it
    ['cd "$T"', "export X=c", 'rm -rf "$T"', "build/pc/pc_game"],
    ['export X="$T/c"', 'cd "$T"', "rm -rf c", "build/pc/pc_game"],
    # the stale run through a redirection, `env`
    STALE + ["build/pc/pc_game > log 2>&1"],
    STALE + ["env MML_AUDIO=pulse build/pc/pc_game --listen"],
    # `mkdir -p` of the parent only makes the parent
    STALE + ['mkdir -p "$T"', "build/pc/pc_game"],
    # `mkdir` without -p repairs nothing here
    STALE + ['mkdir "$T/config"', "build/pc/pc_game"],
    # an `unset` then a plain assignment does not export it again, but an export after `unset` does
    STALE + ["unset XDG_CONFIG_HOME", 'export XDG_CONFIG_HOME="$T/config"', "build/pc/pc_game"],
], ids=["brace", "rm-var", "mv", "tilde", "home-var", "mktemp", "mktemp-quoted", "env-rm", "rmdir", "unlink",
        "worktree", "rel-pwd", "rel-plain", "cd-rel-export", "cd-rel-rm", "redirect", "env-run", "mkdir-parent", "mkdir-no-p",
        "re-export"])
def test_controls_l2(lines):
    found, _ = lint(recipe(*lines))
    assert rules(found) == ["L2"], (lines, found)


def test_no_path_notes_before_a_removal():
    assert lint(recipe('cd "$R"', "export MML_AUDIO=pulse", 'export X="../c"', "make pc")) == ([], [])


def test_pwd_after_cd_and_no_env_builtins():
    found, _ = lint(recipe("make pc", 'cd /x', 'rm -rf "$PWD"'))
    assert has(found, "L1", "after a `cd`")
    assert lint(recipe(*STALE, 'echo "$XDG_CONFIG_HOME"', "true", "unset XDG_CONFIG_HOME", "make pc")) == ([], [])


def test_unset_then_plain_assignment_is_not_exported():
    assert lint(recipe(*STALE, "unset XDG_CONFIG_HOME", 'XDG_CONFIG_HOME="$T/config"', "build/pc/pc_game")) == ([], [])


@pytest.mark.parametrize("line", [
    "source env.sh", ". env.sh", 'eval "$CMD"', "play() { make pc; }", "cat <<EOF > s.sh", 'find "$T" -delete',
    'find "$T" -exec rm {} +', "set -a", "(", "exec build/pc/pc_game", "shopt -s dotglob", "alias rm=true",
    'xargs rm -rf < list', 'sudo rm -rf "$T"', "bash -c 'rm -rf $T'", "rsync -a --delete a/ b/", "git clean -fdx",
    "export -f play", 'export "X=$T/c"', "X+=/c", 'echo "$?"', 'echo "$1"', "rm -rf $T", 'rm -rf "$T"/*',
    'rm -rf "$T" && make pc', 'rm -rf "$T"; make pc', 'rm -rf "$T" &', 'make pc || true', "make pc \\", "`make pc`",
    'echo "$(date)"', "cd -", "cd", "make |& tee log", "diff <(a) <(b)", "make pc >| log", "~user/bin/x", "a~b",
    'echo "${X:-y}"', "for i in 1 2; do make; done", "if true; then make; fi", "{ make; }", "! make", "rm -i x",
    "mv -t dir a", "unset -f play", '"$CMD"', 'env -S "a b"', "nice", "timeout x make", "command -v make",
    "printf -v X %s y", "builtin cd /", "wait", "exit 0", 'echo "unclosed', "echo 'unclosed",
    'git -c a=b worktree remove "$T"', "rmdir -p a/b", "> log make", "make pc >", "| tail", "make pc |",
    # self-break (m7-recipelint1 r1)
    'busybox rm -rf "$T"', "make 3>log", '"" x', "make 3<in",
    # m7-recipelint1fix r1: shapes the format dropped (wrappers but `env -u`/`env NAME=`, pipelines, `ln`, `printf`, tools
    # given by their path, shells, interpreters with inline code, `find`/`rsync`, git other than clone/checkout/worktree
    # remove, options from variables, special names)
    "env --unset=X make", "env -i make", "env - make", 'nice -n 5 rm -rf "$T"', 'timeout 60 rm -rf "$T"', "time make pc",
    "command make pc", "setsid -w make pc", "nohup make pc", "/bin/rm -rf x", "/usr/bin/env make", "./mkdir -p x",
    "make pc 2>&1 | tail -n 3", "echo a | cat", 'ln -s "$T" "$L"', "printf %s x", "bash x.sh", "sh", "/bin/sh -c x",
    "python3 -c 'import os'", "perl -e 1", ".venv/bin/python -m pytest", 'python3 "$S"', "awk 1 f", 'find "$T" -name x',
    "rsync -a a/ b/", 'git rm -r "$T"', "git checkout -- .", 'git -C "$R" reset --hard', 'git clone --template=t a b',
    "git -C r clone a b", "git worktree add x", "env env make", "X=1 env make", "PATH=/x make", "export PATH=/x",
    "unset HOME", "HOME=/x", "env -u PATH make", "export LD_PRELOAD=x.so", 'cd -P /x', '"${D}m" -rf x', '"$D/rm" -rf x',
    "mktemp -d", "T=$(mktemp)",
])
def test_constructs_outside_the_format_are_findings(line):
    found, _ = lint(recipe("make pc", line))
    assert has(found, "L1", NOT_LINE), (line, found)


@pytest.mark.parametrize("lines,words", [
    (['export X="$T/c"', 'cd "$T/.."', "rm -rf t", "build/pc/pc_game"], "relative after the `cd`"),
    (['export X="$T/c"', 'rm -rf "$T/../t"', "build/pc/pc_game"], "has a `..`"),
    (['export X="$T/c"', "T=/tmp/x", 'rm -rf "$T"', "build/pc/pc_game"], "assigned after a line used it unset"),
    (['export X="$HOME/t/c"', "rm -rf /home/u/t", "build/pc/pc_game"], "mix `$HOME` and a literal home path"),
    (['export X="$T/c"', 'rm -rf "$T"', 'mv "$U" "$T"', "unset X", "make pc"], "in or over a removed folder"),
    (['XDG_CONFIG_HOME="$T/config"', 'rm -rf "$T"', "build/pc/pc_game"], "never exported or unset in the block"),
    (['export X="$T/c"', 'git -C /r worktree remove t', "make pc"], "relative path under `-C`"),
    (['cd "$T/.."', "export X=c", 'rm -rf "$T"', "make pc"], "relative after the `cd`"),
    (['export X="$T/c"', 'rm -rf "$T"', 'cd "$T"', "unset X", "make pc"], "a removed folder: the `cd` fails"),
], ids=["cd-relative", "dotdot", "reassigned", "home-literal", "mv-into", "maybe-inherited", "worktree-relative",
        "cd-relative-export", "cd-into-removed"])
def test_unchecked_notes_and_no_finding(lines, words):
    found, notes = lint(recipe(*lines))
    assert found == [] and has(notes, "L2", words), (found, notes)


@pytest.mark.parametrize("body,words", [
    (sh_fence("make pc", lang="powershell"), "powershell"),
    ("| Command to paste |\n|---|\n| `make pc` |\n", "backticked entr"),
    ("1. `make`\n", "backticked entr"),
    ("1. Build it and `make pc`\n", "backticked entr"),
    ("Command: make pc\n", None),
])
def test_free_form_control_inputs(body, words):
    found, notes = lint(body)
    assert has(found, "L1", NO_BLOCK)
    if words:
        assert has(notes, "L1", words), notes


def test_free_form_beside_a_recipe_block_is_a_note_not_a_pass():
    found, notes = lint(recipe("make pc") + sh_fence(*STALE, "build/pc/pc_game"))
    assert found == [] and has(notes, "L1", "free-form commands are not checked")


def test_no_free_form_notes_where_no_recipe_is_wanted():
    assert lint(sh_fence(*STALE, "make pc") + "1. `make pc`\n", brief="# T\n## Do\n1. Write a tool.\n") == ([], [])
    assert lint(sh_fence("make pc"), brief=None) == ([], [])


def test_text_fences_give_no_note():
    assert lint(recipe("make pc") + sh_fence("make pc", lang="text")) == ([], [])


# ---------------------------------------------------------------- [L1] format rules
def test_l1_header_lines():
    found, _ = lint(recipe("make pc", env=None))
    assert has(found, "L1", "declares no environment")
    found, _ = lint(recipe("make pc", env=""))
    assert has(found, "L1", "`# env:` with no environment")
    found, _ = lint(recipe("make pc", rev=None))
    assert has(found, "L1", "pins no revision")
    found, _ = lint(recipe("make pc", rev="85c1f87f74"))
    assert has(found, "L1", "not a full 40-hex sha")
    found, _ = lint(recipe("make pc", f"# rev: {'b' * 40}"))
    assert has(found, "L1", "two different revisions")
    assert lint(recipe("make pc", f"# rev: {SHA}")) == ([], [])


def test_l1_unclosed_block():
    found, _ = lint("```recipe\n# env: x\n# rev: " + SHA + "\nmake pc\n")
    assert has(found, "L1", "not closed")


def test_each_block_is_its_own_shell():
    two = recipe(*STALE) + recipe("build/pc/pc_game")
    assert lint(two) == ([], [])
    found, _ = lint(recipe(*STALE, "build/pc/pc_game") + recipe("make pc"))
    assert rules(found) == ["L2"]


def test_comments_quotes_and_shapes_in_the_format():
    lines = ["# a comment", "", "R=~/mml-rel", 'git clone /home/u/MML1 "$R"', f'git -C "$R" checkout {SHA}  # pin',
             "T=$(mktemp -d)", 'export XDG_CONFIG_HOME="$T/config" XDG_DATA_HOME="$T/data"', 'cd "$R"',
             "make pc -j16 > build.log 2>&1", "'build/pc/pc_game' --listen < /dev/null", 'echo "a|b; c && d"',
             "unset XDG_CONFIG_HOME XDG_DATA_HOME", 'rm -rf "$T"', "build/pc/pc_game", 'export MML_AUDIO=pulse',
             "make pc", "env FOO=1 make pc", "env -u FOO -u BAR BAZ=1 make pc", ".venv/bin/python tools/x.py -q",
             'git -C "$R" worktree remove -f "$R/w"', "export MML_AUDIO", "unset -v MML_AUDIO", 'rm "-rf" "$T"', "rm -rf $HOME/x", "mkdir -p ~/x",
             "cp -r a b", 'mv -f "$T" "$T.old"', "true", ": noop"]
    assert lint(recipe(*lines)) == ([], [])


# ---------------------------------------------------------------- trigger and sections
def test_trigger():
    assert lint("Some prose.\n", brief="# T\nRecord it in the \"Release listening check\" item.\n") == ([], [])
    assert lint("Some prose.\n", brief="# T\n## Why\nRelease recipes failed.\n## Do\n1. Write a tool.\n") == ([], [])
    assert lint("Some prose.\n", brief=None) == ([], [])
    for brief in (BRIEF, "# T\n## Do\n1. The two user checks are the user's: prepare their exact commands.\n",
                  "# T\nGive the exact commands for each user check.\n"):
        found, _ = lint("Some prose.\n", brief=brief)
        assert has(found, "L1", NO_BLOCK), brief
    found, _ = recipelint.lint_text("# r\n## Summary\nnothing\n", BRIEF)
    assert has(found, "L1", "no section for it")


def test_sections():
    # `For the user's ruling` is no recipe section; a sub-heading stays inside the section; a block elsewhere is a note
    found, _ = recipelint.lint_text("# r\n## For the user's ruling\n" + recipe("make pc"), BRIEF)
    assert has(found, "L1", "no section for it")
    assert recipelint.lint_text("# r\n## For the user\n### Desktop check\n" + recipe("make pc") + "## Checks\nx\n",
                                BRIEF) == ([], [])
    for h in ("## User checks", "## Release recipe", "### Release listening", "## Acceptance"):
        assert recipelint.lint_text(f"# r\n{h}\n" + recipe("make pc"), BRIEF) == ([], []), h
    found, notes = recipelint.lint_text("# r\n## For the user\nx\n## Other\n" + recipe("make pc"), BRIEF)
    assert has(found, "L1", NO_BLOCK) and has(notes, "L1", "outside a recipe section")
    # a block is checked whatever the brief says
    found, _ = recipelint.lint_text("# r\n## Other\n" + recipe(*STALE, "make pc"), None)
    assert rules(found) == ["L2"]
    # a heading inside a fence is no heading
    assert recipelint.lint_text("# r\n```text\n## For the user\n```\n", BRIEF)[0][0][2].startswith("the brief asks")


def test_recall_reldry3_r1():
    """m7-reldry3 r1's report (free-form, before the format existed) gives the [L1] finding."""
    rep = Path.home() / "MML1-lane4/.team/m7-reldry3-r1-report.md"
    brief = Path.home() / "MML1/.team/m7-reldry3-r1-task.md"
    if not rep.exists() or not brief.exists():
        pytest.skip("m7-reldry3 r1 report or brief not on this machine")
    found, notes = recipelint.lint_text(rep.read_text(), brief.read_text())
    assert has(found, "L1", NO_BLOCK) and notes


# ---------------------------------------------------------------- m7-recipelint1 r1 review (fix round r1)
# Each review case was silent ([], []) or crashed at 433b8b4f03; the format now rejects the shape or keeps it exact.
def test_review1_wrapper_by_path_is_no_recipe_line():
    for line in ('/usr/bin/env rm -rf "$T"', '/usr/bin/nice rm -rf "$T"', 'env /bin/rm -rf "$T"', 'env env rm -rf "$T"'):
        found, _ = lint(recipe('export X="$T/c"', line, "build/pc/pc_game"))
        assert has(found, "L1", NOT_LINE), (line, found)


def test_review2_option_from_a_variable_is_no_recipe_line():
    for lines in (["FLAG=-c", 'export X="$T/c"', """bash "$FLAG" 'rm -rf "$T"'""", "build/pc/pc_game"],
                  ["F=-delete", 'export X="$T/c"', 'find "$T" "$F"', "build/pc/pc_game"],
                  ["S=clean", 'git "$S" -fdx', "make pc"], ["O=-rf", 'rm "$O" "$T"', "make pc"],
                  ["O=--version", 'mkdir "$O" -p "$T/c"', "make pc"], ['"$P" x'], ['"${P}m" -rf x'],
                  ['FLAG=-c', 'python3 "$FLAG" x']):
        found, _ = lint(recipe(*lines))
        assert has(found, "L1", NOT_LINE), (lines, found)


def test_review3_pipeline_is_no_recipe_line():
    """no pipelines at all: their parts run at once, so a repair in one part is no repair for another."""
    found, _ = lint(recipe('export X="$T/c"', 'rm -rf "$T"', 'mkdir -p "$T/c" | build/pc/pc_game'))
    assert has(found, "L1", "a pipeline"), found


def test_review4_inherited_export_kept_symbolically():
    found, _ = lint(recipe("export XDG_CONFIG_HOME", 'rm -rf "$XDG_CONFIG_HOME"', "build/pc/pc_game"))
    assert rules(found) == ["L2"] and has(found, "L2", "XDG_CONFIG_HOME still exported"), found
    # a removal elsewhere: the terminal's value is unknown, so a note, never a pass
    found, notes = lint(recipe("export XDG_CONFIG_HOME", 'rm -rf "$HOME/.config"', "build/pc/pc_game"))
    assert found == [] and has(notes, "L2", "exports the terminal's value"), (found, notes)
    # repaired, given a value, unset, or unset before the export (exported with no value): clean
    for lines in (["export XDG_CONFIG_HOME", 'rm -rf "$XDG_CONFIG_HOME"', 'mkdir -p "$XDG_CONFIG_HOME"', "make pc"],
                  ["export XDG_CONFIG_HOME", 'rm -rf "$T"', 'XDG_CONFIG_HOME="$HOME/.c"', "make pc"],
                  ["export XDG_CONFIG_HOME", 'rm -rf "$T"', "unset XDG_CONFIG_HOME", "make pc"],
                  ["unset XDG_CONFIG_HOME", "export XDG_CONFIG_HOME", 'rm -rf "$T"', "make pc"],
                  ["export XDG_CONFIG_HOME", 'rm -rf "$T"', "env -u XDG_CONFIG_HOME make pc"]):
        assert lint(recipe(*lines)) == ([], []), lines


def test_review5_root_paths():
    assert lint(recipe("export X=/", 'rm -rf "$T"', "build/pc/pc_game")) == ([], [])
    for lines in (["export X=/", "rm -rf /", "build/pc/pc_game"], ['export X="$T/c"', "rm -rf /", "build/pc/pc_game"],
                  ["export X=//", "rm -rf /.", "make pc"], ['export X="$HOME"', "rm -rf /", "make pc"]):
        found, _ = lint(recipe(*lines))
        assert rules(found) == ["L2"], (lines, found)
    found, notes = lint(recipe("export X=/home", 'rm -rf "$HOME/t"', "make pc"))
    assert found == [], found
    assert lint(recipe('export X="$HOME/t"', "mkdir -p /", 'rm -rf /home', "make pc"))[1]   # mixed home forms: a note


def test_selfbreak_untouched_env_name_removed():
    """`rm -rf "$XDG_CONFIG_HOME"` with the name never exported, set or unset: the terminal may export it."""
    found, notes = lint(recipe('rm -rf "$XDG_CONFIG_HOME"', "build/pc/pc_game"))
    assert found == [] and has(notes, "L2", "never exported or unset in the block"), (found, notes)
    assert lint(recipe('rm -rf "$XDG_CONFIG_HOME"', "unset XDG_CONFIG_HOME", "make pc")) == ([], [])


def test_selfbreak_unset_name_expands_empty():
    """after `unset T`, `"$T/c"` is `/c`, and `mkdir -p ""` makes nothing."""
    found, _ = lint(recipe("T=/a", "export X=/c", "unset T", 'rm -rf "$T/c"', "make pc"))
    assert rules(found) == ["L2"], found
    for mk in ("mkdir -p ''", 'mkdir -p "$D"'):
        found, _ = lint(recipe('export XDG_CONFIG_HOME="$T/config"', 'cd "$T/config"', 'rm -rf "$T"', "unset D", mk, "make pc"))
        assert rules(found) == ["L2"], (mk, found)


def test_no_crash_on_any_mix_of_the_shapes():
    """every mix of allowed and rejected shapes gives findings or notes, never an exception."""
    import random
    pool = ["export X=/", "export X=", "export X", 'export X="$T/c"', "export XDG_CONFIG_HOME", 'rm -rf "$T"', "rm -rf /",
            "rm -rf /.", 'rm -rf "$X"', "rm -rf ~", 'mkdir -p "$T/c"', "mkdir -p /", 'cd "$T"', "cd /", "cd ..",
            "unset X", "X=/", 'T="$HOME"', "T=$(mktemp -d)", 'mv "$T" /', 'mv / "$T"', 'git worktree remove "$X"',
            'git -C / worktree remove ""', 'rm ""', "make pc", "build/pc/pc_game", 'env -u X make', 'env X=/ make',
            'X="" make', "echo | x", '"$X"', "rm -rf $X", 'cd "$X"', "unset XDG_CONFIG_HOME", 'export Y="$X"',
            "rmdir /", "unlink /", '> "$T" make', 'make > "$X"', "~", "rm -rf ~/", 'rm -rf "${T}"//', "export X=..",
            "cd /..", 'export X="$PWD"', "mkdir -p ''", "rm -- -", "rm -rf -- /",
            # m7-recipelint1fix2 r1: the template edges
            "mkdir -p -- -p", "mkdir -p --help /", "mkdir --", "git worktree remove -- --force", "git clone worktree /",
            "git -C worktree checkout x", 'mkdir -p "$U"--help /', "env -u X Y=1 -u Z make", "git -C"]
    rnd = random.Random(20261127)
    for _ in range(3000):
        lines = [rnd.choice(pool) for _ in range(rnd.randint(1, 7))]
        recipelint.lint_text(HEAD + recipe(*lines), BRIEF)


# ---------------------------------------------------------------- m7-recipelint1fix r1 review (fix round r2)
# Every allowed shape is an exact positional token template; a word is never taken for a subcommand or an option by its
# spelling alone. Each test fails at 73bc163d5f (silent there, or a removal invented) and passes now.
GSTALE = ["export X=/a/c", "rm -rf /a"]


def test_review_fix2_git_subcommand_by_position():
    """a clone source, a checkout revision or a `-C` folder named `worktree` is no removal: the run check applies."""
    for line in ("git clone worktree /dest", "git checkout worktree", "git -C worktree checkout main"):
        found, notes = lint(recipe(*GSTALE, line))
        assert rules(found) == ["L2"] and has(found, "L2", line) and notes == [], (line, found, notes)
    # and no removal is invented: `/a` is not removed, so the later run is clean
    for line in ("git clone worktree /a", "git checkout /a", "git -C worktree checkout /a"):
        assert lint(recipe("export X=/a/c", line, "make pc")) == ([], []), line
    # `git -C worktree status` is outside the format (no `status` template): a finding, as at BASE
    found, _ = lint(recipe(*GSTALE, "git -C worktree status"))
    assert has(found, "L1", NOT_LINE), found
    # the real removal, with a `-C` folder named `worktree`, an operand named `remove` or `--force` after `--`
    for line in ("git -C worktree worktree remove /a", "git worktree remove --force -- /a", "git worktree remove -- /a"):
        found, _ = lint(recipe("export X=/a/c", line, "make pc"))
        assert rules(found) == ["L2"], (line, found)
    assert lint(recipe("export X=/a/c", "git worktree remove -- --force", "git worktree remove remove", "make pc")) \
        == ([], [])


@pytest.mark.parametrize("line", [
    "mkdir -p --help /a/c", "mkdir -p --bogus /a/c", "mkdir --parents -m 700 /a/c", "mkdir -p /a/c -m 700",
    "mkdir -p -p /a/c", "mkdir -p --parents /a/c", "mkdir -pv /a/c", 'mkdir -p "-p" /a/c', "mkdir -p /a/c --",
    'mkdir -p "$U"--help /a/c', 'mkdir -p "$U$V"-m /a/c', "mkdir -p", "mkdir -p --",
])
def test_review_fix2_mkdir_outside_the_repair_template(line):
    """`mkdir -p [--] DIR ...` exactly: any other option is no recipe line, and the folder is not taken as made."""
    found, _ = lint(recipe(*GSTALE, line, "build/pc/pc_game"))
    assert has(found, "L1", NOT_LINE) and has(found, "L2", "build/pc/pc_game"), (line, found)


def test_review_fix2_mkdir_repair_template():
    for line in ("mkdir -p -- /a/c", "mkdir -p /a/c", "mkdir --parents /a/c", "mkdir -p -- -- /a/c", "mkdir -p /a/c > log",
                 "env -u Y mkdir -p /a/c", 'mkdir -p "$HOME"-x /a/c'):
        assert lint(recipe(*GSTALE, line, "build/pc/pc_game")) == ([], []), line
    # `mkdir -- -p /a/c` is the plain `mkdir` of `-p` and `/a/c`: no repair credited
    found, _ = lint(recipe(*GSTALE, "mkdir -- -p /a/c", "build/pc/pc_game"))
    assert rules(found) == ["L2"], found


@pytest.mark.parametrize("line", [
    "rm /a -rf", "mv /a /a.old -f", "git worktree remove -f -f /a", "git worktree remove /a --force", "git -C -C worktree remove /a",
    "git checkout main --", "env -u X Y=1 -u Z make pc", "-p make", "T=$(mktemp -d --help)", "T=$(mktemp -d -u)",
    "T=$(mktemp -d -p /x)", "T=$(mktemp -d a b)", "T=$(mktemp -d -- a)",
])
def test_selfbreak_fix2_outside_the_templates(line):
    """self-break over the template table: an option after an operand, a doubled or extra option, a word in the
    program's place after `env`'s assignments, `mktemp` options other than `-t`."""
    found, _ = lint(recipe("make pc", line))
    assert has(found, "L1", NOT_LINE), (line, found)


def test_selfbreak_fix2_operands_spelled_like_options():
    """after `--` a word that looks like an option is an operand (a path), as the tools read it."""
    assert lint(recipe(*GSTALE, "unset X", "rm -rf -- -r", "rm -- -rf", "mv -f -- -n /b", "mkdir -p -- -p",
                       "T=$(mktemp -d -t)", "T2=$(mktemp -d mkdir)", "make pc")) == ([], [])


# ---------------------------------------------------------------- the command line
def test_cli(tmp_path):
    rep, brief = tmp_path / "r.md", tmp_path / "b.md"
    brief.write_text(BRIEF)
    run = lambda *a: subprocess.run([sys.executable, str(ROOT / "tools/recipelint.py"), *a], capture_output=True, text=True)
    rep.write_text(HEAD + recipe("make pc"))
    p = run(str(rep), "--brief", str(brief))
    assert p.returncode == 0 and p.stdout.strip().splitlines()[-1] == "recipelint: 0 findings, 0 unchecked notes"
    rep.write_text(HEAD + recipe(*STALE, "make pc") + sh_fence("make pc"))
    p = run(str(rep), "--brief", str(brief))
    out = p.stdout.splitlines()
    assert p.returncode == 1 and out[0].startswith(f"recipelint: [L2] {rep}:9: ")
    assert out[1].startswith(f"recipelint: unchecked [L1] {rep}:11: ") and out[-1] == "recipelint: 1 finding, 1 unchecked note"
    assert run(str(tmp_path / "missing.md")).returncode == 2
