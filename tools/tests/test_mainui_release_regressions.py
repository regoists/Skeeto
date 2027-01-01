"""Guard native difficulty selection and local quick-test loadouts."""
import _fixture_paths
import re
import unittest

from generate_menu_discovery import array_rows
from skeeto_core_paths import locate
from test_support.harness import block


def function(text, name):
    return block(text, rf"^(?:static\s+)?(?:void|const char\*)\s+{name}\s*\([^;{{}}]*\)\s*\{{", label=name)


class MainUiReleaseRegressionTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.dispatch = locate("skeeto_mainui_dispatch.cpp").read_text(encoding="utf-8-sig")
        cls.home_paint = locate("skeeto_mainui_home_paint.cpp").read_text(encoding="utf-8-sig")
        cls.home_view = locate('skeeto_mainui_home_view.cpp').read_text(encoding='utf-8-sig')
        cls.actions = function(cls.dispatch, "MainUiDispatch")

    def test_solo_play_does_not_force_expert_but_other_shortcuts_keep_it(self):
        solo = re.search(r'\bcase\s+108\s*:(.*?)\bbreak\s*;', self.actions, re.S)
        self.assertIsNotNone(solo)
        self.assertIn('"SoloPlay"', solo[1])
        for action in (solo[1], function(self.dispatch, 'MainUiPlayCurrentMutation')):
            self.assertIn('MainUiClearExpertPending', action)
            self.assertNotIn('MainUiPushExpertDifficulty', action)

        execute = function(self.home_view, 'MainUiGameExecute')
        self.assertRegex(execute, r'if\s*\(\s*action\s*==\s*915\s*\)\s*MainUiClearExpertPending\(')
        expert = re.search(r'if\s*\(([^()]+)\)\s*MainUiPushExpertDifficulty\(', execute)
        self.assertIsNotNone(expert)
        self.assertCountEqual(re.sub(r'\s+', '', expert[1]).split('||'),
                              ['action==911', 'action==912', 'action==913', 'action==924'])

        consume = function(self.dispatch, 'MainUiConsumeExpertPending')
        non_host = block(consume, r'if\s*\(\s*!ListenIsHost\(\)\s*\)\s*\{')
        self.assertRegex(non_host, r'g_mainUiExpertPending\s*=\s*0\s*;')

        self.assertIn('z_difficulty Impossible; map %s coop', self.dispatch)
        self.assertIn('coop - - Impossible friends listen', self.dispatch)
        self.assertIn('Impossible friends listen', self.home_view)
        self.assertIn('z_difficulty Impossible; map %s %s', self.home_view)

    def test_quick_test_menus_match_loadout_map_ids(self):
        expected = []
        for table in ('tests', 'maldives'):
            for row in array_rows(self.home_paint, table):
                if row[1] == 'nullptr':  # Submenu or back button.
                    continue
                command = re.search(r'\bmap\s+([^"]+)"$', row[1])
                self.assertIsNotNone(command, row)
                self.assertEqual(row[3], 'true', row)
                level = 'tgxl_day' if command[1] == 'tgxl' else command[1]
                expected.append((row[4], level))

        map_names = function(self.dispatch, 'MainUiQuickTestMapName')
        actual = re.findall(r'case\s+(\d+)\s*:\s*return\s+"([^"]+)"', map_names)
        self.assertTrue(expected)
        self.assertCountEqual(actual, expected)

    def test_quick_test_loadout_only_runs_after_matching_local_map_spawn(self):
        quick_click = block(self.actions, r'if\s*\(\s*items\[index\]\.console\s*\)\s*\{')
        self.assertLess(quick_click.index('MainUiQuickTestLoadoutArm(items[index].quickLoadoutMapId)'),
                        quick_click.index('EngClientCmdUnrestricted(items[index].command)'))

        level_init = function(self.dispatch, 'MainUiQuickTestLoadoutLevelInit')
        self.assertIn('ListenIsHost()', level_init)
        self.assertRegex(level_init, r'_stricmp\(\s*mapName\s*,\s*expected\s*\)')
        self.assertRegex(level_init, r'compare_exchange_strong\(\s*state\s*,\s*-state\b')

        pump = function(self.dispatch, 'MainUiQuickTestLoadoutPump')
        self.assertIn('g_paintInGame.load', pump)
        self.assertIn('g_dbgLifeState.load', pump)
        self.assertIn('g_dbgLocalTeam.load', pump)
        self.assertIn('g_dbgObsMode.load', pump)
        self.assertIn('compare_exchange_strong', pump)
        self.assertNotIn('give knife', pump)
        for command in (
            'sv_cheats 1', 'give katana', 'give smg_silenced', 'upgrade_add LASER_SIGHT',
            'give first_aid_kit', 'give pain_pills', 'give molotov',
        ):
            with self.subTest(command=command):
                self.assertIn(command, pump)


if __name__ == '__main__':
    unittest.main()
