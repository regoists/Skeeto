#include "ui_esc/skeeto_escui_editor.h"
#include "macro/skeeto_macro.h"
#include "ui_esc/skeeto_escui_controls.h"
#include "ui_esc/skeeto_esc_skin.h"
#include "ui_esc/skeeto_esc_type.h"
#include "settings/skeeto_escmenu_settings.h"
#include "ui_esc/skeeto_escui_platform.h"
#include "ui_esc/skeeto_escui_io.h"
#include "ui_esc/skeeto_escui_geometry.h"
#include "ui_esc/skeeto_escui_presets.h"
#include "shared/skeeto_bootstrap_common.h"
#include "clientux/system/skeeto_skt_cvar.h"
#include "clientux/listen/skeeto_listen_local.h"
#include "shared/skeeto_fcvar_bits.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "settings/skeeto_hud_visibility.h"
#include "ui_main/skeeto_mainui_services.h"
#include "bus/helpers/skeeto_memread.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/helpers/skeeto_cvar.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "bus/skeeto_feature_gate.h"
#include "shared/skeeto_runtime.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/escape.generated.h"
#include "shared/skeeto_ui_keys.h"
#include "platform/skeeto_vgui_panel.h"
#include "view/skeeto_xhair_style.h"

static bool g_optEscMenuUi = false;
static skesc::Layout g_escUiLayout{},g_escUiDraft{},g_escUiIoLayout{};
static bool g_escUiEditing=false,g_escUiEditRequested=false,g_escUiTextDirty=true,g_escUiDraftAvailable=false;
static int g_escUiDraftTheme=-1;
static std::atomic_int g_escUiRequest{0}; // Console -> Paint: 1 on, 2 off, 3 native for this opening.
static std::atomic_int g_escUiServerMax{0};

bool EscUiEnabled(){return g_optEscMenuUi;}
void EscUiLoadEnabled(bool enabled){g_optEscMenuUi=enabled;}
void EscUiSetServerMax(int maxPlayers){g_escUiServerMax.store(maxPlayers,std::memory_order_relaxed);}

static void EscUiExtrasPump();
static void EscUiExtrasClose();
static void EscUiSelectOne(int index);
static void EscUiNavigate(const skesc::Layout& l,bool home);

static unsigned int g_escUiHome=0,g_escUiParent=0;
// VGUI_ivgui008 on retail x86: slots 15/16 are PanelToHandle / HandleToPanel.
// Only capture from a live traversal. The engine checks the slot and serial on lookup.
using EscUiHandleFn=unsigned int(__thiscall*)(void*,unsigned int);
static constexpr unsigned int kEscInvalidHandle=~0u;
static void* g_escUiVgui=nullptr;
static EscUiHandleFn g_escUiToHandle=nullptr,g_escUiResolve=nullptr;
static unsigned int g_escUiHomeHandle=kEscInvalidHandle,g_escUiParentHandle=kEscInvalidHandle;
static unsigned int EscUiResolve(unsigned int handle){
    return handle==kEscInvalidHandle?0:g_escUiResolve(g_escUiVgui,handle);
}
static unsigned int EscUiCapture(unsigned int panel){
    if(!panel)return kEscInvalidHandle;
    const unsigned int handle=g_escUiToHandle(g_escUiVgui,panel);
    return EscUiResolve(handle)==panel?handle:kEscInvalidHandle;
}
static bool g_escUiOwned=false,g_escUiDraw=false,g_escUiFault=false,g_escUiOpen=false;
static bool g_escUiMapInfoWanted=false;
bool EscUiWantsMapInfo(){return g_optEscMenuUi&&g_escUiDraw&&!g_escUiEditing&&g_escUiMapInfoWanted;}
static void EscUiRefreshMapWanted(){
    g_escUiMapInfoWanted=false;
    for(int i=0;i<g_escUiLayout.count;++i)if(g_escUiLayout.items[i].visible&&g_escUiLayout.items[i].action==skesc::kMapInfo){
        bool visible=true;for(int at=g_escUiLayout.items[i].parent;at>=0;at=g_escUiLayout.items[at].parent)if(!g_escUiLayout.items[at].visible){visible=false;break;}
        if(visible){g_escUiMapInfoWanted=true;break;}
    }
}
enum class EscUiRoute { Custom,Native,Suspended };
static EscUiRoute g_escUiRoute=EscUiRoute::Custom;
static bool g_escUiSeed=true;
static UiMenuKeys g_escUiKeys;
static int g_escUiPressed=-1,g_escUiFocus=0,g_escUiWidth=0,g_escUiHeight=0;
static DWORD g_escUiSearchAt=0;
static const char* g_escUiGate="disabled";
enum class EscUiStatus { Ready,ArrangeError,Saving,Saved,ReadError,SaveError,Busy,ProfileSaved,ProfileLoaded,ProfileMissing,BadProfile,TextError,NeedResume,RgbError,Limit,Confirm,ParameterError,LayoutError,PinError,PinDeferred };
static EscUiStatus g_escUiStatus=EscUiStatus::Ready;
static wchar_t g_escUiDirectory[SKT_PATH_CAP]{},g_escUiCurrentPath[SKT_PATH_CAP]{};
static std::atomic_int g_escUiIoJob{0},g_escUiIoResult{0};
static int g_escUiIoKind=0,g_escUiProfile=1,g_escUiIoProfile=1;
static bool g_escUiIoBusy=false,g_escUiWritable=true;
static int g_escUiSelected=0,g_escUiTextIndex=-1,g_escUiTextLanguage=0,g_escUiDrag=-1;
static MainUiTextRequest g_escUiTextRequest=0;
static int g_escUiSliderDrag=-1,g_escUiPick=0,g_escUiPickPage=0;
static int g_escUiFlyout=-1,g_escUiFlyoutPage=0;
static wchar_t g_escUiCvarFields[4][64]{};
static EscUiDrag g_escDrag;
static bool g_escUiConfirmProfile=false,g_escUiConfirmCurrent=false;
static skesc::Typography g_escType;
const wchar_t* EscUiConfigDirectory(){return g_escUiDirectory;}
EscUiAppearance EscUiSetupAppearance(){
    return {g_escUiLayout.accent,g_escUiLayout.backdrop,g_escUiLayout.titlePx,g_escUiLayout.bodyPx};
}

