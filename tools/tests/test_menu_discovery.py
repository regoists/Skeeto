"""Run production discovery matching and generated menu metadata checks, offline."""
import _fixture_paths
from pathlib import Path
from test_support.harness import CPP17, CORE, compile_cpp, write_cpp, check_fixture
import os
import subprocess
import sys
import tempfile
import unittest
import importlib.util
import re

from skeeto_core_paths import CLIENT_RUNTIME, ROOT, menu_page_ids
FIXTURE = r'''
#include "menu/shell/skeeto_menu_discovery.h"
#include <cassert>
using namespace skmenufind;
static constexpr Entry entries[]={
 {L"镜像反转",L"Mirror",L"反转持枪模型",L"Mirror the held model",L"持枪视角",L"Viewmodel",L"翻转 flip",{121,0,2},false,false},
 {L"镜像反转强度",L"Mirror strength",L"测试参数",L"Parameter",L"持枪视角",L"Viewmodel",L"",{121,0,3},false,false},
 {L"物资雷达",L"Supply radar",L"显示附近物资",L"Show nearby supplies",L"导航与物资",L"Navigation",L"找东西",{100,0,1},false,false},
 {L"雷达透明度",L"Radar opacity",L"调整物资图标",L"Adjust icons",L"物资雷达",L"Supply radar",L"透明 alpha",{100,0,5},false,false},
 {L"镜像音效",L"Mirror audio",L"另一个镜像条目",L"Another entry",L"声音",L"Audio",L"",{70,0,1},false,false}
};
int main(){Index<5> index(entries);
 assert(index.Search(L"镜像反转")&&index.count==2&&index.results[0].index==0);
 assert(index.Search(L"  ViewMODEL  翻转 ")&&index.count==1&&index.results[0].index==0);
 assert(!wcscmp(index.query,L"ViewMODEL 翻转"));
 assert(index.Search(L"SUPPLY radar")&&index.count==2&&index.results[0].index==2);
 assert(index.Search(L"雷达 透明")&&index.count==1&&index.results[0].index==3);
 assert(index.Search(L"根本不存在的功能")&&index.count==0);
 wchar_t tooLong[66]{};for(int i=0;i<65;++i)tooLong[i]=L'a';
 assert(!index.Search(tooLong)&&index.count==0&&!wcscmp(index.query,L"根本不存在的功能"));
 assert(index.Search(L"镜像"));int expected[]={0,1,4};
 for(int i=0;i<3;++i)assert(index.results[i].index==expected[i]);
 for(int n=0;n<10;++n){index.Search(L"镜像");for(int i=0;i<3;++i)assert(index.results[i].index==expected[i]);}
 puts("PASS: exact/contains/alias/description ranking, bilingual AND tokens, stable ties, empty/missing/long query");
}
'''


class DiscoveryMatching(unittest.TestCase):
    def test_production_matching(self):
        with tempfile.TemporaryDirectory(prefix="skeeto-menu-find-") as tmp:
            folder = Path(tmp)
            cpp = write_cpp(folder / "fixture.cpp", FIXTURE)
            exe = folder / "fixture.exe"
            compile_cpp([cpp], exe, flags=(*CPP17, '/W4', '/WX'), includes=[CORE])
            check_fixture(exe)


class DiscoveryLabels(unittest.TestCase):
    def test_dynamic_counter_does_not_leave_sentence_fragments(self):
        path = ROOT / "tools/generate_menu_discovery.py"
        spec = importlib.util.spec_from_file_location("label_catalog", path)
        generator = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(generator)
        self.assertEqual(generator.clean_label("[3] 重新扫描配置（发现 %d 套）"), "重新扫描配置")
        self.assertEqual(generator.clean_label("[3] Rescan configs (%d found)"), "Rescan configs")
        self.assertEqual(generator.clean_label("[8] 加载提速（Beta）"), "加载提速（Beta）")
        self.assertEqual(generator.clean_label("[4] 数值（1-100）"), "数值（1-100）")


