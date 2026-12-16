#!/usr/bin/env python3
"""Static call-site contract lint for tools/**/*.py calls in shell, Makefile and hooks.

Finds every tools/**/*.py invocation written in tools/**/*.sh, Makefile and
.githooks/* (or explicit paths), reconstructs each target script's argparse
specification statically from its Python AST WITHOUT executing or importing the
target script, and validates each call site's literal arguments against that
parser.

Why static AST extraction instead of importing parser builders:
- Runs under system python3 in .githooks/pre-commit with zero third-party deps
  (no .venv required; target scripts that import pyyaml/pytest/elftools still work).
- Never executes target module top-level code or side effects.
- Fast (< 0.5 s over the whole tree; < 0.05 s when --staged has no matching files).

Variables and shell/Make expansions ($VAR, "$@", $(BASE), etc.) are skipped and
counted:
- A variable immediately following an option that takes a value (e.g. --base $(BASE)
  or --known "$KNOWN") is replaced by a type/choice-compatible placeholder so that
  option validation and missing-required-arg checks still run accurately.
- A quoted single variable in positional position (e.g. "$f") supplies one
  placeholder positional value.
- Opaque multi-word expansions ("$@", $*, "${arr[@]}", unquoted $ARGS, $(MT_ARGS))
  are skipped and suppress missing-required-argument errors while still checking
  every literal flag and literal choice in the call.

Usage:
  callsitelint.py [PATH ...]          check default targets (Makefile, .githooks/*, tools/**/*.sh)
  callsitelint.py --staged            pre-commit: check staged target files and staged tools/**/*.py
  callsitelint.py --root DIR          repository root (default: parent of tools/)
  callsitelint.py -v / --verbose      print checked calls and skip counts

Exit codes:
  0  clean
  1  one or more call-site contract findings
  2  usage or setup error
"""
from __future__ import annotations

import argparse
import ast
import os
import re
import subprocess
import sys
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any, Callable, Iterable


REPO_ROOT = Path(__file__).resolve().parent.parent

# Commands that never execute a tools/*.py argument passed to them.
NON_EXEC_COMMANDS = frozenset({
    "echo", "printf", "log", "warn", "die", "refuse", "info",
    "grep", "egrep", "fgrep", "rg", "sed", "awk", "cut", "tr", "sort", "uniq",
    "cat", "head", "tail", "less", "more", "tee", "wc",
    "rm", "cp", "mv", "ln", "ls", "stat", "chmod", "chown", "touch", "mkdir",
    "git", "sha1sum", "sha256sum", "md5sum", "cmp", "diff",
    "test", "[", "[[", "true", "false", "return", "exit", "export", "local",
    "declare", "typeset", "readonly", "unset", "shift", "read", "source", ".",
    "cd", "pwd", "dirname", "basename", "realpath", "readlink",
})

# Wrapper commands that precede the real command.
WRAPPER_SIMPLE = frozenset({
    "exec", "command", "builtin", "nohup", "time", "!", "if", "then", "else",
    "elif", "do", "while", "until",
})

PY_INTERP_RE = re.compile(
    r"^(?:.*/)?(?:python(?:3(?:\.\d+)?)?|\$\(PYTHON\)|\$\{PYTHON\}|\$PYTHON|"
    r"\$\(VENV_PYTHON\)|\$\{VENV_PYTHON\}|\$VENV_PYTHON|\$PY|\$\{PY\})$"
)

TOOLS_PY_RE = re.compile(r"(?:^|/)(tools/(?:[A-Za-z0-9_.-]+/)*[A-Za-z0-9_.-]+\.py)$")

# Shell variable / command substitution detection.
SHELL_VAR_RE = re.compile(r"(?<!\\)\$|\`")
MAKE_VAR_RE = re.compile(r"\$\([^)]*\)|\$\{[^}]*\}")
SHELL_OPAQUE_RE = re.compile(r"\$[@*]|\$\{[^}]*[@*][^}]*\}")
MAKE_OPAQUE_RE = re.compile(r"\$\((?:if|foreach|wildcard|shell)\b")
HEREDOC_RE = re.compile(r"<<-?\s*['\"]?([A-Za-z_][A-Za-z0-9_]*)['\"]?")
REDIR_RE = re.compile(r"(?:\d*)(?:<<<|<<|>>|>&\d+|>&|<&|&>>|&>|>|<)")
REDIR_FD_RE = re.compile(r"&\d+$")
VAR_ASSIGN_RE = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*=")
NEG_INT_RE = re.compile(r"^-\d+$")
MAKE_SHELL_RE = re.compile(r"\$\(shell\s+")
MAKE_ASSIGN_RE = re.compile(r"^[A-Za-z0-9_.-]+\s*(?:\?=|:=|=)\s*(.+)$")
VENDORED_TOOLS_DIRS = frozenset({
    "asm-differ", "imgui", "libchdr", "mkpsxiso", "maspsx", "decomp-permuter",
    "splat", ".git", "__pycache__",
})
_ARGPARSE_BLOCK_MARKERS = (
    "ArgumentParser",
    "add_argument",
    "add_subparsers",
    "add_parser",
    "add_mutually_exclusive_group",
    "add_argument_group",
    "parse_args",
    "parse_known_args",
)
_TOP_DEF_RE = re.compile(r"^(?:async\s+)?def\s+([A-Za-z_][A-Za-z0-9_]*)\b")


class _ParseError(Exception):
    """Raised by _SilentArgumentParser instead of calling sys.exit."""


class _ParseExit(Exception):
    """Raised by _SilentArgumentParser on --help / --version."""
    def __init__(self, status: int = 0) -> None:
        super().__init__(status)
        self.status = status


class _SilentArgumentParser(argparse.ArgumentParser):
    """ArgumentParser subclass that never prints or exits the process."""

    def error(self, message: str) -> None:  # type: ignore[override]
        raise _ParseError(message)

    def exit(self, status: int = 0, message: str | None = None) -> None:  # type: ignore[override]
        raise _ParseExit(status)

    def print_usage(self, file: Any = None) -> None:
        pass

    def print_help(self, file: Any = None) -> None:
        pass


@dataclass
class ParserSpec:
    """Statically reconstructed argparse specification for a Python script."""
    parsers: list[_SilentArgumentParser]
    uses_parse_known_args: bool = False
    has_dynamic_options: bool = False

    @property
    def parser(self) -> _SilentArgumentParser:
        return self.parsers[0]


@dataclass
class Token:
    """A single shell/Make token with quoting and dynamism metadata."""
    text: str
    quoted: str = ""  # "", "'", '"'
    is_dynamic: bool = False
    is_opaque: bool = False  # True if it can expand to 0 or multiple words/flags


@dataclass
class CallSite:
    """A single tools/**/*.py invocation extracted from a file."""
    file_path: str
    line: int
    script: str  # relative path like "tools/orch/mergetests.py"
    args: list[Token]
    make_branches: list[list[Token]] = field(default_factory=list)


@dataclass
class Finding:
    file_path: str
    line: int
    script: str
    message: str

    def format(self) -> str:
        return f"{self.file_path}:{self.line}: {self.script}: {self.message}"


# ---------------------------------------------------------------------------
# Static AST -> argparse.ArgumentParser reconstruction
# ---------------------------------------------------------------------------

def _eval_const(node: ast.AST, env: dict[str, Any]) -> tuple[bool, Any]:
    """Safely evaluate simple literal expressions and module constants."""
    if isinstance(node, ast.Constant):
        return True, node.value
    if isinstance(node, ast.UnaryOp) and isinstance(node.op, (ast.USub, ast.UAdd)):
        ok, val = _eval_const(node.operand, env)
        if ok and isinstance(val, (int, float)):
            return True, -val if isinstance(node.op, ast.USub) else +val
        return False, None
    if isinstance(node, ast.Name):
        if node.id in env:
            return True, env[node.id]
        if node.id == "int":
            return True, int
        if node.id == "float":
            return True, float
        if node.id == "str":
            return True, str
        if node.id == "REMAINDER":
            return True, argparse.REMAINDER
        if node.id == "OPTIONAL":
            return True, argparse.OPTIONAL
        if node.id == "ZERO_OR_MORE":
            return True, argparse.ZERO_OR_MORE
        if node.id == "ONE_OR_MORE":
            return True, argparse.ONE_OR_MORE
        if node.id == "SUPPRESS":
            return True, argparse.SUPPRESS
        return False, None
    if isinstance(node, ast.Attribute):
        if isinstance(node.value, ast.Name) and node.value.id == "argparse":
            if hasattr(argparse, node.attr):
                return True, getattr(argparse, node.attr)
        return False, None
    if isinstance(node, (ast.List, ast.Tuple, ast.Set)):
        items = []
        for elt in node.elts:
            ok, val = _eval_const(elt, env)
            if not ok:
                return False, None
            items.append(val)
        if isinstance(node, ast.Tuple):
            return True, tuple(items)
        if isinstance(node, ast.Set):
            return True, set(items)
        return True, items
    if isinstance(node, ast.Dict):
        out: dict[Any, Any] = {}
        for k, v in zip(node.keys, node.values):
            if k is None:
                return False, None
            ok_k, vk = _eval_const(k, env)
            if not ok_k:
                return False, None
            ok_v, vv = _eval_const(v, env)
            out[vk] = vv if ok_v else None
        return True, out
    if isinstance(node, ast.Call):
        # sorted(X), list(X), tuple(X), set(X), X.keys()
        if isinstance(node.func, ast.Name) and node.func.id in ("sorted", "list", "tuple", "set"):
            if len(node.args) == 1 and not node.keywords:
                ok, val = _eval_const(node.args[0], env)
                if ok and isinstance(val, (list, tuple, set, dict)):
                    seq = list(val.keys()) if isinstance(val, dict) else list(val)
                    try:
                        if node.func.id == "sorted":
                            return True, sorted(seq)
                        if node.func.id == "tuple":
                            return True, tuple(seq)
                        if node.func.id == "set":
                            return True, set(seq)
                        return True, seq
                    except TypeError:
                        return True, seq
        if isinstance(node.func, ast.Attribute) and node.func.attr == "keys" and not node.args:
            ok, val = _eval_const(node.func.value, env)
            if ok and isinstance(val, dict):
                return True, list(val.keys())
    if isinstance(node, ast.BinOp) and isinstance(node.op, ast.Add):
        ok_l, vl = _eval_const(node.left, env)
        ok_r, vr = _eval_const(node.right, env)
        if ok_l and ok_r:
            try:
                return True, vl + vr
            except TypeError:
                return False, None
    return False, None