void EscUiConfigStartupLoad(const wchar_t* root){
    g_escUiLayout=skesc::Defaults();
    if(!SktJoinPath(root,L"left4dead2\\skeeto\\escmenu",g_escUiDirectory)
        ||!SktJoinPath(g_escUiDirectory,L"current.hud",g_escUiCurrentPath)){
        g_escUiWritable=false;g_escUiStatus=EscUiStatus::ReadError;return;
    }
    skescpreset::Startup(g_escUiDirectory);
    g_escUiWritable=skescio::Load(g_escUiCurrentPath,g_escUiLayout)>=0;
    EscUiRefreshMapWanted();
    if(!g_escUiWritable)g_escUiStatus=EscUiStatus::ReadError;
}
void EscUiWorkerPump(){
    skescpreset::Worker();
    SktCvarWritePinJob();
    const int job=g_escUiIoJob.exchange(0,std::memory_order_acquire);if(!job)return;
    wchar_t path[SKT_PATH_CAP]{};
    if(job==4){
        swprintf_s(path,L"%s\\profiles",g_escUiDirectory);
        const int result=SHCreateDirectoryExW(nullptr,path,nullptr);
        g_escUiIoResult.store(result==ERROR_SUCCESS||result==ERROR_ALREADY_EXISTS||result==ERROR_FILE_EXISTS?1:3,std::memory_order_release);
        return;
    }
    if(job==1)wcscpy_s(path,g_escUiCurrentPath);
    else swprintf_s(path,L"%s\\profiles\\slot%d.hud",g_escUiDirectory,g_escUiIoProfile);
    int result=job==3?skescio::Load(path,g_escUiIoLayout):(skescio::Save(path,g_escUiIoLayout)?1:-1);
    g_escUiIoResult.store(result==1?1:result==0?2:3,std::memory_order_release);
}
static bool EscUiPostIo(int kind){
    if(g_escUiIoBusy){g_escUiStatus=EscUiStatus::Busy;return false;}
    g_escUiIoKind=kind;g_escUiIoProfile=g_escUiProfile;
    if(kind==1||kind==2)g_escUiIoLayout=kind==1?g_escUiLayout:g_escUiDraft;
    g_escUiIoBusy=true;g_escUiStatus=EscUiStatus::Saving;g_escUiIoJob.store(kind,std::memory_order_release);return true;
}
static void EscUiConfigPump(){
    if(!g_escUiIoBusy)return;
    const int result=g_escUiIoResult.exchange(0,std::memory_order_acq_rel);if(!result)return;
    g_escUiIoBusy=false;
    if(g_escUiIoKind==4){
        g_escUiStatus=result!=1?EscUiStatus::SaveError:MainUiServicesOpen(1,"left4dead2\\skeeto\\escmenu\\profiles")?EscUiStatus::Ready:EscUiStatus::Busy;
    }else if(g_escUiIoKind==3){
        if(g_escUiEditing&&result==1){g_escUiDraft=g_escUiIoLayout;g_escUiSelected=0;EscUiSelectOne(0);g_escUiFlyout=-1;g_escUiFlyoutPage=0;g_escUiTextDirty=true;g_escUiStatus=EscUiStatus::ProfileLoaded;}
        else if(g_escUiEditing)g_escUiStatus=result==2?EscUiStatus::ProfileMissing:EscUiStatus::BadProfile;
    }else g_escUiStatus=result==1?(g_escUiIoKind==1?EscUiStatus::Saved:EscUiStatus::ProfileSaved):EscUiStatus::SaveError;
}
static void EscUiCancelText(){MainUiServicesCancelText(g_escUiTextRequest);g_escUiTextRequest=0;g_escUiTextIndex=-1;}
static void EscUiAbortEditor(bool discard=false){
    EscUiCancelText();g_escUiEditing=g_escUiEditRequested=false;g_escUiDrag=g_escUiSliderDrag=-1;g_escUiPick=0;g_escUiFlyout=-1;g_escUiFlyoutPage=0;
    g_escUiConfirmProfile=g_escUiConfirmCurrent=false;g_escUiSeed=true;g_escUiTextDirty=true;
    if(discard){g_escUiDraftAvailable=false;g_escUiDraftTheme=-1;}
}
const wchar_t* EscUiStatusText(){
    switch(g_escUiStatus){
    case EscUiStatus::Saving:return UiText(UiId::EscIoSaving,L"正在保存或读取方案...");
    case EscUiStatus::Saved:return UiText(UiId::EscIoSaved,L"当前布局已保存");
    case EscUiStatus::ReadError:return UiText(UiId::EscIoReadError,L"读取失败，原文件保留；需确认替换。");
    case EscUiStatus::SaveError:return UiText(UiId::EscIoSaveError,L"保存失败，原文件保留；排除占用后重新应用。");
    case EscUiStatus::Busy:return UiText(UiId::EscIoBusy,L"文件操作尚未结束，请稍后再试。");
    case EscUiStatus::ProfileSaved:return UiText(UiId::EscIoProfileSaved,L"方案槽位已保存");
    case EscUiStatus::ProfileLoaded:return UiText(UiId::EscIoProfileLoaded,L"方案已载入草稿，点击应用生效。");
    case EscUiStatus::ProfileMissing:return UiText(UiId::EscIoProfileMissing,L"该方案槽位还没有文件。");
    case EscUiStatus::BadProfile:return UiText(UiId::EscIoBadProfile,L"方案读取失败或内容无效，草稿保持不变。");
    case EscUiStatus::ArrangeError:return UiText(UiId::EscArrangeError,L"请多选同页元素（等间距至少三项）；空间不足或超出画布时不修改。");
    case EscUiStatus::LayoutError:return UiText(UiId::EscEdLayoutError,L"父菜单无效、层级成环或元素参数不合法。先移走子项再改变父菜单动作。");
    case EscUiStatus::PinError:return UiText(UiId::EscEdPinError,L"会话设值未应用：变量不可写、服务器限制或记录表已满。");
    case EscUiStatus::PinDeferred:return UiText(UiId::EscEdPinDeferred,L"当前服务器限制已生效，设置仅记录在本次会话。");
    case EscUiStatus::ParameterError:return UiText(UiId::EscEdParameterError,L"参数无效：命令须为非空单行；滑块须填写变量名、范围与正步进；信息组件使用参数窗口列出的选项。");
    case EscUiStatus::TextError:return UiText(UiId::EscIoTextError,L"文字过长或含有不支持的控制字符。");
    case EscUiStatus::NeedResume:return UiText(UiId::EscIoNeedResume,L"至少保留一个元素。");
    case EscUiStatus::RgbError:return UiText(UiId::EscEdRgbError,L"RGB 请输入三个 0 到 255 的整数，以空格分隔。");
    case EscUiStatus::Limit:return UiText(UiId::EscIoLimit,L"最多支持 128 个元素。");
    case EscUiStatus::Confirm:return UiText(UiId::EscIoConfirm,L"再次点击确认覆盖；取消编辑可放弃草稿。");
    default:return UiText(UiId::EscIoReady,L"位置、尺寸、文字和颜色独立保存。");
    }
}
static void EscUiLayoutChanged(){
    EscUiRefreshMapWanted();g_escUiTextDirty=true;
    if(g_escUiWritable)EscUiPostIo(1);else g_escUiStatus=EscUiStatus::ReadError;
}
static void EscUiSettingsChanged(){EscUiScheduleSettingsSave();}
static void EscUiSetEnabled(bool enabled){
    g_optEscMenuUi=enabled;
    if(enabled){g_escUiRoute=EscUiRoute::Custom;g_escUiFault=false;g_escUiSearchAt=0;}
    else EscUiAbortEditor(true);
    EscUiSettingsChanged();
}
static void EscUiShow(bool native){
    if(!g_engine||!EngConnected()||!EngInGame()||EngDrawingLoading())return;
    if(!native&&!g_optEscMenuUi)return;
    g_escUiRoute=native?EscUiRoute::Native:EscUiRoute::Custom;g_escUiSeed=true;
    MenuForceClose();EngClientCmdUnrestricted("gameui_activate");
}
static void EscUiBeginEditor(){
    EscUiExtrasClose();
    if(g_escUiIoBusy){g_escUiStatus=EscUiStatus::Busy;return;}
    if(!g_escUiDraftAvailable)g_escUiDraft=g_escUiLayout;
    g_escUiDraftAvailable=true;g_escUiEditing=true;g_escUiEditRequested=false;
    g_escUiPick=0;
    g_escUiSelected=std::min(g_escUiSelected,g_escUiDraft.count-1);g_escUiTextDirty=true;g_escUiSeed=true;g_escUiPressed=-1;
    g_escUiConfirmCurrent=g_escUiConfirmProfile=false;
    g_escUiFlyout=g_escUiDraft.items[g_escUiSelected].parent;g_escUiFlyoutPage=skesc::PageFor(g_escUiDraft,g_escUiSelected,true);
}
static void EscUiRequestEditor(){
    if(!g_engine||!EngInGame()||EngDrawingLoading()||!g_optEscMenuUi)return;
    g_escUiEditRequested=true;EscUiShow(false);
}
static bool EscUiContext(bool enabled,bool running,bool allowed,bool connected,bool inGame,bool loading) {
    return enabled && running && allowed && connected && inGame && !loading;
}
// .hud files store the row index as the action ID. Append new actions only.
// Only commands dispatched through InGameMainMenu belong in nativeCommand.
struct EscUiAction { UiToken label; const wchar_t* chinese; const char* nativeCommand=nullptr; };
static constexpr EscUiAction kEscUiActions[] = {
    {UiId::EscEdDecoration, L"仅显示文字"},
    {UiId::EscUiResume, L"继续游戏", "ReturnToGame"},
    {UiId::EscUiAudio, L"音频设置", "Audio"},
    {UiId::EscUiVideo, L"视频设置", "Video"},
    {UiId::EscUiKeyboard, L"键盘 / 鼠标", "KeyboardMouse"},
    {UiId::EscUiSkeeto, L"Skeeto 设置"},
    {UiId::EscUiExit, L"断开连接"},
    {UiId::EscUiNative, L"本次使用原生 ESC 菜单"},
    {UiId::EscUiIdle, L"闲置", "GoIdle"},
    {UiId::EscUiInvite, L"邀请好友", "InviteUI_Steam"},
    {UiId::EscUiBoot, L"踢出玩家", "BootPlayer"},
    {UiId::EscUiChapter, L"投票更换章节", "ChangeChapter"},
    {UiId::EscUiStats, L"统计与成就", "StatsAndAchievements"},
    {UiId::EscUiAddons, L"附加内容", "Addons"},
    {UiId::EscEdCommand, L"控制台命令"},
    {UiId::MainUiCvarSlider, L"ConVar 滑块"},
    {UiId::EscEdFlyout, L"飞出子菜单"},
    {UiId::EscEdPinnedSlider, L"ConVar 会话滑块 (skt_cvar)"},
    {UiId::EscUiVote, L"发起投票"},
    {UiId::EscUiQuit, L"快速退出"},
    {UiId::EscUiDifficulty, L"更改难度", "ChangeDifficulty"},
    {UiId::EscUiScenario, L"开始新战役", "ChangeScenario"},
    {UiId::EscUiRestart, L"重新开始战役", "RestartScenario"},
    {UiId::EscUiLobby, L"返回大厅", "ReturnToLobby"},
    {UiId::EscUiAllTalk, L"更改全局语音", "ChangeAllTalk"},
    {UiId::EscUiNativeVote, L"原生发起投票", "FlmVoteFlyout"},
    {UiId::EscServerInfo, L"局内服务器信息条"},
    {UiId::EscCvarPresets, L"ConVar 预设"},
    {UiId::EscBattleReport, L"近期战报"},
    {UiId::EscMapInfo, L"战役 / 关卡 / 建图代码"},
    {UiId::EscClock, L"世界时间"},
    {UiId::EscRoundTimer, L"本局计时"},
    {UiId::EscNativeOptions, L"选项", "FlmOptionsFlyout"},
};
static_assert(_countof(kEscUiActions)==skesc::kActionCount);

static const wchar_t* EscUiActionLabel(int action) {
    const auto& item=kEscUiActions[action];
    return UiText(item.label,item.chinese);
}

