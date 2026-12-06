#pragma once

// 击杀反馈 · 自由组合（picker）：沿用旧 2.2.23-1 的独立素材浏览/搜索/独立配音选择。
// 仅复用现有菜单/Paint 与有界 catalog，调用方持有文本输入 ticket，不新增窗口或常驻资源。
#include <atomic>
#include <algorithm>
#include <initializer_list>
#include <Windows.h>
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "shared/skeeto_ui_text.h"
#include "bus/skeeto_proxy_bridge.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "platform/skeeto_style.h"
#include "clientux/combat/skeeto_throw_notice.h"
#include "menu/shell/skeeto_menu_shell_externs.h"

// 四个角色：CI 图标 / CI 配音 / SI 图标 / SI 配音。
extern int g_feedbackPickerRole;
extern int g_feedbackPickerItems[kDlcMaxStyles + 2];
extern int g_feedbackPickerCount;
extern unsigned g_feedbackPickerGeneration;
extern wchar_t g_feedbackPickerQuery[65];
extern std::atomic_uint g_feedbackPickerText;
extern std::atomic_int g_feedbackPickerPreview;

// 每帧驱动：catalog 变更时重建列表、处理文本输入结果。
void FeedbackPickerPump();
// 数字键直接选择（0 键返回命中反馈页）。
void FeedbackPickerDigit(int digit);
// 方向键/F/C/V/T/I/O 等非数字键。命中返回 true。
bool FeedbackPickerKey(DWORD vk);
bool FeedbackPickerAdjust(int dir);
// 预览/试听的有界驱动。
void FeedbackPickerPreviewPump();

// --- 内部 helper（定义在 .cpp），Paint 模板需要可见 ---
const char* FeedbackPickerChannel();
bool FeedbackPickerVoice();
bool FeedbackPickerHasVisual(const DlcStyle& st);
bool FeedbackPickerHasVoice(const DlcStyle& st);
const char* FeedbackPickerThumbnail(const DlcStyle& st);
bool FeedbackPickerMatches(const wchar_t* text);
void FeedbackPickerCollect();
bool FeedbackPickerEditing();
int FeedbackPickerPageCount();
// 当前角色下已加载可用的素材数量（不含 off/follow 占位项）。
int FeedbackPickerAvailableCount();
const char* FeedbackPickerSelected();
const char* FeedbackPickerId(int item);
const wchar_t* FeedbackPickerName(int item, wchar_t* buffer, int capacity);
void FeedbackPickerCancelInput();
bool FeedbackPickerOwnsFocus(HWND window);

