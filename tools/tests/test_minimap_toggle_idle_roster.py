"""Exercise navigation menu key routing and survivor roster deduplication."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory
from test_support.harness import CPP17, CORE, locate, require_block, compile_cpp, check_fixture, write_cpp

NAV = locate("skeeto_navigation_menu.cpp")
INPUT = locate("skeeto_menu_input_runtime.cpp")
ROUTES = locate("skeeto_menu_route_dispatch.cpp")
HUD = locate("skeeto_team_roster.cpp")
RESOURCE = locate("skeeto_player_resource.cpp")

NAV_STUBS = r"""
#include <cassert>
#include <cstring>
#include "menu/pages/skeeto_navigation_menu.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_return.cpp"
#include "navigation/skeeto_navigation/controls.h"
#include "shared/skeeto_bounded_step.h"
std::atomic<DWORD> g_paintTid{};
int g_menuPage=0,g_menuSub=0,saveCount=0,clicks=0;
int g_menuChoicePage=0,g_menuChoiceSub=0,g_menuChoiceDigit=0;
bool g_menuVisible=true,g_menuParked=false;
namespace skeeto_nav {
controls::Settings config;
int Get(int i){return controls::specs[i].field(config);}
void Set(int i,int v){controls::specs[i].field(config)=v;}
int Maximum(int i){return controls::specs[i].maximum;}
int Minimum(int i){return controls::specs[i].minimum;}
unsigned GoalCount(){return 0;}
bool Enabled(){return Get(0)!=0;}
bool Active(){return Enabled();}
void BeginEdit(){assert(false);} void Reload(){assert(false);} void BeginWorldHudEdit(){assert(false);}
}
void MenuToggle(){assert(false);}
void EngClientCmd(const char* cmd){assert(!strcmp(cmd,"play buttons/button14"));++clicks;}
void RequestDeferredSettingsSave(unsigned t){assert(t==500);++saveCount;}
#define GetTickCount() 100u
void RadarMenuEnter(){}
void SupplyScanFilterFreshEntry(){assert(false);}
bool MenuPositionEditing(){return false;}
void MenuSetPositionEditing(bool){assert(false);}
int RadarMenuSelectionForReturn(){return -1;}
void MenuDiscoveryCopyQuery(wchar_t*,size_t){assert(false);}
void MenuDiscoveryRestore(const MenuReturnFrame&){assert(false);}
int MenuShellRootSubForTargetPage(int){return -1;}
void MenuProcessKeyImpl(int digit){NavigationMenuKey(digit);}
"""

HUD_STUBS = r"""
#include <cassert>
#include <cstring>
#include <cwchar>
#include <algorithm>
#include <Windows.h>
constexpr int kTeamHudMax = 16;
struct PlayerInfo { bool bot; int userid; char name[32]; unsigned char pad1[80]; };
PlayerInfo info[33]{};
int owners[33]{},teams[33]{};
bool connected[33]{};
bool resourceAvailable=true,resourceReadable=true,ownerReadable=true;
int g_tbOffHumanSpecUid=4,forcedHumanSlot=0;
bool PlayerInfoIsBot(const PlayerInfo& pi){return pi.bot;}
int EngPlayerForUserID(int uid){
 if(forcedHumanSlot)return forcedHumanSlot;
 for(int slot=1;slot<33;++slot) if(info[slot].userid==uid) return slot;
 return 0;
}
bool EngPlayerInfo(int slot,PlayerInfo* out){*out=info[slot];return out->userid>0;}
const char* EntNetClassName(int slot){return info[slot].bot ? "SurvivorBot" : "CTerrorPlayer";}
void* EntGet(int slot){return &owners[slot];}
bool EntRead(void* entity,int offset,int* out){
 if(!entity || offset<0 || !ownerReadable)return false;
 *out=*static_cast<int*>(entity);return true;
}
int TabPrIdleOwner(int,int,PlayerInfo* ownerInfo=nullptr,bool allowResourceScan=true);
int resourceScans=0;
enum class TabPrField { Connected, Team };
void* TabPrFindResource(){++resourceScans;return resourceAvailable ? connected : nullptr;}
void* TabPrEntity(bool allowScan){assert(!allowScan);return resourceAvailable ? connected : nullptr;}
bool TabPrRead(void* resource,TabPrField field,int slot,int* out){
 if(!resource || !resourceReadable)return false;
 *out=field==TabPrField::Connected ? connected[slot] : teams[slot];return true;
}
int TeamHudEntPriority(void*,int idx){return 32-idx;}
"""


def run(stubs, source, anchors, cases, name):
    with TemporaryDirectory(prefix="skeeto-" + name) as tmp:
        root = Path(tmp)
        program = stubs + "\n" + "\n".join(require_block(source, p) for p in anchors) + cases
        exe = root / (name + ".exe")
        compile_cpp([write_cpp(root / "fixture.cpp", program)], exe, flags=CPP17, includes=[CORE])
        check_fixture(exe)


def test_nav():
    # Exercise the actual shell selection, page transitions and navigation row tables.
    shell = "\n".join(require_block(INPUT, pattern) for pattern in (
        r"^void MenuClearChoice\(", r"^int MenuChoiceDigit\(", r"^bool MenuSelectChoice\(",
        r"^void MenuProcessKey\("))
    shell += "\n" + require_block(ROUTES, r"^void MenuNavigate\(") + "\n"
    run(NAV_STUBS + shell, NAV, [r"^static void NavMenuSetAndSave\(", r"^void NavMenuAdjust\(", r"^bool NavigationMenuKey\("], r"""