static bool EscUiHomeMatches() {
    return g_escUiHome && !g_hvPanelFaulted
        && EscUiResolve(g_escUiHomeHandle)==g_escUiHome
        && EscUiResolve(g_escUiParentHandle)==g_escUiParent
        && HudVguiParent(g_escUiHome)==g_escUiParent && !g_hvPanelFaulted;
}
static void EscUiSuspendInput(){
    g_escUiDraw=false;g_escUiSeed=true;g_escUiPressed=g_escUiDrag=g_escUiSliderDrag=-1;
}
#include "ui_esc/skeeto_escui_native.h"
static void EscUiRestore() {
    EscUiNativeRelease();
    g_escUiOwned=false;g_escUiHome=g_escUiParent=0;EscUiSuspendInput();
}
static void EscUiFindHome(unsigned int p,int depth,int& budget,unsigned int& found,int& hits) {
    if(!p||budget<=0||depth>6||g_hvPanelFaulted)return;
    --budget;if(!HudVguiIsVisible(p))return;
    if(!_stricmp(HudVguiName(p),"InGameMainMenu")){found=p;++hits;return;}
    const int count=HudVguiChildCount(p);
    if(count<0||count>256){budget=0;return;}
    if(depth==6)return;
    for(int i=0;i<count&&budget>0&&!g_hvPanelFaulted;++i)
        EscUiFindHome(HudVguiChild(p,i),depth+1,budget,found,hits);
}
void EscUiBeforePaint(int mode) {
    EscUiConfigPump();EscUiExtrasPump();
    const int request=g_escUiRequest.exchange(0,std::memory_order_acq_rel);
    if(request==1)EscUiSetEnabled(true);
    else if(request==2)EscUiSetEnabled(false);
    else if((request>=3&&request<=5)||(request<=-3&&request>=-5)){
        const int opening=request<0?-request:request;
        if(g_engine&&g_run.load(std::memory_order_relaxed)&&EngConnected()&&EngInGame()&&!EngDrawingLoading()
            &&(opening==3||SkeetoFeaturesOn())){
            if(request>0){
                if(opening!=3&&!g_optEscMenuUi)EscUiSetEnabled(true);
                EscUiShow(opening==3);
            }
            if(!EngGameUiVisible()){
                // Negative requests wait for the one queued activation. A new
                // user request wins; never enqueue activation every Paint.
                int empty=0;g_escUiRequest.compare_exchange_strong(empty,-opening,std::memory_order_release,std::memory_order_relaxed);
            }else{
                if(opening!=4&&g_escUiEditing)EscUiAbortEditor();
                g_escUiRoute=opening==3?EscUiRoute::Native:EscUiRoute::Custom;
                if(opening==4)g_escUiEditRequested=true;
            }
        }
    }
    const bool wantsHome=g_optEscMenuUi||skmacro::EditorWanted();
    if(!wantsHome&&!g_escUiHome&&!g_escUiHomeTable){g_escUiOpen=false;g_escUiGate="disabled";return;}
    const bool allowed=g_engine&&EscUiContext(wantsHome,g_run.load(std::memory_order_relaxed),SkeetoFeaturesOn(),
        EngConnected(),EngInGame(),EngDrawingLoading());
    if(!allowed){
        EscUiExtrasClose();
        if(g_escUiEditing||g_escUiEditRequested)EscUiAbortEditor();
        EscUiRestore();
        g_escUiOpen=false;g_escUiRoute=EscUiRoute::Custom;g_escUiSearchAt=0;g_escUiGate="disabled-or-outside-game";return;
    }
    if(skmacro::EditorWanted()&&g_escUiRoute==EscUiRoute::Native)g_escUiRoute=EscUiRoute::Custom;
    if(g_escUiRoute!=EscUiRoute::Native&&!g_escUiFault&&!g_hvPanelFaulted&&!g_escUiOwned){
        if(!HudVguiReady()||!EscUiNativeAcquire()){
            g_escUiFault=true;EscUiRestore();g_escUiGate="native-bridge-unavailable";return;
        }
    }
    const bool gameUi=EngGameUiVisible();
    g_escUiDraw=false;
    if(!gameUi){
        if(g_escUiOpen){
            // End the opening once. A console must not leak into the next ESC.
            if(BackgroundConsoleOpen())EngClientCmdUnrestricted("hideconsole");
            if(g_escUiEditing||g_escUiEditRequested)EscUiAbortEditor();
            EscUiExtrasClose();EscUiNativeFlyoutReturn();EscUiSuspendInput();g_escUiOpen=false;g_escUiRoute=EscUiRoute::Custom;g_escUiFlyout=-1;g_escUiFlyoutPage=0;
        }
        g_escUiGate="closed";return;
    }
    g_escUiOpen=true;
    if(!(mode&kPaintUiPanels))return;
    if(g_escUiFault||g_hvPanelFaulted){EscUiRestore();g_escUiGate="panel-or-command-fault";return;}
    if(g_escUiRoute==EscUiRoute::Native){EscUiRestore();g_escUiGate="explicit-native";return;}
    if(!MenuEnsureSurf()||!HudVguiReady()||!SurfEnsureDrawingFns()){g_escUiGate="surface-unavailable";return;}
    if(g_escUiHome&&!EscUiHomeMatches()){
        g_escUiHome=g_escUiParent=0;g_escUiBasePanel=nullptr;EscUiNativeFlyoutReturn();g_escUiSearchAt=0;
    }
    const DWORD now=GetTickCount();
    if(!g_escUiHome){
        if(g_escUiSearchAt&&(LONG)(now-g_escUiSearchAt)<0)return;
        g_escUiSearchAt=now+250u;int budget=192,hits=0;unsigned int found=0;
        EscUiFindHome(HudVguiEnginePanel(1),0,budget,found,hits);
        if(hits!=1||!budget||g_hvPanelFaulted){g_escUiGate="home-not-unique-or-budget";return;}
        const unsigned int parent=HudVguiParent(found);
        g_escUiHomeHandle=EscUiCapture(found);
        g_escUiParentHandle=EscUiCapture(parent);
        if(g_escUiHomeHandle==kEscInvalidHandle||g_escUiParentHandle==kEscInvalidHandle){
            g_escUiFault=true;EscUiRestore();g_escUiGate="invalid-panel-handle";return;
        }
        g_escUiHome=found;g_escUiParent=parent;
        g_escUiSeed=true;
    }
    if(!EscUiNativeBaseReady()||g_escUiNativeFaults.load(std::memory_order_relaxed)){
        g_escUiFault=true;EscUiRestore();g_escUiGate="native-entry-fault";return;
    }
    const bool foreground=g_gameHwnd&&GetForegroundWindow()==g_gameHwnd;
    const bool console=BackgroundConsoleOpen();
    const bool steamChord=foreground&&(GetAsyncKeyState(VK_SHIFT)&0x8000)&&(GetAsyncKeyState(VK_TAB)&0x8000);
    // Steam's overlay can retain focus after Shift+Tab is released. Preserve
    // the opening's suspended route, without restoring the stock homepage;
    // closing/reopening ESC or an explicit home/edit request returns ownership.
    if(steamChord)g_escUiRoute=EscUiRoute::Suspended;
    if(!foreground||console||g_escUiRoute==EscUiRoute::Suspended||(g_menuVisible&&!g_menuParked)){
        skmacro::SuspendEditorInput();
        EscUiSuspendInput();g_escUiGate="interaction-suspended";return;
    }
    if(!SurfGetScreenSize(&g_escUiWidth,&g_escUiHeight)||g_escUiWidth<640||g_escUiHeight<360){
        EscUiSuspendInput();g_escUiGate="screen-size";return;
    }
    g_escUiDraw=true;g_escUiGate="ready";
    if(g_escUiEditRequested)EscUiBeginEditor();
}

static void EscUiActivate(int action) {
    if(action==skesc::kDisconnect||action==skesc::kQuit){EscUiSuspendInput();EngClientCmdUnrestricted(action==skesc::kDisconnect?"disconnect":"quit");return;}
    if(action==skesc::kNative){EscUiRestore();g_escUiRoute=EscUiRoute::Native;return;}
    if(action==skesc::kSkeeto){EscUiSuspendInput();if(!g_menuVisible)MenuToggle();return;}
    const char* nativeCommand=kEscUiActions[action].nativeCommand;
    if(!nativeCommand)return;
    // Retail x86 InGameMainMenu, distinct from MainMenu: primary slot 96,
    // ECX=this, one const char* argument, ret 4. Resolve only on an action edge.
    using GetFn=void*(__thiscall*)(void*,unsigned int,const char*);
    using CommandFn=void(__thiscall*)(void*,const char*);
    static uintptr_t expected=0;
    if(!expected)expected=FindPat("gameui.dll","55 8B EC 81 EC C0 00 00 00 A1 ? ? ? ? 33 C5 89 45 FC 53 56 8B 75 08 57 8B F9");
    auto get=(GetFn)VGet(g_ipanel,55);
    if(!expected||!get||!IsExec((void*)get)||!EscUiHomeMatches()){
        EscUiRestore();g_escUiFault=true;g_escUiGate="native-entry-unavailable";return;
    }
    __try{
        void* panel=get(g_ipanel,g_escUiHome,"GameUI");
        auto command=panel?(CommandFn)VGet(panel,96):nullptr;
        if((uintptr_t)command!=expected){EscUiRestore();g_escUiFault=true;g_escUiGate="native-entry-mismatch";return;}
        EscUiSuspendInput();if(action==skesc::kNativeVote||action==skesc::kNativeOptions){
            EscUiNativeKeyboard(g_escUiHome,true);
            command(panel,nativeCommand);
            if(!EscUiNativeFlyoutTake(nativeCommand)){
                g_escUiFault=true;EscUiRestore();g_escUiGate="native-flyout-unavailable";
            }
        }else command(panel,nativeCommand);
    }__except(EXCEPTION_EXECUTE_HANDLER){g_escUiFault=true;EscUiRestore();g_escUiGate="native-command-fault";}
}
static bool g_escUiMulti[skesc::kMaxItems]{},g_escUiSnap=true;
static void EscUiSelectOne(int index){std::fill(g_escUiMulti,g_escUiMulti+skesc::kMaxItems,false);g_escUiMulti[index]=true;}
// Paint-owned UI; the existing
// text service supplies a short-lived IME dialog. No file IO or entity work here.
// Paint input edges only. Same UI samples and hover debounce as the homepage.
static void EscUiSound(bool select){
    static DWORD last=0;DWORD now=GetTickCount();if(!select&&last&&(DWORD)(now-last)<80u)return;
    last=now;EngClientCmd(select?"play UI/menu_accept.wav":"play UI/menu_focus.wav");
}
static COLORREF EscUiColor(int preset){
    static constexpr COLORREF colors[]={RGB(255,199,86),RGB(105,222,235),RGB(137,224,175),RGB(223,164,245),RGB(255,153,125),RGB(238,240,245)};
    return colors[preset];
}
static COLORREF EscUiAccentColor(int preset,COLORREF item=RGB(240,242,246)){return preset==6?item:preset==1?RGB(147,197,253):EscUiColor(preset);}
static COLORREF EscUiTextColor(int color){return color?EscUiColor(color-1):RGB(240,242,246);}
static COLORREF EscUiItemColor(const skesc::Item& b){
    return b.textRgb<0?EscUiTextColor(b.color):RGB((b.textRgb>>16)&255,(b.textRgb>>8)&255,b.textRgb&255);
}
static const wchar_t* EscUiColorLabel(int color){
    const UiTextEntry colors[]={{UiId::EscEdWhite,L"默认白色"},{UiId::EscEdAmber,L"琥珀"},{UiId::EscEdCyan,L"青色"},{UiId::EscEdGreen,L"绿色"},{UiId::EscEdPurple,L"紫色"},{UiId::EscEdOrange,L"橙色"},{UiId::EscEdSilver,L"银白"}};
    return UiText(colors[color].id,colors[color].chinese);
}
const wchar_t* EscUiAccentLabel(int preset){
    if(preset==6)return UiText(UiId::EscAccentFollow,L"跟随当前按钮颜色");
    if(preset==1)return UiText(UiId::EscAccentBlue,L"淡蓝色");
    return EscUiColorLabel(preset+1);
}
static const wchar_t* EscUiBackgroundLabel(int color){
    if(color==-1)return UiText(UiId::EscEdBgGlobal,L"使用统一背景");
    if(!color)return UiText(UiId::EscEdBgClear,L"完全透明");
    if(color==1)return UiText(UiId::EscEdBgFollow,L"跟随文字颜色");
    return EscUiColorLabel(color-2);
}
static const wchar_t* EscUiLabel(const skesc::Item& b,wchar_t (&out)[128]){
    const bool en=g_uiEnglish.load(std::memory_order_relaxed);
    const char* text=en&&b.en[0]?b.en:b.zh;
    if(text[0]){MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text,-1,out,128);return out;}
    // The editor distinguishes decoration and pinned sliders; on the HUD
    // unnamed instances use the menu title and the ordinary slider label.
    if(!b.action)return UiText(UiId::EscUiTitle,L"游戏菜单");
    return EscUiActionLabel(b.action==skesc::kPinnedSlider?skesc::kSlider:b.action);
}
static int EscUiButtonState(const skesc::Item& b){
    if(b.action!=skesc::kCommand)return -1;
    if(!_stricmp(b.parameter,"skeeto_hud_toggle"))return g_optPauseSampling?(g_optHideAllCustomHud?5:4):g_optHideAllCustomHud?1:0;
    if(!_stricmp(b.parameter,"skeeto_world_hud_toggle"))return g_optPauseSampling?(g_optHideAllWorldHud?5:4):g_optHideAllWorldHud?1:0;
    if(!_stricmp(b.parameter,"skeeto_xhair_toggle"))return g_xhairSettings.hideAll?1:0;
    if(!_stricmp(b.parameter,"skeeto_hud_pause"))return g_optPauseSampling?3:2;
    return -1;
}
static void EscUiText(int index,const skesc::Item& b,int x,int y,int width,COLORREF color,bool dirty){
    struct Cache{wchar_t text[128];int width,state;unsigned long font;};static Cache cache[skesc::kMaxItems]{};
    auto& c=cache[index];const unsigned long font=g_escType.fonts[b.font];int state=g_escUiEditing?-1:EscUiButtonState(b);
    if(dirty||c.width!=width||c.font!=font||c.state!=state){
        wchar_t converted[128]{},raw[128]{},suffix[32]{};wcsncpy_s(raw,EscUiLabel(b,converted),_TRUNCATE);
        if(state>=0){const UiTextEntry states[]={{UiId::EscStateShown,L"显示"},{UiId::EscStateHidden,L"隐藏"},{UiId::EscStateRunning,L"未暂停"},{UiId::EscStatePaused,L"已暂停"},{UiId::EscStateShownPaused,L"显示 / 已暂停"},{UiId::EscStateHiddenPaused,L"隐藏 / 已暂停"}};
            swprintf_s(suffix,L" [%s]",UiText(states[state].id,states[state].chinese));}
        int limit=std::min((int)wcslen(raw),124-(int)wcslen(suffix));swprintf_s(c.text,L"%.*s%s",limit,raw,suffix);
        if(SurfTextWFont(font,c.text)>width){
            int lo=0,hi=std::min(limit,120-(int)wcslen(suffix));
            while(lo<hi){int mid=(lo+hi+1)/2;swprintf_s(c.text,L"%.*s...%s",mid,raw,suffix);
                if(SurfTextWFont(font,c.text)<=width)lo=mid;else hi=mid-1;}
            swprintf_s(c.text,L"%.*s...%s",lo,raw,suffix);if(SurfTextWFont(font,c.text)>width)c.text[0]=0;
        }
        c.width=width;c.font=font;c.state=state;
    }
    SurfTextAt(font,x,y,color,c.text);
}
#include "ui_esc/skeeto_escui_extras.h"