def _collect_module_consts(tree: ast.Module) -> dict[str, Any]:
    """Collect simple module-level constant assignments for resolving choices/nargs."""
    env: dict[str, Any] = {}
    for stmt in tree.body:
        if isinstance(stmt, ast.Assign) and len(stmt.targets) == 1 and isinstance(stmt.targets[0], ast.Name):
            ok, val = _eval_const(stmt.value, env)
            if ok:
                env[stmt.targets[0].id] = val
        elif isinstance(stmt, ast.AnnAssign) and isinstance(stmt.target, ast.Name) and stmt.value is not None:
            ok, val = _eval_const(stmt.value, env)
            if ok:
                env[stmt.target.id] = val
    return env


def _is_argparse_ctor(call: ast.Call) -> bool:
    if isinstance(call.func, ast.Name) and call.func.id == "ArgumentParser":
        return True
    if isinstance(call.func, ast.Attribute) and call.func.attr == "ArgumentParser":
        return True
    return False


class _ParserBuilder:
    """Walks an AST block/function to populate a reconstructed _SilentArgumentParser."""

    def __init__(self, funcs: dict[str, ast.FunctionDef], consts: dict[str, Any]) -> None:
        self.funcs = funcs
        self.consts = consts
        self.root_parsers: list[_SilentArgumentParser] = []
        self.uses_parse_known_args = False
        self.uses_parse_args = False
        self.has_dynamic_options = False
        self._visited_funcs: set[str] = set()
        self._ctor_cache: dict[str, bool] = {}

    def build_from_module(self, tree: ast.Module) -> ParserSpec | None:
        # Look for ArgumentParser creation in priority order:
        # 1. main() if present (follows calls to helpers like mjs_parse/build_parser,
        #    while skipping sliced sub-mode dispatches like classify_main(argv[1:])).
        # 2. Dedicated builder functions (when there is no main()).
        # 3. Module top-level statements.
        # 4. Any other function (only when there is no main()).
        if "main" in self.funcs:
            env: dict[str, Any] = {}
            self._walk_stmts(self.funcs["main"].body, env)
        else:
            preferred = ["build_parser", "make_parser", "_build_parser", "create_parser", "get_parser", "parse_args"]
            ordered_funcs: list[ast.FunctionDef] = []
            seen: set[str] = set()
            for name in preferred:
                if name in self.funcs:
                    ordered_funcs.append(self.funcs[name])
                    seen.add(name)
            for name, fn in self.funcs.items():
                if name not in seen:
                    ordered_funcs.append(fn)

            for fn in ordered_funcs:
                if self._func_has_ctor(fn.name):
                    env = {}
                    self._walk_stmts(fn.body, env)
                    if self.root_parsers:
                        break

        if not self.root_parsers and self._subtree_has_ctor(tree) and "main" not in self.funcs:
            env = {}
            self._walk_stmts(tree.body, env)

        if not self.root_parsers:
            return None

        # Scan entire module for parse_known_args if we haven't seen parse_args
        if not self.uses_parse_args and not self.uses_parse_known_args:
            self._scan_parse_method(tree)

        return ParserSpec(
            parsers=self.root_parsers,
            uses_parse_known_args=(self.uses_parse_known_args and not self.uses_parse_args),
            has_dynamic_options=self.has_dynamic_options,
        )

    def _subtree_has_ctor(self, node: ast.AST) -> bool:
        for sub in ast.walk(node):
            if isinstance(sub, ast.Call) and _is_argparse_ctor(sub):
                return True
        return False

    def _func_has_ctor(self, name: str, seen: set[str] | None = None) -> bool:
        if name in self._ctor_cache:
            return self._ctor_cache[name]
        if seen is None:
            seen = set()
        if name in seen or name not in self.funcs:
            return False
        seen.add(name)
        fn = self.funcs[name]
        if self._subtree_has_ctor(fn):
            self._ctor_cache[name] = True
            return True
        for sub in ast.walk(fn):
            if isinstance(sub, ast.Call) and isinstance(sub.func, ast.Name):
                callee = sub.func.id
                if callee in self.funcs and not self._has_sliced_arg(sub):
                    if self._func_has_ctor(callee, seen):
                        self._ctor_cache[name] = True
                        return True
        self._ctor_cache[name] = False
        return False

    @staticmethod
    def _has_sliced_arg(call: ast.Call) -> bool:
        for arg in call.args:
            if isinstance(arg, ast.Subscript) and isinstance(arg.slice, ast.Slice):
                return True
        return False

    def _scan_parse_method(self, node: ast.AST) -> None:
        for sub in ast.walk(node):
            if isinstance(sub, ast.Call) and isinstance(sub.func, ast.Attribute):
                if sub.func.attr == "parse_known_args":
                    self.uses_parse_known_args = True
                elif sub.func.attr == "parse_args":
                    self.uses_parse_args = True

    def _make_parser(self, call: ast.Call) -> _SilentArgumentParser:
        kwargs: dict[str, Any] = {"add_help": True}
        for kw in call.keywords:
            if kw.arg in ("add_help", "allow_abbrev"):
                ok, val = _eval_const(kw.value, self.consts)
                if ok and isinstance(val, bool):
                    kwargs[kw.arg] = val
        return _SilentArgumentParser(**kwargs)

    def _apply_add_argument(self, target: Any, call: ast.Call, local_consts: dict[str, Any]) -> None:
        merged_consts = {**self.consts, **local_consts}
        pos_names: list[str] = []
        for a in call.args:
            if isinstance(a, ast.Starred):
                ok, val = _eval_const(a.value, merged_consts)
                if ok and isinstance(val, (list, tuple)) and all(isinstance(x, str) for x in val):
                    pos_names.extend(val)
                else:
                    self.has_dynamic_options = True
                    return
            else:
                ok, val = _eval_const(a, merged_consts)
                if ok and isinstance(val, str):
                    pos_names.append(val)
                else:
                    self.has_dynamic_options = True
                    return
        if not pos_names:
            return

        kwargs: dict[str, Any] = {}
        action_val: str | None = None
        for kw in call.keywords:
            if kw.arg is None:
                continue
            if kw.arg == "action":
                ok, val = _eval_const(kw.value, merged_consts)
                if ok and isinstance(val, str) and val in (
                    "store", "store_const", "store_true", "store_false",
                    "append", "append_const", "count", "help", "version", "extend",
                ):
                    kwargs["action"] = val
                    action_val = val
                else:
                    # Custom Action class: skip strict action handling, fall back to store
                    self.has_dynamic_options = True
            elif kw.arg == "nargs":
                ok, val = _eval_const(kw.value, merged_consts)
                if ok and (isinstance(val, int) or val in ("?", "*", "+", "...", argparse.REMAINDER)):
                    kwargs["nargs"] = val
            elif kw.arg == "required":
                ok, val = _eval_const(kw.value, merged_consts)
                if ok and isinstance(val, bool):
                    kwargs["required"] = val
            elif kw.arg == "dest":
                ok, val = _eval_const(kw.value, merged_consts)
                if ok and isinstance(val, str):
                    kwargs["dest"] = val
            elif kw.arg == "const":
                ok, val = _eval_const(kw.value, merged_consts)
                if ok:
                    kwargs["const"] = val
            elif kw.arg == "choices":
                ok, val = _eval_const(kw.value, merged_consts)
                if ok and isinstance(val, (list, tuple, set)):
                    seq = list(val)
                    if seq and all(isinstance(x, (str, int, float)) for x in seq):
                        kwargs["choices"] = seq
            elif kw.arg == "type":
                ok, val = _eval_const(kw.value, merged_consts)
                if ok and val in (int, float, str):
                    kwargs["type"] = val
            elif kw.arg == "default":
                ok, val = _eval_const(kw.value, merged_consts)
                if ok and val is argparse.SUPPRESS:
                    kwargs["default"] = argparse.SUPPRESS

        if action_val in ("store_const", "append_const") and "const" not in kwargs:
            kwargs["const"] = True
        if action_val == "version":
            kwargs.setdefault("version", "0")

        # Validate choices vs type compatibility
        if "choices" in kwargs and "type" in kwargs:
            t = kwargs["type"]
            if not all(isinstance(c, t) for c in kwargs["choices"]):
                kwargs.pop("type", None)

        try:
            target.add_argument(*pos_names, **kwargs)
        except (ValueError, TypeError, argparse.ArgumentError):
            # Fallback without choices/type/nargs if static approximation conflicted
            safe_kw = {k: v for k, v in kwargs.items() if k in ("action", "required", "nargs", "const", "dest")}
            try:
                target.add_argument(*pos_names, **safe_kw)
            except (ValueError, TypeError, argparse.ArgumentError):
                pass

    def _apply_add_subparsers(self, target: Any, call: ast.Call, local_consts: dict[str, Any]) -> Any:
        merged_consts = {**self.consts, **local_consts}
        kwargs: dict[str, Any] = {}
        for kw in call.keywords:
            if kw.arg == "dest":
                ok, val = _eval_const(kw.value, merged_consts)
                if ok and isinstance(val, str):
                    kwargs["dest"] = val
            elif kw.arg == "required":
                ok, val = _eval_const(kw.value, merged_consts)
                if ok and isinstance(val, bool):
                    kwargs["required"] = val
        try:
            return target.add_subparsers(**kwargs)
        except (ValueError, TypeError, argparse.ArgumentError):
            return None

    def _apply_add_parser(self, subparsers: Any, call: ast.Call, local_consts: dict[str, Any]) -> Any:
        merged_consts = {**self.consts, **local_consts}
        if not call.args:
            return None
        ok, name = _eval_const(call.args[0], merged_consts)
        if not ok or not isinstance(name, str):
            self.has_dynamic_options = True
            return None
        kwargs: dict[str, Any] = {}
        for kw in call.keywords:
            if kw.arg == "aliases":
                ok_a, val_a = _eval_const(kw.value, merged_consts)
                if ok_a and isinstance(val_a, (list, tuple)) and all(isinstance(x, str) for x in val_a):
                    kwargs["aliases"] = list(val_a)
            elif kw.arg in ("add_help", "allow_abbrev"):
                ok_b, val_b = _eval_const(kw.value, merged_consts)
                if ok_b and isinstance(val_b, bool):
                    kwargs[kw.arg] = val_b
        try:
            return subparsers.add_parser(name, **kwargs)
        except (ValueError, TypeError, argparse.ArgumentError):
            return None

    def _eval_expr(self, expr: ast.AST, env: dict[str, Any], local_consts: dict[str, Any]) -> Any:
        if isinstance(expr, ast.Call):
            if _is_argparse_ctor(expr):
                p = self._make_parser(expr)
                self.root_parsers.append(p)
                return p
            if isinstance(expr.func, ast.Attribute):
                obj = self._eval_expr(expr.func.value, env, local_consts)
                attr = expr.func.attr
                if obj is not None:
                    if attr == "add_argument":
                        self._apply_add_argument(obj, expr, local_consts)
                        return None
                    if attr == "add_argument_group":
                        try:
                            return obj.add_argument_group()
                        except Exception:
                            return obj
                    if attr == "add_mutually_exclusive_group":
                        req = False
                        for kw in expr.keywords:
                            if kw.arg == "required":
                                ok, val = _eval_const(kw.value, {**self.consts, **local_consts})
                                if ok and isinstance(val, bool):
                                    req = val
                        try:
                            return obj.add_mutually_exclusive_group(required=req)
                        except Exception:
                            return obj
                    if attr == "add_subparsers":
                        return self._apply_add_subparsers(obj, expr, local_consts)
                    if attr == "add_parser":
                        return self._apply_add_parser(obj, expr, local_consts)
                    if attr == "parse_known_args":
                        self.uses_parse_known_args = True
                        return None
                    if attr == "parse_args":
                        self.uses_parse_args = True
                        return None
            if isinstance(expr.func, ast.Name) and expr.func.id in self.funcs:
                fname = expr.func.id
                if fname not in self._visited_funcs and not self._has_sliced_arg(expr):
                    # Pass any parser-like arguments into helper functions (e.g. add_common_args(ap))
                    fn = self.funcs[fname]
                    call_env: dict[str, Any] = {}
                    for param, arg in zip(fn.args.args, expr.args):
                        val = self._eval_expr(arg, env, local_consts)
                        if val is not None:
                            call_env[param.arg] = val
                    if call_env or self._func_has_ctor(fname):
                        self._visited_funcs.add(fname)
                        ret = self._walk_stmts(fn.body, call_env)
                        self._visited_funcs.discard(fname)
                        return ret
        elif isinstance(expr, ast.Name):
            return env.get(expr.id)
        return None

    def _walk_stmts(
        self,
        stmts: list[ast.stmt],
        env: dict[str, Any],
        local_consts: dict[str, Any] | None = None,
    ) -> Any:
        if local_consts is None:
            local_consts = {}
        ret_val: Any = None
        for stmt in stmts:
            if isinstance(stmt, ast.Assign):
                val = self._eval_expr(stmt.value, env, local_consts)
                if val is not None:
                    for tgt in stmt.targets:
                        if isinstance(tgt, ast.Name):
                            env[tgt.id] = val
                elif len(stmt.targets) == 1 and isinstance(stmt.targets[0], ast.Attribute):
                    # Handle sub.required = True
                    tgt = stmt.targets[0]
                    obj = self._eval_expr(tgt.value, env, local_consts)
                    if obj is not None and tgt.attr == "required":
                        ok, bval = _eval_const(stmt.value, {**self.consts, **local_consts})
                        if ok and isinstance(bval, bool):
                            try:
                                obj.required = bval
                            except Exception:
                                pass
                elif len(stmt.targets) == 1 and isinstance(stmt.targets[0], ast.Name):
                    ok, cval = _eval_const(stmt.value, {**self.consts, **local_consts})
                    if ok:
                        local_consts[stmt.targets[0].id] = cval
            elif isinstance(stmt, ast.AnnAssign) and stmt.value is not None:
                val = self._eval_expr(stmt.value, env, local_consts)
                if val is not None and isinstance(stmt.target, ast.Name):
                    env[stmt.target.id] = val
            elif isinstance(stmt, ast.Expr):
                self._eval_expr(stmt.value, env, local_consts)
            elif isinstance(stmt, ast.Return) and stmt.value is not None:
                val = self._eval_expr(stmt.value, env, local_consts)
                if val is not None:
                    ret_val = val
            elif isinstance(stmt, ast.For):
                ok, iterable = _eval_const(stmt.iter, {**self.consts, **local_consts})
                if ok and isinstance(iterable, (list, tuple)):
                    for item in iterable:
                        iter_consts = dict(local_consts)
                        if isinstance(stmt.target, ast.Name):
                            iter_consts[stmt.target.id] = item
                        elif isinstance(stmt.target, ast.Tuple) and isinstance(item, (list, tuple)):
                            for t, v in zip(stmt.target.elts, item):
                                if isinstance(t, ast.Name):
                                    iter_consts[t.id] = v
                        self._walk_stmts(stmt.body, env, iter_consts)
                else:
                    # Still walk body once in case it registers static args on a parser
                    self._walk_stmts(stmt.body, env, local_consts)
            elif isinstance(stmt, (ast.If, ast.With, ast.Try)):
                self._walk_stmts(stmt.body, env, local_consts)
                if isinstance(stmt, ast.If):
                    self._walk_stmts(stmt.orelse, env, local_consts)
                elif isinstance(stmt, ast.Try):
                    for h in stmt.handlers:
                        self._walk_stmts(h.body, env, local_consts)
                    self._walk_stmts(stmt.orelse, env, local_consts)
                    self._walk_stmts(stmt.finalbody, env, local_consts)
        return ret_val


