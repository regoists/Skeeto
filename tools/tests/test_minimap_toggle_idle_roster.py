"""Exercise navigation menu key routing and survivor roster deduplication."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory
from test_support.harness import CPP17, locate, require_block, compile_cpp, check_fixture, write_cpp

NAV = locate("skeeto_navigation_menu.cpp")
HUD = locate("skeeto_team_roster.cpp")
RESOURCE = locate("skeeto_player_resource.cpp")

NAV_STUBS = r"""
#include <cassert>
constexpr int kMenuPageRoot=0,kMenuPageNavigation=1,kMenuPageNavDisplay=2,kMenuPageNavRoute=3,
 kMenuPageNavSupplies=4,kMenuPageNavWeapons=5,kNavShapeSetting=50,kNavItemStyleSetting=52,kNavStyleSetting=46,kNavArrowColorSetting=47,kNavWorldHudSetting=51;
constexpr int kNavRowEditMap=-4,kNavRowReload=-2,kNavRowWorldEdit=-3;
int g_menuPage=kMenuPageNavDisplay,g_menuSub=0,g_navMenuSel=0,saveCount=0;
static void MenuNavigate(int page, int sub = 0, int = -1, int = -2) { g_menuPage = page; g_menuSub = sub; }
namespace skeeto_nav {
constexpr int kSettingCount=59; int values[59]={1,300,1200,1};
int Get(int i){return values[i];}
void Set(int i,int v){values[i]=v;}
int Maximum(int i){return i==kNavStyleSetting?3:i==1?480:i==2?4200:1;}
int Minimum(int i){return i==1?180:i==2?600:0;}
unsigned GoalCount(){return 0;}
bool Enabled(){return values[0]!=0;}
bool Active(){return Enabled();}
void BeginEdit(){} void Reload(){} void BeginWorldHudEdit(){}
}
bool NavMenuAdjustable(int index){return index==kNavStyleSetting||skeeto_nav::Maximum(index)!=1;}
bool NavMenuHasSettingSelection(){return g_navMenuSel==kNavStyleSetting || (g_navMenuSel>=0 && g_navMenuSel<9);}
int NavMenuStep(int i){return i==1?20:1;}
int ClampAdd(int v,int d,int lo,int hi){v+=d;return v<lo?lo:v>hi?hi:v;}
int NavMenuSettingIndexForRow(int,int,int row){return row==2?kNavStyleSetting:row==4?1:row==0?0:-1;}
struct {int targetPage;} kNavCategoryItems[]={{kMenuPageNavDisplay}};
int NavCategoryItemCount(){return 1;}
void EngClientCmd(const char*){} void MenuToggle(){}
unsigned GetTickCount(){return 100;}
void RequestDeferredSettingsSave(unsigned t){assert(t==500);++saveCount;}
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
        compile_cpp([write_cpp(root / "fixture.cpp", program)], exe, flags=CPP17)
        check_fixture(exe)


def test_nav():
    run(NAV_STUBS, NAV, [r"^static void NavMenuSetAndSave\(", r"^void NavMenuAdjust\(", r"^bool NavigationMenuKey\("], r"""
int main(){
 NavMenuAdjust(+1); // Page's implicit initial selection must not toggle the master.
 assert(skeeto_nav::Enabled() && saveCount==0);
 assert(!NavigationMenuKey(9));
 assert(NavigationMenuKey(1));
 assert(!skeeto_nav::Enabled() && saveCount==1);
 NavMenuAdjust(-1);
 assert(!skeeto_nav::Enabled() && saveCount==1);
 assert(NavigationMenuKey(5)); NavMenuAdjust(+1);
 assert(skeeto_nav::Get(1)==320 && !skeeto_nav::Enabled() && saveCount==2);
 assert(NavigationMenuKey(3)&&saveCount==2&&skeeto_nav::Get(kNavStyleSetting)==0);
 assert(NavigationMenuKey(3)&&g_navMenuSel==-1&&saveCount==2);
 assert(NavigationMenuKey(3));
 for(int i=1;i<=4;++i) {
   NavMenuAdjust(+1);
   assert(skeeto_nav::Get(kNavStyleSetting)==i%4);
 }
 NavMenuAdjust(-1);
 assert(skeeto_nav::Get(kNavStyleSetting)==3 && !skeeto_nav::Enabled() && saveCount==7);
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