// Only displayed live sliders sample Cvars, <=4Hz each. Parsing occurs after
// document changes. No Source pointers survive between samples or maps.
struct EscUiSlider {skmenu::CvarSpec spec{};DWORD readAt=0,sendAt=0;float value=0,lastSent=0;bool valid=false,available=false,writable=false,sent=false;wchar_t number[48]{};};
static EscUiSlider g_escUiSliders[skesc::kMaxItems]{};
static EscUiSlider& EscUiSliderRead(int index,const skesc::Item& b,bool dirty){
    auto& c=g_escUiSliders[index];
    if(dirty){c=EscUiSlider{};c.valid=skmenu::CvarParse(b.parameter,&c.spec);}
    DWORD now=GetTickCount();
    if(c.valid&&(!c.readAt||(DWORD)(now-c.readAt)>=250u)){
        c.readAt=now;void* var=CvarFind(c.spec.name);float value=0;
        const bool available=var&&CvarReadPair(var,nullptr,&value)&&_finite(value);
        const int flags=var?CvarFlagsOf(var):0;
        c.writable=available&&(b.action==skesc::kPinnedSlider||!(flags&(kFCvarCheat|kFCvarDevOnly|kFCvarHidden)));
        if(available!=c.available||(available&&value!=c.value))c.sent=false;
        c.available=available;
        if(c.available){c.value=value;swprintf_s(c.number,L"%.4g",double(value));}else wcscpy_s(c.number,L"--");
    }
    return c;
}
static void EscUiSliderSet(int index,float fraction,int direction=0,bool final=false){
    auto& c=g_escUiSliders[index];if(!c.writable)return;
    const auto& spec=c.spec;double raw=direction?double(c.value)+direction*spec.step:spec.minimum+double(fraction)*(spec.maximum-spec.minimum);
    float value=(float)(spec.minimum+floor((raw-spec.minimum)/spec.step+.5)*spec.step);
    value=std::max(spec.minimum,std::min(spec.maximum,value));
    if((c.sent&&c.lastSent==value)||(!c.sent&&c.value==value))return;
    DWORD now=GetTickCount();if(!final&&c.sendAt&&(DWORD)(now-c.sendAt)<50u)return;c.sendAt=now;
    if(g_escUiLayout.items[index].action==skesc::kPinnedSlider){
        int result=SktCvarMenuWrite(spec.name,value);
        if(result!=1){g_escUiStatus=result==2?EscUiStatus::PinDeferred:EscUiStatus::PinError;return;}
        if(g_escUiStatus==EscUiStatus::PinError||g_escUiStatus==EscUiStatus::PinDeferred)g_escUiStatus=EscUiStatus::Ready;
    }else{char command[128]{};snprintf(command,sizeof(command),"%s %.9g",spec.name,double(value));EngClientCmd(command);}
    c.sent=true;c.lastSent=c.value=value;c.sendAt=c.readAt=now;swprintf_s(c.number,L"%.4g",double(value));
}
static void EscUiRevealSelected(){
    g_escUiFlyout=g_escUiDraft.items[g_escUiSelected].parent;
    g_escUiFlyoutPage=g_escUiFlyout<0?0:skesc::PageFor(g_escUiDraft,g_escUiSelected,true);
}
static void EscUiOpenFlyout(int index){
    g_escUiFlyout=index;g_escUiFlyoutPage=0;g_escUiPressed=g_escUiDrag=g_escUiSliderDrag=-1;g_escUiFocus=-1;g_escUiTextDirty=true;
}
static int EscUiPickCount(){
    switch(g_escUiPick){case 1:return g_escUiDraft.count;case 2:return skesc::kActionCount;case 3:return 8;case 4:return 2;case 5:return 8;case 6:return 5;case 8:return 5;case 9:return 10;case 10:return 9;case 11:return 0;case 12:return 11;default:break;}
    int count=1;for(int i=0;i<g_escUiDraft.count;++i)if(skesc::IsMenu(g_escUiDraft.items[i].action))++count;return count;
}
static int EscUiParentChoice(int nth){
    if(!nth)return -1;for(int i=0;i<g_escUiDraft.count;++i)if(skesc::IsMenu(g_escUiDraft.items[i].action)&&!--nth)return i;return -1;
}
static void EscUiTextStart(int field){
    if(g_escUiTextRequest){g_escUiStatus=EscUiStatus::Busy;return;}
    const auto& b=g_escUiDraft.items[g_escUiSelected];wchar_t seed[384]{};
    if(field==7){COLORREF rgb=EscUiItemColor(b);swprintf_s(seed,L"%d %d %d",GetRValue(rgb),GetGValue(rgb),GetBValue(rgb));}
    else if(field>=3)wcscpy_s(seed,g_escUiCvarFields[field-3]);
    else MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,field==0?b.zh:field==1?b.en:b.parameter,-1,seed,384);
    char caption[512]{};WideCharToMultiByte(CP_UTF8,0,(field==7?UiText(UiId::EscEdRgbInput,L"输入 RGB：R G B，每项 0 到 255"):UiText(UiId::EscEdTextCaption,L"Skeeto ESC 文字编辑")),-1,caption,512,nullptr,nullptr);
    if(field==2){if(const char* choices=skesc::ComponentOptions(b.action))snprintf(caption,sizeof(caption),"Skeeto: %s",choices);}
    g_escUiTextRequest=MainUiServicesText(seed,caption);
    if(g_escUiTextRequest){g_escUiTextIndex=g_escUiSelected;g_escUiTextLanguage=field;}
    else g_escUiStatus=EscUiStatus::Busy;
}
static void EscUiPickOpen(int kind){g_escUiPick=kind;g_escUiPickPage=kind==1?g_escUiSelected/kEscPickerSize:0;g_escUiDrag=g_escUiSliderDrag=-1;}
static void EscUiEditorAction(EscUiEditAction action){
    if(action==EscUiEditAction::Cancel){EscUiAbortEditor(true);return;}
    if(g_escUiIoBusy){g_escUiStatus=EscUiStatus::Busy;return;}
    auto& l=g_escUiDraft;auto& b=l.items[g_escUiSelected];
    if(action!=EscUiEditAction::SaveProfile)g_escUiConfirmProfile=false;
    if(action!=EscUiEditAction::Apply)g_escUiConfirmCurrent=false;
    EscUiCancelText();EscUiSelectOne(g_escUiSelected);
    switch(action){
    case EscUiEditAction::Apply:
        if(!skesc::Valid(l)){g_escUiStatus=EscUiStatus::LayoutError;return;}
        if(!g_escUiWritable&&!g_escUiConfirmCurrent){g_escUiConfirmCurrent=true;g_escUiStatus=EscUiStatus::Confirm;return;}
        if(g_escUiDraftTheme>=0&&g_escUiDraftTheme!=EscUiTheme()){
            EscUiSetTheme(g_escUiDraftTheme);
            EscUiSettingsChanged();
        }
        g_escUiWritable=true;g_escUiLayout=l;EscUiAbortEditor(true);EscUiLayoutChanged();return;
    case EscUiEditAction::Next:EscUiPickOpen(1);return;
    case EscUiEditAction::TextZh:EscUiTextStart(0);return;
    case EscUiEditAction::TextEn:EscUiTextStart(1);return;
    case EscUiEditAction::Action:EscUiPickOpen(2);return;
    case EscUiEditAction::Parameter:
        if(b.action==skesc::kCommand||skesc::ComponentOptions(b.action)){EscUiTextStart(2);return;}
        if(skesc::IsSlider(b.action)){skmenu::CvarSpec v{};skmenu::CvarParse(b.parameter,&v);
            MultiByteToWideChar(CP_UTF8,0,v.name,-1,g_escUiCvarFields[0],64);
            swprintf_s(g_escUiCvarFields[1],L"%.9g",double(v.minimum));swprintf_s(g_escUiCvarFields[2],L"%.9g",double(v.maximum));swprintf_s(g_escUiCvarFields[3],L"%.9g",double(v.step));EscUiPickOpen(6);return;}
        g_escUiStatus=EscUiStatus::ParameterError;return;
    case EscUiEditAction::Parent:EscUiPickOpen(7);return;
    case EscUiEditAction::Enter:if(skesc::IsMenu(b.action))EscUiOpenFlyout(g_escUiSelected);return;
    case EscUiEditAction::Visible:b.visible=!b.visible;break;
    case EscUiEditAction::Accent:l.accent=(l.accent+1)%7;break;
    case EscUiEditAction::Color:EscUiPickOpen(3);return;
    case EscUiEditAction::Background:EscUiPickOpen(8);return;
    case EscUiEditAction::Opacity:return; // Inline slider owns this row.
    case EscUiEditAction::Font:EscUiPickOpen(4);return;
    case EscUiEditAction::Back:g_escUiSelected=skesc::Move(l,g_escUiSelected,-1);break;
    case EscUiEditAction::Front:g_escUiSelected=skesc::Move(l,g_escUiSelected,1);break;
    case EscUiEditAction::Duplicate:{int copied=skesc::Duplicate(l,g_escUiSelected);if(copied>=0)g_escUiSelected=copied;else g_escUiStatus=EscUiStatus::Limit;break;}
    case EscUiEditAction::Delete:if(skesc::Erase(l,g_escUiSelected))g_escUiSelected=std::min(g_escUiSelected,l.count-1);else g_escUiStatus=EscUiStatus::NeedResume;break;
    case EscUiEditAction::AddButton:case EscUiEditAction::AddText:case EscUiEditAction::AddMenu:{
        int kind=action==EscUiEditAction::AddMenu?skesc::kFlyout:action==EscUiEditAction::AddButton?2:0;
        if(skesc::Add(l,kind,g_escUiFlyout)){
            g_escUiSelected=l.count-1;
            if(!skesc::Valid(l)){--l.count;g_escUiSelected=0;g_escUiStatus=EscUiStatus::LayoutError;}
            else if(action==EscUiEditAction::AddButton)EscUiPickOpen(2);
        }else g_escUiStatus=EscUiStatus::Limit;break;}
    case EscUiEditAction::Defaults:l=skesc::Defaults();g_escUiSelected=0;break;
    case EscUiEditAction::Profile:EscUiPickOpen(5);return;
    case EscUiEditAction::SaveProfile:
        if(!g_escUiConfirmProfile){g_escUiConfirmProfile=true;g_escUiStatus=EscUiStatus::Confirm;return;}
        g_escUiConfirmProfile=false;EscUiPostIo(2);return;
    case EscUiEditAction::LoadProfile:EscUiPostIo(3);return;
    case EscUiEditAction::OpenProfiles:EscUiPostIo(4);return;
    default:break;
    }
    EscUiRevealSelected();g_escUiTextDirty=true;
}
static void EscUiPickerChoose(int action){
    if(action==2000){EscUiCancelText();g_escUiPick=0;return;}
    if(g_escUiIoBusy)return;
    if(action==2001){g_escUiPickPage=std::max(0,g_escUiPickPage-1);return;}
    if(action==2002){g_escUiPickPage=std::min((EscUiPickCount()-1)/kEscPickerSize,g_escUiPickPage+1);return;}
    if(action<1000||action>=1000+kEscPickerSize)return;
    const int selected=action-1000+g_escUiPickPage*kEscPickerSize;auto& b=g_escUiDraft.items[g_escUiSelected];
    EscUiCancelText();g_escUiConfirmCurrent=g_escUiConfirmProfile=false;
    if(g_escUiPick==12){
        g_escUiStatus=skescgeo::Arrange(g_escUiDraft,g_escUiMulti,g_escUiSelected,selected)?EscUiStatus::Ready:EscUiStatus::ArrangeError;
        g_escUiPick=0;g_escUiTextDirty=true;return;
    }
    if(g_escUiPick==1){g_escUiSelected=selected;EscUiSelectOne(selected);}
    else if(g_escUiPick==2){auto old=b;skesc::SetAction(b,selected);skesc::ClampItem(g_escUiDraft,g_escUiSelected);
        if(!skesc::Valid(g_escUiDraft)){b=old;g_escUiStatus=EscUiStatus::LayoutError;return;}}
    else if(g_escUiPick==3){if(selected==7){EscUiTextStart(7);return;}b.color=selected;b.textRgb=-1;}
    else if(g_escUiPick==4){b.font=selected;skesc::ClampItem(g_escUiDraft,g_escUiSelected);}
    else if(g_escUiPick==5)g_escUiProfile=selected+1;
    else if(g_escUiPick==8){
        if(selected<3){EscUiPickOpen(9+selected);return;}
        if(selected==4){g_escUiDraft.transparentBorder=!g_escUiDraft.transparentBorder;return;}
        for(int i=0;i<g_escUiDraft.count;++i){g_escUiDraft.items[i].background=-1;g_escUiDraft.items[i].opacity=-1;}
        return;
    }
    else if(g_escUiPick==9)b.background=selected-1;
    else if(g_escUiPick==10)g_escUiDraft.background=selected;
    else if(g_escUiPick==7){if(!skesc::SetParent(g_escUiDraft,g_escUiSelected,EscUiParentChoice(selected))){g_escUiStatus=EscUiStatus::LayoutError;return;}}
    else if(g_escUiPick==6){
        if(selected<4){EscUiTextStart(3+selected);return;}
        char fields[4][64]{},parameter[skesc::kParamBytes]{};
        for(int i=0;i<4;++i)if(!WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,g_escUiCvarFields[i],-1,fields[i],64,nullptr,nullptr)){g_escUiStatus=EscUiStatus::ParameterError;return;}
        int n=snprintf(parameter,sizeof(parameter),"%s %s %s %s",fields[0],fields[1],fields[2],fields[3]);
        if(n<0||n>=(int)sizeof(parameter)||!skmenu::CvarParse(parameter,nullptr)){g_escUiStatus=EscUiStatus::ParameterError;return;}
        strcpy_s(b.parameter,parameter);
    }
    EscUiRevealSelected();g_escUiTextDirty=true;g_escUiPick=0;
}
static void EscUiTakeEditorText(){
    if(g_escUiTextIndex<0||!g_escUiTextRequest)return;wchar_t input[384]{};
    auto result=MainUiServicesTakeText(g_escUiTextRequest,input,384);if(result==MainUiTextResult::None)return;
    g_escUiTextRequest=0;
    if(result!=MainUiTextResult::Accepted){g_escUiTextIndex=-1;g_escUiSeed=true;if(result==MainUiTextResult::Failed)g_escUiStatus=EscUiStatus::TextError;return;}
    auto& b=g_escUiDraft.items[g_escUiTextIndex];int field=g_escUiTextLanguage;
    if(field==7){char rgb[64]{};int value=0;
        if(WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,input,-1,rgb,64,nullptr,nullptr)&&skesc::RgbParse(rgb,value)){
            b.textRgb=value;g_escUiTextDirty=true;g_escUiPick=0;
        }else g_escUiStatus=EscUiStatus::RgbError;
    }
    else if(field>=3){if(wcslen(input)<64)wcscpy_s(g_escUiCvarFields[field-3],input);else g_escUiStatus=EscUiStatus::ParameterError;}
    else{char utf8[skesc::kParamBytes]{};int cap=field==2?skesc::kParamBytes:skesc::kLabelBytes;
        if(WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,input,-1,utf8,cap,nullptr,nullptr)&&skesc::LabelValid(utf8,cap)){
            if(field==2){auto candidate=b;strcpy_s(candidate.parameter,utf8);if(skesc::ParameterValid(candidate))strcpy_s(b.parameter,utf8);else g_escUiStatus=EscUiStatus::ParameterError;}
            else strcpy_s(field?b.en:b.zh,skesc::kLabelBytes,utf8);
            g_escUiTextDirty=true;
        }else g_escUiStatus=EscUiStatus::TextError;
    }
    g_escUiTextIndex=-1;g_escUiSeed=true;
}
static void EscUiNavigate(const skesc::Layout& l,bool home){
    int old=g_escUiFlyout;if(old<0)return;
    int target=home?-1:l.items[old].parent;
    int selected=old;
    if(home)for(int depth=0;depth<skesc::kDepth&&l.items[selected].parent>=0;++depth)selected=l.items[selected].parent;
    g_escUiFlyout=target;g_escUiFlyoutPage=target<0?0:skesc::PageFor(l,selected,g_escUiEditing);
    if(g_escUiEditing)g_escUiSelected=selected;
    g_escUiPressed=g_escUiDrag=g_escUiSliderDrag=-1;g_escUiFocus=-1;g_escUiTextDirty=true;
}
void EscUiAfterPaint(int mode){
    if(!g_escUiDraw||!(mode&kPaintUiPanels))return;
    // Native RunFrame/OnOpen can change windows inside the original Paint.
    // Decide ownership at the final consumer, immediately before input/drawing.
    if(!EscUiNativeHomeReady()){skmacro::SuspendEditorInput();EscUiSuspendInput();return;}
    SurfDrawingLease drawing;if(!drawing.ready)return;
    if(skmacro::EditorWanted()){skmacro::DrawEditor(g_escUiWidth,g_escUiHeight);return;}
    auto& l=g_escUiEditing?g_escUiDraft:g_escUiLayout;
    const int theme=g_escUiEditing&&g_escUiDraftTheme>=0?g_escUiDraftTheme:EscUiTheme();
    EscUiFrame frame(l,g_escUiEditing,theme,g_escUiWidth,g_escUiHeight);
    if(!g_escType.Ensure(l,frame.canvas,frame.scale,g_escUiTextDirty)){EscUiRestore();g_escUiGate="font-unavailable";return;}
    static bool english=false;bool language=g_uiEnglish.load(std::memory_order_relaxed);
    if(language!=english){english=language;g_escUiTextDirty=true;}
    if(g_escUiEditing)EscUiTakeEditorText();
    frame.Interact();
}