def _scan_triple_state(s: str, triple: str | None) -> str | None:
    """Update open triple-quote delimiter state across a single Python source line."""
    i = 0
    n = len(s)
    while i < n:
        if triple is not None:
            if s[i] == "\\":
                i += 2
                continue
            if s[i:i + 3] == triple:
                triple = None
                i += 3
                continue
            i += 1
        else:
            ch = s[i]
            if ch == "#":
                return None
            if s[i:i + 3] in ('"""', "'''"):
                triple = s[i:i + 3]
                i += 3
                continue
            if ch in ('"', "'"):
                i += 1
                while i < n and s[i] != ch:
                    if s[i] == "\\":
                        i += 2
                        continue
                    i += 1
                if i < n:
                    i += 1
                continue
            i += 1
    return triple


def _prune_source_for_argparse(source: str) -> str:
    """Drop top-level class/def blocks unrelated to argparse before ast.parse.

    Keeps all module-level statements (imports, constants, if __name__ blocks),
    def main, any def mentioning argparse builder/parser APIs, and any def
    referencing those helper functions. Falls back to full source on parse error.
    """
    blocks: list[tuple[str, str, list[str]]] = []
    pending_dec: list[str] = []
    cur_kind = "other"
    cur_name = ""
    cur_lines: list[str] = []
    triple: str | None = None

    def flush() -> None:
        nonlocal cur_lines
        if cur_lines:
            blocks.append((cur_kind, cur_name, cur_lines))
            cur_lines = []

    for line in source.splitlines(keepends=True):
        if triple is None and line and line[0] not in (" ", "\t", "\r", "\n", "#"):
            if line[0] == "@":
                if not pending_dec:
                    flush()
                pending_dec.append(line)
            elif pending_dec and line[0] in (")", "]", "}"):
                pending_dec.append(line)
            else:
                m_def = _TOP_DEF_RE.match(line)
                if m_def:
                    flush()
                    cur_kind = "def"
                    cur_name = m_def.group(1)
                    cur_lines = pending_dec + [line] if pending_dec else [line]
                    pending_dec = []
                elif line.startswith("class "):
                    flush()
                    cur_kind = "class"
                    cur_name = ""
                    cur_lines = pending_dec + [line] if pending_dec else [line]
                    pending_dec = []
                else:
                    if pending_dec:
                        flush()
                        cur_kind = "other"
                        cur_name = ""
                        cur_lines = pending_dec + [line]
                        pending_dec = []
                    elif cur_kind != "other":
                        flush()
                        cur_kind = "other"
                        cur_name = ""
                        cur_lines = [line]
                    else:
                        cur_lines.append(line)
        else:
            if pending_dec:
                pending_dec.append(line)
            else:
                cur_lines.append(line)

        if triple is not None:
            if triple in line:
                triple = _scan_triple_state(line, triple)
        elif '"""' in line or "'''" in line:
            triple = _scan_triple_state(line, None)

    if pending_dec:
        flush()
        blocks.append(("other", "", pending_dec))
    else:
        flush()

    joined: list[tuple[str, str, str]] = [(k, nm, "".join(ls)) for k, nm, ls in blocks]
    keep_idx: set[int] = set()
    kept_helpers: set[str] = set()
    for idx, (kind, name, text) in enumerate(joined):
        if kind == "other":
            keep_idx.add(idx)
        elif kind == "def":
            if name == "main" or any(m in text for m in _ARGPARSE_BLOCK_MARKERS):
                keep_idx.add(idx)
                if name != "main":
                    kept_helpers.add(name)

    # Pull in thin wrapper defs that delegate to a kept argparse helper.
    for _ in range(3):
        added: set[str] = set()
        for idx, (kind, name, text) in enumerate(joined):
            if kind != "def" or idx in keep_idx:
                continue
            for hname in kept_helpers:
                if hname in text and re.search(rf"\b{re.escape(hname)}\b", text):
                    keep_idx.add(idx)
                    if name != "main":
                        added.add(name)
                    break
        if not added:
            break
        kept_helpers.update(added)

    return "".join(joined[i][2] for i in sorted(keep_idx))


