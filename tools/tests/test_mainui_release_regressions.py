"""Guard native difficulty selection and local quick-test loadouts."""
import _fixture_paths
from test_support.mainui_notices import notice_state
import test_server_browser_return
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
        test_server_browser_return.test_return()

    def test_hub_notices_follow_operations_not_snapshot_updates(self):
        hub = locate("skeeto_mainui_hub.cpp").read_text(encoding="utf-8-sig")
        native = locate("skeeto_mainui_native.cpp").read_text(encoding="utf-8-sig")
        driver = "\n".join((
            notice_state(services=True),
            native[native.index("// Paint-owned history"):native.index("const wchar_t* MainUiNoticeText()")],
            block(native, r"^const wchar_t\* MainUiNoticeText\("),
            block(native, r"^bool MainUiNativeFailure\("),
            hub[hub.index("static MainUiHubSnapshot g_mainUiHub"):hub.index("void MainUiHubParameterized(")],
            function(hub, "MainUiHubPump"),
        ))
        with TemporaryDirectory(prefix="skeeto-mainui-notices-") as tmp:
            folder = Path(tmp)
            (folder / "left4dead2").mkdir()
            write_cpp(folder / "notices.inc", driver)
            exe = folder / "notices.exe"
            compile_cpp([Path(__file__).with_name("test_mainui_notices.cpp"),
                         locate("skeeto_mainui_services.cpp"), locate("skeeto_text_input.cpp")], exe,
                        flags=("/O2", "/MT", "/D_CRT_SECURE_NO_WARNINGS", *CPP17),
                        includes=[folder, ROOT / "src/skeeto/core"],
                        libs=["ws2_32.lib", "user32.lib", "shell32.lib", "ole32.lib", "comdlg32.lib"])
            check_fixture(exe, folder)

    def test_custom_flyout_rows(self):
        view = locate("skeeto_mainui_home_view.cpp").read_text(encoding="utf-8-sig")
        model = locate("skeeto_mainui_layout_model.cpp").read_text(encoding="utf-8-sig")
        hub = locate("skeeto_mainui_hub.cpp").read_text(encoding="utf-8-sig")

        def functions(source, *names):
            return "\n".join(block(source, rf"^(?:static )?[\w: ]+\*? {name}\(") for name in names)

        driver = "\n".join((
            functions(model, "MainUiFlyoutFor", "MainUiFlyoutGrid::At", "MainUiServerConnectParameter"),
            functions(view, "MainUiLayoutFind", "MainUiSliderSlot", "MainUiCustomSlider", "MainUiPlaybackSlider",
                      "MainUiCustomSliderSet", "MainUiSlotHeight", "MainUiDrawSlot", "MainUiDrawCustomFlyout"),
            self.dispatch[self.dispatch.index("static MainUiCustomPage s_customPage"):
                          self.dispatch.index("static void MainUiToggleFlyout(")],
            notice_state(),
            functions(self.dispatch, "MainUiInterruptInput", "MainUiToggleFlyout", "MainUiFlyoutBack", "MainUiBeginAction",
                      "MainUiCustomDispatch", "MainUiDispatch", "MainUiActionAllowed", "MainUiFocusStep", "MainUiHit",
                      "MainUiPollActionKeys", "MainUiCustomSliderDrag", "MainUiPollHomeInput"),
            functions(hub, "MainUiHubFavorites", "MainUiCollectServerQueries", "MainUiHubDispatch",
                      "MainUiFindServerStatus", "MainUiQueryMessage", "MainUiHubDraw"),
        ))
        with TemporaryDirectory(prefix="skeeto-mainui-flyout-") as tmp:
            folder = Path(tmp)
            write_cpp(folder / "fly.inc", driver)
            exe = folder / "fly.exe"
            compile_cpp([Path(__file__).with_name("test_mainui_flyout.cpp")], exe,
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
