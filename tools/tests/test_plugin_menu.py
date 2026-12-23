"""Guard the optional host's integration and keep callbacks outside render passes."""
import _fixture_paths
from test_support import menu_routes
import re
from skeeto_core_paths import CLIENT_RUNTIME, locate

bus = CLIENT_RUNTIME.read_text(encoding="utf-8-sig")
settings = locate("skeeto_menu_shell_settings.cpp").read_text(encoding="utf-8-sig")
keys = locate("skeeto_menu_input_runtime.cpp").read_text(encoding="utf-8-sig")
render = locate("skeeto_menu_paint_engine.cpp").read_text(encoding="utf-8-sig")
menu = locate("skeeto_plugins_menu.cpp").read_text(encoding="utf-8-sig")
host = locate("skeeto_plugins.cpp").read_text(encoding="utf-8-sig")

assert "kMenuPagePluginPlatform" in menu_routes.load(), "platform root page missing"
assert 'plugin_platform=%d\\n' in settings and '"plugin_platform"' in settings
assert 'bool g_optPluginPlatform = false;' in settings
assert 'const bool pluginPlatformAtLaunch = LaunchOverrideEnabled(g_pluginPlatformCmdOverride, g_optPluginPlatform);' in bus
assert 'CmdLineOverride01(L"-skeeto_plugin_platform")' in bus
assert bus.index('skplugins::Start(bootRoot,pluginPlatformAtLaunch)') > bus.index('SktBootstrapMark(SKT_BOOT_READY)')
assert 'PluginMenuPaintPump(mode);' in bus and 'skplugins::PaintPump(english);' in menu
assert 'skplugins::RequestPage' in menu and 'skplugins::RequestAction' in menu
assert "MenuKeyEdge('R'," in keys and 'PluginMenuRefresh' in keys
assert not re.search(r'\.build_page\s*\(|\.on_action\s*\(|skplugins::PaintPump\s*\(', render)
assert 'PluginMenuPaintPump' not in keys
start = host.split('void Start(', 1)[1].split('bool Started()', 1)[0]
assert start.index('if(!enabled)return;') < start.index('FindFirstFileW')
assert not re.search(r'\b(?:FreeLibrary|CreateThread|VirtualQuery)\s*\(', host)
print('plugin menu: optional startup snapshot, shared pages/input, Paint ownership and render isolation passed')