def _extract_parser_spec_from_source(source: str) -> ParserSpec | None:
    try:
        tree = ast.parse(source)
    except SyntaxError:
        return None
    consts = _collect_module_consts(tree)
    funcs = {stmt.name: stmt for stmt in tree.body if isinstance(stmt, ast.FunctionDef)}
    builder = _ParserBuilder(funcs, consts)
    return builder.build_from_module(tree)


def extract_parser_spec(source: str) -> ParserSpec | None:
    """Statically extract a ParserSpec from Python source text without executing it."""
    if "ArgumentParser" not in source:
        return None
    if len(source) >= 4000:
        pruned = _prune_source_for_argparse(source)
        if len(pruned) < len(source):
            spec = _extract_parser_spec_from_source(pruned)
            if spec is not None:
                return spec
    return _extract_parser_spec_from_source(source)


# ---------------------------------------------------------------------------
# Shell and Makefile lexing & call-site extraction
# ---------------------------------------------------------------------------

def _join_continuations(text: str) -> list[tuple[int, str]]:
    """Join backslash-continued lines, returning (start_line_1based, joined_line)."""
    raw_lines = text.splitlines()
    out: list[tuple[int, str]] = []
    i = 0
    while i < len(raw_lines):
        start_line = i + 1
        buf = raw_lines[i]
        while buf.endswith("\\") and not buf.endswith("\\\\") and i + 1 < len(raw_lines):
            i += 1
            buf = buf[:-1] + " " + raw_lines[i].lstrip()
        out.append((start_line, buf))
        i += 1
    return out


def _strip_heredocs(lines: list[tuple[int, str]]) -> list[tuple[int, str]]:
    """Replace heredoc bodies in shell scripts so embedded text is not parsed as commands."""
    out: list[tuple[int, str]] = []
    end_marker: str | None = None
    for lineno, line in lines:
        if end_marker is not None:
            if line.strip() == end_marker:
                end_marker = None
            continue
        out.append((lineno, line))
        stripped = line.lstrip()
        if not stripped.startswith("#"):
            m = HEREDOC_RE.search(line)
            if m and "<<<" not in line[max(0, m.start() - 1):m.start() + 3]:
                end_marker = m.group(1)
    return out


def _classify_token(text: str, quoted: str, is_make: bool) -> Token:
    """Classify a token as literal, dynamic single-value, or opaque multi-word."""
    if quoted == "'":
        # Inside single quotes: completely literal in shell (in Make, $(VAR) still expands!).
        if is_make and MAKE_VAR_RE.search(text):
            return Token(text=text, quoted=quoted, is_dynamic=True, is_opaque=False)
        return Token(text=text, quoted=quoted, is_dynamic=False, is_opaque=False)

    has_make = is_make and bool(MAKE_VAR_RE.search(text))
    has_shell = bool(SHELL_VAR_RE.search(text))
    if not has_make and not has_shell:
        return Token(text=text, quoted=quoted, is_dynamic=False, is_opaque=False)

    # Check for opaque multi-word expansions: "$@", $*, "${arr[@]}", unquoted $VAR, $(if ...)
    if SHELL_OPAQUE_RE.search(text):
        return Token(text=text, quoted=quoted, is_dynamic=True, is_opaque=True)
    if is_make and MAKE_OPAQUE_RE.search(text):
        return Token(text=text, quoted=quoted, is_dynamic=True, is_opaque=True)
    if quoted == '"':
        # Double-quoted single variable/substitution expands to exactly one argument.
        return Token(text=text, quoted=quoted, is_dynamic=True, is_opaque=False)
    # Unquoted $VAR or $(VAR) could be empty or multiple words (e.g. $EXTRA_ARGS, $(MT_ARGS)).
    return Token(text=text, quoted=quoted, is_dynamic=True, is_opaque=True)


def _split_shell_commands(line: str, is_make: bool = False) -> tuple[list[list[Token]], list[str]]:
    """Split a shell line into simple commands (lists of Tokens) and embedded $(...) bodies.

    Handles single quotes, double quotes (with nested $(...) preserving inner quotes),
    backslash escapes, comments, redirections, and command separators.
    """
    commands: list[list[Token]] = []
    subshells: list[str] = []
    cur_cmd: list[Token] = []

    n = len(line)
    i = 0
    in_double_bracket = False
    skip_next_word = False  # target of a redirection

    def flush_cmd() -> None:
        nonlocal cur_cmd, skip_next_word
        if cur_cmd:
            commands.append(cur_cmd)
            cur_cmd = []
        skip_next_word = False

    def scan_cmd_subst(pos: int) -> tuple[str, int]:
        """Scan $(...) starting at pos (the '$'). Returns (raw_text, new_pos)."""
        assert line[pos:pos + 2] == "$("
        start = pos
        pos += 2
        depth = 1
        inner_start = pos
        while pos < n and depth > 0:
            ch = line[pos]
            if ch == "\\" and pos + 1 < n:
                pos += 2
                continue
            if ch == "'":
                pos += 1
                while pos < n and line[pos] != "'":
                    pos += 1
                if pos < n:
                    pos += 1
                continue
            if ch == '"':
                pos += 1
                while pos < n and line[pos] != '"':
                    if line[pos] == "\\" and pos + 1 < n:
                        pos += 2
                        continue
                    if line[pos:pos + 2] == "$(":
                        _, pos = scan_cmd_subst(pos)
                        continue
                    pos += 1
                if pos < n:
                    pos += 1
                continue
            if ch == "(":
                depth += 1
            elif ch == ")":
                depth -= 1
                if depth == 0:
                    inner = line[inner_start:pos]
                    if not is_make or inner.startswith("shell "):
                        subshells.append(inner[6:] if is_make and inner.startswith("shell ") else inner)
                    pos += 1
                    return line[start:pos], pos
            pos += 1
        return line[start:pos], pos

    while i < n:
        ch = line[i]

        # Skip whitespace
        if ch in " \t\r\n":
            i += 1
            continue

        # Comment (only at token boundary)
        if ch == "#":
            break

        # Command separators
        if ch in ";|&\n":
            if ch in "|&" and i + 1 < n and line[i + 1] == ch:
                i += 2
            else:
                i += 1
            flush_cmd()
            in_double_bracket = False
            continue

        if ch in "()":
            i += 1
            flush_cmd()
            continue

        # Redirections: 2>&1, >&2, 2>, >>, <, <<, <<<, &>
        m_redir = REDIR_RE.match(line, i)
        if m_redir:
            op = m_redir.group(0)
            i += len(op)
            # If redirection does not end with a digit (like 2>&1), the next word is the filename
            if not REDIR_FD_RE.search(op):
                skip_next_word = True
            continue

        # Read one word (may concatenate unquoted, single-quoted, double-quoted parts)
        buf: list[str] = []
        word_quote = ""
        has_parts = 0
        while i < n:
            c = line[i]
            if c in " \t\r\n;|&()<>":
                break
            if c == "'" :
                has_parts += 1
                if has_parts == 1:
                    word_quote = "'"
                else:
                    word_quote = ""
                i += 1
                while i < n and line[i] != "'":
                    buf.append(line[i])
                    i += 1
                if i < n:
                    i += 1
                continue
            if c == '"':
                has_parts += 1
                if has_parts == 1:
                    word_quote = '"'
                else:
                    word_quote = ""
                i += 1
                while i < n and line[i] != '"':
                    if line[i] == "\\" and i + 1 < n and line[i + 1] in '"\\$`':
                        buf.append(line[i + 1])
                        i += 2
                        continue
                    if line[i:i + 2] == "$(":
                        raw, i = scan_cmd_subst(i)
                        buf.append(raw)
                        continue
                    buf.append(line[i])
                    i += 1
                if i < n:
                    i += 1
                continue
            if c == "\\" and i + 1 < n:
                buf.append(line[i + 1])
                i += 2
                has_parts += 1
                word_quote = ""
                continue
            if c == "$" and i + 1 < n and line[i + 1] == "(":
                raw, i = scan_cmd_subst(i)
                buf.append(raw)
                has_parts += 1
                word_quote = ""
                continue
            if c == "`":
                i += 1
                start_bt = i
                while i < n and line[i] != "`":
                    if line[i] == "\\" and i + 1 < n:
                        i += 2
                        continue
                    i += 1
                inner = line[start_bt:i]
                subshells.append(inner)
                buf.append("`" + inner + "`")
                if i < n:
                    i += 1
                has_parts += 1
                word_quote = ""
                continue
            buf.append(c)
            i += 1
            has_parts += 1
            word_quote = ""

        word = "".join(buf)
        if not word and word_quote == "":
            continue

        if skip_next_word:
            skip_next_word = False
            continue

        if word == "[[":
            in_double_bracket = True
            flush_cmd()
            continue
        if word == "]]":
            in_double_bracket = False
            flush_cmd()
            continue
        if in_double_bracket:
            continue

        # If this is a pure shell variable assignment like out=$(...), don't add it as a command word
        # (its $(...) was already captured in subshells!).
        if not cur_cmd and VAR_ASSIGN_RE.match(word):
            continue

        cur_cmd.append(_classify_token(word, word_quote, is_make))

    flush_cmd()
    return commands, subshells


