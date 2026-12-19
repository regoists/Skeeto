"""Check project skill navigation and exercise the shipped feedback validator."""
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import unittest
from urllib.parse import unquote, urlsplit


ROOT = Path(__file__).resolve().parents[2]
SKILLS = ROOT / ".agents/skills"
PLAYER = ROOT / "packages/Skeeto-dev/Skeeto/DIY/Agent Skills/skeeto-hit-feedback"
VALIDATOR = Path("scripts/validate_feedback.py")


class SkillFiles(unittest.TestCase):
    def test_entry_points_and_local_links(self):
        entries = sorted(SKILLS.glob("*/SKILL.md"))
        self.assertTrue(entries)
        for entry in [*entries, PLAYER / "SKILL.md"]:
            with self.subTest(entry=entry):
                skill = entry.parent
                text = entry.read_text(encoding="utf-8")
                self.assertTrue(text.startswith("---\n"), "The Skill loader expects front matter at byte zero")
                header, sep, _ = text[4:].partition("\n---")
                self.assertTrue(sep, "Unclosed front matter")
                self.assertRegex(header, rf"""(?m)^name:\s*['"]?{re.escape(skill.name)}['"]?\s*$""")
                self.assertRegex(header, r"(?m)^description:\s*\S")
                # The player copy embeds the two authoring references as named sections.
                if skill == PLAYER:
                    for anchor in re.findall(r"\]\(#([^)]+)\)", text):
                        self.assertIn(f'id="{anchor}"', text)
                # Ignore examples in fenced blocks, external URLs and same-document anchors.
                for doc in skill.rglob("*.md"):
                    body = re.sub(r"(?ms)^```.*?^```.*?$", "", doc.read_text(encoding="utf-8-sig"))
                    for link in re.findall(r"\]\(([^)\n]+)\)", body):
                        dest = urlsplit(link.strip("<>"))
                        if dest.scheme or dest.netloc or not dest.path:
                            continue
                        target = (doc.parent / unquote(dest.path)).resolve()
                        if skill == PLAYER:
                            self.assertTrue(target.is_relative_to(PLAYER), f"External player file {link}")
                        self.assertTrue(target.exists(), f"Broken link in {doc}: {link}")

    def test_player_validator_matches_authoring_copy(self):
        # The package preserves CRLF even in a checkout with LF source files.
        self.assertEqual((SKILLS / "skeeto-hit-feedback" / VALIDATOR).read_text(encoding="utf-8"),
                         (PLAYER / VALIDATOR).read_text(encoding="utf-8"))

    def test_claude_skills_match_project_skills(self):
        run = subprocess.run([sys.executable, "-B", "-X", "utf8",
                              ROOT / "tools/sync_claude_skills.py", "--check"],
                             capture_output=True, encoding="utf-8", timeout=20)
        self.assertEqual(run.returncode, 0, run.stdout + run.stderr)

    def test_handoff_snapshots(self):
        subprocess.run([sys.executable, "-B", "-X", "utf8",
                        SKILLS / "skeeto-handoff/scripts/test_handoff_state.py"], check=True)


class FeedbackValidator(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory(prefix="skeeto-validators-")
        self.addCleanup(temp.cleanup)
        self.pack = Path(temp.name) / "player pack"
        self.dep = Path(temp.name) / "dependencies"

    def style(self, name, style_id, channel="ci", *, dep=False):
        folder = (self.dep if dep else self.pack) / "skeeto"
        folder.mkdir(parents=True, exist_ok=True)
        (folder / f"skeeto_{name}.json").write_text(
            json.dumps({"channel": channel, "id": style_id}), encoding="utf-8")

    def validate(self, *args, exit_code=0):
        run = subprocess.run([sys.executable, "-B", "-X", "utf8", PLAYER / VALIDATOR, self.pack, *args],
                             capture_output=True, encoding="utf-8", timeout=20)
        self.assertEqual(run.returncode, exit_code, run.stdout + run.stderr)
        return run.stdout

    def test_ascii_case_collision_across_channels(self):
        self.style("a", "Test")
        self.style("b", "test", "si")
        self.assertIn("duplicates", self.validate(exit_code=1))

    def test_off_is_reserved_and_follow_is_voice_specific(self):
        self.style("a", "OFF", "fx")
        self.assertIn("off", self.validate(exit_code=1).lower())
        self.style("a", "Follow", "si")
        self.assertIn("voice", self.validate().lower())
        self.style("a", "follow", "fx")
        self.assertIn("0 warning", self.validate())

    def test_channel_case_and_unavailable_dependencies(self):
        self.style("a", "Follow", "sI")
        self.assertIn("voice", self.validate().lower())
        self.style("a", "visual", "CI")
        self.assertIn("0 warning", self.validate())
        self.assertIn("unavailable", self.validate("--dependency-root", self.dep))

    def test_capacity_counts_distinct_ids_and_dependency_paths(self):
        for i in range(64):
            self.style(str(i), f"Test{i}")
        self.style("duplicate", "tEST0", "ff", dep=True)
        output = self.validate("--dependency-root", self.dep, "--dependency-root", self.dep)
        self.assertEqual(output.count("duplicates"), 1)
        self.assertNotIn("exceeds capacity", output)
        self.style("new", "new", dep=True)
        self.assertIn("exceeds capacity", self.validate("--dependency-root", self.dep))
        self.style("new", "new")
        self.assertIn("capacity", self.validate(exit_code=1))


if __name__ == "__main__":
    unittest.main(verbosity=2)