template <class Line, class Rule, class Footer, class Pages>
bool FeedbackPickerPaint(Line line, Rule rule, Footer footer, Pages pages,
	COLORREF title, COLORREF section, COLORREF text, COLORREF accent, COLORREF adjust) {
	if (g_menuPage != kMenuPageFeedbackPicker) return false;
	const wchar_t* roles[] = {
		UiText(UiId::FeedbackPickerCiVisual, L"普感图标"), UiText(UiId::FeedbackPickerCiVoice, L"普感击杀配音"),
		UiText(UiId::FeedbackPickerSiVisual, L"特感图标"), UiText(UiId::FeedbackPickerSiVoice, L"特感击杀配音") };
	wchar_t label[192]{};
	line(10, title, UiText(UiId::FeedbackPickerTitle, L"击杀反馈 · 自由组合")); rule();
	int y = 44, height = MenuDesignLineH();
	struct Shortcut { const wchar_t* key; const wchar_t* description; };
	auto shortcuts = [&](COLORREF body, std::initializer_list<Shortcut> items) {
		MenuNoteBottom(y + height);
		int x = 14;
		for (const auto& item : items) {
			if (!g_menuLayoutDry) SurfText(MenuSx(x), MenuSy(y), adjust, item.key);
			x += MenuTextDesignW(item.key) + 6;
			if (!g_menuLayoutDry) SurfText(MenuSx(x), MenuSy(y), body, item.description);
			x += MenuTextDesignW(item.description);
			g_menuContentRight = (std::max)(g_menuContentRight, x);
			x += 16;
		}
		y += height;
	};
	swprintf_s(label, UiText(UiId::FeedbackPickerRole, L"切换类别：%s"), roles[g_feedbackPickerRole]);
	shortcuts(section, {{L"[↑ / ↓]", label}});
	// 独立页码 + 当前角色已加载可用素材数量。
	const int pageTotal = FeedbackPickerPageCount();
	const int available = FeedbackPickerAvailableCount();
	if (FeedbackPickerVoice()) {
		swprintf_s(label, UiText(UiId::FeedbackPickerVoicePageInfo, L"第 %d/%d 页    已加载可用语音 %d 个"),
			g_menuSub + 1, pageTotal, available);
	} else {
		swprintf_s(label, UiText(UiId::FeedbackPickerVisualPageInfo, L"第 %d/%d 页    已加载可用图标 %d 个"),
			g_menuSub + 1, pageTotal, available);
	}
	line(y, text, label); y += height;
	const bool si = g_feedbackPickerRole >= 2;
	const char* visualSource = si && g_optSiVisual ? "si" : "ci";
	const char* voiceSource = si && g_optSiSound ? "si" : "ci";
	const char* voiceId = DlcGetSoundSelected(voiceSource);
	if (!_stricmp(voiceId, "follow")) voiceId = DlcGetSelected(voiceSource);
	for (int part = 0; part < 2; ++part) {
		const char* id = part ? voiceId : DlcGetSelected(visualSource);
		const DlcStyle* choice = (si && !_stricmp(DlcGetSelected("si"), "off")) ? nullptr : DlcFindStyle(id);
		if (part && choice && _stricmp(choice->channel, voiceSource)) choice = nullptr;
		if (si && !_stricmp(DlcGetSelected("si"), "off")) id = "off";
		wchar_t name[96]{};
		if (choice && part && !FeedbackPickerHasVoice(*choice)) wcsncpy_s(name, UiText(UiId::FeedbackPickerNoVoice, L"未选择配音"), _TRUNCATE);
		else if (choice) MultiByteToWideChar(CP_UTF8, 0, choice->name, -1, name, _countof(name));
		else wcsncpy_s(name, id[0] && _stricmp(id, "off") ? UiText(UiId::FeedbackPickerMissing, L"未加载") : UiText(UiId::FeedbackPickerOff, L"关闭"), _TRUNCATE);
		swprintf_s(label, part ? UiText(UiId::FeedbackPickerCurrentVoice, L"当前配音：%s") : UiText(UiId::FeedbackPickerCurrentVisual, L"当前图标：%s"), name);
		line(y, text, label); y += height;
	}
	shortcuts(text, {
		{L"[1-9]", UiText(UiId::FeedbackPickerSelectKey, L"选择")},
		{L"[V]", UiText(UiId::FeedbackPickerPreviewKey, L"预览 / 试听")},
		{L"[F]", UiText(UiId::FeedbackPickerSearchKey, L"搜索")},
		{L"[C]", UiText(UiId::FeedbackPickerClearKey, L"清空搜索")}});
	const auto on = UiText(UiId::Text_10ffed01, L"【开】"), off = UiText(UiId::Text_d50b7932, L"【关】");
	wchar_t sound[64]{};
	swprintf_s(label, UiText(UiId::FeedbackPickerIconToggle, L"图标：%s"), g_optIcon ? on : off);
	swprintf_s(sound, UiText(UiId::FeedbackPickerSoundToggle, L"音效：%s"), g_optSound ? on : off);
	shortcuts(text, {{L"[I]", label}, {L"[O]", sound}});
	swprintf_s(label, UiText(UiId::FeedbackPickerThrows, L"投掷喊话：%s"),
		g_optCfThrowVoice ? (g_cfThrowVoiceReady.load(std::memory_order_relaxed) ? on
			: UiText(UiId::FeedbackPickerMissingThrows, L"未就绪")) : off);
	shortcuts(text, {{L"[T]", label}});
	swprintf_s(label, UiText(UiId::FeedbackPickerVolume, L"音量：%d%%"), g_optSfxVol);
	shortcuts(text, {{L"[- / +]", label}});
	if (g_feedbackPickerQuery[0]) { swprintf_s(label, UiText(UiId::FeedbackPickerQuery, L"搜索：%s"), g_feedbackPickerQuery); line(y, text, label); y += height; }
	const char* selected = FeedbackPickerSelected();
	for (int row = 0; row < 9 && g_menuSub * 9 + row < g_feedbackPickerCount; ++row) {
		const int item = g_feedbackPickerItems[g_menuSub * 9 + row];
		wchar_t name[96]{};
		const bool current = !_stricmp(selected[0] ? selected : "off", FeedbackPickerId(item));
		swprintf_s(label, L"[%d] %s%s", row + 1, current ? L"> " : L"", FeedbackPickerName(item, name, _countof(name)));
		if (!FeedbackPickerVoice() && item >= 0) {
			const int h = height - 4, iconX = 56, nameX = iconX + 2 * h + 8;
			wchar_t prefix[16]{}; swprintf_s(prefix, L"[%d]", row + 1);
			wchar_t entry[112]{}; swprintf_s(entry, L"%s%s", current ? L"> " : L"", FeedbackPickerName(item, name, _countof(name)));
			MenuNoteBottom(y + height); MenuNoteTextDesign(nameX, entry);
			if (!g_menuLayoutDry) {
				const COLORREF color = current ? accent : text;
				SurfText(MenuSx(14), MenuSy(y), color, prefix);
				const char* thumbnail = FeedbackPickerThumbnail(*DlcGetCatalog()->styles[item]);
				const int texture = thumbnail[0] ? SurfHudMat(thumbnail) : -1;
				if (texture >= 0) {
					SurfColor(255, 255, 255, 255);
					SurfDrawTextured(MenuSx(iconX), MenuSy(y + 2), MenuSx(iconX + 2 * h), MenuSy(y + 2 + h), texture);
				}
				SurfText(MenuSx(nameX), MenuSy(y), color, entry);
			}
		} else line(y, current ? accent : text, label);
		y += height;
	}
	pages(pageTotal); footer(); return true;
}
