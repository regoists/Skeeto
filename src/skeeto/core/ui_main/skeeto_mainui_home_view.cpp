#include "ui_main/skeeto_mainui_home_view.h"
#include "ui_main/skeeto_mainui_hits.h"
#include "ui_main/skeeto_mainui_skin.h"

#include "platform/skeeto_background.h"
#include "ui_main/skeeto_mainui_paint_state.h"
#include "ui_main/skeeto_mainui_shell_state.h"
#include "ui_main/skeeto_mainui_editor.h"
#include "ui_main/skeeto_mainui_preferences.h"
#include "ui_main/skeeto_mainui_editor_host.h"
#include "ui_main/skeeto_mainui_layout.h"
#include "ui_main/skeeto_mainui_slot_paint.h"
#include "ui_main/skeeto_mainui_sliders.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "shared/ui_ids/main.generated.h"

#include <algorithm>
#include <cwchar>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
struct TextFit {
	const wchar_t* source;
	unsigned long font, face;
	int width, drawnWidth, dy;
	bool compact;
	unsigned short generation;
	unsigned contentVersion;
	wchar_t text[192];
};
TextFit s_fits[kMainUiLayoutMax * 3]{};
unsigned s_nextFit;
unsigned short s_fitGeneration = 1;
}

void MainUiInvalidateTextFits() {
	// Old generations are empty probe slots. Clear storage only before reuse
	// of the first generation. The tag fits in the existing Win32 padding.
	s_nextFit = 0;
	if (!++s_fitGeneration) {
		memset(s_fits, 0, sizeof(s_fits));
		s_fitGeneration = 1;
	}
}

// Localized labels and versioned editor values, fitted once per content change.
// Fixed cache, bounded binary search, no allocation or recurring measurement.
void MainUiText(unsigned long font, int x, int y, COLORREF color, const wchar_t* text, int width, unsigned contentVersion, int* drawnWidth) {
	if(drawnWidth)*drawnWidth=0;
	if (!text || !text[0] || width <= 0) return;
	const bool compact=(font==g_mainUiFonts[1]||font==g_mainUiFonts[3]) && skmain::Active() && !MainUiEditorActive();
	static int epoch = 0;
	static unsigned layout = 0;
	static bool english = false;
	const bool language = g_uiEnglish.load(std::memory_order_relaxed);
	if (epoch != g_sktFontEpoch || layout != g_mainUiAppliedLayout.revision || english != language) {
		MainUiInvalidateTextFits();
		epoch = g_sktFontEpoch;
		layout = g_mainUiAppliedLayout.revision;
		english = language;
	}
	TextFit* changed = nullptr;
	// Fixed open-addressed lookup; no allocations, the same cache capacity and
	// invalidation rules. Warm draws no longer walk every preceding text label.
	unsigned hash=(unsigned)(uintptr_t)text ^ (unsigned)font*0x9e3779b9u ^ (unsigned)width*0x85ebca6bu;
	hash^=hash>>16;hash*=0x7feb352du;hash^=hash>>15;
	const unsigned start=hash%(kMainUiLayoutMax*3);
	for(unsigned probe=0;probe<kMainUiLayoutMax*3;++probe){
		auto& item=s_fits[(start+probe)%(kMainUiLayoutMax*3)];
		if(item.generation != s_fitGeneration){changed=&item;break;}
		if (item.source == text && item.font == font && item.width == width && item.compact==compact) {
			if(item.contentVersion==contentVersion){if(drawnWidth)*drawnWidth=item.drawnWidth;SurfTextAt(item.face,x,y+item.dy,color,item.text); return;}
			changed=&item;break;
		}
	}
	auto& item = changed?*changed:s_fits[s_nextFit++ % (kMainUiLayoutMax*3)];
	item.generation = s_fitGeneration;
	item.source = text; item.font = font; item.width = width; item.contentVersion=contentVersion;
	wcsncpy_s(item.text,text,_TRUNCATE);
	item.compact=compact;
	item.dy=0;
	item.drawnWidth=SurfTextWFont(font,item.text);
	if (compact && item.drawnWidth>width) {
		// A long stock label can use the smaller existing widget faces.
		// Reserve ellipsis for strings that still overflow at body size.
		const int tall=g_mainUiFontPx[font==g_mainUiFonts[3]?3:1];
		int px=(std::max)(g_mainUiFontPx[2],(tall*width/item.drawnWidth)&~1);
		font=MainUiElementFont(px);
		item.dy=(tall-px)/2;
		item.drawnWidth=SurfTextWFont(font,item.text);
	}
	item.face=font;
	if (item.drawnWidth > width) {
		int lo = 0, hi = (int)wcslen(item.text);
		wchar_t trial[192]{};
		// Reserve one position for the ellipsis and one for the terminator.
		if (hi > 190) hi = 190;
		while (lo < hi) {
			const int n = (lo + hi + 1) / 2;
			wmemcpy(trial,item.text,n); trial[n] = 0x2026; trial[n+1] = 0;
			if (SurfTextWFont(font,trial) <= width) lo = n; else hi = n - 1;
		}
		if(lo && IS_HIGH_SURROGATE(item.text[lo-1])) --lo;
		item.text[lo] = 0x2026; item.text[lo+1] = 0;
		item.drawnWidth=SurfTextWFont(font,item.text);
		if (item.drawnWidth > width) {item.text[0] = 0;item.drawnWidth=0;}
	}
	if(drawnWidth)*drawnWidth=item.drawnWidth;
	SurfTextAt(item.face,x,y+item.dy,color,item.text);
}

