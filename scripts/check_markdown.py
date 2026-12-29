# /// script
# requires-python = ">=3.10"
# dependencies = ["markdown-it-py==4.0.0", "rumdl==0.4.4"]
# ///
"""Check the checkout's Markdown with `uv run scripts/check_markdown.py`."""

import os
import re
import subprocess
import sys
from functools import cache
from pathlib import Path
from urllib.parse import unquote, urlsplit

from markdown_it import MarkdownIt

ROOT = Path(__file__).resolve().parents[1]
MARKDOWN = MarkdownIt(options_update={"store_labels": True}).enable("table")


@cache
def line_count(path: Path) -> int:
    with path.open("rb") as source:
        return sum(1 for _ in source)


def check_source_link(document: Path, href: str) -> str | None:
    url = urlsplit(href)
    if url.scheme or url.netloc or not url.path or url.path.startswith("/"):
        return None
    target = document.parent / unquote(url.path)
    fragment = unquote(url.fragment)
    if target.suffix.lower() in {".md", ".markdown"} or not fragment.startswith("L"):
        return None
    match = re.fullmatch(r"L([1-9][0-9]*)(?:-L([1-9][0-9]*))?", fragment)
    if not match:
        return f"invalid source line reference: {href} (expected #L12 or #L12-L34)"
    if not target.is_file():
        return None  # rumdl reports missing targets.
    if not target.resolve().is_relative_to(ROOT):
        return f"source line reference outside the checkout: {href}"
    first = int(match[1])
    last = int(match[2] or match[1])
    total = line_count(target)
    if not first <= last <= total:
        return f"invalid source line range: {href} (file has {total} lines)"
    return None


def check_document(path: Path) -> int:
    text = path.read_text(encoding="utf-8")
    errors = 0

    def report(line: int, message: str) -> None:
        nonlocal errors
        print(f"{path}:{line}: {message}", file=sys.stderr)
        errors += 1

    for number, line in enumerate(text.split("\n"), 1):
        if line.endswith((" ", "\t")):
            report(number, "trailing whitespace")

    env = {}
    for token in MARKDOWN.parse(text, env):
        if token.type == "fence":
            # CommonMark accepts an implicit close at EOF or a container boundary.
            # An explicit close occupies a line beyond the opener and content.
            start, end = token.map
            if end - start < len(token.content.splitlines()) + 2:
                report(start + 1, f"unclosed {token.markup} code fence")
        elif token.type == "inline":
            for child in token.children:
                if child.type != "link_open" or "label" in child.meta:
                    continue
                if problem := check_source_link(path, child.attrs["href"]):
                    report(token.map[0] + 1, problem)

    for definition in env.get("references", {}).values():
        if problem := check_source_link(path, definition["href"]):
            report(definition["map"][0] + 1, problem)
    return errors


def main() -> int:
    os.chdir(ROOT)
    names = subprocess.check_output(
        [
            "git",
            "ls-files",
            "-z",
            "--cached",
            "--others",
            "--exclude-standard",
            "--",
            "*.md",
            "*.markdown",
        ]
    )
    paths = sorted({Path(os.fsdecode(name)) for name in names.split(b"\0") if name})
    paths = [path for path in paths if path.is_file()]
    if not paths:
        sys.exit("No Markdown files found in the checkout.")
    lint = subprocess.run(
        [
            "rumdl",
            "check",
            "--no-cache",
            "--no-config",
            "--quiet",
            "--enable",
            "MD042,MD051,MD052,MD057",
            "--",
            *paths,
        ],
        check=False,
    )
    errors = sum(check_document(path) for path in paths)
    if lint.returncode or errors:
        return lint.returncode or 1
    print(f"Markdown integrity: {len(paths)} files checked.")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, subprocess.CalledProcessError, ValueError) as error:
        sys.exit(str(error))
