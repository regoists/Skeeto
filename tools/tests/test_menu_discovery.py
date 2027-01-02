"""Run production discovery matching and generated menu metadata checks, offline."""
import _fixture_paths  # noqa: F401
from functools import cache
from pathlib import Path
import re
import tempfile
import unittest
from unittest.mock import patch

import generate_menu_discovery as generator
from skeeto_core_paths import menu_page_ids
from ui_catalog import Label, catalog_files, load_labels, project_labels
from test_support.harness import CPP17, CORE, compile_cpp, write_cpp, check_fixture


@cache
def catalog_and_targets():
    targets = {}
    rows = generator.build(table_targets=targets)
    return rows, targets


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


class EnglishSources(unittest.TestCase):
    def test_independent_edits_preserve_id_order_and_merge_in_either_order(self):
        def exercise(first, second):
            with tempfile.TemporaryDirectory() as work:
                root = Path(work)
                (root / "main.inc").write_text('SKEETO_UI(1, Beta, L"B")\n', encoding="utf-8")
                (root / "hud.inc").write_text('SKEETO_UI(0, Zulu, L"Z")\n', encoding="utf-8")
                baseline = dict(catalog_files(load_labels(root), root))
                (root / "hud.inc").write_text('SKEETO_UI(0, Zulu, L"Changed")\n', encoding="utf-8")
                edited = dict(catalog_files(load_labels(root), root))
                changed = {p.name for p in edited if edited[p] != baseline[p]}
                self.assertEqual(changed, {"skeeto_ui_en.inc"})
                # Two developers add labels without assigning IDs in a shared file.
                for feature, name in (first, second):
                    with (root / (feature + ".inc")).open("a", encoding="utf-8") as stream:
                        stream.write(f'SKEETO_UI({name}, L"New")\n')
                labels = load_labels(root)
                self.assertEqual([item.name for item in labels], ["Zulu", "Beta", "Alpha", "Gamma"])
                return {p.name: content for p, content in catalog_files(labels, root)}

        a, b = ("main", "Gamma"), ("hud", "Alpha")
        self.assertEqual(exercise(a, b), exercise(b, a))

    def test_private_id_growth_does_not_touch_shared_headers(self):
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            (root / "common.inc").write_text('SKEETO_UI(0, Text, L"T")\n', encoding="utf-8")
            hud = root / "hud.inc"
            hud.write_text('SKEETO_UI(1, Toggle, L"H")\n', encoding="utf-8")
            before = dict(catalog_files(load_labels(root), root))
            with hud.open("a", encoding="utf-8") as stream:
                stream.write('SKEETO_UI(NewToggle, L"More")\n')
            after = dict(catalog_files(load_labels(root), root))
            self.assertEqual({p.name for p in after if before[p] != after[p]},
                             {"skeeto_ui_en.inc", "count.generated.h", "hud.generated.h"})
            self.assertIn("Toggle{1}", after[root / "ui_ids/hud.generated.h"])
            self.assertIn("NewToggle{2}", after[root / "ui_ids/hud.generated.h"])

    def test_retiring_middle_and_last_slots_keeps_names_and_fallback_stable(self):
        with tempfile.TemporaryDirectory() as folder:
            work = Path(folder)
            shared = work / "shared"
            sources = shared / "ui_en"
            sources.mkdir(parents=True)
            (sources / "main.inc").write_text(
                'SKEETO_UI(0, First, L"First")\nSKEETO_UI(2, Next, L"Next")\n'
                'SKEETO_UI(Gamma, L"G")\nSKEETO_UI(Alpha, L"A")\n', encoding="utf-8")
            old = sources / "old.inc"
            old.write_text('SKEETO_UI(1, Middle, L"M")\nSKEETO_UI(3, Last, L"L")\n', encoding="utf-8")
            before = dict(catalog_files(project_labels(shared), shared))
            old.write_text("SKEETO_UI_RETIRED(1)\nSKEETO_UI_RETIRED(3)\n", encoding="utf-8")
            after = dict(catalog_files(project_labels(shared), shared))
            self.assertEqual({p.name for p in before if before[p] != after[p]},
                             {"skeeto_ui_en.inc", "old.generated.h"})
            self.assertNotIn("UiToken", after[shared / "ui_ids/old.generated.h"])
            for path, content in after.items():
                path.parent.mkdir(exist_ok=True)
                path.write_text(content, encoding="utf-8")

            cpp = write_cpp(work / "retired.cpp", r"""
#include "shared/ui_ids/count.generated.h"
#include "shared/ui_ids/main.generated.h"
#include "shared/ui_ids/old.generated.h"
#include <cassert>
#include <cwchar>

static_assert(UiId::First == UiToken{0} && UiId::Next == UiToken{2});
static_assert(UiId::Alpha == UiToken{4} && UiId::Gamma == UiToken{5});
static_assert(UiId::Count == UiToken{6} && kUiTextCapacity == 1024);

int main() {
    const wchar_t* fallback = L"中文";
    assert(UiText(UiId::Next, fallback) == fallback);
    assert(UiText(UiToken{1}, fallback) == fallback);
    g_uiEnglish = true;
    assert(std::wcscmp(UiText(UiId::First, fallback), L"First") == 0);
    assert(std::wcscmp(UiText(UiId::Next, fallback), L"Next") == 0);
    assert(std::wcscmp(UiText(UiId::Alpha, fallback), L"A") == 0);
    assert(!g_uiEnglishText[1] && !g_uiEnglishText[3]);
    assert(UiText(UiToken{1}, fallback) == fallback);
    assert(UiText(UiToken{3}, fallback) == fallback);
    assert(UiText(UiId::Count, fallback) == fallback);
}
""")
            exe = work / "retired.exe"
            compile_cpp([cpp, CORE / "shared/skeeto_ui_text.cpp"], exe,
                        flags=(*CPP17, "/W4", "/WX"), includes=[work, CORE])
            check_fixture(exe)

    def test_orphaned_header_cannot_alias_a_new_label(self):
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            sources, ids = root / "ui_en", root / "ui_ids"
            sources.mkdir()
            ids.mkdir()

            def emit_catalog():
                for path, content in catalog_files(project_labels(root), root):
                    path.write_text(content, encoding="utf-8")

            feature = sources / "hud.inc"
            feature.write_text('SKEETO_UI(OldLabel, L"Old")\n', encoding="utf-8")
            emit_catalog()
            old = ids / "hud.generated.h"
            original = old.read_bytes()
            self.assertIn(b"OldLabel{0}", original)
            feature.unlink()
            with self.assertRaisesRegex(ValueError, r"hud\.generated\.h"):
                project_labels(root)

            (sources / "main.inc").write_text('SKEETO_UI(NewLabel, L"New")\n', encoding="utf-8")
            menu = root / "menu.inc"
            with patch.object(generator, "SHARED", root), patch.object(generator, "OUTPUT", menu):
                for option in ([], ["--check"]):
                    with patch("sys.argv", ["generator", *option]), self.assertRaisesRegex(
                            SystemExit, r"hud\.generated\.h"):
                        generator.main()
            self.assertEqual(old.read_bytes(), original)
            self.assertFalse(menu.exists())

            old.rename(ids / "saved.h")
            emit_catalog()
            self.assertIn(b"NewLabel{0}", (ids / "main.generated.h").read_bytes())
            # Even after all expected outputs have been refreshed, a restored old header is unsafe.
            old.write_bytes(original)
            with self.assertRaisesRegex(ValueError, r"hud\.generated\.h"):
                project_labels(root)

    def test_unmarked_header_is_preserved(self):
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            (root / "ui_en").mkdir()
            (root / "ui_ids").mkdir()
            (root / "ui_en/main.inc").write_text('SKEETO_UI(Label, L"Title")\n', encoding="utf-8")
            manual = root / "ui_ids/main.generated.h"
            manual.write_bytes(b"// hand-written")
            with self.assertRaisesRegex(ValueError, r"unmarked.*main\.generated\.h"):
                project_labels(root)
            self.assertEqual(manual.read_bytes(), b"// hand-written")

    def test_capacity_changes_only_after_the_last_slot_on_a_page(self):
        labels = [Label("owner", f"Item{i}", 'L"T"') for i in range(4097)]
        for count, capacity in ((4095, 4096), (4096, 4096), (4097, 5120)):
            with self.subTest(count=count):
                files = {p.name: value for p, value in catalog_files(labels[:count], Path("."))}
                self.assertIn(f"kUiTextCapacity = {capacity};", files["skeeto_ui_ids.generated.inc"])
                self.assertIn(f"Count{{{count}}}", files["count.generated.h"])
                self.assertIn(f"Item{count - 1}{{{count - 1}}}", files["owner.generated.h"])

    def test_broken_shards_cannot_silently_replace_labels(self):
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            (root / "main.inc").write_text('SKEETO_UI(0, Beta, L"B")\n', encoding="utf-8")
            for row, error in (
                ("// no labels", "Empty UI catalog"),
                ('SKEETO_UI(Beta, L"duplicate")', "duplicate token"),
                ('SKEETO_UI(0, Other, L"duplicate")', "duplicate order"),
                ("SKEETO_UI_RETIRED(0)", "duplicate order"),
                ('SKEETO_UI_RETIRED(1)\nSKEETO_UI(1, Other, L"duplicate")', "duplicate order"),
                ("SKEETO_UI_RETIRED(1)\nSKEETO_UI_RETIRED(1)", "duplicate order"),
                ('SKEETO_UI(2, Other, L"sparse")', "Missing UI slot 1"),
                ("SKEETO_UI_RETIRED(4294967295)", "Missing UI slot 1"),
                ("SKEETO_UI_RETIRED(-1)", "expected one"),
                ('SKEETO_UI(Other, L"")', "empty translation"),
                ('SKEETO_UI(Other, "missing wide prefix")', "expected one"),
                ('SKEETO_UI(Count, L"reserved")', "invalid UI token"),
            ):
                with self.subTest(row=row), self.assertRaisesRegex(ValueError, error):
                    (root / "script.inc").write_text(row + "\n", encoding="utf-8")
                    load_labels(root)