void EscUiFrame::Interact(){
    POINT pos{};RECT client{};
    if(GetCursorPos(&pos)&&ScreenToClient(g_gameHwnd,&pos)&&GetClientRect(g_gameHwnd,&client)&&client.right>0&&client.bottom>0){
        const int px=MulDiv(pos.x,g_escUiWidth,client.right),py=MulDiv(pos.y,g_escUiHeight,client.bottom);
        Cursor(px,py);
    }
    static bool mouseMode=true;static int lastMx=-1,lastMy=-1,lastHover=-1;
    if(g_escUiSeed){mouseMode=true;lastHover=-1;}
    if(mx!=lastMx||my!=lastMy)mouseMode=true;
    lastMx=mx;lastMy=my;
    Collect(g_escUiFlyout,g_escUiFlyoutPage);
    if(editing){
        bool shown[skesc::kMaxItems]{};for(int n=0;n<count;++n)shown[view[n]]=true;
        if(count&&!shown[g_escUiSelected]){g_escUiSelected=view[0];EscUiSelectOne(g_escUiSelected);}
        if(g_escUiSeed||!g_escUiMulti[g_escUiSelected])EscUiSelectOne(g_escUiSelected);
        for(int i=0;i<l.count;++i)if(!shown[i])g_escUiMulti[i]=false;
    }
    if(editing&&g_escUiPick)Picker(g_escUiPick,g_escUiPickPage,EscUiPickCount());
    else{
        const bool resume=!editing&&theme&&!g_escUiExtraPanel&&g_escUiFlyout<0&&skesc::skin::ResumeFits(l);
        Panel(g_escUiFlyout>=0,resume,!editing&&g_escUiExtraPanel);
    }
    hit=HitTest(editing?g_escUiPick!=0:g_escUiExtraPanel!=0,g_escUiIoBusy);
    auto keys=g_escUiKeys;
    keys.PollAsync(VK_BACK);
    g_escUiFocus=Focus(g_escUiFocus);
    if(!editing&&!g_escUiExtraPanel)for(int n=0;n<count;++n){int i=view[n];if(skesc::IsSlider(l.items[i].action))EscUiSliderRead(i,l.items[i],g_escUiTextDirty);}
    const int oldFocus=g_escUiFocus;
    int action=-1;
    if(!g_escUiSeed){
        if(keys.click.pressed){
            mouseMode=true;if(hit>=0)EscUiSound(true);
            g_escUiPressed=hit;
            Press();
        }
        Drag(keys.click.held);
        if(keys.click.released){
            if(hit>=0&&hit==g_escUiPressed)action=hit;
            g_escUiPressed=g_escUiDrag=-1;
        }
        if(keys.back.pressed&&g_escUiFlyout>=0&&!g_escUiPick)action=902;
        if(!editing&&!g_escUiExtraPanel){
            if(keys.enter.pressed){
                if(mouseMode&&hit>=0&&hit<l.count&&l.items[hit].action)g_escUiFocus=hit;
                mouseMode=false;EscUiSound(true);
            }
            if(keys.back.pressed)EscUiSound(true);
            if(keys.left.pressed||keys.right.pressed)mouseMode=false;
            if(keys.up.pressed||keys.down.pressed||keys.tab.pressed){
                mouseMode=false;
                int direction=keys.up.held||(keys.tab.held&&(GetAsyncKeyState(VK_SHIFT)&0x8000))?-1:1;
                g_escUiFocus=StepFocus(g_escUiFocus,direction);
            }
            if(g_escUiFocus>=0&&skesc::IsSlider(l.items[g_escUiFocus].action)){
                if(keys.left.pressed||keys.right.pressed)EscUiSliderSet(g_escUiFocus,0,keys.left.held?-1:1,true);
            }else if(keys.enter.pressed)action=g_escUiFocus;
        }else if(editing&&!g_escUiPick){
            static DWORD repeatAt=0;
            const bool edge=keys.up.pressed||keys.down.pressed||keys.left.pressed||keys.right.pressed;
            const DWORD now=GetTickCount();
            if((keys.up.held||keys.down.held||keys.left.held||keys.right.held)&&!(g_escUiIoBusy&&g_escUiIoKind==3)&&(edge||(LONG)(now-repeatAt)>=0)){
                const int step=(GetAsyncKeyState(VK_SHIFT)&0x8000)?10:1;
                skescgeo::Move(l,g_escUiMulti,(int(keys.right.held)-int(keys.left.held))*step,
                               (int(keys.down.held)-int(keys.up.held))*step);
                repeatAt=now+80u;
            }
        }
        if(mouseMode&&hit>=0&&hit!=lastHover)EscUiSound(false);
        else if(!mouseMode&&g_escUiFocus!=oldFocus)EscUiSound(false);
    }
    lastHover=hit;
    const bool opening=g_escUiSeed;
    g_escUiKeys=keys;g_escUiSeed=false;
    if(action>=0&&Dispatch(action))return;
    Draw(opening,mouseMode?hit:g_escUiFocus,keys.click.held);
}

