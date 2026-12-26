"""Guard the restored native difficulty flow and Witch rage menu copy."""
import _fixture_paths
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[2]
from skeeto_core_paths import locate


class MainUiReleaseRegressionTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.dispatch = locate("skeeto_mainui_dispatch.cpp").read_text(encoding="utf-8-sig")
        cls.home_paint = locate("skeeto_mainui_home_paint.cpp").read_text(encoding="utf-8-sig")
        cls.world_menu = locate("skeeto_world_notice_menu.h").read_text(encoding="utf-8-sig")
        cls.home_view = locate('skeeto_mainui_home_view.cpp').read_text(encoding='utf-8-sig')

    def test_solo_play_does_not_force_expert_but_other_shortcuts_keep_it(self):
        mutation = self.dispatch.split('static void MainUiPlayCurrentMutation()', 1)[1].split('struct MainUiNativeVolumeState', 1)[0]
        self.assertIn('MainUiClearExpertPending();', mutation)
        self.assertNotIn('MainUiPushExpertDifficulty()', mutation)

        dispatch = self.dispatch.split('void MainUiDispatch(int action) {', 1)[1]
        solo = dispatch.split('case 108:', 1)[1].split('case 200:', 1)[0]
        self.assertIn('MainUiClearExpertPending();', solo)
        self.assertNotIn('MainUiPushExpertDifficulty()', solo)

        execute = self.home_view.split('void MainUiGameExecute(int action,const char* parameter)', 1)[1].split('bool MainUiLayoutDispatch', 1)[0]
        self.assertIn('if(action==915)MainUiClearExpertPending();', execute)
        self.assertIn('else if(action==911||action==912||action==913||action==924)MainUiPushExpertDifficulty();', execute)

        consume = self.dispatch.split('void MainUiConsumeExpertPending()', 1)[1].split('void MainUiPlayCurrentMutation()', 1)[0]
        self.assertIn('if (!ListenIsHost())', consume)
        self.assertIn('g_mainUiExpertPending = 0;', consume)

        self.assertIn('z_difficulty Impossible; map %s coop', self.dispatch)
        self.assertIn('coop - - Impossible friends listen', self.dispatch)
        self.assertIn('Impossible friends listen', self.home_view)
        self.assertIn('z_difficulty Impossible; map %s %s', self.home_view)

    def test_witch_rage_hint_describes_rage_sampling(self):
        hint = self.world_menu.split('WitchRageHudPositionHint', 1)[1].split('));', 1)[0]
        self.assertIn('怒气', hint)
        self.assertNotIn('检查点伤害', hint)

    def test_quick_test_loadout_only_runs_after_matching_local_map_spawn(self):
        tests = self.home_paint.split('static const MainUiFlyItem tests[] = {', 1)[1].split('};', 1)[0]
        maldives = self.home_paint.split('static const MainUiFlyItem maldives[] = {', 1)[1].split('};', 1)[0]
        expected = {
            'tumtara': tests,
            'tumtara_l4d1': tests,
            'range_whitaker': tests,
            'range_whitaker_l4d1': tests,
            'range': tests,
            'tgxl': tests,
            'tgxl_night': tests,
            'tankskeeting': tests,
            '0resort_sea_sunset': maldives,
            '0resort_sea_night': maldives,
            '0resort_sea_day': maldives,
            '0resort_beach_day': maldives,
            '0resort_beach_night': maldives,
            '0resort_beach_sunset': maldives,
            'df_shootingarea': tests,
            'df_shootingarea_l4d1': tests,
        }
        for map_id, (map_name, table) in enumerate(expected.items(), 1):
            with self.subTest(map_name=map_name):
                self.assertIn(f'map {map_name}', table)
                self.assertRegex(table, rf'map {map_name}"\s*,nullptr,true,{map_id}\}}')

        map_names = self.dispatch.split('static const char* MainUiQuickTestMapName(int id) {', 1)[1].split('static void MainUiQuickTestLoadoutArm', 1)[0]
        expected_level_init_names = list(expected)
        expected_level_init_names[5] = 'tgxl_day'
        for map_id, map_name in enumerate(expected_level_init_names, 1):
            with self.subTest(map_id=map_id):
                self.assertIn(f'case {map_id}: return "{map_name}";', map_names)

        dispatch = self.dispatch.split('void MainUiDispatch(int action) {', 1)[1]
        quick_click = dispatch.split('if (items[index].console) {', 1)[1].split('char command[64]', 1)[0]
        self.assertIn('MainUiQuickTestLoadoutArm(items[index].quickLoadoutMapId);', quick_click)
        self.assertLess(quick_click.index('MainUiQuickTestLoadoutArm'), quick_click.index('EngClientCmdUnrestricted(items[index].command)'))

        level_init = self.dispatch.split('void MainUiQuickTestLoadoutLevelInit(const char* mapName) {', 1)[1].split('void MainUiQuickTestLoadoutPump() {', 1)[0]
        self.assertIn('ListenIsHost()', level_init)
        self.assertIn('_stricmp(mapName, expected)', level_init)
        self.assertIn('compare_exchange_strong(state, -state', level_init)

        pump = self.dispatch.split('void MainUiQuickTestLoadoutPump() {', 1)[1].split('static void MainUiPlayCurrentMutation()', 1)[0]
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
