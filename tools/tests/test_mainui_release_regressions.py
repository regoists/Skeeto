"""Guard native difficulty selection and local quick-test loadouts."""
import _fixture_paths
import re
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory

from generate_menu_discovery import array_rows
from skeeto_core_paths import locate
from test_support.harness import CPP17, ROOT, block, check_fixture, compile_cpp, write_cpp


def function(text, name):
    return block(text, rf"^(?:static\s+)?(?:void|const char\*)\s+{name}\s*\([^;{{}}]*\)\s*\{{", label=name)


class MainUiReleaseRegressionTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.dispatch = locate("skeeto_mainui_dispatch.cpp").read_text(encoding="utf-8-sig")
        cls.home_paint = locate("skeeto_mainui_home_paint.cpp").read_text(encoding="utf-8-sig")
        cls.actions = function(cls.dispatch, "MainUiDispatchFixed")

    def test_homepage_requests_and_input_lifetime(self):
        paint = locate("skeeto_mainui_paint_frame.cpp").read_text(encoding="utf-8-sig")
        commands = locate("skeeto_skcmd_mainmenu.cpp").read_text(encoding="utf-8-sig")
        owner = paint[paint.index("std::atomic_bool g_mainUiMenuContext{"):paint.index("struct UiTraceBudget")]
        config = locate("skeeto_mainui_config.cpp").read_text(encoding="utf-8-sig")
        shortcuts = locate("skeeto_mainui_shortcuts.cpp").read_text(encoding="utf-8-sig")
        driver = "\n".join((
            shortcuts[shortcuts.index("static MainUiShortcutState"):shortcuts.index("static bool MainUiBindShortcut")],
            function(shortcuts, "MainUiSeedCapturedKeys"),
            block(shortcuts, r"^bool MainUiStartKeyCapture\("),
            function(config, "MainUiRememberHomePreference"),
            block(locate("skeeto_mainui_dispatch.h").read_text(encoding="utf-8-sig"),
                  r"^enum class MainUiInputPause") + ";",
            function(self.dispatch, "MainUiInterruptInput"),
            block(shortcuts, r"^MainUiCaptureResult MainUiCaptureInput\("),
            function(locate("skeeto_mainui_sliders.cpp").read_text(encoding="utf-8-sig"), "MainUiPlaybackCancelDrag"),
            block(self.dispatch, r"^static bool MainUiPollActionKeys\("),
            owner,
            function(commands, "SkCmd_MainMenuUi"),
            function(commands, "SkCmd_MainMenuBackground"),
            block(paint, r"^struct BrowserClick") + ";",
            function(paint, "MainUiBeforePaint"),
        ))
        with TemporaryDirectory(prefix="skeeto-mainui-presentation-") as tmp:
            folder = Path(tmp)
            write_cpp(folder / "home_driver.inc", driver)
            exe = folder / "home.exe"
            compile_cpp([Path(__file__).with_name("test_mainui_presentation.cpp")], exe,
                        flags=("/O2", "/MT", *CPP17), includes=[folder, ROOT / "src/skeeto/core"])
            check_fixture(exe)

    def test_hub_reuses_buffers_across_pages_and_snapshots(self):
        hub = locate("skeeto_mainui_hub.cpp").read_text(encoding="utf-8-sig")
        view = locate("skeeto_mainui_home_view.cpp").read_text(encoding="utf-8-sig")
        layout = locate("skeeto_mainui_layout_model.cpp").read_text(encoding="utf-8-sig")
        driver = "\n".join((
            view[view.index("namespace {\nstruct TextFit {"):view.index("const wchar_t* MainUiSlotTitle(")],
            self.home_paint[self.home_paint.index("static int s_formattedCareerPage"):
                            self.home_paint.index("void MainUiDrawHome(")],
            function(layout, "MainUiServerConnectParameter"),
            hub[hub.index("static MainUiHubSnapshot g_mainUiHub"):hub.index("static char g_mainUiQueryAddresses")],
            block(hub, r"^static int MainUiHubFavorites\("),
            hub[hub.index("static const MainUiServerStatus* MainUiFindServerStatus("):],
        ))
        with TemporaryDirectory(prefix="skeeto-hub-rows-") as tmp:
            folder = Path(tmp)
            write_cpp(folder / "hub_rows.inc", driver)
            exe = folder / "rows.exe"
            compile_cpp([Path(__file__).with_name("test_mainui_hub_rows.cpp")], exe,
                        flags=("/O2", "/MT", *CPP17), includes=[folder, ROOT / "src/skeeto/core"])
            check_fixture(exe)

    def test_bounded_friend_scan_and_avatar_publication(self):
        with TemporaryDirectory(prefix="skeeto-mainui-friends-") as tmp:
            exe = Path(tmp) / "friends.exe"
            compile_cpp([Path(__file__).with_name("test_mainui_friends.cpp")], exe,
                        flags=("/O2", "/MT", *CPP17), includes=[ROOT / "src/skeeto/core"])
            check_fixture(exe)
            check_fixture(exe, "without-utils")

    def test_solo_play_does_not_force_expert_but_other_shortcuts_keep_it(self):
        solo = re.search(r'\bcase\s+108\s*:(.*?)\bbreak\s*;', self.actions, re.S)
        self.assertIsNotNone(solo)
        self.assertIn('"SoloPlay"', solo[1])
        for action in (solo[1], function(self.dispatch, 'MainUiPlayCurrentMutation')):
            self.assertIn('MainUiClearExpertPending', action)
            self.assertNotIn('MainUiPushExpertDifficulty', action)

        execute = function(self.dispatch, 'MainUiGameExecute')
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
        self.assertIn('Impossible friends listen', self.dispatch)
        self.assertIn('z_difficulty Impossible; map %s %s', self.dispatch)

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
        self.assertIn('g_paintPawn.IsActiveSurvivor()', pump)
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
