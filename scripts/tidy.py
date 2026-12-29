"""Run clang-tidy on project translation units and gate source diagnostics."""

from __future__ import annotations

import argparse
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

from clang_tidy_diff_issues import filter_issues, report_issues

ROOT = Path(__file__).resolve().parents[1]
HEADERS = {".hpp", ".h", ".hxx", ".icc"}
EXTENSIONS = HEADERS | {".cpp", ".c", ".cxx", ".cc"}


def arguments() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        prog="bash scripts/tidy.sh", description=__doc__, allow_abbrev=False
    )
    build = parser.add_mutually_exclusive_group(required=True)
    build.add_argument("--project", help="MPD project name")
    build.add_argument("--build-dir", type=Path, help="standalone build directory")
    parser.add_argument(
        "--clang-tidy-dir", type=Path, default=os.getenv("CLANG_TIDY_DIR") or None
    )
    scope = parser.add_mutually_exclusive_group()
    scope.add_argument(
        "--base",
        help="compare from merge-base with REF (default: remote HEAD or main/master/develop)",
        metavar="REF",
    )
    scope.add_argument(
        "--worktree",
        action="store_true",
        help="compare to HEAD, excluding committed changes",
    )
    parser.add_argument(
        "--diff-only",
        action="store_true",
        help="report only diagnostics on changed lines",
    )
    parser.add_argument(
        "--informational", action="store_true", help="report warnings without failing"
    )
    parser.add_argument(
        "--core-only",
        action="store_true",
        help="select changes built by the core configuration",
    )
    parser.add_argument("--jobs", "-j", type=int)
    parser.add_argument(
        "--all-tus", action="store_true", help="check all project translation units"
    )
    parser.add_argument("files", nargs="*", type=Path, metavar="FILE")
    args = parser.parse_intermixed_args()
    if args.all_tus and args.files:
        parser.error("Cannot combine --all-tus with explicit FILE arguments")
    if args.core_only and (args.all_tus or args.files):
        parser.error("--core-only requires automatic change selection")
    if args.project == "" or args.base == "":
        parser.error("Expected a nonempty project or base reference")
    if args.jobs is not None and args.jobs < 1:
        parser.error("Invalid value for --jobs: must be positive")
    return args


def git(*args: str) -> str:
    return subprocess.check_output(
        ["git", *args], cwd=ROOT, text=True, errors="surrogateescape"
    )


def diff_base(args: argparse.Namespace) -> str:
    ref = "HEAD" if args.worktree else args.base
    if not ref:
        # Use only locally recorded remote defaults; never fetch or guess HEAD.
        defaults = git(
            "for-each-ref", "--format=%(symref)", "refs/remotes/*/HEAD"
        ).split()
        defaults.sort(
            key=lambda name: (
                not name.startswith("refs/remotes/upstream/"),
                not name.startswith("refs/remotes/origin/"),
            )
        )
        branches = set(
            git(
                "for-each-ref", "--format=%(refname)", "refs/remotes", "refs/heads"
            ).split()
        )
        candidates = defaults + [
            prefix + branch
            for branch in ("main", "master", "develop")
            for prefix in (
                "refs/remotes/upstream/",
                "refs/remotes/origin/",
                "refs/heads/",
            )
        ]
        ref = next((name for name in candidates if name in branches), None)
    if not ref:
        sys.exit("Cannot determine default branch; pass --base REF or --worktree.")
    try:
        base = git("merge-base", ref, "HEAD").strip()
    except subprocess.CalledProcessError:
        sys.exit(f"Cannot resolve merge base of {ref} and HEAD.")
    print(f"Comparison: {ref} (merge base {base}) to working tree", file=sys.stderr)
    return base


def select_files(
    args: argparse.Namespace, database: Path, changed: set[Path]
) -> list[str]:
    requested = set()
    if args.files:
        for path in args.files:
            if not path.is_file():
                path = ROOT / path
            if not path.is_file():
                sys.exit(f"File not found: {path}")
            requested.add(path.resolve())
    elif not args.all_tus:
        if not changed:
            print("No C++ changes: selected=0 analyzed=0", file=sys.stderr)
            return []
        requested = {path.resolve() for path in changed}

    headers = any(p.suffix in HEADERS for p in requested)
    if headers:
        print(
            "Header change or request: checking all project translation units.",
            file=sys.stderr,
        )
        requested = {p for p in requested if p.suffix not in HEADERS}

    # Match canonical paths but pass the database spelling back to run-clang-tidy
    # (MPD can refer to the checkout through a symlink).
    entries = json.loads(database.read_text())
    paths = {os.path.abspath(os.path.join(e["directory"], e["file"])) for e in entries}
    project_dirs = (ROOT / "fhicl4", ROOT / "tools")
    selected = []
    missing = requested.copy()
    for path in sorted(paths):
        real = Path(path).resolve()
        if real in requested or (
            (args.all_tus or headers)
            and any(real.is_relative_to(d) for d in project_dirs)
        ):
            selected.append(path)
            missing.discard(real)
    if missing:
        coverage = "Partial coverage" if selected else "No coverage"
        print(
            f"{coverage}: {len(missing)} source(s) absent from {database}:",
            file=sys.stderr,
        )
        for path in sorted(missing):
            print(f"  {path}", file=sys.stderr)
    if not selected or (args.files and missing):
        sys.exit(
            f"Cannot satisfy selection with {database}: selected={len(selected)} analyzed=0"
        )
    return selected


