#include "menu/pages/skeeto_feedback_picker.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "platform/skeeto_text_input.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "clientux/combat/skeeto_style.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/skeeto_feature_gate.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "shared/ui_ids/feedback.generated.h"
#include "ui_main/skeeto_mainui_services.h"
#include "clientux/system/skeeto_catalog_precache.h"
#include "clientux/combat/skeeto_hit_feedback.h"
#include "settings/skeeto_hit_feedback_settings.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"

#include <algorithm>
#include <cstring>
#include <initializer_list>
#include <utility>

// Only Paint accesses these indices. Their lifetime is one catalog generation.
static int g_feedbackPickerRole = 0; // CI 图标 / CI 配音 / SI 图标 / SI 配音
static int g_feedbackPickerItems[kDlcMaxStyles + 2]{};
static int g_feedbackPickerCount = 0;
static unsigned g_feedbackPickerGeneration = ~0u;
static wchar_t g_feedbackPickerQuery[65]{};
static MainUiTextRequest g_feedbackPickerText = 0;
static int g_feedbackPickerPreview = 0;

static const char* FeedbackPickerChannel() { return g_feedbackPickerRole >= 2 ? "si" : "ci"; }
static bool FeedbackPickerVoice() { return (g_feedbackPickerRole & 1) != 0; }

static bool FeedbackPickerHasVisual(const DlcStyle& st) {
	auto visual = [](const DlcFx& fx) {
		return fx.overlay[0] || fx.OverlayFrameCount() > 0 || fx.particle[0] || fx.particleExtraCount > 0;
	};
	if (visual(st.hit) || visual(st.kill) || visual(st.headshot) || visual(st.melee) || visual(st.grenade)) return true;
	for (const auto& fx : st.streak) if (visual(fx)) return true;
	for (const auto& fx : st.meleeStreak) if (visual(fx)) return true;
	return false;
}

static bool FeedbackPickerHasVoice(const DlcStyle& st) {
	auto sound = [](const DlcFx& fx) { return fx.sound[0] || fx.soundExtraCount > 0; };
	if (sound(st.kill) || sound(st.headshot) || sound(st.melee) || sound(st.grenade)) return true;
	for (const auto& fx : st.streak) if (sound(fx)) return true;
	for (const auto& fx : st.meleeStreak) if (sound(fx)) return true;
	return false;
}

static bool FeedbackPickerMatches(const wchar_t* text) {
	const int n = (int)wcslen(g_feedbackPickerQuery), len = (int)wcslen(text);
	if (!n) return true;
	for (int i = 0; i + n <= len; ++i)
		if (CompareStringOrdinal(text + i, n, g_feedbackPickerQuery, n, TRUE) == CSTR_EQUAL) return true;
	return false;
}

static void FeedbackPickerCollect() {
	g_feedbackPickerCount = 0;
	const bool voice = FeedbackPickerVoice();
	const char* channel = FeedbackPickerChannel();
	if (voice) g_feedbackPickerItems[g_feedbackPickerCount++] = -2;
	g_feedbackPickerItems[g_feedbackPickerCount++] = -1;
	const DlcCatalog* cat = DlcGetCatalog();
	// 专用配音包排在前面，选择角色就是一次直接的列表操作；混合包随后保留。
	for (int pass = 0; pass < (voice ? 2 : 1); ++pass) {
		for (int i = 0; i < cat->count; ++i) {
			const DlcStyle& st = *cat->styles[i];
			if (_stricmp(st.channel, channel)) continue;
			if (voice) {
				if (!FeedbackPickerHasVoice(st) || FeedbackPickerHasVisual(st) != (pass == 1)) continue;
			} else if (!FeedbackPickerHasVisual(st)) continue;
			wchar_t name[96]{};
			MultiByteToWideChar(CP_UTF8, 0, st.name, -1, name, _countof(name));
			if (FeedbackPickerMatches(name)) g_feedbackPickerItems[g_feedbackPickerCount++] = i;
		}
	}
	g_feedbackPickerGeneration = DlcCatalogGeneration();
	const int lastSub = FeedbackPickerPageCount() - 1;
	if (g_menuSub > lastSub) MenuNavigate(g_menuPage, lastSub);
}