void EscUiFrame::Press(){
    if(editing&&!g_escUiPick&&hit>=0&&hit<l.count&&!(g_escUiIoBusy&&g_escUiIoKind==3)){
        EscUiCancelText();
        if(GetAsyncKeyState(VK_CONTROL)&0x8000){
            if(g_escUiMulti[hit]&&skescgeo::Count(l,g_escUiMulti)>1){g_escUiMulti[hit]=false;if(g_escUiSelected==hit)for(int n=0;n<count;++n)if(g_escUiMulti[view[n]]){g_escUiSelected=view[n];break;}}
            else{g_escUiMulti[hit]=true;g_escUiSelected=hit;}
            g_escUiDrag=-1;
        }else{
            if(!g_escUiMulti[hit])EscUiSelectOne(hit);
            g_escUiSelected=g_escUiDrag=hit;
            g_escDrag.Start(*this,hit);
        }
    }else if(editing&&(hit==kEscOpacity||hit==kEscUniformOpacity)){EscUiCancelText();g_escUiSliderDrag=hit;}
    else if(!editing&&hit>=0&&hit<l.count&&skesc::IsSlider(l.items[hit].action)&&g_escUiSliders[hit].writable){g_escUiSliderDrag=hit;g_escUiFocus=hit;}
}

void EscUiFrame::Drag(bool held){
    g_escDrag.guideX=g_escDrag.guideY=-1;
    if(editing&&held&&g_escUiDrag>=0)
        g_escDrag.Move(*this,g_escUiDrag,g_escUiMulti,g_escUiSnap&&!(GetAsyncKeyState(VK_MENU)&0x8000));
    if(editing&&(g_escUiSliderDrag==kEscOpacity||g_escUiSliderDrag==kEscUniformOpacity)){
        auto& opacity=g_escUiSliderDrag==kEscUniformOpacity?l.opacity:l.items[g_escUiSelected].opacity;
        opacity=OpacityAt(g_escUiSliderDrag);
        if(!held){g_escUiSliderDrag=-1;g_escUiPressed=-1;}
    }
    if(!editing&&g_escUiSliderDrag>=0){const auto& b=l.items[g_escUiSliderDrag];
        EscUiSliderSet(g_escUiSliderDrag,float(mx-b.x-18)/std::max(1,b.w-36),0,!held);
        if(!held){g_escUiSliderDrag=-1;g_escUiPressed=-1;}
    }
}

void EscUiFrame::Edit(int action){
    if(action==920){EscUiPickOpen(12);return;}
    if(action==921){g_escUiSnap=!g_escUiSnap;return;}
    if(EscUiThemeTab(action)){
        g_escUiDraftTheme=action-kEscThemeFirst;
        g_escUiConfirmProfile=g_escUiConfirmCurrent=false;
        return;
    }
    if(action==kEscInherit)l.items[g_escUiSelected].opacity=-1;
    else if(g_escUiPick)EscUiPickerChoose(action);
    else if(const auto* property=EscUiProperty(action))EscUiEditorAction(property->action);
}

// True discards this snapshot before drawing. Editing can erase or reorder
// items, change pages or replace the draft, even if the editor stays open.
bool EscUiFrame::Dispatch(int action){
    if(!editing&&action>=2100&&action<=2111){EscUiPresetAction(action);return true;}
    const int oldPick=g_escUiPick,oldFlyout=g_escUiFlyout;
    if(!g_escUiPick&&action>=902&&action<=905){
        if(action==902||action==903){EscUiNavigate(l,action==903);EscUiSelectOne(g_escUiSelected);}
        else{g_escUiFlyoutPage=std::max(0,std::min(pages-1,g_escUiFlyoutPage+(action==904?-1:1)));g_escUiFocus=-1;g_escUiTextDirty=true;}
        return true;
    }
    if(editing){Edit(action);return true;}
    if(action==900)EscUiBeginEditor();
    else if(action==901){EscUiActivate(skesc::kResume);return true;}
    else if(l.items[action].action==skesc::kCvarPresets){g_escUiExtraPanel=1;g_escUiFlyout=-1;g_escUiFlyoutPage=0;return true;}
    else if(l.items[action].action==skesc::kServerInfo){const char* field=l.items[action].parameter;
        if(!field[0]||!strcmp(field,"all")||!strcmp(field,"address"))EscUiCopyServer();}
    else if(l.items[action].action==skesc::kMapInfo){EscUiCopyMap();return true;}
    else if(l.items[action].action==skesc::kNativeOptions)EscUiActivate(skesc::kNativeOptions);
    else if(l.items[action].action==skesc::kClock||l.items[action].action==skesc::kRoundTimer)return true;
    else if(l.items[action].action==skesc::kBattleReport){
        EscUiExtraNotice(MainUiOpenBattleReport()?UiText(UiId::EscReportQueued,L"正在打开近期战报"):UiText(UiId::EscReportBusy,L"战报服务忙碌，请稍后再试"));
    }
    else if(skesc::IsMenu(l.items[action].action))EscUiOpenFlyout(action);
    else if(l.items[action].action==skesc::kCommand){
        const char* command=l.items[action].parameter;
        EscUiSuspendInput();EngClientCmdUnrestricted(command);
    }
    else if(!skesc::IsSlider(l.items[action].action))EscUiActivate(l.items[action].action);
    return !g_escUiDraw||oldPick!=g_escUiPick||oldFlyout!=g_escUiFlyout||&l!=(g_escUiEditing?&g_escUiDraft:&g_escUiLayout);
}

void EscUiFrame::DrawItem(int i,int focused,bool themed) const{
    const auto& b=l.items[i];
    int x=cx+C(b.x),y=cy+C(b.y),w=C(b.w),h=C(b.h);
    const bool selected=editing?i==g_escUiSelected:focused==i;
    const bool slider=skesc::IsSlider(b.action);
    const auto& c=g_escUiSliders[i];
    const bool muted=slider&&!editing&&!c.writable;
    COLORREF text=b.visible&&!muted?EscUiItemColor(b):RGB(130,134,140);
    const int bg=b.background<0?l.background:b.background;
    const float fraction=slider&&!editing&&c.available?
        std::clamp((c.value-c.spec.minimum)/(c.spec.maximum-c.spec.minimum),0.f,1.f):0.f;
    const auto label=skesc::skin::DrawItem(l,i,{x,y,w,h},g_escType.sizes[b.font],text,
        EscUiAccentColor(l.accent,text),selected,g_escUiPressed==i,muted,fraction,
        slider&&!editing?c.number:nullptr,bg>1?EscUiTextColor(bg-2):EscUiItemColor(b));
    if(!editing&&(b.action==skesc::kServerInfo||(b.action>=skesc::kMapInfo&&b.action<=skesc::kRoundTimer))){
        wchar_t value[192]{},code[80]{};
        const bool mission=themed&&b.action==skesc::kMapInfo&&!b.font&&(!*b.parameter||!strcmp(b.parameter,"all"));
        EscUiComponentText(b,value,mission?code:nullptr);
        if(mission){g_escType.Mission(i,label.x,y,label.width,h,label.ink,value,code);return;}
        if(themed&&!b.font&&(b.action==skesc::kClock||b.action==skesc::kRoundTimer)){
            const auto* time=b.action==skesc::kRoundTimer?wcschr(value,L' '):nullptr;
            if(skesc::skin::Digits(time?time+1:value,label.x,y+(h-C(22))/2,label.width,C(22),label.ink))return;
        }
        g_escType.Caption(skesc::Typography::firstItem+i,label.x,label.y,label.width,label.ink,value,b.font);return;
    }
    EscUiText(i,b,label.x,label.y,label.width,label.ink,g_escUiTextDirty);
    if(slider&&!editing&&!label.valueDrawn)g_escType.Caption(skesc::Typography::firstItem+i,x+w-C(90),y+C(10),C(82),label.ink,c.number);
    if(!themed&&skesc::IsMenu(b.action))SurfTextAt(g_escType.fonts[2],x+w-C(28),y+C(14),text,L">");
    if(editing&&g_escUiMulti[i]&&!selected){SurfColor(147,197,253,190);SurfOutline(x,y,x+w,y+h);}
    if(editing&&selected){const COLORREF edge=EscUiAccentColor(l.accent,text);SurfColor(GetRValue(edge),GetGValue(edge),GetBValue(edge),255);SurfOutline(x,y,x+w,y+h);SurfFill(x+w-C(10),y+h-C(10),x+w,y+h);}
}