const wchar_t* MainUiSlotTitle(const MainUiLayoutSlot& b){
 if(b.id==0&&b.action==916&&!b.text[0])return UiText(UiId::MainUiCreateLobby,L"快速创建大厅");
 if(b.action>=930&&b.action<=937&&b.paramText[0])return b.paramText;
 if(b.text[0])return b.text;
 if(b.action==928){const auto state=SkeetoBackgroundGetPlayback();return !state.available?UiText(UiId::MainUiPlaybackUnavailable,L"MP4 不可用"):state.paused?UiText(UiId::MainUiPlaybackResume,L"继续"):UiText(UiId::MainUiPlaybackPause,L"暂停");}
 if(MainUiIsElement(b.action))return MainUiElementText(b.action);
 if(b.action==218)return UiText(UiId::MainUiExportButton,L"导出主菜单");
 if(b.action==219)return UiText(UiId::MainUiImportButton,L"导入主菜单");
 if(b.action==211)return UiText(UiId::MainUiHudProfiles,L"主菜单方案");
 if(b.id==644&&b.action==904)return UiText(UiId::SkeetoDeveloper,L"Skeeto开发者");
if(b.id==645&&b.action==904)return UiText(UiId::SkeetoOpenSource,L"skeeto开源仓库");
 if(b.id==620&&b.action==903)return UiText(UiId::MainUiRelated,L"Skeeto 相关");
 if(b.id==636&&b.action==905)return UiText(UiId::MainUiAutoexec,L"打开 autoexec.cfg");
 if(b.id==637&&b.action==906)return UiText(UiId::MainUiWorkshopL4d2,L"创意工坊");
 if(b.id==217&&b.action==903)return UiText(UiId::MainUiFavoritesTab,L"收藏服务器");
 if(b.id==621&&b.action==903)return UiText(UiId::MainUiWebPresets,L"常用网页");
 if(b.id==622&&b.action==901)return UiText(UiId::MainUiMapSample,L"地图入口：死亡中心");
 if(b.id==632&&b.action==906)return UiText(UiId::MainUiAssetsSample,L"预设素材包");
 if(b.id==634&&b.action==905)return UiText(UiId::MainUiProfileFolderSample,L"主菜单方案目录");
 if(b.id==635&&b.action==905)return UiText(UiId::MainUiFolderSample,L"打开 cfg 文件夹");
 if(b.action==904){switch(b.id){case 640:return UiText(UiId::MainUiWebSoda,L"汽水查服网页");case 641:return UiText(UiId::MainUiWebMaps,L"三方图下载");case 642:return UiText(UiId::MainUiWebSherlock,L"夏洛克查服网页");case 643:return UiText(UiId::MainUiWebCat,L"猫服查服网页");}}
 return MainUiActionTitle(b.action);
}
COLORREF MainUiSlotColor(int preset) {
	static const COLORREF colors[]={RGB(255,199,86),RGB(105,222,235),RGB(137,224,175),RGB(223,164,245),RGB(255,153,125),RGB(238,240,245),RGB(150,225,210),RGB(145,195,255),RGB(255,145,150),RGB(255,184,125),RGB(190,201,215),RGB(215,229,145)};
	return preset>=0x1000000&&preset<=0x1ffffff?(COLORREF)(preset&0xffffff):preset>=0&&preset<12?colors[preset]:MainUiAccentColor();
}
MainUiLayoutSlot* MainUiLayoutFind(int id) {
	for(int i=0;i<g_mainUiAppliedLayout.count;++i)if(g_mainUiAppliedLayout.slots[i].id==id)return &g_mainUiAppliedLayout.slots[i];
	return nullptr;
}
static const MainUiLayoutSlot* MainUiSliderSlot(int action, int type) {
	if (MainUiEditorActive() || g_mainUiPanel != 0) return nullptr;
	if (g_mainUiFlyout == 12 && action >= kMainUiCustomItemAction &&
	    action < kMainUiCustomItemAction + kMainUiCustomItemMax) {
		const int row = action - kMainUiCustomItemAction;
		if (row >= g_mainUiCustomPage.count) return nullptr;
		const auto& slot = g_mainUiAppliedLayout.slots[g_mainUiCustomPage.rows[row]];
		return slot.action == type ? &slot : nullptr;
	}
	const auto* slot = MainUiLayoutFind(action);
	return slot && slot->visible && slot->parent < 0 && slot->action == type ? slot : nullptr;
}