int FeedbackPickerPageCount() { return MenuPageCountForItems(g_feedbackPickerCount); }

// 当前角色下真正可用的素材数量（去掉 off / follow 等内置占位项）。
static int FeedbackPickerAvailableCount() {
	const int placeholders = FeedbackPickerVoice() ? 2 : 1; // 语音：follow + off；图标：仅 off
	return (std::max)(0, g_feedbackPickerCount - placeholders);
}

static const char* FeedbackPickerSelected() {
	return FeedbackPickerVoice() ? DlcGetSoundSelected(FeedbackPickerChannel()) : DlcGetSelected(FeedbackPickerChannel());
}

static const char* FeedbackPickerId(int item) {
	return item == -2 ? "follow" : item == -1 ? "off" : DlcGetCatalog()->styles[item]->id;
}

static const wchar_t* FeedbackPickerName(int item, wchar_t* buffer, int capacity) {
	if (item == -2) return UiText(UiId::FeedbackPickerFollow, L"跟随图标素材包");
	if (item == -1) return FeedbackPickerVoice()
		? UiText(UiId::FeedbackPickerOff, L"关闭")
		: UiText(UiId::FeedbackPickerChannelOff, L"关闭此感染者通道");
	MultiByteToWideChar(CP_UTF8, 0, DlcGetCatalog()->styles[item]->name, -1, buffer, capacity);
	return buffer;
}

static void FeedbackPickerChoiceLabel(int role, wchar_t* buffer, int capacity) {
	if (!buffer || capacity <= 0) return;
	buffer[0] = 0;
	const bool si = role >= 2;
	const bool voice = (role & 1) != 0;
	const char* channelSelection = DlcGetSelected(si ? "si" : "ci");
	if (!channelSelection[0] || !_stricmp(channelSelection, "off")) {
		wcsncpy_s(buffer, capacity, UiText(UiId::FeedbackPickerChannelDisabled, L"通道已关闭"), _TRUNCATE);
		return;
	}
	const char* source = si && (voice ? g_optSiSound : g_optSiVisual) ? "si" : "ci";
	const char* id = voice ? DlcGetSoundSelected(source) : DlcGetSelected(source);
	if (voice && !_stricmp(id, "follow")) {
		wcsncpy_s(buffer, capacity, UiText(UiId::FeedbackPickerFollow, L"跟随图标素材包"), _TRUNCATE);
		return;
	}
	if (voice && !_stricmp(id, "off")) {
		wcsncpy_s(buffer, capacity, UiText(UiId::FeedbackPickerOff, L"关闭"), _TRUNCATE);
		return;
	}
	if (!voice && (!_stricmp(id, "off") || !id[0])) {
		wcsncpy_s(buffer, capacity, UiText(UiId::FeedbackPickerOff, L"关闭"), _TRUNCATE);
		return;
	}
	const DlcStyle* choice = DlcFindStyle(id);
	if (voice && choice && _stricmp(choice->channel, source)) choice = nullptr;
	if (choice && voice && !FeedbackPickerHasVoice(*choice)) {
		wcsncpy_s(buffer, capacity, UiText(UiId::FeedbackPickerNoVoice, L"未选择配音"), _TRUNCATE);
		return;
	}
	if (choice) {
		MultiByteToWideChar(CP_UTF8, 0, choice->name, -1, buffer, capacity);
		return;
	}
	wcsncpy_s(buffer, capacity,
		id[0] && _stricmp(id, "off") ? UiText(UiId::FeedbackPickerMissing, L"未加载")
			: UiText(UiId::FeedbackPickerOff, L"关闭"),
		_TRUNCATE);
}

