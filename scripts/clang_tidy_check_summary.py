#!/usr/bin/env python3
"""Summarize clang-tidy diagnostics from a fixes YAML or text log as a markdown checklist.

Each output line is an unchecked GitHub-Flavored Markdown task item::

    - [ ] cert-err34-c (3)
    - [ ] modernize-use-nullptr (12)
    - [ ] readability-identifier-naming (47)

Supports both ``-export-fixes`` YAML files (requires PyYAML) and standard
clang-tidy text logs (stdlib only, e.g. output from ``scripts/tidy.sh``).
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

_LOG_DIAG_RE = re.compile(
    r"^(/\S[^:]*\.(?:cpp|hpp|c|h|cxx|cc|hxx|icc)):(\d+)(?::(\d+))?:"
    r" (?:warning|error): .+?\s+\[([\w,.\-]+)\]\s*$"
)


def _count_from_log_text(text: str) -> dict[str, int]:
    seen: set[tuple[str, str, int, int]] = set()
    counts: dict[str, int] = {}
    for line in text.splitlines():
        m = _LOG_DIAG_RE.match(line)
        if not m:
            continue
        filepath = str(Path(m.group(1)).resolve())
        lineno = int(m.group(2))
        col = int(m.group(3)) if m.group(3) is not None else 0
        for name in m.group(4).split(","):
            key = (name, filepath, lineno, col)
            if key not in seen:
                seen.add(key)
                counts[name] = counts.get(name, 0) + 1
    return counts


def _load_yaml_diagnostics(text: str) -> list[dict]:
    try:
        import yaml  # type: ignore[import-untyped]
    except ImportError:
        print(
            "Error: PyYAML is required to parse -export-fixes YAML input; "
            "pass a clang-tidy text log instead or install PyYAML.",
            file=sys.stderr,
        )
        sys.exit(2)

    try:
        data = yaml.safe_load(text)
    except yaml.YAMLError as exc:
        print(f"Failed to parse clang-tidy YAML: {exc}", file=sys.stderr)
        return []
    if not isinstance(data, dict):
        return []
    diagnostics = data.get("Diagnostics")
    return diagnostics if isinstance(diagnostics, list) else []


def count_unique_diagnostics(diagnostics: list[dict]) -> dict[str, int]:
    """Count unique (DiagnosticName, FilePath, FileOffset) occurrences."""
    seen: set[tuple[str, str, int | None]] = set()
    counts: dict[str, int] = {}

    for entry in diagnostics:
        name = str(entry.get("DiagnosticName") or "clang-tidy")
        msg = entry.get("DiagnosticMessage") or {}
        file_path = str(msg.get("FilePath") or "")
        raw_offset = msg.get("FileOffset")
        file_offset: int | None = None
        try:
            if raw_offset is not None:
                file_offset = int(raw_offset)
        except (TypeError, ValueError):
            file_offset = None

        key = (name, file_path, file_offset)
        if key not in seen:
            seen.add(key)
            counts[name] = counts.get(name, 0) + 1

    return counts


def _check_url(name: str) -> str:
    if name.startswith("clang-analyzer-"):
        rest = name[len("clang-analyzer-") :]
        return f"https://clang.llvm.org/extra/clang-tidy/checks/clang-analyzer/{rest}.html"
    if "-" in name:
        category, rest = name.split("-", 1)
        return f"https://clang.llvm.org/extra/clang-tidy/checks/{category}/{rest}.html"
    return f"https://clang.llvm.org/extra/clang-tidy/checks/{name}.html"


def format_checklist(counts: dict[str, int], *, links: bool = False) -> str:
    lines = []
    for name, count in sorted(counts.items()):
        label = f"[{name}]({_check_url(name)})" if links else name
        lines.append(f"- [ ] {label} ({count})")
    return "\n".join(lines)


def build_arg_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="clang_tidy_check_summary.py",
        description=(
            "Summarize clang-tidy diagnostics from a fixes YAML or text log as an "
            "alphabetically ordered markdown task list with unique occurrence counts."
        ),
        epilog=(
            "examples:\n"
            "  %(prog)s build/clang-tidy-fixes.yaml\n"
            "  bash scripts/tidy.sh --build-dir build --all-tus | %(prog)s --links\n"
            "  run-clang-tidy -p build -export-fixes build/fixes.yaml fhiclcpp4/ tools/ && %(prog)s build/fixes.yaml"
        ),
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    parser.add_argument(
        "input",
        type=Path,
        nargs="?",
        metavar="INPUT_FILE",
        help=(
            "Path to a clang-tidy export-fixes YAML file or text log. "
            "Reads from stdin when omitted."
        ),
    )
    parser.add_argument(
        "-o",
        "--output",
        type=Path,
        metavar="FILE",
        help="Write the markdown checklist to FILE instead of stdout.",
    )
    parser.add_argument(
        "--links",
        action="store_true",
        default=False,
        help="Hyperlink each check name to its documentation page on clang.llvm.org.",
    )
    return parser


def main() -> int:
    args = build_arg_parser().parse_args()
    text = args.input.read_text(encoding="utf-8", errors="replace") if args.input is not None else sys.stdin.read()

    is_yaml = (
        args.input is not None and args.input.suffix.lower() in {".yaml", ".yml"}
    ) or text.lstrip().startswith(("---", "MainSourceFile:", "Diagnostics:"))

    if is_yaml:
        counts = count_unique_diagnostics(_load_yaml_diagnostics(text))
    else:
        counts = _count_from_log_text(text)

    if not counts:
        print("No diagnostics found.", file=sys.stderr)
        return 0

    checklist = format_checklist(counts, links=args.links)
    if args.output is not None:
        args.output.write_text(checklist + "\n", encoding="utf-8")
    else:
        print(checklist)
    return 0


if __name__ == "__main__":
    sys.exit(main())