class DiscoveryCatalog(unittest.TestCase):
    def test_catalog_is_generated_from_current_menu_sources(self):
        path = ROOT / "tools/generate_menu_discovery.py"
        spec = importlib.util.spec_from_file_location("menu_catalog", path)
        generator = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(generator)
        rows = generator.build()
        self.assertGreater(len(rows), 300)
        keys = [(r["page"], r["sub"], r["row"]) for r in rows]
        self.assertEqual(len(keys), len(set(keys)))
        labels = {r["id"] for r in rows}
        for required in ("ViewModelMirror", "ViewModelMoveStep", "NativeUiFontSize", "SoundVolumeUi", "NavLabel47", "RadarLabel4", "PluginPlatformEntry"):
            self.assertIn(required, labels)
        self.assertTrue(all(r["zh"] and r["en"] and r["path_zh"] and r["path_en"] for r in rows))
        by_id = {}
        for row in rows:
            by_id.setdefault(row["id"], []).append(row)
        for theme, chinese in (("Regalia", "鎏金"), ("Rush", "疾驰"), ("Bloom", "花信")):
            entry = by_id[theme+"Name"][0]
            self.assertIn(chinese, entry["zh"])
            self.assertIn(theme.upper(), entry["en"])
        suites = {
            "Signal": (176, 174), "DeadPrint": (178, 179), "Orbit": (191, 192), "Koi": (193, 194),
            "Vesper": (199, 200), "Soda": (201, 202), "Relay": (203, 204),
            "Regalia": (205, 206), "Rush": (207, 208), "Bloom": (209, 210),
            "Mw4": (211, 212), "Bf6": (213, 214),
        }
        # These are actual consumer positions, including the two shared target
        # filters and the sound mixer's reserved controls (not a flat /9 grid).
        for ident, expected in {
            "ViewModelMirror": {(121, 0, 2)},
            "ViewModelMoveStep": {(121, 1, 1)},
            "NativeUiFontSize": {(131, 0, 5), (132, 0, 4)},
            "SoundVolumeUi": {(70, 1, 7)},
            "NavLabel46": {(85, 0, 3)},
            "NavLabel47": {(86, 0, 5)},
            "NavLabel51": {(86, 0, 6)},
            "NavEdit": {(85, 1, 4)},
            "NavReload": {(86, 0, 4)},
            "NavWorldEdit": {(86, 0, 7)},
            "RadarHomeChanges": {(0, 2, 5)},
            "AboutEntry": {(197, 0, 0)},
            "HudSuites": {(175, 0, 0)},
            "HudSuiteSelfOnly": {(page, 0, 3) for page, _ in suites.values()},
            "HudSuiteSiCount": {(page, 1, 1) for _, page in suites.values()},
            "HudSuiteMission": {(page, 1, 2) for _, page in suites.values()},
            "HudSuiteVoice": {(page, 1, 3) for _, page in suites.values()},
            "HudSuiteInteraction": {(page, 1, 4) for _, page in suites.values()},
            "HudSuiteWorldInteraction": {(page, 1, 5) for _, page in suites.values()},
            **{f"{name}Master": {(page, 0, 1)} for name, (page, _) in suites.items()},
            **{f"{name}Parts": {(page, 0, 0)} for name, (_, page) in suites.items()},
            **{f"HudSuitePart{i}": {(page, 0, i) for _, page in suites.values()} for i in range(1, 10)},
            "PanelStyleEntry": {(82, 0, 0), (83, 0, 0)},
            "TabBoardRestoreTab": {(80, 0, 7)},
            "TabBoardBindTab": {(80, 0, 8)},
            "TabBoardBindVanillaTab": {(80, 0, 9)},
            "RadarLabel4": {(116, 1, 2)},
            "RadarFilterEntry": {(116, 0, 9)},
            "RadarItem1": {(117, 0, 1)},
            "OverlayProgressColor": {(100, 0, 3)},
            "MenuVisualTheme": {(4, 0, 1)},
            "MenuPanelMove": {(4, 0, 3)},
            "SiPresenceToggleCommon": {(50, 0, 3)},
            "PluginPlatformEntry": {(134, 0, 0)},
        }.items():
            self.assertEqual({(r['page'], r['sub'], r['row']) for r in by_id[ident]}, expected, ident)
        pages = set(menu_page_ids().values())
        self.assertTrue(all(r['page'] in pages and 0 <= r['row'] <= 9 and 0 <= r['sub'] < 5 for r in rows))
        self.assertFalse(any(r['page'] in (48, 135, 136, 137, 138) for r in rows))
        self.assertFalse(any(re.search('Diagnostic|PrintStatus',r['id']) for r in rows))
        self.assertFalse(any(r['page']==98 and r['row']>0 for r in rows), 'overlay root must not inherit its edit rows')
        self.assertIn('翻转', by_id['ViewModelMirror'][0]['aliases'])
        self.assertIn('枪的位置', by_id['ViewModelRootEntry'][0]['aliases'])
        self.assertTrue(all(r['local'] for r in rows if r['group']=='Local'))
        self.assertTrue(all(r['experimental'] for r in rows if 'Beta' in r['path_zh']))
        result = subprocess.run([os.sys.executable, str(path), "--check"], capture_output=True, text=True)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)


GUNS_PATH = ("Vscript功能客户端化 > 物资扫描，即Survivor Sense > 物资过滤",
             "Skeetoscript > Survivor Sense [Settings] > Item filter")