void EscUiFrame::DrawButton(Hit c,const wchar_t* label,int slot,COLORREF ink) const{
    const auto t=skesc::skin::Button({ox+U(c.x),oy+U(c.y),U(c.w),U(c.h)},c.id,hit==c.id,g_escUiPressed==c.id,g_escType.sizes[2],ink,scale);
    g_escType.Caption(slot,t.x,t.y,t.width,t.ink,label);
}

void EscUiFrame::DrawOpacity(Hit row,int opacity,int slot) const{
    const auto bar=OpacityBar(row);
    const int percent=100-opacity;wchar_t label[64]{};
    swprintf_s(label,UiText(UiId::EscEdTransparencyValue,L"透明度：%d%%"),percent);
    g_escType.Caption(slot,ox+U(row.x),oy+U(row.y+(row.h-22)/2),U(224),RGB(194,225,236),label);
    const int start=ox+U(bar.x),end=ox+U(bar.x+bar.w),line=oy+U(bar.y+bar.h/2),knob=start+(end-start)*percent/100;
    SurfColor(194,225,236,75);SurfFill(start,line,end,line+U(2));
    SurfColor(105,222,235,255);SurfFill(start,line,knob,line+U(2));SurfFill(knob-U(4),line-U(6),knob+U(4),line+U(8));
}

void EscUiFrame::DrawProperties() const{
    SurfColor(18,22,29,245);SurfFill(ox+U(1280),oy+U(16),ox+U(1920),oy+U(1080));
    if(!g_escUiPick)g_escType.Caption(102,ox+U(32),oy+U(111),U(146),RGB(194,225,236),UiText(UiId::MainUiEditorTheme,L"视觉主题"));
    if(!g_escUiPick){for(int n=0;n<controlCount;++n){const auto& c=controls[n];
        if(EscUiThemeTab(c.id)){
            const int i=c.id-kEscThemeFirst;
            const auto t=skesc::skin::ThemeTab({ox+U(c.x),oy+U(c.y),U(c.w),U(c.h)},i,i==theme,hit==c.id,g_escType.sizes[2]);
            g_escType.Caption(skesc::Typography::firstTheme+i,t.x,t.y,t.width,t.ink,skesc::ThemeLabel(i));
        }
        if(c.id==920)DrawButton(c,UiText(UiId::EscArrangeTools,L"对齐与尺寸（Ctrl 点击多选）"),100);
        if(c.id==921)DrawButton(c,g_escUiSnap?UiText(UiId::EscSnapOn,L"吸附：开启 / Alt 暂停"):UiText(UiId::EscSnapOff,L"吸附：关闭"),101);
    }}
    g_escType.Caption(0,ox+U(1300),oy+U(38),U(600),RGB(255,199,86),UiText(UiId::EscEdTitle,L"拖动移动 / 右下角缩放 / 方向键微调"));
    wchar_t geometry[128]{};const auto& b=l.items[g_escUiSelected];swprintf_s(geometry,UiText(UiId::EscGeometrySelection,L"X %d  Y %d  W %d  H %d  /  选中 %d"),b.x,b.y,b.w,b.h,skescgeo::Count(l,g_escUiMulti));
    g_escType.Caption(1,ox+U(1300),oy+U(78),U(600),RGB(210,214,222),geometry);
    // Keep properties readable behind a picker; only picker rectangles get input.
    for(int i=0;i<(int)_countof(kEscUiEditItems);++i){auto& item=kEscUiEditItems[i];wchar_t label[192]{};
        if(item.action==EscUiEditAction::Opacity){const auto row=Property(i);DrawOpacity(row,b.opacity<0?l.opacity:b.opacity,2+i);
            DrawButton(Inherit(row),UiText(UiId::EscEdOpacityInherit,L"继承"),79,b.opacity<0?RGB(137,224,175):RGB(194,225,236));continue;}
        switch(item.action){
        case EscUiEditAction::Next:swprintf_s(label,UiText(item.id,item.chinese),g_escUiSelected+1,l.count);break;
        case EscUiEditAction::Action:swprintf_s(label,UiText(item.id,item.chinese),EscUiActionLabel(b.action));break;
        case EscUiEditAction::Parent:{wchar_t name[128]{};swprintf_s(label,UiText(item.id,item.chinese),b.parent<0?UiText(UiId::EscEdHomepage,L"首页"):EscUiLabel(l.items[b.parent],name));break;}
        case EscUiEditAction::Visible:swprintf_s(label,UiText(item.id,item.chinese),b.visible?UiText(UiId::EscEdYes,L"开启"):UiText(UiId::EscEdNo,L"隐藏"));break;
        case EscUiEditAction::Color:{wchar_t rgb[48]{};COLORREF color=EscUiItemColor(b);
            swprintf_s(rgb,L"RGB %d %d %d",GetRValue(color),GetGValue(color),GetBValue(color));swprintf_s(label,UiText(item.id,item.chinese),rgb);break;}
        case EscUiEditAction::Accent:swprintf_s(label,UiText(item.id,item.chinese),EscUiAccentLabel(l.accent));break;
        case EscUiEditAction::Font:swprintf_s(label,UiText(item.id,item.chinese),b.font?UiText(UiId::EscEdTitleSize,L"标题"):UiText(UiId::EscEdBodySize,L"按钮"));break;
        case EscUiEditAction::Profile:swprintf_s(label,UiText(item.id,item.chinese),g_escUiProfile);break;
        default:wcsncpy_s(label,UiText(item.id,item.chinese),_TRUNCATE);break;}
        if(item.action==EscUiEditAction::Apply&&g_escUiConfirmCurrent)wcscpy_s(label,UiText(UiId::EscEdConfirmCurrent,L"确认替换损坏的当前布局"));
        if(item.action==EscUiEditAction::SaveProfile&&g_escUiConfirmProfile)wcscpy_s(label,UiText(UiId::EscEdConfirmProfile,L"确认保存（覆盖该方案槽位）"));
        DrawButton(Property(i),label,2+i);
    }
    g_escType.Caption(54,ox+U(1300),oy+U(982),U(600),RGB(255,199,86),EscUiStatusText());
    g_escType.Caption(55,ox+U(1300),oy+U(1024),U(600),RGB(190,196,206),UiText(UiId::EscEdHint,L"应用后保存；ESC 暂离保留本次草稿。"));
}

void EscUiFrame::DrawPicker() const{
    const auto& b=l.items[g_escUiSelected];
    SurfColor(12,16,22,255);SurfFill(ox+U(128),oy+U(128),ox+U(1230),oy+U(960));
    const UiTextEntry titles[]={{UiId::EscEdElements,L"选择元素"},{UiId::EscEdActions,L"选择动作"},{UiId::EscEdColors,L"选择文字颜色"},{UiId::EscEdFonts,L"选择字号类型"},{UiId::EscEdSlots,L"选择方案槽位"},{UiId::EscEdSliderFields,L"ConVar：变量名 / 最小值 / 最大值 / 步进"},{UiId::EscEdPickParent,L"选择所属菜单"},{UiId::EscEdBackground,L"按钮底色 / 统一配色 / 透明度"},{UiId::EscEdBgItem,L"当前按钮背景"},{UiId::EscEdBgUniform,L"统一背景颜色"},{UiId::EscEdBgOpacity,L"统一背景透明度（0% 不透明，100% 透明）"},{UiId::EscArrangeTitle,L"对齐与尺寸"}};
    g_escType.Caption(56,ox+U(160),oy+U(168),U(840),RGB(255,199,86),UiText(titles[g_escUiPick-1].id,titles[g_escUiPick-1].chinese));
    for(int i=0;i<controlCount;++i){const auto& c=controls[i];wchar_t label[192]{};
        if(c.id==kEscUniformOpacity){DrawOpacity(UniformOpacity(),l.opacity,50);continue;}
        if(c.id==2000)wcscpy_s(label,UiText(UiId::EscEdClose,L"关闭选择"));
        else if(c.id==2001)wcscpy_s(label,UiText(UiId::EscEdPrevious,L"上一页"));
        else if(c.id==2002)wcscpy_s(label,UiText(UiId::EscEdFollowing,L"下一页"));
        else{int n=c.id-1000+g_escUiPickPage*kEscPickerSize;
            if(g_escUiPick==1){wchar_t converted[128]{};swprintf_s(label,L"%d. %s%s",n+1,EscUiLabel(l.items[n],converted),l.items[n].visible?L"":UiText(UiId::EscEdHiddenSuffix,L" (隐藏)"));}
            else if(g_escUiPick==2)wcscpy_s(label,EscUiActionLabel(n));
            else if(g_escUiPick==3)wcscpy_s(label,n==7?UiText(UiId::EscEdRgbInput,L"输入 RGB：R G B，每项 0 到 255"):EscUiColorLabel(n));
            else if(g_escUiPick==4)wcscpy_s(label,n?UiText(UiId::EscEdTitleSize,L"标题"):UiText(UiId::EscEdBodySize,L"按钮"));
            else if(g_escUiPick==5)swprintf_s(label,UiText(UiId::EscEdSlotChoice,L"方案槽位 %d"),n+1);
            else if(g_escUiPick==7){int parent=EscUiParentChoice(n);wchar_t name[128]{};wcscpy_s(label,parent<0?UiText(UiId::EscEdHomepage,L"首页"):EscUiLabel(l.items[parent],name));}
            else if(g_escUiPick==8){
                if(n==0)swprintf_s(label,UiText(UiId::EscEdBgItemValue,L"当前按钮背景：%s"),EscUiBackgroundLabel(b.background));
                else if(n==1)swprintf_s(label,UiText(UiId::EscEdBgUniformValue,L"统一背景：%s"),EscUiBackgroundLabel(l.background));
                else if(n==2)swprintf_s(label,UiText(UiId::EscEdBgOpacityValue,L"统一背景透明度：%d%%"),100-l.opacity);
                else if(n==3)wcscpy_s(label,UiText(UiId::EscEdBgAll,L"所有按钮使用统一背景及透明度"));
                else swprintf_s(label,UiText(UiId::EscEdTransparentBorder,L"完全透明时显示边框：%s"),l.transparentBorder?UiText(UiId::EscEdYes,L"开启"):UiText(UiId::EscEdNo,L"隐藏"));
            }
            else if(g_escUiPick==12){const UiTextEntry tools[]={
                {UiId::EscAlignLeft,L"左边对齐"},{UiId::EscAlignCenter,L"水平居中对齐"},{UiId::EscAlignRight,L"右边对齐"},
                {UiId::EscAlignTop,L"顶边对齐"},{UiId::EscAlignMiddle,L"垂直居中对齐"},{UiId::EscAlignBottom,L"底边对齐"},
                {UiId::EscMatchWidth,L"统一宽度"},{UiId::EscMatchHeight,L"统一高度"},{UiId::EscMatchSize,L"统一宽高"},
                {UiId::EscSpaceHorizontal,L"水平等间距"},{UiId::EscSpaceVertical,L"垂直等间距"}};wcscpy_s(label,UiText(tools[n].id,tools[n].chinese));}
            else if(g_escUiPick==9||g_escUiPick==10)wcscpy_s(label,EscUiBackgroundLabel(n-(g_escUiPick==9?1:0)));
            else if(n==4)wcscpy_s(label,UiText(UiId::EscEdApplyParameters,L"应用这些参数"));
            else{const UiTextEntry fields[]={{UiId::MainUiCvarName,L"变量名"},{UiId::MainUiCvarMin,L"最小值"},{UiId::MainUiCvarMax,L"最大值"},{UiId::MainUiCvarStep,L"步进"}};swprintf_s(label,L"%s: %s",UiText(fields[n].id,fields[n].chinese),g_escUiCvarFields[n]);}
        }
        COLORREF ink=RGB(194,225,236);
        if(c.id>=1000&&c.id<1016){int n=c.id-1000+g_escUiPickPage*kEscPickerSize;
            if(g_escUiPick==3)ink=n==7?EscUiItemColor(b):EscUiTextColor(n);
            if((g_escUiPick==9&&n>=3)||(g_escUiPick==10&&n>=2))ink=EscUiTextColor(n-(g_escUiPick==9?3:2));
        }
        DrawButton(c,label,57+i,ink);
    }
    g_escType.Caption(77,ox+U(160),oy+U(940),U(1020),RGB(190,196,206),(g_escUiPick==12?UiText(UiId::EscArrangeHint,L"对齐/尺寸以当前项为基准；等间距保留两端位置，至少选三项。"):UiText(UiId::EscEdPickHint,L"直接点选；选择期间不会移动元素或执行游戏动作。")));
}