def _split_make_if_branches(text: str) -> tuple[str, str] | None:
    """Parse $(if cond,then_part[,else_part]) into (then_part, else_part)."""
    if not text.startswith("$(if ") or not text.endswith(")"):
        return None
    inner = text[5:-1]
    parts: list[str] = []
    cur: list[str] = []
    depth = 0
    for ch in inner:
        if ch in "({":
            depth += 1
            cur.append(ch)
        elif ch in ")}":
            depth = max(0, depth - 1)
            cur.append(ch)
        elif ch == "," and depth == 0 and len(parts) < 2:
            parts.append("".join(cur))
            cur = []
        else:
            cur.append(ch)
    parts.append("".join(cur))
    if len(parts) < 2:
        return None
    then_part = parts[1].strip()
    else_part = parts[2].strip() if len(parts) >= 3 else ""
    return then_part, else_part


def _extract_calls_from_cmd(cmd: list[Token], file_path: str, line: int, is_make: bool) -> list[CallSite]:
    """Given a single shell command token list, extract any tools/**/*.py CallSite(s)."""
    if not cmd:
        return []

    # Strip leading wrappers: exec, nice [-n N], timeout [-s SIG] N, env VAR=V, step LABEL, etc.
    idx = 0
    n = len(cmd)
    while idx < n:
        w = cmd[idx].text
        if w in WRAPPER_SIMPLE or VAR_ASSIGN_RE.match(w):
            idx += 1
            continue
        if w == "nice":
            idx += 1
            if idx < n and cmd[idx].text == "-n" and idx + 1 < n:
                idx += 2
            elif idx < n and NEG_INT_RE.match(cmd[idx].text):
                idx += 1
            continue
        if w == "timeout":
            idx += 1
            while idx < n and cmd[idx].text.startswith("-"):
                if cmd[idx].text in ("-s", "-k", "--signal", "--kill-after") and idx + 1 < n:
                    idx += 2
                else:
                    idx += 1
            if idx < n:  # duration
                idx += 1
            continue
        if w == "env":
            idx += 1
            while idx < n and (cmd[idx].text.startswith("-") or "=" in cmd[idx].text):
                idx += 1
            continue
        if w == "step" and idx + 1 < n:
            # mjs_checks.sh: step LABEL <cmd...>
            idx += 2
            continue
        break

    if idx >= n:
        return []

    head = cmd[idx].text
    if head in NON_EXEC_COMMANDS:
        return []

    results: list[CallSite] = []

    def make_callsite(script_rel: str, raw_args: list[Token]) -> CallSite:
        # Handle Make $(if cond,then,else) tokens by also collecting their branch tokens
        branches: list[list[Token]] = []
        if is_make:
            for tok in raw_args:
                br = _split_make_if_branches(tok.text)
                if br is not None:
                    for side in br:
                        if side:
                            sub_cmds, _ = _split_shell_commands(side, is_make=True)
                            if sub_cmds:
                                branches.append(sub_cmds[0])
        return CallSite(file_path=file_path, line=line, script=script_rel, args=raw_args, make_branches=branches)

    # Case 1: Python interpreter followed by tools/.../*.py
    if PY_INTERP_RE.match(head):
        j = idx + 1
        # Skip python interpreter flags (-u, -B, -E, -s, -O, -W xxx)
        while j < n and cmd[j].text.startswith("-"):
            if cmd[j].text in ("-c", "-m"):
                # python -m pytest ... or python -c ... -> not a tools/*.py script call
                return []
            if cmd[j].text in ("-W", "-X") and j + 1 < n:
                j += 2
            else:
                j += 1
        if j < n:
            m = TOOLS_PY_RE.search(cmd[j].text)
            if m:
                results.append(make_callsite(m.group(1), cmd[j + 1:]))
                # Also check if a wrapper like jobpool.py or mml_temp.py wraps another tools/*.py call after `--`
                if m.group(1).endswith(("jobpool.py", "mml_temp.py")):
                    for k in range(j + 1, n):
                        if cmd[k].text == "--" and k + 1 < n:
                            results.extend(_extract_calls_from_cmd(cmd[k + 1:], file_path, line, is_make))
                            break
                return results
        return []

    # Case 2: Direct execution of tools/.../*.py (via shebang)
    m = TOOLS_PY_RE.search(head)
    if m:
        results.append(make_callsite(m.group(1), cmd[idx + 1:]))
        return results

    return []


def extract_calls_from_text(text: str, file_path: str, is_make: bool = False) -> list[CallSite]:
    """Extract all tools/**/*.py call sites from a shell script, hook, or Makefile."""
    lines = _join_continuations(text)
    if not is_make:
        lines = _strip_heredocs(lines)

    calls: list[CallSite] = []

    def process_shell_snippet(snippet: str, lineno: int, make_mode: bool) -> None:
        cmds, subshells = _split_shell_commands(snippet, is_make=make_mode)
        for c in cmds:
            calls.extend(_extract_calls_from_cmd(c, file_path, lineno, make_mode))
        for sub in subshells:
            process_shell_snippet(sub, lineno, make_mode)

    for lineno, line in lines:
        if "tools/" not in line or ".py" not in line:
            continue
        if is_make:
            stripped = line.lstrip()
            if not stripped or stripped.startswith("#"):
                continue
            if line.startswith("\t"):
                recipe = line.lstrip("\t").lstrip("@-+ ")
                if recipe.startswith("#"):
                    continue
                process_shell_snippet(recipe, lineno, True)
            else:
                # Check $(shell ...) in non-recipe Makefile lines
                for m in MAKE_SHELL_RE.finditer(line):
                    # Extract balanced $(shell ...)
                    pos = m.end()
                    depth = 1
                    start = pos
                    while pos < len(line) and depth > 0:
                        if line[pos] == "(":
                            depth += 1
                        elif line[pos] == ")":
                            depth -= 1
                            if depth == 0:
                                process_shell_snippet(line[start:pos], lineno, True)
                                break
                        pos += 1
                # Check Makefile variable assignments holding a direct $(PYTHON) tools/... command
                m_assign = MAKE_ASSIGN_RE.match(stripped)
                if m_assign:
                    rhs = m_assign.group(1).strip()
                    if "tools/" in rhs and ".py" in rhs and not rhs.startswith("$(") or rhs.startswith(("$(PYTHON)", "python3 ")):
                        process_shell_snippet(rhs, lineno, True)
        else:
            stripped = line.lstrip()
            if not stripped or stripped.startswith("#"):
                continue
            process_shell_snippet(line, lineno, False)

    return calls


# ---------------------------------------------------------------------------
# Argument validation against ParserSpec
# ---------------------------------------------------------------------------

def _placeholder_for_action(action: argparse.Action | None) -> str:
    """Return a valid placeholder string for a dynamic argument of `action`."""
    if action is None:
        return "__VAR__"
    if action.choices:
        first = next(iter(action.choices))
        return str(first)
    if action.type is int:
        return "0"
    if action.type is float:
        return "0.0"
    return "__VAR__"


def _find_subparser(parser: _SilentArgumentParser, name: str) -> _SilentArgumentParser | None:
    for act in parser._actions:
        if isinstance(act, argparse._SubParsersAction):
            if name in act.choices:
                return act.choices[name]  # type: ignore[return-value]
    return None


def _known_option_map(parser: _SilentArgumentParser) -> dict[str, argparse.Action]:
    return dict(parser._option_string_actions)


def _action_takes_value(action: argparse.Action) -> bool:
    if isinstance(action, (argparse._StoreTrueAction, argparse._StoreFalseAction,
                           argparse._StoreConstAction, argparse._AppendConstAction,
                           argparse._CountAction, argparse._HelpAction, argparse._VersionAction)):
        return False
    if action.nargs == 0:
        return False
    return True


