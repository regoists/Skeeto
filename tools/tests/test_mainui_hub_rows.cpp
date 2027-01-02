// Exercise the Paint owner with the same slot addresses on every draw.
#define NOMINMAX
#include <Windows.h>
#include <algorithm>
#include <cassert>
#include <ctime>
#include <string>
#include <vector>

#include "shared/skeeto_ui_text.cpp"
#include "shared/ui_ids/main.generated.h"
#include "ui_main/skeeto_mainui_editor_host.h"
#include "ui_main/skeeto_mainui_hits.h"
#include "ui_main/skeeto_mainui_home_paint.h"
#include "ui_main/skeeto_mainui_home_view.h"
#include "ui_main/skeeto_mainui_hub.h"
#include "ui_main/skeeto_mainui_services.h"

MainUiAppliedLayout g_mainUiAppliedLayout{};
static int g_mainUiSw=1920, g_mainUiSh=1080, g_mainUiPanel=5;
static bool g_mainUiUnderlay, g_optMainUiServerQuery, g_optMainUiRememberServers, g_optMainUiBattleArchive;
static unsigned long g_mainUiFonts[]{1,2,3,4};
static int g_mainUiFontPx[]{24,20,16,26}, g_sktFontEpoch=1;
static int measurements, validations, archiveReads;
static DWORD now=1000;
#define GetTickCount() now

namespace skmain { bool Active(){return false;} }
bool MainUiEditorActive(){return false;}
bool MainUiMouse(int*,int*){return false;}
int MainUiHit(int,int){assert(false);return -1;}
COLORREF MainUiAccentColor(){return 0;}
unsigned long MainUiElementFont(int){assert(false);return 1;}
const wchar_t* MainUiActionTitle(int){assert(false);return L"";}
void CareerArchiveRefresh(){++archiveReads;}
bool MainUiLayoutParamValid(int action,const char* address){
    ++validations;
    return action==900 && address[0];
}
static std::vector<std::wstring> labels;
static void SurfTextAt(unsigned long,int,int,COLORREF,const wchar_t* s){labels.emplace_back(s);}
static int SurfTextWFont(unsigned long,const wchar_t* s){++measurements;return (int)wcslen(s)*8;}
void MainUiDrawSlot(const MainUiLayoutSlot&,int,int,int w,int,MainUiHitList* registration,
                    int,int,const wchar_t* label,unsigned version){
    if(!registration) MainUiText(g_mainUiFonts[1],0,0,0,label,w,version);
}

#include "hub_rows.inc"

static bool Contains(const wchar_t* label){
    for(const auto& row:labels) if(row.find(label)!=std::wstring::npos) return true;
    return false;
}
static void Paint(){
    labels.clear();
    MainUiHitList hits;
    const int before=measurements;
    MainUiHubDraw(&hits);
    assert(measurements==before && labels.empty());
    MainUiHubDraw(nullptr);
}

int main(){
    g_mainUiServerTab=1;
    g_mainUiAppliedLayout.count=kMainUiHubPageSize+1;
    for(int i=0;i<g_mainUiAppliedLayout.count;++i){
        auto& slot=g_mainUiAppliedLayout.slots[i];
        slot=MainUiLayoutBlank();
        slot.action=900;
        sprintf_s(slot.title,"host-%02d",i);
        swprintf_s(slot.text,L"host-%02d",i);
        sprintf_s(slot.parameter,"127.0.0.1:%d@27016",27015+i);
    }
    ++g_mainUiAppliedLayout.revision;
    Paint();
    assert(Contains(L"host-00") && !Contains(L"host-22") && !Contains(L"@27016"));
    const int warm=measurements;
    Paint();
    assert(measurements==warm);
    g_mainUiHubPage=1;
    Paint();
    assert(!Contains(L"host-00") && Contains(L"host-22"));
    assert(validations==g_mainUiAppliedLayout.count);

    auto& slot=g_mainUiAppliedLayout.slots[0];
    const wchar_t *name,*details;
    unsigned version;
    auto card=[&](){MainUiServerPresentation(slot,&name,&details,&version);};
    card();
    const unsigned original=version;
    assert(!wcscmp(name,L"host-00") && wcsstr(details,MainUiQueryMessage(nullptr)));
    card();
    assert(version==original);

    // Layout replacement reuses the first slot. Losing page two must reset the cursor.
    g_mainUiAppliedLayout.count=1;
    strcpy_s(slot.title,"favorite");
    wcscpy_s(slot.text,L"favorite");
    ++g_mainUiAppliedLayout.revision;
    Paint();
    card();
    assert(!g_mainUiHubPage && Contains(L"favorite") && !Contains(L"host-22"));
    assert(version!=original && !wcscmp(name,L"favorite"));
    const int layoutChecks=validations;
    // A local language change does not imply a new service snapshot or layout.
    const auto* chinese=MainUiQueryMessage(nullptr);
    g_uiEnglish=true;
    Paint();
    card();
    const auto* english=MainUiQueryMessage(nullptr);
    assert(wcscmp(chinese,english) && Contains(english) && !Contains(chinese));
    assert(wcsstr(details,english) && !wcsstr(details,chinese));
    g_uiEnglish=false;
    Paint();
    card();
    assert(Contains(chinese) && !Contains(english) && wcsstr(details,chinese));
    const unsigned replaced=version;
    g_optMainUiServerQuery=true;
    Paint();
    card();
    assert(version!=replaced && Contains(MainUiQueryMessage(nullptr)) && wcsstr(details,MainUiQueryMessage(nullptr)));
    auto& status=g_mainUiHub.queries[0];
    strcpy_s(status.address,slot.parameter);
    strcpy_s(status.name,"online");
    status.state=QueryReady;
    status.maxPlayers=8;
    g_mainUiHub.queryCount=1;
    ++g_mainUiHub.revision;
    Paint();
    card();
    assert(Contains(L"online") && Contains(L"0/8") && wcsstr(details,L"0/8"));
    assert(!wcscmp(name,L"online") && validations==layoutChecks);

    g_mainUiPanel=7;
    g_mainUiHub.profileCount=1;
    strcpy_s(g_mainUiHub.profiles[0],"first.hud");
    Paint();
    assert(Contains(L"first.hud"));
    strcpy_s(g_mainUiHub.profiles[0],"second.hud");
    ++g_mainUiHub.revision;
    Paint();
    assert(Contains(L"second.hud") && !Contains(L"first.hud"));

    g_mainUiPanel=6;
    g_mainUiHub.battleCount=1;
    Paint();
    assert(Contains(L"评分关闭"));
    g_uiEnglish=true;
    Paint();
    assert(!Contains(L"评分关闭") && Contains(UiText(UiId::MainUiScoreDisabled,L"评分关闭")));
    g_uiEnglish=false;
    Paint();
    assert(Contains(L"评分关闭"));

    MainUiRefreshCareer(false);
    s_formattedCareerPage=4;
    MainUiRefreshCareer(false);
    assert(archiveReads==1 && s_formattedCareerPage==4);
    MainUiRefreshCareer(true);
    assert(archiveReads==2 && s_formattedCareerPage==-1);
    now+=1999;
    MainUiRefreshCareer(false);
    assert(archiveReads==2);
    ++now;
    MainUiRefreshCareer(false);
    assert(archiveReads==3);
}
