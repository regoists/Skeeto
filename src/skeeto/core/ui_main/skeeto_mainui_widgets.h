// Main-menu-only text and Steam friends components. Paint owns all state.
#pragma once
#include "shared/ui_ids/main.generated.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_interfaces.h"

#include "ui_main/skeeto_mainui_skin.h"
#include "ui_main/skeeto_mainui_widgets_friends_state.h"
#include <algorithm>

const wchar_t* MainUiElementText(int action) {
 static wchar_t version[32]{};if(!version[0])swprintf_s(version,L"v%s",SKEETO_VERSION_W);
 switch(action){
 case 930:return UiText(UiId::MainUiWelcome,L"Welcome to Skeeto");
 case 931:return UiText(UiId::MainUiWelcomeSub,L"Make L4D2 yours.");
 case 932:return L"SKEETO";case 933:return version;case 934:return L"Beyond Vanilla.";
 case 935:return UiText(UiId::MainUiNavigationHint,L"鼠标 / ↑↓ / Tab / Enter    ←→ 调节滑块    Esc 返回；快捷键在主菜单设置中自定义。");
 case 936:return UiText(UiId::MainUiElementNotice,L"状态提示");
 case 937:return UiText(UiId::MainUiElementFriends,L"正在玩 L4D2 的好友");
 case 938:return UiText(UiId::MainUiElementAccentLine,L"标识色条");
 }return L"";
}
bool MainUiElementVisible(int action){
 if(action==930||action==931)return !g_mainUiAppliedLayout.hideDecor&&g_mainUiFlyout<0;
 if(action==932)return g_mainUiShowLogo;if(action==933)return g_mainUiShowVersion;
 if(action==934)return g_mainUiShowGameName;if(action==935)return g_mainUiShowHints;
 if(action==936)return g_mainUiNotice!=0;if(action==938)return g_mainUiShowAccentLine;return g_mainUiFlyout<0;
}
// Fixed two-pixel buckets, at most 91 handles; never allocate by frame/element.
unsigned long MainUiElementFont(int px){
 static unsigned long fonts[91]{};static bool tried[91]{},valid[91]{};static int epoch=0;
 if(px<12)px=12;if(px>192)px=192;px=(px+1)&~1;int slot=(px-12)/2;
 if(epoch!=g_sktFontEpoch){memset(tried,0,sizeof(tried));memset(valid,0,sizeof(valid));epoch=g_sktFontEpoch;}
 if(!tried[slot]){tried[slot]=true;
  if(!fonts[slot]){fonts[slot]=SurfMakeGameFontRaw(px,500,kFontFlagAntiAlias|kFontFlagDropShadow);valid[slot]=fonts[slot]!=0;}
  else {using Fn=bool(__thiscall*)(void*,unsigned long,const char*,int,int,int,int,int,int,int);auto glyph=(Fn)VGet(g_surf,kVmtSurfSetFontGlyphSet);
   if(glyph&&IsExec((void*)glyph)){__try{valid[slot]=SurfApplyGlyphFace(g_surf,glyph,fonts[slot],px,500,kFontFlagAntiAlias|kFontFlagDropShadow);}__except(EXCEPTION_EXECUTE_HANDLER){valid[slot]=false;}}
  }
 }return valid[slot]?fonts[slot]:g_mainUiFonts[2];
}
int MainUiElementPixels(const MainUiLayoutSlot& b,float scale){int base=b.font>=1008&&b.font<=1096?b.font-1000:b.font==0?14:b.font==2?30:22;return (int)(base*(g_mainUiTextAutoScale?scale:1.f)+.5f);}
void MainUiDrawElement(const MainUiLayoutSlot& b,int x,int y,int w,int h){
 float scale=(g_mainUiSw-48.f)/1040.f;float v=(g_mainUiSh-48.f)/600.f;if(v<scale)scale=v;
 const bool themed=skmain::Active()&&!b.paramText[0]&&!b.text[0]&&b.color<0x1000000;
 if(themed&&b.action==932&&b.font==1044&&skmain::Masthead({x,y,w,h},b.opacity<0?255:b.opacity*255/100))return;
 int px=MainUiElementPixels(b,scale);if(px>h)px=h;
 unsigned long font=themed&&b.action==930&&b.font==1030&&g_mainUiFontPx[3]<=h+1?g_mainUiFonts[3]:MainUiElementFont(px);
 const wchar_t* text=b.paramText[0]?b.paramText:b.text[0]?b.text:MainUiElementText(b.action);
 if(b.action==936&&!b.paramText[0]&&!b.text[0])text=g_mainUiNotice==5?UiText(UiId::MainUiHubIoError,L"文件读取、写入或打开失败；请检查路径、文件与权限。"):g_mainUiNotice==3?UiText(UiId::MainUiHubBusy,L"任务队列忙；请稍后重试。"):g_mainUiNotice==4?UiText(UiId::MainUiProfileApplied,L"主菜单方案已应用。"):g_mainUiNotice==2?UiText(UiId::MainUiEditorInvalid,L"内容无效或超长；请检查动作参数或主菜单方案格式。"):MainUiFailureHint();
 COLORREF ink=MainUiSlotColor(b.color);
 if(themed&&b.action==931)ink=skmain::Accent();
 MainUiText(font,x,y,ink,text,w);
}
void MainUiDrawAccentLine(const MainUiLayoutSlot& b,int x,int y,int w,int h){
 if(w<1||h<1)return;COLORREF c=MainUiSlotColor(b.color);int alpha=b.opacity<0?255:MulDiv(255,b.opacity,100);if(alpha<=0)return;
 SurfColor(GetRValue(c),GetGValue(c),GetBValue(c),alpha);SurfFill(x,y,x+w,y+h);
}