bool MainUiCustomSlider(int action) { return MainUiSliderSlot(action, 910) != nullptr; }
bool MainUiPlaybackSlider(int action) {
	if (g_mainUiPanel == 1) return action == 929 && !MainUiEditorActive();
	return MainUiSliderSlot(action, 929) != nullptr;
}
void MainUiPlaybackStep(int action, int direction) {
	if (!MainUiPlaybackSlider(action)) return;
	const auto state = SkeetoBackgroundGetPlayback();
	if (state.seekable) SkeetoBackgroundSeek(state.position + direction * 50000000LL);
}
void MainUiCustomSliderSet(int action, float fraction, int direction, bool throttled, bool final) {
	if (const auto* b = MainUiSliderSlot(action, 910))
		MainUiSetCvarSlider(*b, fraction, direction, throttled, final);
}
int MainUiSlotHeight(int action, int height, int bodyFontPx, bool titleOverride) {
	const int minimum = bodyFontPx + 16;
	if ((action == 910 || action == 929) && !titleOverride && height < minimum)
		return minimum;
	return height;
}

void MainUiDrawSlot(const MainUiLayoutSlot& b,int x,int y,int w,int h,MainUiHitList* registration,int hoverId,int inputId,const wchar_t* titleOverride,unsigned titleVersion) {
	const int id=inputId<0?b.id:inputId;
	h = MainUiSlotHeight(b.action, h, g_mainUiFontPx[2], titleOverride != nullptr);
	if (registration) {
		registration->Add(x, y, x+w, y+h, id);
		return;
	}
	const MainUiSlotPaintState paint{g_mainUiFonts, g_mainUiFontPx, g_mainUiUnderlay, g_mainUiMouseMode,
		g_mainUiFocus, g_mainUiPressed, g_mainUiBackdrop};
	MainUiPaintSlot(b, paint, id, x, y, w, h, hoverId, titleOverride, titleVersion);
}
void MainUiDrawLayout(MainUiHitList* registration) {
    // Any open flyout owns the screen. Home buttons stay out of both pixels and hits.
    if(g_mainUiFlyout>=0)return;
	float s=(g_mainUiSw-48.f)/1040.f;float v=(g_mainUiSh-48.f)/600.f;if(v<s)s=v;
	auto U=[=](int n){return(int)(n*s+.5f);};int ox=(g_mainUiSw-U(1040))/2,oy=(g_mainUiSh-U(600))/2;
	int mx=0,my=0,hover=-1;
	if(!registration&&g_mainUiMouseMode&&!g_mainUiUnderlay.load(std::memory_order_relaxed)&&MainUiMouse(&mx,&my))hover=MainUiHit(mx,my);
	MainUiWelcome welcome{};
	if(!registration&&skmain::Active()&&MainUiElementVisible(930)){
		welcome=MainUiWelcomeArea(g_mainUiAppliedLayout.slots,g_mainUiAppliedLayout.count);
		if(!MainUiElementVisible(934))welcome.signature=nullptr;
		if(welcome.w)skmain::Banner({ox+int(std::lround(welcome.x*s)),oy+U(welcome.y),U(welcome.w),U(welcome.h)});
	}
	for(int i=0;i<g_mainUiAppliedLayout.count;++i) {
		const auto& b=g_mainUiAppliedLayout.slots[i];if(!b.visible||b.parent>=0)continue;
		if(MainUiIsElement(b.action)){
			if(!MainUiElementVisible(b.action))continue;
			const bool title=welcome.InsetTitle(b);
			const int x=ox+U(b.x+(title?12:0)),y=oy+U(b.y-(title?16:0));
			if(b.action==937)MainUiDrawFriends(b,x,y,U(b.w),U(b.h),registration);
			else if(!registration){
				if(MainUiIsAccentLine(b.action))MainUiDrawAccentLine(b,x,y,U(b.w),U(b.h));
				else MainUiDrawElement(b,x,y,U(welcome.TextWidth(b)),U(b.h));
			}
			continue;
		}
		MainUiDrawSlot(b,ox+U(b.x),oy+U(b.y),U(b.w),U(b.h),registration,hover);
	}
}