def prepare_runner(args: argparse.Namespace) -> tuple[list[str], Path]:
    command = ["run-clang-tidy"]
    if args.clang_tidy_dir:
        tools = args.clang_tidy_dir.absolute()
        if not tools.is_dir():
            sys.exit(f"Clang-tidy directory does not exist: {tools}")
        os.environ["PATH"] = f"{tools}{os.pathsep}{os.environ['PATH']}"
        if os.access(tools / "clang-tidy", os.X_OK):
            command.extend(["-clang-tidy-binary", str(tools / "clang-tidy")])
    if args.project:
        build = Path(
            subprocess.check_output(
                ["spack", "mpd", "info", "--build", args.project], text=True
            ).strip()
        )
        if not build.is_dir():
            sys.exit(f"MPD build directory does not exist: {build}")
        subprocess.run(
            ["spack", "mpd", "select", "--project", args.project], check=True
        )
        if not shutil.which("run-clang-tidy"):
            top = subprocess.check_output(
                ["spack", "mpd", "info", "--top", args.project], text=True
            ).strip()
            os.environ["PATH"] = (
                f"{top}/local/.spack-env/view/bin{os.pathsep}{os.environ['PATH']}"
            )
    else:
        build = args.build_dir.absolute()
    database = build / "compile_commands.json"
    if not database.is_file():
        sys.exit(f"Compilation database not found: {database}")
    if not shutil.which("run-clang-tidy"):
        sys.exit(
            "run-clang-tidy not found in PATH (pass --clang-tidy-dir DIR or set CLANG_TIDY_DIR)"
        )
    command.extend(["-p", str(build)])
    if args.jobs:
        command.extend(["-j", str(args.jobs)])
    return command, database


def main() -> int:
    args = arguments()
    command, database = prepare_runner(args)
    changed = set()
    untracked = set()
    patch = ""
    automatic = not args.files and not args.all_tus
    if automatic or args.diff_only:
        base = diff_base(args)
        patterns = ["*" + ext for ext in sorted(EXTENSIONS)]
        if automatic:
            patterns.append(":!scripts/consumer/")  # Separate CMake project.
        if args.core_only:
            # Optional component and COMPILE_ONLY inputs.
            patterns.extend(
                [
                    ":!fhicl4/mp_units/",
                    ":!fhicl4/test/mp_units/",
                    ":!fhicl4/test/types/bad_*.cc",
                ]
            )
        others = git(
            "ls-files", "-z", "--others", "--exclude-standard", "--", *patterns
        )
        untracked = set(others.split("\0")) - {""}
        if automatic:
            tracked = git(
                "diff",
                "--name-only",
                "-z",
                "--diff-filter=ACMRD",
                base,
                "--",
                *patterns,
            )
            for name in untracked.union(tracked.split("\0")):
                path = ROOT / name
                if path.suffix in HEADERS or path.is_file():
                    changed.add(path)
        if args.diff_only:
            patch = git(
                "-c",
                "core.quotePath=false",
                "diff",
                "--no-color",
                "--no-ext-diff",
                "--src-prefix=a/",
                "--dst-prefix=b/",
                "--unified=0",
                base,
                "--",
                *patterns,
            )

    selected = select_files(args, database, changed)
    if not selected:
        return 0
    command.extend("^" + re.escape(path) + "$" for path in selected)
    print(
        f"Running clang-tidy on {len(selected)} translation unit(s).", file=sys.stderr
    )
    result = subprocess.run(
        command,
        check=False,
        cwd=ROOT,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
        errors="replace",
    )
    log = result.stdout
    # LLVM emits one [index/total][elapsed] line after each completed invocation.
    analyzed = len(re.findall(r"^\[ *\d+/\d+\]", log, re.MULTILINE))
    print(
        f"Translation units: selected={len(selected)} analyzed={analyzed}",
        file=sys.stderr,
    )
    if result.returncode or re.search(
        r"No checks enabled\.|Invalid .* regular expression:|Traceback|RuntimeError|ModuleNotFoundError|ImportError",
        log,
    ):
        print(log, file=sys.stderr, end="")
        return result.returncode or 1
    if analyzed != len(selected):
        sys.exit(
            "run-clang-tidy did not confirm the expected number of translation units."
        )

    issues = filter_issues(
        log, patch, str(ROOT), all_issues=not args.diff_only, untracked=untracked
    )
    status = report_issues(issues)
    if args.informational and all(level == "warning" for _, _, level, _ in issues):
        return 0
    return status


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (
        OSError,
        subprocess.CalledProcessError,
        ValueError,
        KeyError,
        TypeError,
    ) as error:
        sys.exit(str(error))