def catalog_problems(catalog):
    problems = []
    if len([r for r in catalog if r["page"] == 82 and r["row"] > 0]) != 9:
        problems.append("TAB style rows")
    if len([r for r in catalog if r["page"] == 83 and r["row"] > 0]) != 9:
        problems.append("chapter style rows")
    guns = next((r for r in catalog if r["id"] == "SupplyScanFilterGun"), None)
    if not guns or (guns["path_zh"], guns["path_en"]) != GUNS_PATH:
        problems.append("Guns path")
    targets = [(r["page"], r["sub"], r["row"]) for r in catalog]
    if len(targets) != len(set(targets)):
        problems.append("duplicate destination")
    return problems


class DiscoveryCoverage(unittest.TestCase):
    def test_table_rows_stay_searchable(self):
        spec = importlib.util.spec_from_file_location("menu_catalog_cov", ROOT / "tools/generate_menu_discovery.py")
        generator = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(generator)
        source = generator.flatten_proxy_source()
        expected = {}
        catalog = generator.build(table_targets=expected)
        actual = {(r["id"], r["page"], r["sub"], r["row"]) for r in catalog}
        self.assertLessEqual(len(generator.CATALOG_EXCLUDE), 2, "keep automatic catalog coverage from regressing")
        self.assertEqual(set(expected), generator.TABLES.keys() - generator.CATALOG_EXCLUDE)
        roles = [r for r in catalog if r["page"] == 47 and r["id"] == "Text_6930b354"]
        self.assertEqual(len(roles), 8)
        self.assertTrue(all(r["zh"] == r["en"] and r["row"] > 0 for r in roles))
        self.assertFalse(any(r["page"] == 48 for r in catalog))
        self.assertEqual({r["zh"] for r in catalog if r["id"] == "Text_8429ffc1"},
                         {"Hunter 背景", "Jockey 背景", "Smoker 背景", "Charger 背景"})
        self.assertEqual(next(r["path_zh"] for r in catalog if r["id"] == "RadarItem1"), "物资雷达 > 物品")
        for label, number in (("PanelStyleThemeRow", 1), ("PanelStyleMotionRow", 2), ("PanelStyleBgRow", 6)):
            self.assertEqual({(r["page"], r["row"]) for r in catalog if r["id"] == label}, {(82, number), (83, number)})
        self.assertEqual(len([r for r in catalog if r["page"] == 82 and r["row"] > 0]), 9)
        self.assertEqual(len([r for r in catalog if r["page"] == 83 and r["row"] > 0]), 9)
        guns = next(r for r in catalog if r["id"] == "SupplyScanFilterGun")
        self.assertEqual((guns["path_zh"], guns["path_en"], guns["page"], guns["row"]), (*GUNS_PATH, 141, 3))
        feed = [r for r in catalog if r["page"] == 61 and r["row"] > 0]
        cross = [r for r in catalog if r["page"] == 18 and r["row"] > 0]
        self.assertGreaterEqual(len(feed), 7)
        self.assertGreaterEqual(len(cross), 11)
        tank = next(r for r in catalog if r["id"] == "ElimTankModeRow")
        self.assertEqual((tank["page"], tank["sub"], tank["row"]), (5, 1, 1))
        for table, targets in expected.items():
            with self.subTest(table=table):
                rows = generator.array_rows(source, table)
                hidden = sum(any(
                    re.search(r"::(?:OpenSearch|PrintStatus|Diagnostic)$", field)
                    or field == "AmmoGfxHudMenuAction::PosOrReset"
                    or (field.startswith("UiId::") and generator.is_diagnostic_label(field[6:]))
                    for field in row
                ) for row in rows)
                pages = len(generator.TABLES[table])
                self.assertEqual(len(targets), pages * (len(rows) - hidden), "registered rows omitted before indexing")
                self.assertTrue(set(targets) <= actual, f"missing catalog entries: {set(targets) - actual}")
        self.assertEqual(catalog_problems(catalog), [])
        missing = [r for r in catalog if not (r["id"] == "PanelStyleBgRow" and r["page"] == 82)]
        self.assertIn("TAB style rows", catalog_problems(missing))
        wrong_parent = [dict(r) for r in catalog]
        next(r for r in wrong_parent if r["id"] == "SupplyScanFilterGun")["path_zh"] = "医疗道具"
        self.assertIn("Guns path", catalog_problems(wrong_parent))
        wrong_action = [dict(r) for r in catalog]
        tab = next(r for r in wrong_action if r["id"] == "PanelStyleBgRow" and r["page"] == 82)
        tab["page"], tab["row"] = 83, 6
        self.assertTrue(catalog_problems(wrong_action))
        same_label = [r for r in catalog if r["zh"] == "背景颜色" and r["page"] in (82, 83)]
        self.assertEqual({(r["page"], r["path_zh"]) for r in same_label}, {
            (82, "战斗信息可视化 > TAB 计分面板 HUD > 面板样式"),
            (83, "战斗信息可视化 > 章节结算面板 HUD > 面板样式"),
        })


if __name__ == "__main__":
    unittest.main()