void FeedbackPickerPump() {
	const auto request = g_feedbackPickerText;
	if (!request) return;
	if (!g_menuVisible || g_menuPage != kMenuPageFeedbackPicker) {
		g_feedbackPickerText = 0;
		sktext::Release(request);
		return;
	}
	MenuPollDialogFocus(request);
	wchar_t query[65]{};
	const MainUiTextResult result = MainUiServicesTakeText(request, query, _countof(query));
	if (result == MainUiTextResult::None) return;
	g_feedbackPickerText = 0;
	if (result == MainUiTextResult::Accepted) {
		wcsncpy_s(g_feedbackPickerQuery, query, _TRUNCATE);
		MenuNavigate(g_menuPage);
		FeedbackPickerCollect();
	}
}

// The catalog can change between the dialog pump and menu input. Reconcile
// after input, once before measurement, so a digit never selects an unseen row.
void FeedbackPickerPreparePage() {
	if (g_feedbackPickerGeneration != DlcCatalogGeneration()) FeedbackPickerCollect();
}

void FeedbackPickerDigit(int digit) {
	if (g_menuPage != kMenuPageFeedbackPicker) return;
	if (g_feedbackPickerText) return;
	if (digit == 0) {
		MenuNavigate(kMenuPageHitFeedback); return;
	}
	if (g_feedbackPickerGeneration != DlcCatalogGeneration()) return;
	const int index = g_menuSub * kMenuItemsPerPage + digit - 1;
	if (digit < 1 || digit > kMenuItemsPerPage || index >= g_feedbackPickerCount) return;
	const char* channel = FeedbackPickerChannel();
	const char* id = FeedbackPickerId(g_feedbackPickerItems[index]);
	if (FeedbackPickerVoice()) {
		DlcSetSoundSelected(channel, id);
		if (g_feedbackPickerRole >= 2) g_optSiSound = true;
	} else {
		DlcSetSelected(channel, id);
		if (g_feedbackPickerRole >= 2) g_optSiVisual = true;
		PrecacheFeedbackSelectionInGame("feedback-picker");
	}
	g_feedbackPickerPreview = 0;
	HitFeedbackResetChannelStreak(channel, FeedbackPickerVoice());
	SaveSettings();
}

bool FeedbackPickerKey(DWORD vk) {
	if (g_menuPage != kMenuPageFeedbackPicker) return false;
	if (g_feedbackPickerText) return true;
	if (vk == VK_LEFT || vk == VK_RIGHT) {
		const int next = g_menuSub + (vk == VK_RIGHT ? 1 : -1);
		if (next >= 0 && next < FeedbackPickerPageCount()) MenuNavigate(g_menuPage, next);
	} else if (vk == VK_UP || vk == VK_DOWN) {
		g_feedbackPickerRole = (g_feedbackPickerRole + (vk == VK_DOWN ? 1 : 3)) % 4;
		g_feedbackPickerPreview = 0;
		MenuNavigate(g_menuPage);
		FeedbackPickerCollect();
	} else if (vk == 'F') {
		g_feedbackPickerText = MainUiServicesText(g_feedbackPickerQuery, "Skeeto", 64);
	} else if (vk == 'C') {
		g_feedbackPickerQuery[0] = 0;
		MenuNavigate(g_menuPage);
		FeedbackPickerCollect();
	} else if (vk == 'V') {
		g_feedbackPickerPreview = g_feedbackPickerRole + 1;
	} else return false;
	return true;
}

void FeedbackPickerPreviewPump() {
	const int request = std::exchange(g_feedbackPickerPreview, 0);
	if (!request || !g_menuVisible || g_menuParked || g_menuPage != kMenuPageFeedbackPicker || !SkeetoFeaturesOn()
		|| !g_engine || !EngInGame() || EngDrawingLoading()) return;
	const int role = request - 1;
	HitFeedbackPreviewFx(role >= 2 ? "si" : "ci", (role & 1) != 0);
}

void FeedbackPickerPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageFeedbackPicker) return;
	const wchar_t* roles[] = {UiText(UiId::FeedbackPickerCiVisual, L"普感图标"),
	    UiText(UiId::FeedbackPickerCiVoice, L"普感击杀配音"), UiText(UiId::FeedbackPickerSiVisual, L"特感图标"),
	    UiText(UiId::FeedbackPickerSiVoice, L"特感击杀配音")};
	wchar_t label[192]{};
	ui.Line(10, ui.cTitle, UiText(UiId::FeedbackPickerTitle, L"击杀反馈 · 自由组合"));
	ui.Rule();
	int y = 44, height = MenuDesignLineH();
	struct Shortcut {
		const wchar_t* key;
		const wchar_t* description;
	};
	auto shortcuts = [&](std::initializer_list<Shortcut> items) {
		MenuNoteBottom(y + height);
		int x = 14;
		for (auto item = items.begin(); item != items.end(); ++item) {
			if (!g_menuLayoutDry) SurfText(MenuSx(x), MenuSy(y), ui.cAdjust, item->key);
			x += MenuTextDesignW(item->key) + 6;
			if (!g_menuLayoutDry) SurfText(MenuSx(x), MenuSy(y), ui.cText, item->description);
			if (item + 1 != items.end()) x += MenuTextDesignW(item->description) + 16;
			else if (g_menuLayoutDry) MenuNoteTextDesign(x, item->description);
		}
		y += height;
	};

	// 最醒目的操作提示：上下换类，红色置顶。
	ui.Line(y, RGB(255, 56, 56), UiText(UiId::FeedbackPickerSwitchRole, L"[↑ / ↓] 切换类别"));
	y += height;

	// 上区：四通道当前搭配；高亮正在编辑的通道。
	for (int role = 0; role < 4; ++role) {
		wchar_t choice[96]{};
		FeedbackPickerChoiceLabel(role, choice, _countof(choice));
		const bool editing = role == g_feedbackPickerRole;
		if (editing) {
			swprintf_s(label, UiText(UiId::FeedbackPickerSummaryEditing, L"%s  %s  ← 编辑中"), roles[role], choice);
			ui.Line(y, ui.cAccent, label);
		} else {
			swprintf_s(label, UiText(UiId::FeedbackPickerSummaryRow, L"%s  %s"), roles[role], choice);
			ui.Line(y, ui.cText, label);
		}
		y += height;
	}

	// 下区工具行 + 素材列表。
	const int pageTotal = FeedbackPickerPageCount();
	const int available = FeedbackPickerAvailableCount();
	if (FeedbackPickerVoice()) {
		swprintf_s(label, UiText(UiId::FeedbackPickerVoicePageInfo, L"第 %d/%d 页 · 可用语音 %d"), g_menuSub + 1,
		    pageTotal, available);
	} else {
		swprintf_s(label, UiText(UiId::FeedbackPickerVisualPageInfo, L"第 %d/%d 页 · 可用图标 %d"), g_menuSub + 1,
		    pageTotal, available);
	}
	ui.Line(y, ui.cText, label);
	y += height;
	shortcuts({{L"[1-9]", UiText(UiId::FeedbackPickerSelectKey, L"选择")},
	    {L"[V]", UiText(UiId::FeedbackPickerPreviewKey, L"预览 / 试听")},
	    {L"[F]", UiText(UiId::FeedbackPickerSearchKey, L"搜索")},
	    {L"[C]", UiText(UiId::FeedbackPickerClearKey, L"清空搜索")}});
	if (g_feedbackPickerQuery[0]) {
		swprintf_s(label, UiText(UiId::FeedbackPickerQuery, L"搜索：%s"), g_feedbackPickerQuery);
		ui.Line(y, ui.cText, label);
		y += height;
	}
	const char* selected = FeedbackPickerSelected();
	for (int row = 0; row < kMenuItemsPerPage && g_menuSub * kMenuItemsPerPage + row < g_feedbackPickerCount; ++row) {
		const int item = g_feedbackPickerItems[g_menuSub * kMenuItemsPerPage + row];
		wchar_t name[96]{};
		const bool current = !_stricmp(selected[0] ? selected : "off", FeedbackPickerId(item));
		swprintf_s(label, L"[%d] %s%s", row + 1, current ? L"> " : L"",
		    FeedbackPickerName(item, name, _countof(name)));
		ui.Line(y, current ? ui.cAccent : ui.cText, label);
		y += height;
	}
	ui.PageNav(pageTotal);
	ui.Footer();
}
