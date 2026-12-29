"""Exercise the real Markdown checker in disposable checkouts."""

import os
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path


class MarkdownTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name) / "test repo"
        self.env = {k: v for k, v in os.environ.items() if not k.startswith("GIT_")}
        self.env.update(GIT_CONFIG_GLOBAL=os.devnull, GIT_CONFIG_NOSYSTEM="1")
        subprocess.run(["git", "init", "-q", self.root], env=self.env, check=True)
        self.script = self.root / "scripts/check_markdown.py"
        self.script.parent.mkdir()
        shutil.copy(Path(__file__).with_name(self.script.name), self.script)
        (self.root / "file name.cc").write_text("one\ntwo\nthree")
        (self.root / "intro.md").write_text("# The `API`\n\n## Details\n\n## Details\n")
        subprocess.run(
            ["git", "add", "intro.md"], env=self.env, cwd=self.root, check=True
        )
        self.guide = self.root / "doc/guide.md"
        self.guide.parent.mkdir()

    def check(self, text, status=1):
        self.guide.write_text(text)
        result = subprocess.run(
            ["uv", "run", self.script],
            cwd=self.root.parent,
            env=self.env,
            capture_output=True,
            text=True,
            check=False,
        )
        output = result.stderr + result.stdout
        self.assertEqual(result.returncode, status, output)
        return output

    def test_valid_checkout_and_literal_examples(self):
        (self.root / ".gitignore").write_text("ignored.md\n")
        (self.root / "ignored.md").write_text("[bad](absent.md)\n")
        output = self.check(
            "# Usage\n\n[here](#usage) [API](../intro.md#the-api) "
            "[second](../intro.md#details-1) [remote](https://example.org/a#L999)\n\n"
            "[range](../file%20name.cc#L1-L3) [last][ref]\n\n"
            "[ref]: ../file%20name.cc#L3\n\n"
            "`[literal](../file%20name.cc#L42)`\n\n"
            "````markdown\n```\n[example](missing.md)\n```\n````\n\n"
            "~~~cpp\n[example](../file%20name.cc#L99)\n~~~~\n",
            status=0,
        )
        self.assertIn("2 files checked", output)

    def test_links_and_section_anchors(self):
        output = self.check(
            "[missing](absent.md)\n\n![image](absent.png)\n\n[local](#here)\n\n"
            "[section](../intro.md#wrong)\n\n[undefined][ref]\n"
        )
        for problem in ("absent.md", "absent.png", "#here", "wrong", "MD052"):
            self.assertIn(problem, output)

    def test_source_locations_in_tables_and_definitions(self):
        output = self.check(
            "| Source |\n|---|\n| [past end](../file%20name.cc#L4) |\n\n"
            "[zero](../file%20name.cc#L0) [backwards](../file%20name.cc#L3-L2)\n\n"
            "[bad][ref]\n\n[ref]: ../file%20name.cc#L1-L4\n"
        )
        self.assertIn("doc/guide.md:3:", output)
        self.assertIn("doc/guide.md:9:", output)
        for problem in ("#L4", "#L0", "#L3-L2", "#L1-L4"):
            self.assertIn(problem, output)

    def test_unclosed_fences_and_trailing_whitespace(self):
        output = self.check("text  \n\n> ~~~\n> example\n\n````cpp\nint i;\t\n```")
        for line in (1, 7):
            self.assertIn(f"guide.md:{line}: trailing whitespace", output)
        for line in (3, 6):
            self.assertIn(f"guide.md:{line}: unclosed", output)


if __name__ == "__main__":
    unittest.main()
