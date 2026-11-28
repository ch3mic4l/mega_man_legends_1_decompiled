"""Shared, inert Markdown inputs for the two recipe lint entry points."""

import pytest

SHA = "a" * 40
BRIEF = "# Task m7-x\n## Do\n1. Prepare release recipes for the two checks.\n"
SECTION = f"## For the user\nEnvironment: `desktop`.\nRevision: `{SHA}`\n\n"
METADATA_TABLE = "| Expected command output | Revision |\n|---|---|\n| `desktop` | `aaaaaaa` |\n"

EXPORT = 'export XDG_CONFIG_HOME="$T/config"'
REMOVE = 'rm -rf "$T"'
UNSET = "unset XDG_CONFIG_HOME"
RUN = "build/pc/pc_game"
REPAIR = 'mkdir -p "$T/config"'
STALE = (EXPORT, REMOVE)
NO_BLOCK = ("L1", "no ```recipe block")
NOT_LINE = ("L1", "not a recipe line")
STALE_EXPORT = ("L2", "XDG_CONFIG_HOME still exported")
UNCHECKED_INLINE = ("L1", "backticked entry in the recipe section outside")


def recipe(*lines):
    return f"```recipe\n# env: desktop\n# rev: {SHA}\n" + "\n".join(lines) + "\n```\n"


# Expected findings and unchecked notes are separate. An empty tuple means no diagnostics of that kind.
CASES = [
    pytest.param("No commands supplied.\n", (NO_BLOCK,), (), id="command-revision-only"),
    pytest.param(METADATA_TABLE, (NO_BLOCK,), (UNCHECKED_INLINE,), id="command-output-column"),
    pytest.param(recipe("make pc"), (), (), id="command-recipe"),
    pytest.param(
        "```sh\n" + "\n".join((*STALE, RUN)) + "\n```\n",
        (NO_BLOCK,), (("L1", "free-form commands are not checked"),), id="command-free-form-fence",
    ),
    pytest.param(
        recipe("export XDG_CONFIG_HOME", 'rm -rf "$XDG_CONFIG_HOME"', RUN),
        (STALE_EXPORT,), (), id="inherited-export-stale",
    ),
    pytest.param(
        recipe("export XDG_CONFIG_HOME", 'rm -rf "$HOME/.config"', RUN),
        (), (("L2", "exports the terminal's value"),), id="inherited-export-unknown",
    ),
    pytest.param(
        recipe("export XDG_CONFIG_HOME", 'rm -rf "$XDG_CONFIG_HOME"', UNSET, RUN),
        (), (), id="inherited-export-unset",
    ),
    pytest.param(
        recipe(EXPORT, '/usr/bin/env rm -rf "$T"', RUN),
        (NOT_LINE,), (), id="wrapper-absolute",
    ),
    pytest.param(
        recipe(EXPORT, 'env env rm -rf "$T"', RUN),
        (NOT_LINE,), (), id="wrapper-nested",
    ),
    pytest.param(recipe(*STALE, f"env -u XDG_CONFIG_HOME {RUN}"), (), (), id="wrapper-env-unset"),
    pytest.param(
        recipe("FLAG=-rf", EXPORT, 'rm "$FLAG" "$T"', RUN),
        (NOT_LINE,), (), id="expanded-option",
    ),
    pytest.param(
        recipe("FLAG=-c", EXPORT, """bash "$FLAG" 'rm -rf "$T"'""", RUN),
        (NOT_LINE,), (), id="expanded-shell-option",
    ),
    pytest.param(
        recipe('DIR="$T"', EXPORT, 'rm -rf "$DIR"', "unset DIR XDG_CONFIG_HOME", RUN),
        (), (), id="expanded-operand",
    ),
    pytest.param(
        recipe('DIR="$T"', EXPORT, 'rm -rf "$DIR"', "unset DIR", RUN),
        (STALE_EXPORT,), (), id="expanded-removal-stale",
    ),
    pytest.param(
        recipe(*STALE, 'DIR="$T/config"', 'mkdir -p "$DIR"', RUN),
        (), (), id="expanded-repair-clears-stale",
    ),
    pytest.param(
        recipe(*STALE, f"false && {UNSET}", RUN),
        (NOT_LINE, STALE_EXPORT), (), id="conditional-and",
    ),
    pytest.param(
        recipe(*STALE, f"true || {UNSET}", RUN),
        (NOT_LINE, STALE_EXPORT), (), id="conditional-or",
    ),
    pytest.param(recipe(*STALE, UNSET, RUN), (), (), id="conditional-unconditional-unset"),
    pytest.param(
        recipe(*STALE, f"{REPAIR} | {RUN}"),
        (("L1", "a pipeline"),), (), id="pipeline-concurrent-repair",
    ),
    pytest.param(recipe(*STALE, REPAIR, RUN), (), (), id="pipeline-ordered-repair"),
    pytest.param(
        recipe(EXPORT, f"({REMOVE})", RUN),
        (("L1", "a subshell"),), (), id="subshell-disk-removal",
    ),
    pytest.param(
        recipe(EXPORT, f"OUT=$({REMOVE})", RUN),
        (NOT_LINE,), (), id="subshell-command-substitution",
    ),
    pytest.param(
        recipe(*STALE, f"({UNSET})", RUN),
        (("L1", "a subshell"), STALE_EXPORT), (), id="subshell-unset-local",
    ),
    pytest.param(
        recipe(*STALE, f"({RUN})"),
        (("L1", "a subshell"),), (), id="subshell-inherits-export",
    ),
    pytest.param(
        recipe(f'XDG_CONFIG_HOME="$T/config" {RUN}', REMOVE, RUN),
        (), (), id="command-local-export",
    ),
    pytest.param(
        recipe(*STALE, EXPORT, RUN),
        (STALE_EXPORT,), (), id="reassignment-export-same-path",
    ),
    pytest.param(
        recipe(*STALE, 'XDG_CONFIG_HOME="$T/config"', RUN),
        (STALE_EXPORT,), (), id="reassignment-plain-same-path",
    ),
    pytest.param(
        recipe(*STALE, 'export XDG_CONFIG_HOME="$T.keep/config"', RUN),
        (), (), id="reassignment-unaffected-path",
    ),
]


def assert_diagnostics(actual, expected):
    assert len(actual) == len(expected), (actual, expected)
    for (rule, _, message), (expected_rule, fragment) in zip(actual, expected):
        assert rule == expected_rule and fragment in message, (actual, expected)