def _positional_actions(parser: _SilentArgumentParser) -> list[argparse.Action]:
    return [
        a for a in parser._actions
        if not a.option_strings and not isinstance(a, argparse._SubParsersAction)
    ]


def _consume_positional(
    pos_actions: list[argparse.Action],
    pos_idx: int,
    pos_rem: int,
) -> tuple[argparse.Action | None, int, int, bool]:
    """Consume one positional argument and return (action, next_idx, next_rem, entered_remainder)."""
    if pos_idx >= len(pos_actions):
        return None, pos_idx, 0, False
    act = pos_actions[pos_idx]
    if act.nargs == argparse.REMAINDER:
        return act, pos_idx, 0, True
    if act.nargs in ("*", "+"):
        return act, pos_idx, 0, False
    if isinstance(act.nargs, int) and act.nargs > 1:
        rem = act.nargs if pos_rem == 0 else pos_rem
        rem -= 1
        if rem == 0:
            return act, pos_idx + 1, 0, False
        return act, pos_idx, rem, False
    return act, pos_idx + 1, 0, False


def _validate_action_value(
    parser: _SilentArgumentParser,
    action: argparse.Action,
    raw_val: str,
) -> str | None:
    """Validate a single literal option value against action's type and choices."""
    try:
        converted = parser._get_value(action, raw_val)
        parser._check_value(action, converted)
    except argparse.ArgumentError as exc:
        return str(exc)
    return None


def _is_negative_number_arg(parser: _SilentArgumentParser, token: str) -> bool:
    return bool(
        parser._negative_number_matcher.match(token)
        and not parser._has_negative_number_optionals
    )


def _resolve_long_option(
    parser: _SilentArgumentParser,
    cur_opts: dict[str, argparse.Action],
    opt_key: str,
) -> argparse.Action | None:
    act = cur_opts.get(opt_key)
    if act is not None:
        return act
    if parser.allow_abbrev:
        matches = [k for k in cur_opts if k.startswith(opt_key)]
        if len(matches) == 1:
            return cur_opts[matches[0]]
    return None


def _missing_arg_error(opt_name: str, action: argparse.Action) -> str:
    if action.nargs is None:
        return f"argument {opt_name}: expected one argument"
    if action.nargs == "+":
        return f"argument {opt_name}: expected at least one argument"
    if isinstance(action.nargs, int):
        unit = "argument" if action.nargs == 1 else "arguments"
        return f"argument {opt_name}: expected {action.nargs} {unit}"
    return f"argument {opt_name}: expected argument"


def _start_pending_option(
    action: argparse.Action,
    opt_name: str,
) -> tuple[argparse.Action | None, str, int, bool, bool]:
    """Return (pending_action, pending_opt_name, pending_needed, pending_optional, entered_remainder)."""
    if not _action_takes_value(action):
        return None, "", 0, False, False
    if action.nargs is None:
        return action, opt_name, 1, False, False
    if isinstance(action.nargs, int) and action.nargs > 0:
        return action, opt_name, action.nargs, False, False
    if action.nargs == "+":
        return action, opt_name, 1, True, False
    if action.nargs in ("?", "*"):
        return action, opt_name, 0, True, False
    if action.nargs == argparse.REMAINDER:
        return None, "", 0, False, True
    return None, "", 0, False, False


