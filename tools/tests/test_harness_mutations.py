"""Opt-in checks that feedback fixtures reject known bad production changes."""
import _fixture_paths
from pathlib import Path
import tempfile
import unittest

from test_support.harness import block, locate
import test_feedback_dispatch
from test_feedback_sources import main as feedback_sources
from test_feedback_workshop_recovery import run_cases
import test_survivor_addons


def copy_with_edit(folder, name, old, new):
    path = locate(name)
    source = path.read_text(encoding="utf-8-sig")
    if source.count(old) != 1:
        raise ValueError(f"{path}: mutation must select exactly one production anchor")
    target = folder / path.name
    target.write_text(source.replace(old, new, 1), encoding="utf-8")
    return target


class HarnessMutations(unittest.TestCase):
    def test_forbidden_listener_rejected(self):
        events = locate("skeeto_game_events.cpp")
        guard = test_feedback_dispatch.FeedbackDispatch("test_disproven_event_and_boomer_paths_are_removed")
        guard.assert_registration_policy(events, {events: events.read_text(encoding="utf-8-sig")})
        anchor = 'GameEventsAddListener("player_hurt_concise")'
        with tempfile.TemporaryDirectory(prefix="skeeto-listener-mutation-") as temp:
            bad = copy_with_edit(Path(temp), events.name, anchor,
                                 'GameEventsAddListener("weapon_fire"); ' + anchor)
            with self.assertRaisesRegex(AssertionError, r'GameEventsAddListener\("weapon_fire"\)'):
                guard.assert_registration_policy(events, {events: bad.read_text(encoding="utf-8")})

    def test_nonzero_setting_is_really_checked(self):
        fixture = test_survivor_addons.SurvivorAddons("test_independent_categories_and_settings")
        good = fixture.run_category_fixture()
        self.assertEqual(good.returncode, 0, good.stdout + good.stderr)
        with tempfile.TemporaryDirectory(prefix="skeeto-addon-mutation-") as temp:
            bad = copy_with_edit(Path(temp), "skeeto_clientux_settings.cpp",
                                 "g_optClientBackItemHidden[(int)ClientBackItemCategory::Medicine]),",
                                 "g_optClientBackItemHidden[(int)ClientBackItemCategory::Medicine]).Reject(0, 1),")
            result = fixture.run_category_fixture(bad)
            self.assertEqual(result.returncode, 9, result.stdout + result.stderr)

    def test_stale_workshop_hash_rejected_by_case_16(self):
        good = run_cases(cases=(16,))[16]
        self.assertEqual(good.returncode, 0, good.stdout + good.stderr)
        with tempfile.TemporaryDirectory(prefix="skeeto-hash-mutation-") as temp:
            name = "skeeto_style.cpp"
            source = locate(name).read_text(encoding="utf-8-sig")
            original = block(source, r"^static unsigned HashGameSearchPath\(\)", label=name)
            bad = copy_with_edit(Path(temp), name, original,
                                 "static unsigned HashGameSearchPath() { return 42; }")
            result = run_cases(bad, cases=(16,))[16]
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("firsts>f0||g_feedbackCatalogRecoveryRunning", result.stderr)

    def test_signature_drift_rejected_by_msvc(self):
        with tempfile.TemporaryDirectory(prefix="skeeto-signature-mutation-") as temp:
            bad = copy_with_edit(Path(temp), "skeeto_hit_feedback.cpp",
                                 "int gunVictim, int serverHitgroup) {",
                                 "int gunVictim) { const int serverHitgroup = -1;")
            with self.assertRaisesRegex(RuntimeError, r"MSVC failed[\s\S]*error C\d+:[^\n]*HitFeedbackSiHit"):
                feedback_sources(bad)


if __name__ == "__main__":
    unittest.main()