static int g_mainUiFriendPages[600 + kMainUiLayoutMax]{};
static constexpr int kFriendActionBase = 10000;
static constexpr int kFriendActionsPerSlot = 32;
static constexpr int kFriendHeader = 30;
static constexpr int kFriendMore = 31;

static bool MainUiIsFriendAction(int action) {
	return action >= kFriendActionBase && action < 50000;
}

static void MainUiFriendsNext(int id) {
	if (id < 0 || id >= (int)_countof(g_mainUiFriendPages)) return;
	g_mainUiFriendPages[id] = (g_mainUiFriendPages[id] + 1) % MainUiFriendsView::kRows;
}

static bool MainUiFriendHitAllowed(int action) {
	if (g_mainUiPanel != 0 || g_mainUiFlyout >= 0) return false;
	const int id = (action - kFriendActionBase) / kFriendActionsPerSlot;
	const int row = (action - kFriendActionBase) % kFriendActionsPerSlot;
	if (row >= g_mainUiFriends.count && row != kFriendHeader && row != kFriendMore) return false;
	for (int i = 0; i < g_mainUiAppliedLayout.count; ++i) {
		const auto& slot = g_mainUiAppliedLayout.slots[i];
		if (slot.id == id && slot.action == 937 && slot.visible && slot.parent < 0) return true;
	}
	return false;
}

void MainUiDrawFriends(const MainUiLayoutSlot& b, int x, int y, int w, int h, bool registration) {
	if (w < 1 || h < 12) return;
	if (!registration && !g_mainUiUnderlay && g_mainUiInputReady && !MainUiIsFriendAction(g_mainUiPressed))
		MainUiFriendsSample();
	const auto& friends = g_mainUiFriends;
	const float scale = (std::min)((g_mainUiSw - 48.f) / 1040.f, (g_mainUiSh - 48.f) / 600.f);
	const int px = std::clamp(MainUiElementPixels(b, scale), 12, (std::min)(h, 192));
	const int fontPx = (px + 1) & ~1;
	const int rowH = fontPx + 8;
	const int titleH = (std::min)(fontPx + 6, h);
	const unsigned long font = registration ? 0 : MainUiElementFont(fontPx);
	const int rows = (std::min)((h - titleH) / rowH, (std::min)(6, friends.count));
	const int pages = rows ? (friends.count + rows - 1) / rows : 1;
	const int first = (g_mainUiFriendPages[b.id] % pages) * rows;
	const int actionBase = kFriendActionBase + b.id * kFriendActionsPerSlot;
	const int arrowW = pages > 1 ? (std::min)(fontPx + 6, w) : 0;
	if (registration) {
		if (g_mainUiButtonCount < kMainUiHitMax && w > arrowW)
			g_mainUiButtons[g_mainUiButtonCount++] = {x, y, x + w - arrowW, y + titleH, actionBase + kFriendHeader};
		if (pages > 1 && g_mainUiButtonCount < kMainUiHitMax)
			g_mainUiButtons[g_mainUiButtonCount++] = {x + w - arrowW, y, x + w, y + titleH, actionBase + kFriendMore};
		for (int i = 0; i < rows && first + i < friends.count && g_mainUiButtonCount < kMainUiHitMax; ++i) {
			const int top = y + titleH + i * rowH;
			g_mainUiButtons[g_mainUiButtonCount++] = {x, top, x + w, top + rowH, actionBase + first + i};
		}
		return;
	}

	const bool themed = skmain::Active();
	const int inset = themed ? (std::min)(w / 8, int(10 * scale + .5f)) : 0;
	if (themed && b.opacity != 0) skmain::Panel({x, y, w, h});
	const COLORREF heading = themed && b.color == 6 ? skmain::Accent() : MainUiSlotColor(b.color);
	static wchar_t title[128]{};
	const wchar_t* label = b.paramText[0] ? b.paramText : b.text[0] ? b.text : MainUiElementText(937);
	_snwprintf_s(title, _countof(title), _TRUNCATE, L"%s: %d", label, friends.total);
	MainUiText(font, x + inset, y + inset / 3, heading, title, w - 2 * inset - arrowW,
		friends.revision + g_mainUiTextRevision);
	if (!rows && h >= titleH + fontPx) {
		const wchar_t* status = friends.available ? UiText(UiId::MainUiFriendsEmpty, L"暂无好友正在玩 L4D2")
			: UiText(UiId::MainUiFriendsUnavailable, L"Steam 好友状态暂不可用");
		MainUiText(font, x + inset, y + titleH, RGB(180, 188, 197), status, w - 2 * inset);
	}
	if (pages > 1) MainUiText(font, x + w - arrowW, y, MainUiSlotColor(b.color), L">", arrowW);
	const int ax = x + inset;
	const int avatar = (std::min)(rowH - 4, w / 3);
	for (int i = 0; i < rows && first + i < friends.count; ++i) {
		const int at = first + i;
		const int top = y + titleH + i * rowH;
		const int texture = MainUiFriendAvatar(at);
		if (texture >= 0) {
			SurfColor(255, 255, 255, 255);
			SurfDrawTextured(ax, top, ax + avatar, top + avatar, texture);
		} else {
			SurfColor(75, 85, 98, 180);
			SurfFill(ax, top, ax + avatar, top + avatar);
		}
		const COLORREF ink = g_mainUiFocus == actionBase + at ? MainUiSlotColor(b.color) : RGB(225, 235, 239);
		MainUiText(font, ax + avatar + 4, top + 2, ink, friends.names[at], w - avatar - 4 - 2 * inset, friends.revision);
	}
}
