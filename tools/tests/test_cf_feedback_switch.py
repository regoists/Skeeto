"""Verify the CF HUD's switch and explicit preview controls."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory
from test_support.harness import CPP17, locate, require_block, compile_cpp, check_fixture, write_cpp

menu = locate("skeeto_cf_feedback_menu.cpp")
header = locate("skeeto_cf_feedback_menu.h")
runtime = locate("skeeto_cf_feedback_runtime.cpp")
settings = locate("skeeto_cf_feedback_settings.cpp")

stubs = r"""
#include <cassert>
#include <stdlib.h>
constexpr int kMenuPageCfFeedback=160,kMenuPageHitFeedback=61;
int g_menuPage=kMenuPageCfFeedback,g_menuSub=0,g_cfFeedbackMode=0,g_cfFeedbackScope=0;
void MenuNavigate(int page, int sub = 0, int = -1, int = -2) { g_menuPage = page; g_menuSub = sub; }
int g_cfBioStarSize,g_cfBioFlightSpeed,g_cfChallengeStarSize,g_cfChallengeFlightSpeed;
int g_cfSideSize,g_cfSideX,g_cfSideY,g_cfEnergySize,g_cfEnergyX,g_cfEnergyY,g_cfBadgeSize,g_cfBadgeX,g_cfBadgeY;
bool g_cfDefense=false,g_cfHudReset=false;
unsigned g_cfHudDemoUntil=10;
void SaveSettings(){}
void MenuMarkDirty(){}
void EngClientCmd(const char*){}
bool MenuSelectChoice(int){return true;}
void CfFeedbackPreview(){}
void CfFeedbackResetLayout(){}
enum class UiId {
 CfHudEnabled,CfHudMode,CfHudScope,CfHudStarSize,CfHudFlight,CfHudChallengeStarSize,CfHudChallengeFlight,
 CfHudSideSize,CfHudSideX,CfHudSideY,CfHudEnergySize,CfHudEnergyX,CfHudEnergyY,
 CfHudBadgeSize,CfHudBadgeX,CfHudBadgeY,CfHudDefense,CfHudPreview,CfHudReset
};
constexpr int kMenuItemsPerPage=9;
template <typename Item, size_t N>
static const Item* MenuRowAt(const Item (&items)[N], int subpage, int digit) {
	if (subpage < 0 || digit < 1 || digit > kMenuItemsPerPage) return nullptr;
	const int index = subpage * kMenuItemsPerPage + digit - 1;
	return index < (int)N ? &items[index] : nullptr;
}
"""
cases = r"""
int main(){
 CfFeedbackSettingsResetDefaults();
 assert(!g_cfFeedbackMode && !g_cfDefense);
 assert(CfFeedbackMenuKey(2) && !g_cfFeedbackMode); // Mode selector does not enable the feature.
 assert(CfFeedbackMenuKey(1) && g_cfFeedbackMode==1);
 assert(CfFeedbackMenuKey(2) && g_cfFeedbackMode==2);
 g_cfHudDemoUntil=10;
 assert(CfFeedbackMenuKey(1) && !g_cfFeedbackMode && !g_cfHudDemoUntil);
 assert(CfFeedbackMenuKey(1) && g_cfFeedbackMode==2); // Keep the session's last choice.
 assert(CfFeedbackMenuKey(3) && g_cfDefense && g_cfFeedbackMode==2);
 assert(CfFeedbackMenuKey(1) && !g_cfFeedbackMode && g_cfDefense);
}
"""

with TemporaryDirectory(prefix="skeeto-cf-switch-") as tmp:
    root = Path(tmp)
    parts = [stubs, '#include "settings/skeeto_settings_fields.cpp"',
             require_block(settings, r"^static void CfFeedbackLayoutSave\("),
             require_block(settings, r"^static void CfFeedbackSettingsReset\("),
             require_block(settings, r"^static const SkeetoSettingsField kCfFeedbackFields\[\]") + ";",
             "static void CfFeedbackSettingsResetDefaults() { SkeetoSettingsFieldsReset(kCfFeedbackFields, (int)_countof(kCfFeedbackFields)); CfFeedbackSettingsReset(); }"]
    for pattern in (r"^enum class CfFeedbackMenuAction", r"^struct CfFeedbackMenuItem",
                    r"^static constexpr CfFeedbackMenuItem kCfFeedbackMenuItems", r"^static constexpr bool CfFeedbackImmediateAction",
                    r"^static const CfFeedbackMenuItem\* CfFeedbackMenuItemAt"):
        parts += [require_block(header, pattern) + ";"]
    parts += [require_block(runtime, r"^void CfFeedbackSetMode\("),
              require_block(menu, r"^bool CfFeedbackMenuKey\("), cases]
    exe = root / "cf_switch.exe"
    compile_cpp([write_cpp(root / "fixture.cpp", "\n".join(parts))], exe, flags=CPP17, includes=[locate("skeeto_settings_fields.h").parents[1]])
    check_fixture(exe)
