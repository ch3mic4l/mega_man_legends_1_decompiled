#!/usr/bin/env python3
"""Resolve team panes to their agent start arguments under the active model profile (config/team-profiles.yaml).

tools/team.sh runs this once and reads its output (no eval): one record per line, fields separated by the ASCII unit
separator 0x1F (no argument holds it; the helper refuses one that does):

    profile <US> NAME                                  the profile resolved (the file's active one unless --profile)
    KEY <US> claude|codex <US> ARG <US> ARG ...        per role key (coder, coder2 .. coder8, reviewer, reviewer2 .. 6):
                                                       the arguments after `herdr agent start NAME --kind KIND --`

`--show` prints the same as readable shell words instead. `--start-args NAME` (m7-claudefresh1) prints one pane's arguments only, one per line, for
Servbot's relaunch of an outdated Claude Code (config/servbot.yaml `claude.start`); NAME is the herdr name (`mml-coder2`) or the key (`coder2`), and a
pane whose spec is not `--agent` (default claude) is refused (exit 4), so a pane switched to another agent is never started as Claude. The profile file stays the source of truth (docs/team.md,
"Model profiles"):

  * groups: coders = mml-coder .. mml-coder4 and mml-coder7 / mml-coder8 (lanes 7-8, user 2026-12-01), hard_coders = mml-coder5 / mml-coder6, reviewers = mml-reviewer .. 6;
  * a group is a spec (agent, model, effort, autocompact, extra_flags), a reference "profile.group", or
    {per_pane: {mml-<key>: "profile.group"}} (profile mixed); references are followed, cycles refused;
  * claude: --model M [--effort E] -n TITLE --remote-control TITLE EXTRA... (its autocompact lives in each worktree's
    .claude/settings.json, not on the command line; EXTRA, m7-tokstartu1, is e.g. `--disallowedTools=Artifact,...` for
    reviewers that share ~/MML1 with the orchestrator and so cannot deny tools in a settings file of their own);
  * codex: -m M [-c model_reasoning_effort=E] [-c model_auto_compact_token_limit=N] EXTRA...;
  * for both agents each extra flag is split at its first space only (`-c a=["x","y"]` keeps its quotes), and `"~/` in
    it becomes the home directory (Codex takes the TOML list as written, the hand-started panes used absolute paths).

The environment overrides of tools/team.sh keep working for the panes that still run the agent they were made for:
MML_CODER_MODEL (Claude coders 1-4), MML_CODER5_MODEL / MML_CODER6_MODEL (Claude coder5 / coder6), MML_REVIEWER_MODEL
and MML_REVIEWER_EFFORT (Codex reviewers).

The file may name an overlay (`overlay: FILE`, m7-cfgsplit1): an untracked file with today's `active` and per-pane picks, laid on top of it
(tools/cfgoverlay.py; mappings merge key by key, other values replace; a missing overlay is the file's own values, a broken one exit 2).

Exit status: 0 resolved; 3 the profile file does not exist (team.sh then keeps its built-in profile-opus lines);
2 the file is unusable (bad YAML, unknown active profile, a pane with no spec, ...), with the reason on stderr.
"""

import argparse
import os
import re
import shlex
import sys

import yaml

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cfgoverlay  # noqa: E402

KEYS = ["coder", "coder2", "coder3", "coder4", "coder5", "coder6", "coder7", "coder8",
        "reviewer", "reviewer2", "reviewer3", "reviewer4", "reviewer5", "reviewer6"]
AGENTS = ("claude", "codex")
US = "\x1f"


class ProfileError(Exception):
    pass


def group_of(key):
    if key in ("coder5", "coder6"):
        return "hard_coders"
    return "reviewers" if key.startswith("reviewer") else "coders"


def title_of(key):
    m = re.fullmatch(r"(coder|reviewer)(\d*)", key)
    base = "MML Coder" if m.group(1) == "coder" else "MML Reviewer"
    return f"{base} {m.group(2)}" if m.group(2) else base


def resolve(profiles, profile, group, key, seen=()):
    """The spec (a dict with `agent`) of pane mml-<key> in profiles[profile][group]."""
    where = f"{profile}.{group}"
    if where in seen:
        raise ProfileError(f"reference cycle: {' -> '.join(seen + (where,))}")
    seen = seen + (where,)
    prof = profiles.get(profile)
    if not isinstance(prof, dict):
        raise ProfileError(f"{where}: no profile {profile!r}")
    node = prof.get(group)
    if node is None:
        raise ProfileError(f"{where}: missing")
    if isinstance(node, str):
        return resolve(profiles, *split_ref(node, where), key, seen)
    if not isinstance(node, dict):
        raise ProfileError(f"{where}: neither a spec, a reference nor per_pane")
    if "per_pane" in node:
        per = node["per_pane"]
        ref = per.get(f"mml-{key}") if isinstance(per, dict) else None
        if not isinstance(ref, str):
            raise ProfileError(f"{where}.per_pane: no entry for mml-{key}")
        return resolve(profiles, *split_ref(ref, f"{where}.per_pane.mml-{key}"), key, seen)
    if node.get("agent") not in AGENTS:
        raise ProfileError(f"{where}: agent {node.get('agent')!r} is not one of {', '.join(AGENTS)}")
    if not node.get("model"):
        raise ProfileError(f"{where}: no model")
    return node