void MainUiDrawCustomFlyout(MainUiHitList* registration) {
	const auto& page = g_mainUiCustomPage;
	const auto* menu = MainUiLayoutFind(page.menu);
	if (!menu || menu->action != 903) return;
	const auto& grid = page.grid;
	float s = (g_mainUiSw - 48.f) / 1040.f;
	float v = (g_mainUiSh - 48.f) / 600.f;
	if (v < s) s = v;
	auto U = [=](int n) { return (int)(n * s + .5f); };
	int ox = (g_mainUiSw - U(1040)) / 2, oy = (g_mainUiSh - U(600)) / 2;
	const bool servers = grid.Servers();
	// Server lists reuse the raised wide 2-column chrome from skeeto_mainui_hub.h (16/1008, list 140, footer 510, 11x2=22).
	int x = ox + U(grid.Left()), y = oy + U(servers ? 24 : grid.Top()), hover = -1, mx = 0, my = 0;
	COLORREF accent = MainUiAccentColor();
	if (!registration) {
		if (!g_mainUiUnderlay && MainUiMouse(&mx, &my)) hover = MainUiHit(mx, my);
		COLORREF backdrop = MainUiBackdropColor(MainUiSlotColor(menu->color));
		SurfColor(GetRValue(backdrop), GetGValue(backdrop), GetBValue(backdrop),
		          MulDiv(245, g_mainUiBackdrop, 100));
		SurfFill(x, y, x + U(servers ? 1008 : 728), oy + U(servers ? 560 : 558));
		if (skmain::Active())
			skmain::Panel({x, y, U(servers ? 1008 : 728), oy + U(servers ? 560 : 558) - y});
		else {
			SurfColor(GetRValue(accent), GetGValue(accent), GetBValue(accent), 255);
			SurfFill(x, y, x + U(3), oy + U(servers ? 560 : 558));
		}
		MainUiText(g_mainUiFonts[1], x + U(18), oy + U(servers ? 40 : 136), accent, MainUiSlotTitle(*menu),
		           U(servers ? 984 : 692));
		if (!page.count)
			MainUiText(g_mainUiFonts[2], x + U(18), oy + U(servers ? 140 : 192), RGB(180, 188, 197),
			           UiText(UiId::MainUiCustomEmpty, L"暂无子项；进入编辑模式后新增按钮。"),
			           U(servers ? 984 : 692));
	}
	const int rowTop = oy + U(grid.Top());
	for (int i = 0; i < page.count; ++i) {
		const auto& b = g_mainUiAppliedLayout.slots[page.rows[i]];
		const auto cell = grid.At(i, b);
		MainUiDrawSlot(b, x + U(cell.x), rowTop + U(cell.y), U(cell.w), U(cell.h), registration, hover,
		               kMainUiCustomItemAction + i);
	}
	if (servers) {
		const int fy = oy + U(510), btnW = 234, btnGap = 16;
		int bx = x + U(12);
		MainUiLayoutSlot chrome = MainUiLayoutBlank();
		chrome.font = 0;
		chrome.id = 320;
		MainUiDrawSlot(chrome, bx, fy, U(btnW), U(32), registration, hover, -1,
		               UiText(g_optMainUiServerQuery ? UiId::MainUiQueryOn : UiId::MainUiQueryOff,
		                      g_optMainUiServerQuery ? L"状态查询：开" : L"状态查询：关"));
		bx += U(btnW + btnGap);
		chrome.id = 321;
		MainUiDrawSlot(chrome, bx, fy, U(btnW), U(32), registration, hover, -1,
		               UiText(UiId::MainUiAddServer, L"添加服务器"));
		bx += U(btnW + btnGap);
		chrome.id = 318;
		MainUiDrawSlot(chrome, bx, fy, U(btnW), U(32), registration, hover, -1,
		               UiText(UiId::MainUiCustomBack, L"返回上级"));
		if (page.paged) {
			bx += U(btnW + btnGap);
			chrome.id = 319;
			MainUiDrawSlot(chrome, bx, fy, U(btnW), U(32), registration, hover, -1,
			               UiText(UiId::MainUiCustomNext, L"下一页"));
		}
	} else {
		MainUiLayoutSlot back = MainUiLayoutBlank();
		back.id = 318;
		back.font = 0;
		MainUiDrawSlot(back, x + U(18), oy + U(514), U(316), U(32), registration, hover, -1,
		               UiText(UiId::MainUiCustomBack, L"返回上级"));
		if (page.paged) {
			back.id = 319;
			MainUiDrawSlot(back, x + U(380), oy + U(514), U(330), U(32), registration, hover, -1,
			               UiText(UiId::MainUiCustomNext, L"下一页"));
		}
	}
}