class DiscoveryLabels(unittest.TestCase):
    def test_dynamic_counter_does_not_leave_sentence_fragments(self):
        self.assertEqual(generator.clean_label("[3] 重新扫描配置（发现 %d 套）"), "重新扫描配置")
        self.assertEqual(generator.clean_label("[3] Rescan configs (%d found)"), "Rescan configs")
        self.assertEqual(generator.clean_label("[8] 加载提速（Beta）"), "加载提速（Beta）")
        self.assertEqual(generator.clean_label("[4] 数值（1-100）"), "数值（1-100）")


class DiscoveryCatalog(unittest.TestCase):
    def test_catalog_is_generated_from_current_menu_sources(self):
        rows, _ = catalog_and_targets()
        for path, content in generator.generated_files(rows):
            self.assertTrue(path.is_file() and path.read_text(encoding="utf-8") == content,
                            f"{path.name} is stale; run tools/generate_menu_discovery.py")
        self.assertGreater(len(rows), 300)
        keys = [(r["page"], r["sub"], r["row"]) for r in rows]
        self.assertEqual(len(keys), len(set(keys)))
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
        # Navigation actions share slots with settings. Check what the target
        # digit selects in the menu, even after an insertion or page break.
        nav = (CORE / "menu/pages/skeeto_navigation_menu.h").read_text(encoding="utf-8-sig")
        page_ids = menu_page_ids()
        for page, table, targets in (
            ("kMenuPageNavDisplay", "kNavDisplaySettings", {
                "NavEdit": "kNavRowEditMap", "NavEnemies": "60", "NavLabel46": "46",
            }),
            ("kMenuPageNavRoute", "kNavRouteRows", {
                "NavReload": "kNavRowReload", "NavWorldEdit": "kNavRowWorldEdit",
                "NavLabel47": "kNavArrowColorSetting", "NavLabel51": "kNavWorldHudSetting",
            }),
        ):
            slots = generator.fields(generator.body(nav, table + r"\[\]\s*=\s*\{"))
            for ident, target in targets.items():
                sub, digit = divmod(slots.index(target), 9)
                actual = [(r["page"], r["sub"], r["row"]) for r in by_id[ident]]
                self.assertEqual(actual, [(page_ids[page], sub, digit + 1)], ident)
        # These are actual consumer positions, including the two shared target
        # filters and the sound mixer's reserved controls (not a flat /9 grid).
        for ident, expected in {
            "ViewModelMirror": {(121, 0, 2)},
            "ViewModelMoveStep": {(121, 1, 1)},
            "NativeUiFontSize": {(131, 0, 5), (132, 0, 4)},
            "SoundVolumeUi": {(70, 1, 7)},
            "RadarHomeChanges": {(0, 2, 7)},
            "AboutEntry": {(197, 0, 0)},
            "SupportAuthorEntry": {(216, 0, 0)},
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
            "MacroEntry": {(215, 0, 0)},
            "TongueDodgeRow": {(8, 2, 1)},
            "MacroMaster": {(215, 0, 1)},
            "MacroEditor": {(215, 0, 2)},
            "MacroStop": {(215, 0, 3)},
        }.items():
            self.assertEqual({(r['page'], r['sub'], r['row']) for r in by_id[ident]}, expected, ident)
        pages = set(page_ids.values())
        self.assertTrue(all(r['page'] in pages and 0 <= r['row'] <= 9 and 0 <= r['sub'] < 5 for r in rows))
        self.assertFalse(any(r['page'] in (48, 135, 136, 137, 138) for r in rows))
        self.assertFalse(any(re.search('Diagnostic|PrintStatus',r['id']) for r in rows))
        self.assertFalse(any(r['page']==98 and r['row']>0 for r in rows), 'overlay root must not inherit its edit rows')
        self.assertIn('翻转', by_id['ViewModelMirror'][0]['aliases'])
        self.assertIn('枪的位置', by_id['ViewModelRootEntry'][0]['aliases'])
        self.assertTrue(all(r['local'] for r in rows if r['group']=='Local'))
        self.assertTrue(all(r['experimental'] for r in rows if 'Beta' in r['path_zh']))