def split_ref(ref, where):
    parts = ref.split(".")
    if len(parts) != 2 or not all(parts):
        raise ProfileError(f"{where}: reference {ref!r} is not profile.group")
    return parts[0], parts[1]


def split_flag(flag, home):
    flag = str(flag).strip()
    out = flag.split(None, 1)
    if home:
        out = [w.replace('"~/', f'"{home}/') for w in out]
    return out


def start_args(spec, key, env, home):
    agent = spec["agent"]
    model, effort = str(spec["model"]), spec.get("effort")
    if agent == "claude":
        override = {"coder5": "MML_CODER5_MODEL", "coder6": "MML_CODER6_MODEL"}.get(
            key, "MML_CODER_MODEL" if group_of(key) == "coders" else None)
        if override and env.get(override):
            model = env[override]
        title = title_of(key)
        args = ["--model", model]
        if effort:
            args += ["--effort", str(effort)]
        args += ["-n", title, "--remote-control", title]
        for flag in spec.get("extra_flags") or []:
            args += split_flag(flag, home)
        return args
    if group_of(key) == "reviewers":
        model = env.get("MML_REVIEWER_MODEL") or model
        effort = env.get("MML_REVIEWER_EFFORT") or effort
    args = ["-m", model]
    if effort:
        args += ["-c", f"model_reasoning_effort={effort}"]
    if spec.get("autocompact"):
        args += ["-c", f"model_auto_compact_token_limit={int(spec['autocompact'])}"]
    for flag in spec.get("extra_flags") or []:
        args += split_flag(flag, home)
    return args


def load(path):
    """The profile file with the overlay it names (`overlay: FILE`, tools/cfgoverlay.py: the per-day `active` and per-pane picks) laid on top;
    a missing overlay is the file's own values."""
    try:
        data = cfgoverlay.load(path)
    except cfgoverlay.OverlayError as e:
        raise ProfileError(str(e))
    if not isinstance(data, dict) or not isinstance(data.get("profiles"), dict):
        raise ProfileError(f"{path}: no profiles mapping")
    return data


def argv_keys(argv, a):
    """True when role keys were given on the command line (argparse fills in the default list otherwise)."""
    return a.keys is not KEYS


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--file", required=True, help="the profile file (config/team-profiles.yaml)")
    ap.add_argument("--profile", help="resolve this profile instead of the file's active one")
    ap.add_argument("--show", action="store_true", help="readable shell words instead of the records team.sh reads")
    ap.add_argument("--start-args", metavar="NAME", help="only this pane's arguments, one per line (Servbot's Claude relaunch)")
    ap.add_argument("--agent", default="claude", choices=AGENTS, help="with --start-args: the agent the pane must run (default claude; else exit 4)")
    ap.add_argument("keys", nargs="*", default=KEYS, help="role keys (default: all fourteen panes)")
    a = ap.parse_args(argv)
    if a.start_args is not None and (a.show or argv_keys(argv, a)):
        ap.error("--start-args takes no role keys and no --show")
    if not os.path.exists(a.file):
        print(f"team_profile: {a.file} does not exist", file=sys.stderr)
        return 3
    try:
        data = load(a.file)
        active = a.profile or data.get("active")
        if not isinstance(active, str) or active not in data["profiles"]:
            raise ProfileError(f"{a.file}: active profile {active!r} is not in profiles")
        if a.start_args is not None:
            key = a.start_args[4:] if a.start_args.startswith("mml-") else a.start_args
            if key not in KEYS:
                raise ProfileError(f"unknown pane {a.start_args!r}")
            spec = resolve(data["profiles"], active, group_of(key), key)
            if spec["agent"] != a.agent:
                print(f"team_profile: mml-{key} runs {spec['agent']} in profile {active}, not {a.agent}", file=sys.stderr)
                return 4
            args = start_args(spec, key, os.environ, os.environ.get("HOME", ""))
            bad = [x for x in args if US in x or "\n" in x or not x]
            if bad:
                raise ProfileError(f"mml-{key}: argument {bad[0]!r} is empty or holds a separator")
            print("\n".join(args))
            return 0
        lines = [f"profile {active}" if a.show else f"profile{US}{active}"]
        for key in a.keys:
            if key not in KEYS:
                raise ProfileError(f"unknown role key {key!r}")
            spec = resolve(data["profiles"], active, group_of(key), key)
            args = start_args(spec, key, os.environ, os.environ.get("HOME", ""))
            bad = [x for x in args if US in x or "\n" in x or not x]
            if bad:
                raise ProfileError(f"mml-{key}: argument {bad[0]!r} is empty or holds a separator")
            if a.show:
                lines.append(f"mml-{key}: --kind {spec['agent']} -- " + " ".join(shlex.quote(x) for x in args))
            else:
                lines.append(US.join([key, spec["agent"], *args]))
    except ProfileError as e:
        print(f"team_profile: {e}", file=sys.stderr)
        return 2
    print("\n".join(lines))
    return 0


if __name__ == "__main__":
    sys.exit(main())