void EscUiFrame::DrawPresets(bool themed) const{
    if(themed)skesc::skin::PresetPanel({ox+U(420),oy+U(154),U(1060),U(798)});
    g_escType.Caption(98,ox+U(460),oy+U(176),U(980),RGB(238,240,245),UiText(UiId::EscCvarPresets,L"ConVar 预设"));
    for(int i=0;i<controlCount;++i){const auto& c=controls[i];if(c.id<2100||c.id>2111)continue;
        wchar_t label[192]{};const wchar_t* text=nullptr;COLORREF ink=RGB(194,225,236);int slot=94;
        if(c.id<2108){int n=c.id-2100;const auto& preset=skescpreset::bank.slots[n];
            swprintf_s(label,UiText(UiId::EscPresetTile,L"%d / %s / %d 项"),n+1,preset.name[0]?preset.name:UiText(UiId::EscPresetUnnamed,L"未命名"),preset.count);
            text=label;slot=85+n;if(n==g_escUiPresetSlot)ink=RGB(255,199,86);
        }else{slot=94+c.id-2108;
            if(c.id==2108)text=UiText(UiId::EscPresetExecute,L"执行所选预设");
            if(c.id==2109)text=UiText(UiId::EscPresetCapture,L"保存 / 覆盖所选槽：当前滑块值");
            if(c.id==2110)text=UiText(UiId::EscPresetRename,L"命名 ConVar 预设");
            if(c.id==2111)text=UiText(UiId::EscPresetClose,L"关闭预设页");
        }
        if(text)DrawButton(c,text,slot,ink);
    }
    g_escType.Caption(99,ox+U(460),oy+U(900),U(980),RGB(190,196,206),UiText(UiId::EscPresetHint,L"先选择槽位；保存当前布局全部滑块的实际值。预设不会自动执行。"));
}

void EscUiFrame::Draw(bool opening,int focused,bool dragging) const{
    SurfFillFlush();SurfDrawColorInvalidate();
    if(l.backdrop){SurfColor(0,0,0,l.backdrop*255/100);SurfFill(0,0,g_escUiWidth,g_escUiHeight);}
    const bool themed=skesc::skin::Begin(theme,canvas,{cx,cy,C(1920),C(1080)},editing,
        EscUiMotionEnabled(),opening,focused,g_escUiFlyout*skesc::kMaxItems+g_escUiFlyoutPage,hasResume);
    if(g_escUiFlyout>=0&&pages>1){
        wchar_t number[32]{};swprintf_s(number,L"%d / %d",g_escUiFlyoutPage+1,pages);
        SurfTextAt(g_escType.fonts[0],cx+C(1620),cy+C(970),RGB(210,224,235),number);
    }
    for(int n=0;n<count;++n)if(!g_escUiExtraPanel||editing||l.items[view[n]].action==skesc::kServerInfo)DrawItem(view[n],focused,themed);
    if(editing&&dragging&&g_escUiDrag>=0&&!g_escUiPick){SurfColor(147,197,253,180);
        if(g_escDrag.guideX>=0)SurfFill(cx+C(g_escDrag.guideX),cy,cx+C(g_escDrag.guideX)+1,cy+C(1080));
        if(g_escDrag.guideY>=0)SurfFill(cx,cy+C(g_escDrag.guideY),cx+C(1920),cy+C(g_escDrag.guideY)+1);
    }
    g_escUiTextDirty=false;
    if(!editing)DrawButton(controls[0],g_escUiDraftAvailable?UiText(UiId::EscEdResume,L"继续编辑草稿"):UiText(UiId::EscEdRoot,L"编辑 ESC 布局"),24);
    else{
        DrawProperties();
        if(g_escUiPick)DrawPicker();
    }
    if(!editing&&(g_escUiStatus==EscUiStatus::PinError||g_escUiStatus==EscUiStatus::PinDeferred))
        g_escType.Caption(78,ox+U(850),oy+U(112),U(940),RGB(255,199,86),EscUiStatusText());
    for(int i=0;i<controlCount;++i){const auto& c=controls[i];const wchar_t* label=nullptr;
        if(c.id==901)label=UiText(UiId::EscUiResume,L"继续游戏");
        else if(c.id==902)label=UiText(UiId::EscEdBackMenu,L"返回上一级");
        else if(c.id==903)label=UiText(UiId::EscEdHomepage,L"首页");
        else if(c.id==904)label=UiText(UiId::EscEdPrevious,L"上一页");
        else if(c.id==905)label=UiText(UiId::EscEdFollowing,L"下一页");
        if(label)DrawButton(c,label,30+i%18);
    }
    if(!editing&&g_escUiExtraPanel)DrawPresets(themed);
    if(!editing&&g_escUiExtraNotice[0]&&(LONG)(g_escUiExtraNoticeUntil-GetTickCount())>0)
        g_escType.Caption(93,ox+U(440),oy+U(1024),U(1040),RGB(255,199,86),g_escUiExtraNotice);
    SurfFillFlush();SurfDrawColorInvalidate();
}

void SkCmd_EscMenuUi(int* cmd) {
    const char* arg=CmdArg(cmd,1);
    if(!_stricmp(arg,"1"))g_escUiRequest.store(1,std::memory_order_release);
    else if(!_stricmp(arg,"0"))g_escUiRequest.store(2,std::memory_order_release);
    else if(!_stricmp(arg,"home"))g_escUiRequest.store(5,std::memory_order_release);
    else if(!_stricmp(arg,"native"))g_escUiRequest.store(3,std::memory_order_release);
    else if(!_stricmp(arg,"edit"))g_escUiRequest.store(4,std::memory_order_release);
    else if(!arg[0]||!_stricmp(arg,"status")){
        char line[256]{};snprintf(line,sizeof(line),"escmenu: enabled=%d home=%u owned=%d draw=%d native=%d fault=%d gate=%s",g_optEscMenuUi?1:0,g_escUiHome,g_escUiOwned?1:0,g_escUiDraw?1:0,g_escUiRoute==EscUiRoute::Native?1:0,g_escUiFault?1:0,g_escUiGate);ConEcho(line);
        snprintf(line,sizeof(line),"escmenu: home_paints_suppressed=%u native_faults=%u flyout_open=%d",g_escUiHomePaintSuppressed.load(),g_escUiNativeFaults.load(),EscUiNativeFlyoutObject()?1:0);ConEcho(line);
        snprintf(line,sizeof(line),"escmenu: server_sample_faults=%u preset_file_valid=%d",g_escUiServerFaults,skescpreset::readable?1:0);ConEcho(line);
    }else ConEcho("Usage: skeeto_escmenu 0|1|home|native|edit|status");
}
void SkCmd_EscMenuNative(int*){g_escUiRequest.store(3,std::memory_order_release);}
void SkCmd_EscMenuHome(int*){g_escUiRequest.store(5,std::memory_order_release);}
void SkCmd_EscMenuEdit(int*){g_escUiRequest.store(4,std::memory_order_release);}

void EscUiApplySetup(EscUiSetupAction action, int value) {
    if (action >= EscUiSetupAction::Accent && action <= EscUiSetupAction::BodyFont
        && (g_escUiIoBusy || !g_escUiWritable)) {
        g_escUiStatus = g_escUiIoBusy ? EscUiStatus::Busy : EscUiStatus::ReadError;
        return;
    }

    switch (action) {
    case EscUiSetupAction::Enabled:
        EscUiSetEnabled(!g_optEscMenuUi);
        break;
    case EscUiSetupAction::Theme:
        g_escUiDraftTheme = -1;
        EscUiSetTheme(value);
        break;
    case EscUiSetupAction::Accent:
        g_escUiLayout.accent = value;
        if (g_escUiDraftAvailable) g_escUiDraft.accent = g_escUiLayout.accent;
        EscUiLayoutChanged();
        break;
    case EscUiSetupAction::Backdrop:
        if (g_escUiLayout.backdrop == value) return;
        g_escUiLayout.backdrop = value;
        if (g_escUiDraftAvailable) g_escUiDraft.backdrop = g_escUiLayout.backdrop;
        EscUiLayoutChanged();
        break;
    case EscUiSetupAction::TitleFont:
    case EscUiSetupAction::BodyFont: {
        const bool title = action == EscUiSetupAction::TitleFont;
        int& px = title ? g_escUiLayout.titlePx : g_escUiLayout.bodyPx;
        if (px == value) return;
        px = value;
        for (int i = 0; i < g_escUiLayout.count; ++i) skesc::ClampItem(g_escUiLayout, i);
        if (g_escUiDraftAvailable) {
            (title ? g_escUiDraft.titlePx : g_escUiDraft.bodyPx) = px;
            for (int i = 0; i < g_escUiDraft.count; ++i) skesc::ClampItem(g_escUiDraft, i);
        }
        EscUiLayoutChanged();
        break;
    }
    case EscUiSetupAction::Edit:
        EscUiRequestEditor();
        break;
    case EscUiSetupAction::Show:
        EscUiShow(false);
        break;
    case EscUiSetupAction::Native:
        EscUiShow(true);
        break;
    default:
        break; // Animations and session pins use the numbered menu settings.
    }
}
