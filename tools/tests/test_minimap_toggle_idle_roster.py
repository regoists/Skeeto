"""Exercise navigation menu key routing and survivor roster deduplication."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory
from test_support.harness import CPP17, locate, require_block, compile_cpp, check_fixture, write_cpp

NAV = locate("skeeto_navigation_menu.cpp")
HUD = locate("skeeto_team_hud.cpp")

NAV_STUBS = r"""
#include <cassert>
constexpr int kMenuPageNavigation=1,kMenuPageNavDisplay=2,kMenuPageNavRoute=3,
 kMenuPageNavSupplies=4,kMenuPageNavWeapons=5,kNavArrowColorSetting=47,kNavWorldHudSetting=51;
int g_menuPage=kMenuPageNavDisplay,g_menuSub=0,g_navMenuSel=0,saveCount=0;
namespace skeeto_nav {
constexpr int kSettingCount=59; int values[59]={1,300,1200,1};
int Get(int i){return values[i];}
void Set(int i,int v){values[i]=v;}
int Maximum(int i){return i==1?480:i==2?4200:1;}
int Minimum(int i){return i==1?180:i==2?600:0;}
unsigned GoalCount(){return 0;}
bool Enabled(){return values[0]!=0;}
bool Active(){return Enabled();}
void BeginEdit(){} void Reload(){} void BeginWorldHudEdit(){}
}
bool NavMenuHasSettingSelection(){return g_navMenuSel>=0 && g_navMenuSel<9;}
int NavMenuStep(int i){return i==1?20:1;}
int ClampAdd(int v,int d,int lo,int hi){v+=d;return v<lo?lo:v>hi?hi:v;}
int NavMenuSettingIndexForRow(int,int,int row){return row>=0 && row<4?row:-1;}
struct {int targetPage;} kNavCategoryItems[]={{kMenuPageNavDisplay}};
int NavCategoryItemCount(){return 1;}
void EngClientCmd(const char*){} void MenuToggle(){} void MenuMarkDirty(){}
unsigned GetTickCount(){return 100;}
void RequestDeferredSettingsSave(unsigned t){assert(t==500);++saveCount;}
"""

HUD_STUBS = r"""
#include <cassert>
#include <cwchar>
#include <Windows.h>
constexpr int kTeamHudMax=16;
struct PlayerInfo { bool bot; int userid; char name[24]; };
PlayerInfo info[33]{};
int owners[33]{};
bool connected[33]{};
struct TeamHudIdleLink {
 int playerUserId,botUserId,playerEnt,botEnt;
 DWORD born;
 wchar_t playerName[24];
};
TeamHudIdleLink g_teamHudIdleLinks[kTeamHudMax]{};
const PlayerInfo* TeamHudPlayerInfoCached(int slot){return &info[slot];}
bool PlayerInfoIsBot(const PlayerInfo& pi){return pi.bot;}
int SkeetoIdleHumanUserIdForBot(int slot){return owners[slot];}
int EngPlayerForUserID(int uid){for(int slot=1;slot<33;++slot) if(info[slot].userid==uid) return slot; return 0;}
bool EngPlayerInfo(int slot,PlayerInfo* out){*out=info[slot];return out->userid>0;}
enum class TabPrField { Connected };
void* TabPrFindResource(){return connected;}
bool TabPrRead(void*,TabPrField,int slot,int* out){*out=connected[slot];return true;}
void TeamHudSeedIdleLink(int owner,int bot){g_teamHudIdleLinks[0]={owner,bot,0,0,GetTickCount(),{}};}
int TeamHudEntPriority(void*,int idx){return 32-idx;}
"""

def run(stubs, source, anchors, cases, name):
    with TemporaryDirectory(prefix="skeeto-" + name) as tmp:
        root = Path(tmp)
        program = stubs + "\n" + "\n".join(require_block(source, p) for p in anchors) + cases
        exe = root / (name + ".exe")
        compile_cpp([write_cpp(root / "fixture.cpp", program)], exe, flags=CPP17)
        check_fixture(exe)


def test_nav():
    run(NAV_STUBS, NAV, [r"^static void NavMenuSetAndSave\(", r"^void NavMenuAdjust\(", r"^bool NavigationMenuKey\("], r"""
int main(){
 NavMenuAdjust(+1); // Page's implicit initial selection must not toggle the master.
 assert(skeeto_nav::Enabled() && saveCount==0);
 assert(NavigationMenuKey(1));
 assert(!skeeto_nav::Enabled() && saveCount==1);
 NavMenuAdjust(-1);
 assert(!skeeto_nav::Enabled() && saveCount==1);
 assert(NavigationMenuKey(2)); NavMenuAdjust(+1);
 assert(skeeto_nav::Get(1)==320 && !skeeto_nav::Enabled() && saveCount==2);
}
""", "nav_menu_toggle")


def test_roster():
    run(HUD_STUBS, HUD, [r"^static const wchar_t\* TeamHudIdleNameForBot\(",
                         r"^static const wchar_t\* TeamHudIdleOwnerName\(",
                         r"^int TeamHudDedupRecs\([^;\n]+\) \{"], r"""
void check(int first, int second,int expected){
 int idx[]={ first, second, 5 }; int props[]={ 2, 2, 2 };
 int uids[]={ first+100, second+100, 105 };
 void* ents[]={nullptr,nullptr,nullptr};
 const int count=TeamHudDedupRecs(3,idx,props,ents,uids);
 assert(count==expected);
 if(expected==2) assert(idx[0]==3 && uids[0]==103 && idx[1]==5 && uids[1]==105);
}
int main(){
 info[2]={false,102,"SameName"}; info[3]={true,103,"Bot"};
 info[4]={false,104,"Other"}; info[5]={false,105,"SameName"};
 connected[2]=connected[4]=connected[5]=true;
 owners[3]=102;
 check(2,3,2); // Human shell followed by its idle bot. Unrelated same-name teammate remains.
 check(3,2,2); // Order must not matter.
 connected[2]=false; check(2,3,3); // Unverified owner; never guess from character or name.
 connected[2]=true; owners[3]=0; g_teamHudIdleLinks[0]={}; check(2,3,3); // Takeover cleared the link.
 owners[3]=104; check(2,3,3); // Exact userid, not a shared survivor character.
 owners[3]=102; check(2,3,2); // Reassign the same bot to a different human.
}
""", "idle_teammate_roster")


if __name__ == "__main__":
    test_nav()
    test_roster()