def _validate_tokens_against_single_parser(
    tokens: list[Token],
    parser: _SilentArgumentParser,
    uses_parse_known_args: bool,
    has_dynamic_options: bool,
) -> tuple[str | None, int]:
    """Validate a single call's token list against one _SilentArgumentParser.

    Returns (error_message_or_None, dynamic_args_skipped_count).
    """
    active_parser = parser
    opt_map = _known_option_map(active_parser)
    pos_actions = _positional_actions(active_parser)
    pos_idx = 0
    pos_rem = 0

    argv: list[str] = []
    dynamic_skipped = 0
    has_opaque = False
    after_double_dash = False
    in_remainder = False
    remainder_argv_idx: int | None = None
    pending_action: argparse.Action | None = None
    pending_count = 0

    for tok in tokens:
        t = tok.text

        if in_remainder:
            if tok.is_dynamic:
                dynamic_skipped += 1
                if tok.is_opaque:
                    has_opaque = True
                else:
                    argv.append("__VAR__")
            else:
                argv.append(t)
            continue

        if after_double_dash:
            if tok.is_dynamic:
                dynamic_skipped += 1
                if tok.is_opaque:
                    has_opaque = True
                else:
                    pos_act, pos_idx, pos_rem, entered_rem = _consume_positional(pos_actions, pos_idx, pos_rem)
                    argv.append(_placeholder_for_action(pos_act))
                    if entered_rem:
                        in_remainder = True
                        remainder_argv_idx = len(argv)
            else:
                _, pos_idx, pos_rem, entered_rem = _consume_positional(pos_actions, pos_idx, pos_rem)
                argv.append(t)
                if entered_rem:
                    in_remainder = True
                    remainder_argv_idx = len(argv)
            continue

        if t == "--":
            after_double_dash = True
            pending_action = None
            pending_count = 0
            argv.append(t)
            continue

        # If previous option expects a value, consume this token as its value
        if pending_action is not None and pending_count > 0:
            if tok.is_dynamic:
                dynamic_skipped += 1
                if tok.is_opaque:
                    has_opaque = True
                argv.append(_placeholder_for_action(pending_action))
            else:
                argv.append(t)
            pending_count -= 1
            if pending_count == 0:
                pending_action = None
            continue

        # Handle --opt=value where value might be dynamic
        if t.startswith("--") and "=" in t:
            opt_name, opt_val = t.split("=", 1)
            if not SHELL_VAR_RE.search(opt_name) and not MAKE_VAR_RE.search(opt_name):
                act = opt_map.get(opt_name)
                if tok.is_dynamic:
                    dynamic_skipped += 1
                    argv.append(f"{opt_name}={_placeholder_for_action(act)}")
                else:
                    argv.append(t)
                continue

        if tok.is_dynamic:
            dynamic_skipped += 1
            if tok.is_opaque:
                has_opaque = True
                # If the next positional is REMAINDER, this opaque expansion may begin the remainder command.
                if pos_idx < len(pos_actions) and pos_actions[pos_idx].nargs == argparse.REMAINDER:
                    in_remainder = True
                    remainder_argv_idx = len(argv)
            else:
                # Single quoted variable in positional position: supply a type/choice-compatible placeholder
                pos_act, pos_idx, pos_rem, entered_rem = _consume_positional(pos_actions, pos_idx, pos_rem)
                argv.append(_placeholder_for_action(pos_act))
                if entered_rem:
                    in_remainder = True
                    remainder_argv_idx = len(argv)
            continue

        # Literal token
        argv.append(t)

        # Track subcommand switch and positional progression
        if not t.startswith("-") or t == "-":
            sub = _find_subparser(active_parser, t)
            if sub is not None:
                active_parser = sub
                opt_map = _known_option_map(active_parser)
                pos_actions = _positional_actions(active_parser)
                pos_idx = 0
                pos_rem = 0
            else:
                _, pos_idx, pos_rem, entered_rem = _consume_positional(pos_actions, pos_idx, pos_rem)
                if entered_rem:
                    in_remainder = True
                    remainder_argv_idx = len(argv)
            continue

        # Check if this literal option expects value(s)
        act = opt_map.get(t)
        if act is None and t.startswith("-") and not t.startswith("--") and len(t) == 2:
            act = opt_map.get(t)
        if act is not None and _action_takes_value(act):
            if act.nargs is None:
                pending_action = act
                pending_count = 1
            elif isinstance(act.nargs, int) and act.nargs > 0:
                pending_action = act
                pending_count = act.nargs
            elif act.nargs == "+":
                pending_action = act
                pending_count = 1
            elif act.nargs in ("?", "*"):
                pending_action = None
                pending_count = 0
            elif act.nargs == argparse.REMAINDER:
                # Everything remaining belongs to REMAINDER; stop tracking options
                in_remainder = True
                remainder_argv_idx = len(argv)

    if not has_opaque:
        try:
            if uses_parse_known_args or has_dynamic_options:
                parser.parse_known_args(argv)
            else:
                parser.parse_args(argv)
        except _ParseExit:
            return None, dynamic_skipped
        except _ParseError as exc:
            return str(exc), dynamic_skipped
        return None, dynamic_skipped

    # Opaque expansion present (e.g. "$@", $(MT_ARGS), unquoted $VAR):
    # Suppress only checks whose outcome depends on the expansion (missing required
    # args, positional counts). Still validate every known literal option's value(s)
    # (type= and choices=), certain arity errors, and unknown literal flags.
    cur_p = parser
    cur_opts = _known_option_map(cur_p)
    cur_pos_actions = _positional_actions(cur_p)
    cur_pos_idx = 0
    cur_pos_rem = 0
    op_after_dd = False
    op_in_rem = False
    op_pending: argparse.Action | None = None
    op_pending_name = ""
    op_pending_needed = 0
    op_pending_optional = False

    for tok in tokens:
        if op_in_rem or op_after_dd:
            break
        t = tok.text

        if tok.is_dynamic:
            if tok.is_opaque:
                # Opaque expansion may supply remaining values for a pending option.
                op_pending = None
                op_pending_name = ""
                op_pending_needed = 0
                op_pending_optional = False
                if cur_pos_idx < len(cur_pos_actions) and cur_pos_actions[cur_pos_idx].nargs == argparse.REMAINDER:
                    op_in_rem = True
                continue

            # Single dynamic token (e.g. "$VAR" or --opt="$VAR").
            if op_pending is not None and (op_pending_needed > 0 or op_pending_optional):
                if op_pending_needed > 0:
                    op_pending_needed -= 1
                    if op_pending_needed == 0 and not op_pending_optional:
                        op_pending = None
                        op_pending_name = ""
                elif op_pending.nargs == "?":
                    op_pending = None
                    op_pending_name = ""
                    op_pending_optional = False
                continue

            if t.startswith("--") and "=" in t:
                opt_name = t.split("=", 1)[0]
                if not SHELL_VAR_RE.search(opt_name) and not MAKE_VAR_RE.search(opt_name):
                    act = _resolve_long_option(cur_p, cur_opts, opt_name)
                    if act is not None:
                        if not _action_takes_value(act):
                            return f"argument {opt_name}: ignored explicit argument", dynamic_skipped
                        if isinstance(act.nargs, int) and act.nargs > 1:
                            return f"argument {opt_name}: expected {act.nargs} arguments", dynamic_skipped
                    elif not uses_parse_known_args and not has_dynamic_options:
                        return f"unrecognized option: {opt_name}", dynamic_skipped
                continue

            _, cur_pos_idx, cur_pos_rem, entered_rem = _consume_positional(
                cur_pos_actions, cur_pos_idx, cur_pos_rem
            )
            if entered_rem:
                op_in_rem = True
            continue

        # Literal token
        if op_pending is not None:
            if t == "--":
                if op_pending_needed > 0:
                    return _missing_arg_error(op_pending_name, op_pending), dynamic_skipped
                op_pending = None
                op_pending_name = ""
                op_pending_optional = False
                op_after_dd = True
                continue
            if t.startswith("-") and t != "-" and not _is_negative_number_arg(cur_p, t):
                if op_pending_needed > 0:
                    return _missing_arg_error(op_pending_name, op_pending), dynamic_skipped
                op_pending = None
                op_pending_name = ""
                op_pending_optional = False
                # Fall through to handle t as a flag
            else:
                val_err = _validate_action_value(cur_p, op_pending, t)
                if val_err is not None:
                    return val_err, dynamic_skipped
                if op_pending_needed > 0:
                    op_pending_needed -= 1
                    if op_pending_needed == 0 and not op_pending_optional:
                        op_pending = None
                        op_pending_name = ""
                elif op_pending.nargs == "?":
                    op_pending = None
                    op_pending_name = ""
                    op_pending_optional = False
                continue

        if t == "--":
            op_after_dd = True
            continue

        if not t.startswith("-") or t == "-" or _is_negative_number_arg(cur_p, t):
            sub = _find_subparser(cur_p, t)
            if sub is not None:
                cur_p = sub
                cur_opts = _known_option_map(cur_p)
                cur_pos_actions = _positional_actions(cur_p)
                cur_pos_idx = 0
                cur_pos_rem = 0
            else:
                _, cur_pos_idx, cur_pos_rem, entered_rem = _consume_positional(
                    cur_pos_actions, cur_pos_idx, cur_pos_rem
                )
                if entered_rem:
                    op_in_rem = True
            continue

        if t.startswith("--"):
            if "=" in t:
                opt_key, explicit_val = t.split("=", 1)
                has_explicit = True
            else:
                opt_key, explicit_val, has_explicit = t, None, False
            act = _resolve_long_option(cur_p, cur_opts, opt_key)
            if act is None:
                if not uses_parse_known_args and not has_dynamic_options:
                    return f"unrecognized option: {opt_key}", dynamic_skipped
                continue
            if has_explicit:
                assert explicit_val is not None
                if not _action_takes_value(act):
                    return f"argument {opt_key}: ignored explicit argument '{explicit_val}'", dynamic_skipped
                if isinstance(act.nargs, int) and act.nargs > 1:
                    return f"argument {opt_key}: expected {act.nargs} arguments", dynamic_skipped
                val_err = _validate_action_value(cur_p, act, explicit_val)
                if val_err is not None:
                    return val_err, dynamic_skipped
                continue
            op_pending, op_pending_name, op_pending_needed, op_pending_optional, entered_rem = (
                _start_pending_option(act, opt_key)
            )
            if entered_rem:
                op_in_rem = True
            continue

        # Short / single-dash option(s): -x, -x=val, -j4, -vq, -vj4, -vj=4
        if t in cur_opts:
            act = cur_opts[t]
            op_pending, op_pending_name, op_pending_needed, op_pending_optional, entered_rem = (
                _start_pending_option(act, t)
            )
            if entered_rem:
                op_in_rem = True
            continue

        if "=" in t:
            opt_key, explicit_val = t.split("=", 1)
            act = cur_opts.get(opt_key)
            if act is not None:
                if not _action_takes_value(act):
                    return f"argument {opt_key}: ignored explicit argument '{explicit_val}'", dynamic_skipped
                if isinstance(act.nargs, int) and act.nargs > 1:
                    return f"argument {opt_key}: expected {act.nargs} arguments", dynamic_skipped
                val_err = _validate_action_value(cur_p, act, explicit_val)
                if val_err is not None:
                    return val_err, dynamic_skipped
                continue

        if len(t) == 2:
            if not uses_parse_known_args and not has_dynamic_options:
                return f"unrecognized option: {t}", dynamic_skipped
            continue

        for idx in range(1, len(t)):
            ch_opt = f"-{t[idx]}"
            act = cur_opts.get(ch_opt)
            if act is None:
                if not uses_parse_known_args and not has_dynamic_options:
                    return f"unrecognized option: {t}", dynamic_skipped
                break
            rest = t[idx + 1:]
            if _action_takes_value(act):
                if rest:
                    explicit_val = rest[1:] if rest.startswith("=") else rest
                    if isinstance(act.nargs, int) and act.nargs > 1:
                        return f"argument {ch_opt}: expected {act.nargs} arguments", dynamic_skipped
                    val_err = _validate_action_value(cur_p, act, explicit_val)
                    if val_err is not None:
                        return val_err, dynamic_skipped
                else:
                    op_pending, op_pending_name, op_pending_needed, op_pending_optional, entered_rem = (
                        _start_pending_option(act, ch_opt)
                    )
                    if entered_rem:
                        op_in_rem = True
                break
            if rest.startswith("="):
                return f"argument {ch_opt}: ignored explicit argument '{rest[1:]}'", dynamic_skipped

    if op_pending is not None and op_pending_needed > 0:
        return _missing_arg_error(op_pending_name, op_pending), dynamic_skipped

    return None, dynamic_skipped


def _validate_tokens_against_parser(
    tokens: list[Token],
    spec: ParserSpec,
) -> tuple[str | None, int]:
    """Validate a single call's token list against all parsers in ParserSpec."""
    first_err: str | None = None
    first_dyn = 0
    for i, p in enumerate(spec.parsers):
        err, dyn = _validate_tokens_against_single_parser(
            tokens, p, spec.uses_parse_known_args, spec.has_dynamic_options
        )
        if err is None:
            return None, dyn
        if i == 0:
            first_err, first_dyn = err, dyn
    return first_err, first_dyn


def validate_call(call: CallSite, spec: ParserSpec) -> tuple[list[Finding], int]:
    """Validate a CallSite (and any Make $(if ...) branches) against its ParserSpec."""
    findings: list[Finding] = []
    err, dyn = _validate_tokens_against_parser(call.args, spec)
    if err is not None:
        findings.append(Finding(call.file_path, call.line, call.script, err))

    # Also check literal flags inside Make $(if cond,then,else) branches
    for branch_tokens in call.make_branches:
        # Validate branch tokens as if combined with opaque prefix (so only unknown flags / bad choices fail)
        b_err, _ = _validate_tokens_against_parser(
            [Token(text="$@", is_dynamic=True, is_opaque=True)] + branch_tokens,
            spec,
        )
        if b_err is not None:
            findings.append(Finding(call.file_path, call.line, call.script, f"in Make conditional: {b_err}"))

    return findings, dyn


# ---------------------------------------------------------------------------
# File discovery and git staged mode
# ---------------------------------------------------------------------------

def _is_vendored_tools_path(rel_path: str) -> bool:
    parts = rel_path.split("/")
    return len(parts) >= 2 and parts[0] == "tools" and parts[1] in VENDORED_TOOLS_DIRS


def is_target_file(rel_path: str) -> bool:
    """Return True if rel_path is one of the default call-site target files."""
    if rel_path == "Makefile":
        return True
    if rel_path.startswith(".githooks/") and "/" not in rel_path[len(".githooks/"):]:
        return True
    if rel_path.startswith("tools/") and rel_path.endswith(".sh") and not _is_vendored_tools_path(rel_path):
        return True
    return False


def discover_index_targets(root: Path) -> list[str]:
    """Return sorted relative target paths currently present in the git index."""
    res = subprocess.run(
        ["git", "-C", str(root), "ls-files", "--stage", "-z", "--", "Makefile", ".githooks", "tools"],
        capture_output=True,
        text=True,
        check=True,
    )
    targets: set[str] = set()
    for entry in res.stdout.split("\0"):
        if not entry or "\t" not in entry:
            continue
        meta, rel = entry.split("\t", 1)
        mode = meta.split(" ", 1)[0]
        if mode not in ("100644", "100755"):
            continue
        if is_target_file(rel):
            targets.add(rel)
    return sorted(targets)