GUNS_PATH = ("Vscript功能客户端化 > 物资扫描，即Survivor Sense > 物资过滤",
             "Skeetoscript > Survivor Sense [Settings] > Item filter")


class DiscoveryCoverage(unittest.TestCase):
    def test_table_rows_stay_searchable(self):
        source = generator.flatten_proxy_source()
        catalog, expected = catalog_and_targets()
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
                if table == "kNativeUiMenuItems":
                    # Check each visible field's digit, including shared fields
                    # whose indices differ after the chat/console filters.
                    locations = []
                    page_ids = menu_page_ids()
                    for mask, page in ((1, "kMenuPageChatUi"), (2, "kMenuPageConsoleUi")):
                        labels = [row[0][6:] for row in rows if int(row[3]) & mask]
                        locations.extend((label, page_ids[page], i // 9, i % 9 + 1)
                                         for i, label in enumerate(labels))
                    self.assertCountEqual(targets, locations)
                else:
                    pages = len(generator.TABLES[table])
                    self.assertEqual(len(targets), pages * (len(rows) - hidden), "registered rows omitted before indexing")
                self.assertTrue(set(targets) <= actual, f"missing catalog entries: {set(targets) - actual}")
        same_label = [r for r in catalog if r["zh"] == "背景颜色" and r["page"] in (82, 83)]
        self.assertEqual({(r["page"], r["path_zh"]) for r in same_label}, {
            (82, "战斗信息可视化 > TAB 计分面板 HUD > 面板样式"),
            (83, "战斗信息可视化 > 章节结算面板 HUD > 面板样式"),
        })


if __name__ == "__main__":
    unittest.main()
