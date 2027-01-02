"""Exercise source registration with the real project as a read-only input."""
import _fixture_paths
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

import generate_core_sources as registration
from measure_core_dependencies import compile_records
from skeeto_core_paths import core_compile_paths, locate


class CoreRegistration(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.project = registration.VCXPROJ.read_text(encoding="utf-8-sig")
        cls.units = core_compile_paths(cls.project)

    def test_independent_additions_merge_without_reordering_existing_units(self):
        team = "core/hud/team/skeeto_test_team_widget.cpp"
        world = "core/hud/world/skeeto_test_world_notice.cpp"
        self.assertNotIn(team, self.units)
        self.assertNotIn(world, self.units)
        expected = registration.render_vcxproj(self.project, self.units + [world, team])
        self.assertEqual(expected, registration.render_vcxproj(self.project, [team, world, *self.units]))
        self.assertEqual([path for path in core_compile_paths(expected) if path not in {team, world}],
                         self.units)
        # Use adjacent section anchors to exercise a real three-way Git merge.
        with tempfile.TemporaryDirectory(prefix="skeeto-core-merge-") as tmp:
            root = Path(tmp)
            for key, added in (("base", []), ("team", [team]), ("world", [world])):
                xml = registration.render_vcxproj(self.project, self.units + added)
                (root / key).write_text(xml, encoding="utf-8", newline="\n")
            for ours, theirs in (("team", "world"), ("world", "team")):
                merged = subprocess.check_output(
                    ["git", "merge-file", "-p", ours, "base", theirs], cwd=root)
                self.assertEqual(merged, expected.encode("utf-8"))
        self.assertEqual(registration.check_vcxproj(expected, self.units + [team, world]), [])

    def test_generation_and_deletion_are_local_and_idempotent(self):
        with tempfile.TemporaryDirectory(prefix="skeeto-core-registration-") as tmp:
            project = Path(tmp) / "src/skeeto"
            core = project / "core"
            paths = ("team/card.cpp", "world/info.cpp", "world/draft/old.cpp",
                     "drafts/unused.cpp", "team/hidden.draft.cpp", "DRAFT/other.cpp")
            for name in paths:
                path = core / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.touch()
            (core / "world/draft/card.cpp").touch()
            self.assertEqual(locate("card.cpp", core), core / "team/card.cpp")
            vcx = project / "Skeeto.Core.vcxproj"
            xml = registration.render_vcxproj(self.project, ["core/team/card.cpp"])
            vcx.write_text(xml, encoding="utf-8-sig", newline="\r\n")
            with patch.multiple(registration, SKEETO=project, CORE=core, VCXPROJ=vcx):
                disk = registration.compilable_cpp()
                self.assertEqual(sorted(disk), ["core/team/card.cpp", "core/world/info.cpp"])
                self.assertIn("missing", " ".join(registration.check_vcxproj(xml, disk)))
                self.assertTrue(registration.sync_vcxproj(disk))
                self.assertFalse(registration.sync_vcxproj(disk))
                self.assertTrue(vcx.read_bytes().startswith(b"\xef\xbb\xbf"))
                self.assertIn(b"\r\n", vcx.read_bytes())
                before = vcx.read_bytes()
                with self.assertRaisesRegex(registration.RegistrationError, "object collision"):
                    registration.sync_vcxproj(disk + ["core/other/CARD.cpp"])
                self.assertEqual(vcx.read_bytes(), before)
                # Removing a file must drop just its registration.
                (core / "world/info.cpp").unlink()
                remaining = registration.compilable_cpp()
                old = vcx.read_text(encoding="utf-8-sig")
                self.assertIn("stale", " ".join(registration.check_vcxproj(old, remaining)))
                self.assertTrue(registration.sync_vcxproj(remaining))
                self.assertEqual(vcx.read_text(encoding="utf-8-sig"), xml)

    def test_linker_argument_order_matches_the_project_even_with_drafts(self):
        with tempfile.TemporaryDirectory(prefix="skeeto-link-order-") as tmp:
            project = Path(tmp)
            core = project / "core"
            logs = project / "Skeeto.Core.tlog"
            core.mkdir()
            logs.mkdir()
            (project / "Skeeto.Core.vcxproj").write_text(
                '<Project><ItemGroup><ClCompile Include="core/b.cpp" />'
                '<ClCompile Include="core/a.cpp" /></ItemGroup></Project>', encoding="utf-8")
            a, b = core / "a.cpp", core / "b.cpp"
            x, y = project / "a.obj", project / "b.obj"
            for file in (a, b, core / "other.draft.cpp", x, y):
                file.touch()
            (logs / "Cl.items.tlog").write_text(f"{a};{x}\n{b};{y}\n", encoding="utf-8")
            (logs / "CL.read.1.tlog").write_text(f"^{a}\n^{b}\n", encoding="utf-16")
            dll = project / "skeeto.dll"
            dll.touch()
            (logs / "link.write.1.tlog").write_text(f"^{x}|{y}\n{dll}\n", encoding="utf-16")
            link = logs / "link.command.1.tlog"
            files = ["a.cpp", "b.cpp", "other.draft.cpp"]
            link.write_text(f'^{x}|{y}\n/DLL "{y}" "{x}"\n', encoding="utf-16")
            compile_records(core, project, files)
            link.write_text(f'^{x}|{y}\n/DLL "{x}" "{y}"\n', encoding="utf-16")
            with self.assertRaisesRegex(ValueError, "source order"):
                compile_records(core, project, files)

    def test_reject_duplicate_and_hidden_entries(self):
        path = self.units[0].replace("/", "\\")
        tag = f'    <ClCompile Include="{path}" />'
        duplicate = self.project.replace(tag, tag + "\n" + tag)
        self.assertIn("repeats", " ".join(registration.check_vcxproj(duplicate, self.units)))
        outside = self.project.replace(registration.CL_END, registration.CL_END + "\n" + tag)
        with self.assertRaisesRegex(registration.RegistrationError, "explicit ClCompile"):
            registration.check_vcxproj(outside, self.units)
        draft = self.project.replace(tag, tag + '\n    <ClCompile Include="core\\team\\item.draft.cpp" />')
        self.assertIn("draft", " ".join(registration.check_vcxproj(draft, self.units)))

    def test_deleting_a_stable_source_does_not_sort_its_survivors(self):
        remaining = self.units[:1] + self.units[2:]
        updated = registration.render_vcxproj(self.project, list(reversed(remaining)))
        self.assertEqual(core_compile_paths(updated), remaining)


if __name__ == "__main__":
    unittest.main()
