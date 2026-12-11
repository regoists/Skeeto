"""Exercise real shared idle validation through TAB names, avatars and kill credit."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory
from test_support.harness import block, compile_run
from skeeto_core_paths import locate
from test_minimap_toggle_idle_roster import HUD_STUBS, RESOURCE, require_block

BOUNDARIES = HUD_STUBS + r"""
#include <cstdint>
struct TabBoardRow { bool bot; uint32_t acct; wchar_t name[40]; };
enum class UiId { Text_07846cc7 };
const wchar_t* UiText(UiId,const wchar_t* text){return text;}
"""
CASES = r"""
void check(bool idle){
 TabBoardRow row{true};
 int uid=TabBoardSurvivorName(row,info[3],L"Custom bot",3);
 assert(uid==(idle?102:0));
 assert(!wcscmp(row.name,idle?L"闲置：Idle player":L"Custom bot"));
 assert(row.acct==(idle?104u:0u));
 const int scans=resourceScans;
 assert(TabBoardCreditUid(103)==(idle?102:103));
 assert(TabBoardCreditUid(102)==102); // Human kills are never remapped.
 assert(resourceScans==scans); // Event credit never discovers resources.
}
int main(){
 info[2]={false,102,"Idle player"}; info[3]={true,103,"Bot"};
 teams[2]=1;teams[3]=2;connected[2]=connected[3]=true;owners[3]=102;
 const uint32_t account=104;memcpy(info[2].pad1+36,&account,sizeof(account));
 check(true);
 owners[3]=0;check(false); // Clear while connected, including name, avatar and credit.
 teams[2]=2;check(false); // Returned to play.
 teams[2]=1;owners[3]=102;check(true); // Idle again, no event cache.
 teams[2]=3;check(false); // Ordinary team change with a stale positive bot UID.
 teams[2]=1;connected[2]=false;check(false); // Real disconnect with old PlayerInfo.
 connected[2]=true;check(true);
 resourceAvailable=false;check(false);resourceAvailable=true;
 resourceReadable=false;check(false);resourceReadable=true;
 ownerReadable=false;check(false);ownerReadable=true;
 info[2].userid=202;check(false); // Another human reused the slot.
 info[2].userid=102;check(true);
 owners[3]=0;check(false);
}
"""
if __name__ == "__main__":
    board=locate("skeeto_tab_board.cpp").read_text(encoding="utf-8-sig")
    functions=require_block(RESOURCE,r"^int TabPrIdleOwner\(") + "\n"
    for pattern in (r"^static void TabBoardName\(",r"^static int TabBoardSurvivorName\(",r"^int TabBoardCreditUid\("):
        functions += block(board,pattern) + "\n"
    with TemporaryDirectory(prefix="skeeto-tab-idle-") as temp:
        compile_run(BOUNDARIES+functions+CASES,Path(temp))
    print("PASS shared idle validation through TAB name, avatar, spectator identity and kill credit")