def discover_default_targets(root: Path) -> list[str]:
    """Return sorted relative paths of Makefile, .githooks/*, and tools/**/*.sh."""
    targets: list[str] = []
    mk = root / "Makefile"
    if mk.is_file():
        targets.append("Makefile")
    hooks_dir = root / ".githooks"
    if hooks_dir.is_dir():
        for p in sorted(hooks_dir.iterdir()):
            if p.is_file():
                targets.append(f".githooks/{p.name}")
    tools_dir = root / "tools"
    if tools_dir.is_dir():
        for dirpath, dirnames, filenames in os.walk(tools_dir):
            cur = Path(dirpath)
            if cur == tools_dir:
                dirnames[:] = [d for d in dirnames if d not in VENDORED_TOOLS_DIRS]
            else:
                dirnames[:] = [d for d in dirnames if d not in (".git", "__pycache__")]
            for fname in filenames:
                if fname.endswith(".sh"):
                    rel = (cur / fname).relative_to(root).as_posix()
                    targets.append(rel)
    return sorted(set(targets))


def _git_output(root: Path, *args: str) -> str:
    res = subprocess.run(
        ["git", "-C", str(root), *args],
        capture_output=True,
        text=True,
        check=True,
    )
    return res.stdout


def _read_staged_blob(root: Path, rel_path: str) -> str | None:
    res = subprocess.run(
        ["git", "-C", str(root), "show", f":{rel_path}"],
        capture_output=True,
        text=True,
    )
    if res.returncode != 0:
        return None
    return res.stdout


class _GitIndexReader:
    """Reads file blobs exclusively from the git index using batched cat-file calls."""

    def __init__(self, root: Path) -> None:
        self._root = root
        self._cache: dict[str, str | None] = {}

    def prefetch(self, rel_paths: Iterable[str]) -> None:
        missing: list[str] = []
        seen: set[str] = set()
        for rel in rel_paths:
            if rel not in self._cache and rel not in seen:
                seen.add(rel)
                missing.append(rel)
        if not missing:
            return
        payload_in = "".join(f":{p}\n" for p in missing).encode("utf-8")
        res = subprocess.run(
            ["git", "-C", str(self._root), "cat-file", "--batch"],
            input=payload_in,
            capture_output=True,
            check=True,
        )
        out = res.stdout
        pos = 0
        n = len(out)
        for rel in missing:
            nl = out.find(b"\n", pos)
            if nl == -1:
                self._cache[rel] = None
                break
            header = out[pos:nl].decode("utf-8", errors="replace")
            pos = nl + 1
            if header.endswith(" missing"):
                self._cache[rel] = None
                continue
            parts = header.rsplit(" ", 2)
            if len(parts) != 3:
                self._cache[rel] = None
                continue
            _, obj_type, size_str = parts
            size = int(size_str)
            blob = out[pos:pos + size]
            pos = min(n, pos + size + 1)
            if obj_type == "blob":
                self._cache[rel] = blob.decode("utf-8", errors="replace")
            else:
                self._cache[rel] = None

    def read(self, rel_path: str) -> str | None:
        if rel_path not in self._cache:
            self.prefetch([rel_path])
        return self._cache.get(rel_path)


def lint_files(
    root: Path,
    target_files: list[str],
    staged_overrides: dict[str, str] | None = None,
    only_scripts: set[str] | None = None,
    verbose: bool = False,
    file_reader: Callable[[str], str | None] | None = None,
    prefetch: Callable[[Iterable[str]], None] | None = None,
) -> tuple[list[Finding], int, int, int]:
    """Lint all call sites in target_files.

    Returns (findings, calls_checked, dynamic_args_skipped, no_argparse_scripts).
    """
    overrides = staged_overrides or {}
    parser_cache: dict[str, ParserSpec | None] = {}
    missing_scripts: set[str] = set()
    no_argparse_seen: set[str] = set()
    findings: list[Finding] = []
    calls_checked = 0
    dynamic_skipped = 0

    def read_source(rel_path: str) -> str | None:
        if file_reader is not None:
            return file_reader(rel_path)
        if rel_path in overrides:
            return overrides[rel_path]
        p = root / rel_path
        if not p.is_file():
            return None
        try:
            return p.read_text(encoding="utf-8", errors="replace")
        except OSError:
            return None

    def get_spec(script_rel: str) -> tuple[bool, ParserSpec | None]:
        if script_rel in parser_cache:
            return True, parser_cache[script_rel]
        if script_rel in missing_scripts:
            return False, None
        src = read_source(script_rel)
        if src is None:
            missing_scripts.add(script_rel)
            return False, None
        spec = extract_parser_spec(src)
        parser_cache[script_rel] = spec
        return True, spec

    extracted: list[CallSite] = []
    for rel in target_files:
        content = read_source(rel)
        if content is None:
            continue
        is_make = Path(rel).name == "Makefile"
        calls = extract_calls_from_text(content, rel, is_make=is_make)
        for call in calls:
            if only_scripts is not None and call.script not in only_scripts:
                continue
            extracted.append(call)

    if prefetch is not None and extracted:
        prefetch(call.script for call in extracted)

    for call in extracted:
        exists, spec = get_spec(call.script)
        if not exists:
            # Skip vendored / non-existent references like tools/decomp-permuter/permuter.py
            if verbose:
                print(f"SKIP (missing) {call.file_path}:{call.line}: {call.script}", file=sys.stderr)
            continue
        if spec is None:
            no_argparse_seen.add(call.script)
            if verbose:
                print(f"SKIP (no argparse) {call.file_path}:{call.line}: {call.script}", file=sys.stderr)
            continue
        calls_checked += 1
        call_findings, dyn = validate_call(call, spec)
        dynamic_skipped += dyn
        if verbose:
            status = "FAIL" if call_findings else "OK"
            arg_str = " ".join(t.text for t in call.args)
            print(f"{status} {call.file_path}:{call.line}: {call.script} {arg_str}", file=sys.stderr)
        findings.extend(call_findings)

    return findings, calls_checked, dynamic_skipped, len(no_argparse_seen)


def build_parser() -> argparse.ArgumentParser:
    ap = argparse.ArgumentParser(
        description="Static call-site contract lint for tools/**/*.py calls in shell, Makefile and hooks."
    )
    ap.add_argument(
        "paths",
        nargs="*",
        help="Files to scan (default: Makefile, .githooks/*, tools/**/*.sh).",
    )
    ap.add_argument(
        "--staged",
        action="store_true",
        help="Pre-commit mode: check staged target files (and callers of staged tools/**/*.py).",
    )
    ap.add_argument(
        "--root",
        default=str(REPO_ROOT),
        help="Repository root directory (default: parent of tools/).",
    )
    ap.add_argument(
        "-v", "--verbose",
        action="store_true",
        help="Print each checked call site and skip reason to stderr.",
    )
    return ap


def main(argv: list[str] | None = None) -> int:
    ap = build_parser()
    args = ap.parse_args(argv)
    root = Path(args.root).resolve()
    if not root.is_dir():
        print(f"callsitelint: root directory not found: {root}", file=sys.stderr)
        return 2

    file_reader: Callable[[str], str | None] | None = None
    prefetch: Callable[[Iterable[str]], None] | None = None
    only_scripts: set[str] | None = None

    if args.staged:
        try:
            raw = _git_output(root, "diff", "--cached", "--name-only", "--diff-filter=ACMRT")
        except (subprocess.CalledProcessError, OSError) as exc:
            print(f"callsitelint: git diff --cached failed: {exc}", file=sys.stderr)
            return 2
        staged_files = [ln.strip() for ln in raw.splitlines() if ln.strip()]
        staged_targets = [f for f in staged_files if is_target_file(f)]
        staged_py = [
            f for f in staged_files
            if f.startswith("tools/") and f.endswith(".py") and not _is_vendored_tools_path(f)
        ]
        if not staged_targets and not staged_py:
            return 0
        index_reader = _GitIndexReader(root)
        file_reader = index_reader.read
        prefetch = index_reader.prefetch
        if staged_py:
            try:
                target_files = discover_index_targets(root)
            except (subprocess.CalledProcessError, OSError) as exc:
                print(f"callsitelint: git ls-files failed: {exc}", file=sys.stderr)
                return 2
            for f in staged_targets:
                if f not in target_files:
                    target_files.append(f)
            if not staged_targets:
                only_scripts = set(staged_py)
        else:
            target_files = staged_targets
        index_reader.prefetch(target_files)
    elif args.paths:
        target_files = []
        for raw_p in args.paths:
            p = Path(raw_p)
            if p.is_absolute():
                try:
                    rel = p.resolve().relative_to(root).as_posix()
                except ValueError:
                    print(f"callsitelint: path outside root: {raw_p}", file=sys.stderr)
                    return 2
            else:
                rel = p.as_posix()
            if not (root / rel).is_file():
                print(f"callsitelint: file not found: {raw_p}", file=sys.stderr)
                return 2
            target_files.append(rel)
    else:
        target_files = discover_default_targets(root)

    findings, checked, dyn_skipped, no_ap = lint_files(
        root,
        target_files,
        only_scripts=only_scripts,
        verbose=args.verbose,
        file_reader=file_reader,
        prefetch=prefetch,
    )

    for f in findings:
        print(f.format())

    print(
        f"callsitelint: {len(findings)} finding(s) "
        f"({checked} call(s) checked, {dyn_skipped} dynamic arg(s) skipped, "
        f"{no_ap} script(s) without argparse)",
        file=sys.stderr,
    )
    return 1 if findings else 0


if __name__ == "__main__":
    raise SystemExit(main())
