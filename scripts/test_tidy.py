"""Exercise tidy.sh with local Git history and a recording run-clang-tidy."""

import json
import os
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

RUNNER = r"""#!/usr/bin/env python3
import argparse, json, os, re, shlex
from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument('-p', type=Path)
parser.add_argument('-j')
parser.add_argument('-clang-tidy-binary')
parser.add_argument('patterns', nargs='+')
args = parser.parse_args()
db = json.loads((args.p / 'compile_commands.json').read_text())
files = {os.path.abspath(os.path.join(e['directory'], e['file'])) for e in db}
selected = sorted(f for f in files if re.search('|'.join(args.patterns), f))
(args.p / 'selected').write_text(json.dumps([Path(f).name for f in selected]))
for i, f in enumerate(selected, 1):
    if i <= int(os.getenv('LIMIT', len(selected))):
        print(f'[{i:2}/{len(selected)}][0.1s] clang-tidy -p=build {shlex.quote(f)}')
if 'WARNING' in os.environ:
    print(f"{Path.cwd()}/{os.environ['WARNING']}:1: warning: example [test-check]")
raise SystemExit(int(os.getenv('STATUS', '0')))
"""


class TidyTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name).resolve() / "source tree"
        self.root.mkdir()
        self.build = self.root.parent / "build"
        self.build.mkdir()
        self.record = self.build / "selected"
        runner = self.build / "run-clang-tidy"
        runner.write_text(RUNNER)
        runner.chmod(0o755)
        scripts = self.root / "scripts"
        scripts.mkdir()
        for script in Path(__file__).parent.glob("*tidy*"):
            if script.is_file():
                shutil.copy(script, scripts)
        self.env = dict(
            os.environ, GIT_CONFIG_GLOBAL=os.devnull, GIT_CONFIG_NOSYSTEM="1"
        )
        self.git("init", "-q", "-b", "master")
        self.source = self.root / "fhicl4/a.cc"
        self.header = self.root / "fhicl4/a.h"
        self.tool = self.root / "tools/b.cc"
        for path in (self.source, self.header, self.tool):
            path.parent.mkdir(exist_ok=True)
            path.write_text("int before;\n")
        self.git("add", "fhicl4", "tools")
        self.git("commit", "-qm", "base")
        self.git("switch", "-qc", "feature")
        self.database(self.source, self.source, self.tool, self.build / "generated.cc")

    def git(self, *args):
        return subprocess.check_output(
            ["git", "-c", "user.name=Test", "-c", "user.email=test@example.org", *args],
            cwd=self.root,
            env=self.env,
            text=True,
        ).strip()

    def database(self, *paths):
        entries = [
            {"directory": str(p.parent), "file": p.name, "command": "c++ " + p.name}
            for p in paths
        ]
        (self.build / "compile_commands.json").write_text(json.dumps(entries))

    def tidy(self, *args, status=0, project=False, **env):
        self.record.unlink(missing_ok=True)
        build_args = ["--project", "test"] if project else ["--build-dir", self.build]
        result = subprocess.run(
            [
                "bash",
                self.root / "scripts/tidy.sh",
                *build_args,
                "--clang-tidy-dir",
                self.build,
                *args,
            ],
            cwd=self.build,
            env={**self.env, **env},
            text=True,
            capture_output=True,
            check=False,
        )
        self.assertEqual(result.returncode, status, result.stdout + result.stderr)
        self.selected = (
            json.loads(self.record.read_text()) if self.record.exists() else []
        )
        return result.stdout + result.stderr

    def commit_source(self):
        self.source.write_text("int after;\n")
        self.git("commit", "-qam", "change source")

    def test_master_fallback_includes_commits(self):
        self.commit_source()
        output = self.tidy()
        self.assertEqual(self.selected, ["a.cc"])
        self.assertIn("master", output)
        self.assertIn(self.git("rev-parse", "master")[:7], output)
        self.assertIn("selected=1 analyzed=1", output)

    def test_remote_head_precedes_conventional_names_and_uses_merge_base(self):
        self.commit_source()
        self.git("branch", "main")
        self.git("switch", "-qc", "trunk", "master")
        self.tool.write_text("int upstream;\n")
        self.git("commit", "-qam", "upstream only")
        self.git("update-ref", "refs/remotes/origin/trunk", "HEAD")
        self.git(
            "symbolic-ref", "refs/remotes/origin/HEAD", "refs/remotes/origin/trunk"
        )
        self.git("switch", "-q", "feature")
        output = self.tidy("--diff-only", WARNING="fhicl4/a.cc:1", status=1)
        self.assertEqual(self.selected, ["a.cc"])
        self.assertIn("origin/trunk", output)
        self.assertIn("example [test-check]", output)

    def test_worktree_and_explicit_base(self):
        self.commit_source()
        self.tool.write_text("int staged;\n")
        self.git("add", "tools")
        for args in (("--worktree",), ("--base", "HEAD")):
            self.tidy(*args, "--diff-only", WARNING="fhicl4/a.cc:1")
            self.assertEqual(self.selected, ["b.cc"])
        self.tidy("--base", "master")
        self.assertEqual(self.selected, ["a.cc", "b.cc"])
        self.tidy("--base", "master", "--worktree", status=2)

    def test_unknown_base_does_not_silently_use_head(self):
        self.git("branch", "-m", "master", "trunk")
        self.assertIn("--base", self.tidy(status=1))
        self.assertIn("missing", self.tidy("--base", "missing", status=1))

    def test_header_only_checks_project_units_and_filters_lines(self):
        self.header.write_text("int before;\nint after;\n")
        output = self.tidy("--diff-only", WARNING="fhicl4/a.h:2", status=1)
        self.assertEqual(self.selected, ["a.cc", "b.cc"])
        self.assertIn("selected=2 analyzed=2", output)
        self.tidy("--diff-only", WARNING="fhicl4/a.h:1")

    def test_untracked_source_counts_as_added(self):
        new = self.root / "tools/new file+.cpp"
        new.write_text("int added;\n")
        self.database(new, self.tool)
        output = self.tidy("--diff-only", WARNING="tools/new file+.cpp:1", status=1)
        self.assertEqual(self.selected, [new.name])
        self.assertIn("example [test-check]", output)

    def test_untracked_header_expands_a_mixed_selection(self):
        self.commit_source()
        (self.root / "tools/new.h").write_text("int new_header;\n")
        self.tidy("--diff-only", WARNING="tools/new.h:1", status=1)
        self.assertEqual(self.selected, ["a.cc", "b.cc"])

    def test_mpd_uses_database_spelling_through_symlink(self):
        link = self.build / "src"
        link.symlink_to(self.root, target_is_directory=True)
        self.database(link / "fhicl4/a.cc")
        spack = self.build / "spack"
        spack.write_text("""#!/bin/sh
case "$*" in
    "mpd info --build test") pwd ;;
    "mpd select --project test") exit 0 ;;
    *) exit 1 ;;
esac
""")
        spack.chmod(0o755)
        self.commit_source()
        self.tidy(project=True)
        self.assertEqual(self.selected, ["a.cc"])

    def test_empty_changes_skip_runner(self):
        output = self.tidy()
        self.assertFalse(self.record.exists())
        self.assertIn("selected=0 analyzed=0", output)

    def test_database_miss_is_not_a_clean_run(self):
        self.database(self.tool)
        self.commit_source()
        self.assertIn("compile_commands.json", self.tidy(status=1))
        self.assertIn("a.cc", self.tidy("--", "fhicl4/a.cc", status=1))

    def test_explicit_and_all_tus_do_not_require_a_base(self):
        self.git("branch", "-m", "master", "trunk")
        self.tidy("-j", "2", "--", "tools/b.cc")
        self.assertEqual(self.selected, ["b.cc"])
        self.tidy("--all-tus")
        self.assertEqual(self.selected, ["a.cc", "b.cc"])

    def test_incomplete_or_failed_runner_is_not_a_clean_run(self):
        for count in ("0", "1"):
            output = self.tidy("--all-tus", LIMIT=count, status=1)
            self.assertIn(f"selected=2 analyzed={count}", output)
        self.tidy("--all-tus", STATUS="7", status=7)

    def test_informational_warns_but_requires_successful_analysis(self):
        self.commit_source()
        args = ("--informational", "--diff-only")
        output = self.tidy(*args, WARNING="fhicl4/a.cc:1")
        self.assertIn("example [test-check]", output)
        self.tidy(*args, WARNING="fhicl4/a.cc:1", STATUS="1", status=1)
        self.tidy(*args, LIMIT="0", status=1)
        self.tidy(*args, "--base", "missing", status=1)
        self.database(self.tool)
        self.tidy(*args, status=1)

    def test_separate_consumer_requires_an_explicit_request(self):
        consumer = self.root / "scripts/consumer/main.cc"
        consumer.parent.mkdir()
        consumer.write_text("int main() {}\n")
        self.assertIn("selected=0 analyzed=0", self.tidy("--worktree"))
        self.tidy("--", consumer, status=1)
        self.database(consumer)
        self.tidy("--", consumer)
        self.assertEqual(self.selected, ["main.cc"])

    def test_core_selection_excludes_separate_build_inputs(self):
        for name in (
            "fhicl4/test/types/bad_atom_t.cc",
            "fhicl4/test/mp_units/units.cc",
            "fhicl4/mp_units/Quantity.h",
        ):
            path = self.root / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text("int other;\n")
        output = self.tidy("--core-only", "--diff-only")
        self.assertIn("selected=0 analyzed=0", output)
        self.assertFalse(self.record.exists())
        self.commit_source()
        self.tidy("--core-only")
        self.assertEqual(self.selected, ["a.cc"])
        self.tidy()
        self.assertEqual(self.selected, ["a.cc", "b.cc"])

    def test_partial_database_coverage_is_visible_even_without_warnings(self):
        self.commit_source()
        self.tool.write_text("int changed;\n")
        self.database(self.source)
        output = self.tidy("--core-only", "--informational")
        self.assertIn("Partial coverage", output)
        self.assertIn("tools/b.cc", output)
        self.assertIn("selected=1 analyzed=1", output)


if __name__ == "__main__":
    unittest.main()