int main(){
 using namespace skeeto_nav;
 for(const auto& page : kNavCategoryItems) {
   for(int sub=0;sub<NavMenuPageCount(page.targetPage);++sub) {
     MenuNavigate(page.targetPage,sub);
     const int first=NavMenuSettingIndexForRow(page.targetPage,sub,0), before=Get(first);
     NavMenuAdjust(+1);
     assert(Get(first)==before && saveCount==0);
     NavMenuAdjust(-1);
     assert(Get(first)==before && saveCount==0 && clicks==0);
   }
 }
 assert(!NavigationMenuKey(9)); // Empty row on the last weapon page.
 MenuNavigate(kMenuPageNavDisplay);
 config.enabled=1;
 MenuProcessKey(1);
 assert(!Enabled() && saveCount==1 && !MenuChoiceDigit());
 NavMenuAdjust(-1);
 assert(!Enabled() && saveCount==1);
 MenuProcessKey(5); NavMenuAdjust(+1);
 assert(Get(1)==320 && !Enabled() && saveCount==2);
 const int initial=Get(kNavStyleSetting);
 MenuProcessKey(3);
 assert(saveCount==2 && Get(kNavStyleSetting)==initial && MenuChoiceDigit()==3);
 MenuProcessKey(3);
 NavMenuAdjust(+1);
 assert(!MenuChoiceDigit() && saveCount==2 && clicks==4);
 MenuProcessKey(3);
 for(int i=1;i<=4;++i) {
   NavMenuAdjust(+1);
   assert(Get(kNavStyleSetting)==(initial+i)%4);
 }
 NavMenuAdjust(-1);
 assert(Get(kNavStyleSetting)==(initial+3)%4 && !Enabled() && saveCount==7);
 MenuNavigate(kMenuPageNavDisplay,1);
 NavMenuAdjust(+1);
 assert(!MenuChoiceDigit() && saveCount==7);
 MenuNavigate(kMenuPageNavRoute);
 MenuProcessKey(1);
 NavMenuAdjust(-1);
 assert(Get(8)==1 && saveCount==8 && !MenuChoiceDigit() && clicks==6);
}
""", "nav_menu_toggle")


def test_roster():
    identity = require_block(locate("skeeto_survivor_identity.h"), r"^struct SurvivorIdentity \{") + ";\n"
    run(HUD_STUBS + identity + require_block(RESOURCE, r"^int TabPrIdleOwner\("), HUD, [r"^static bool TeamHudIdleOwnerName\(",
                         r"^static int TeamHudDedupRecs\([^;\n]+\) \{"], r"""
void check(int first, int second,int expected){
 SurvivorIdentity rows[]={{nullptr,first,2,&info[first]}, {nullptr,second,2,&info[second]}, {nullptr,5,2,&info[5]}};
 const int count=TeamHudDedupRecs(rows,3);
 assert(count==expected);
 if(expected==2) assert(rows[0].ent==3 && rows[0].player->userid==103 && rows[1].ent==5 && rows[1].player->userid==105);
}
void noOwner(){
 int owner=0;
 wchar_t name[24]{};
 assert(TabPrIdleOwner(3,103)==0);
 assert(!TeamHudIdleOwnerName(3,103,owner,name));
 check(2,3,3);
}
int main(){
 info[2]={false,102,"SameName"}; info[3]={true,103,"Bot"};
 info[4]={false,104,"Other"}; info[5]={false,105,"SameName"};
 connected[2]=connected[3]=connected[4]=connected[5]=true;
 teams[2]=teams[4]=1;teams[3]=teams[5]=2;
 owners[3]=102;
 check(2,3,2);check(3,2,2); // Same-name unrelated player stays; ordering does not matter.
 int owner=0;
 wchar_t name[24]{};
 assert(TeamHudIdleOwnerName(3,103,owner,name) && owner==102 && !wcscmp(name,L"SameName"));
 owners[3]=0; noOwner(); // Explicitly cleared association, human still connected; no cache reset.
 teams[2]=2; noOwner(); // Human has returned to play.
 teams[2]=1;owners[3]=102;check(2,3,2); // Idle again without relying on another event.
 teams[2]=3;owners[3]=0;noOwner(); // Ordinary team switch can produce player_bot_replace.
 owners[3]=102;noOwner(); // Even an old replicated UID cannot represent a non-spectator.
 teams[2]=2;noOwner();
 teams[2]=1;check(2,3,2);
 connected[2]=false;noOwner(); // Real disconnect: old PlayerInfo and bot UID still exist.
 connected[2]=true;owners[3]=0;noOwner();
 owners[3]=102;check(2,3,2); // Reconnected, genuinely bound spectator.
 info[2].userid=202;forcedHumanSlot=2;noOwner(); // Reused slot, stale UID must not match by name.
 forcedHumanSlot=0;info[2].userid=102;
 owners[3]=104;check(2,3,3); // A different confirmed spectator does not hide this human.
 owners[3]=102;check(2,3,2);
 ownerReadable=false;noOwner();ownerReadable=true;check(2,3,2);
 g_tbOffHumanSpecUid=-1;noOwner();g_tbOffHumanSpecUid=4;
 resourceAvailable=false;noOwner();resourceAvailable=true;
 resourceReadable=false;noOwner();resourceReadable=true;
 // Identity must not depend on a display name fitting in 24 wchar_t.
 memset(info[2].name,'A',31);info[2].name[31]=0;
 check(2,3,2);
 assert(TeamHudIdleOwnerName(3,103,owner,name) && wcslen(name)==23);
 info[2].name[0]=0;check(2,3,2);
 assert(!TeamHudIdleOwnerName(3,103,owner,name));
 assert(owner==102);
 assert(TabPrIdleOwner(3,999)==0); // Reused bot identity.
 teams[3]=3;noOwner(); // SurvivorBot field cannot qualify an infected-team entity.
}
""", "idle_teammate_roster")


if __name__ == "__main__":
    test_nav()
    test_roster()
