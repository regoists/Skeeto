#include "menu/shell/skeeto_menu_route_dispatch.h"
#include "shared/ui_ids/menu.generated.h"
#include "bus/skeeto_host.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_menu_shell_settings.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "menu/shell/skeeto_menu_discovery_runtime.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "menu/shell/skeeto_menu_discovery_host.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "shared/skeeto_inline_edit.h"
#include "menu/pages/skeeto_navigation_menu.h"
#include "menu/pages/skeeto_supply_radar_menu.h"
#include "menu/pages/skeeto_sound_volume_menu.h"
#include "view/skeeto_viewmodel_runtime.h"
#include "view/skeeto_xhair_texture.h"
#include "platform/skeeto_career.h"
#include <algorithm>

static int g_menuSearchRows = kMenuDiscoveryPerPage;
static bool g_menuSearchNewRequest = false;
static MenuSearchIndex g_menuSearch(kMenuDiscoveryEntries), preview(kMenuDiscoveryEntries);
static wchar_t draft[skmenufind::kQueryLimit + 1]{};
static std::atomic_uint g_menuSearchRequest{0};
MenuSearchView MenuDiscoveryResults() {
	const unsigned ticket = g_menuSearchRequest.load();
	return {ticket ? preview : g_menuSearch, ticket, ticket ? static_cast<int>(wcslen(draft)) : 0};
}
unsigned g_menuDiscoveryRevision = 0;
DWORD g_menuDiscoveryNoticeUntil = 0;
bool g_menuDiscoveryFailed = false;

void MenuDiscoveryCopyQuery(wchar_t* out, size_t cap) {
	if (!out || cap == 0) return;
	wcsncpy_s(out, cap, g_menuSearch.query, _TRUNCATE);
}

bool MenuDiscoveryPage(int page) {
	return page == kMenuPageSearch;
}
int MenuDiscoveryRows(int page) {
	(void)page;
	return g_menuSearchRows;
}
int MenuDiscoveryPageCount(int page) {
	(void)page;
	const int rows = MenuDiscoveryRows(kMenuPageSearch);
	return (std::max)(1, (g_menuSearch.count + rows - 1) / rows);
}
void MenuDiscoveryLayout() {
	if (g_menuPage != kMenuPageSearch) return;
	const int height = MenuDesignLineH();
	const int available = g_menuClientCh > 80 && g_menuScale > 0.01f
		? static_cast<int>((g_menuClientCh - 2 * kMenuMargin) / g_menuScale)
		: kMenuDesignH;
	const int header = 48 + height * 2 + 22;
	const int footer = MenuFooterReserve() + height + 20;
	const int rows = (std::max)(1, (std::min)(kMenuDiscoveryPerPage, (available - header - footer) / (3 * height + 6)));
	if (g_menuSearchRows != rows) {
		const int first = g_menuSub * g_menuSearchRows;
		g_menuSearchRows = rows;
		MenuNavigate(g_menuPage, first / rows);
		++g_menuDiscoveryRevision;
	}
}
static void MenuDiscoveryNotice(bool failed) {
	g_menuDiscoveryFailed = failed;
	g_menuDiscoveryNoticeUntil = GetTickCount() + 4000;
}
bool MenuDiscoveryRequest(bool newSearch) {
	if (g_menuSearchRequest) { MenuDiscoveryNotice(false); return false; }
	const auto ticket = skedit::Begin(g_menuSearch.query, skmenufind::kQueryLimit);
	if (!ticket) { MenuDiscoveryNotice(false); return false; }
	g_menuDiscoveryNoticeUntil = 0;
	wcscpy_s(draft, g_menuSearch.query);
	preview.Search(draft);
	++g_menuDiscoveryRevision;
	g_menuSearchRequest = ticket;
	g_menuSearchNewRequest = newSearch;
	if (newSearch) MenuNavigate(kMenuPageSearch);
	return true;
}
void MenuDiscoveryRestore(const MenuReturnFrame& frame) {
	if (frame.parentPage == kMenuPageSearch && wcscmp(g_menuSearch.query, frame.discoveryQuery)) {
		g_menuSearch.Search(frame.discoveryQuery);
		++g_menuDiscoveryRevision;
	}
	MenuNavigate(frame.parentPage, frame.parentSub, frame.parentNavSelection,
		MenuDiscoveryPage(frame.parentPage) ? -1 : frame.discoveryAnchor);
	RadarMenuRestoreSelection(frame.parentRadarSelection);
}
void MenuDiscoveryCancelInput() {
	skedit::End(g_menuSearchRequest.exchange(0));
}
void MenuDiscoveryPump() {
	const unsigned ticket = g_menuSearchRequest.load();
	if (!ticket) return;
	if (!g_menuVisible || g_menuPage != kMenuPageSearch) { MenuDiscoveryCancelInput(); return; }
	wchar_t text[skmenufind::kQueryLimit + 1]{};
	const auto result = skedit::Read(ticket, text, _countof(text), !g_menuParked);
	if (result == skedit::Result::PasteRejected) {
		MenuDiscoveryNotice(true);
		return;
	}
	if (result == skedit::Result::Editing) {
		// Keep raw input separate from the matcher, which normalizes spaces.
		if (wcscmp(text, draft)) {
			g_menuDiscoveryNoticeUntil = 0;
			wcscpy_s(draft, text);
			preview.Search(draft);
			++g_menuDiscoveryRevision;
		}
		return;
	}
	unsigned expected = ticket;
	if (!g_menuSearchRequest.compare_exchange_strong(expected, 0)) return;
	skedit::End(ticket);
	g_menuDiscoveryNoticeUntil = 0;
	++g_menuDiscoveryRevision;
	if (result == skedit::Result::Accepted) {
		g_menuSearch.Search(text);
		MenuNavigate(g_menuPage);
	} else {
		if (g_menuSearchNewRequest) MenuReturnFromSearch();
		if (result == skedit::Result::Failed) MenuDiscoveryNotice(true);
	}
}
static void MenuDiscoveryJump(int index) {
	const auto& target = kMenuDiscoveryEntries[index].target;
	MenuNavigate(target.page, target.sub, -1, index);
	if (target.page == kMenuPageSoundVolume) g_soundVolumeMenuSel = 0;
	if (target.page == kMenuPageCareerArchive) CareerArchiveRefresh();
	if (target.page == kMenuPageTextureCrosshair) TexXhairRefreshList();
}
void MenuDiscoveryKey(int digit) {
	if (digit == 0) {
		MenuDiscoveryCancelInput();
		MenuNavigate(kMenuPageRoot);
		return;
	}
	if (digit == 1) { MenuDiscoveryRequest(false); return; }
	if (g_menuSearchRequest) return;
	const int row = digit - 2;
	const int result = g_menuSub * MenuDiscoveryRows(kMenuPageSearch) + row;
	if (row < 0 || row >= MenuDiscoveryRows(kMenuPageSearch) || result >= g_menuSearch.count) return;
	MenuDiscoveryJump(g_menuSearch.results[result].index);
}

// The cache touches only this page's five entries. It is invalidated by actual
// list/page/language/font/scale changes. Measuring and drawing never run the matcher.
void MenuDiscoveryFit(wchar_t* text, int width) {
	const int length = static_cast<int>(wcslen(text));
	if (MenuTextDesignW(text) <= width) return;
	int low = 0, high = (std::min)(length, 764);
	wchar_t copy[768]{}; wcsncpy_s(copy, text, _TRUNCATE);
	while (low < high) {
		const int middle = (low + high + 1) / 2;
		text[middle] = 0; wcscat_s(text, 768, L"...");
		if (MenuTextDesignW(text) <= width) low = middle; else high = middle - 1;
		wcsncpy_s(text, 768, copy, _TRUNCATE);
	}
	// Do not split a UTF-16 surrogate pair at the visible boundary.
	if (low && text[low - 1] >= 0xd800 && text[low - 1] <= 0xdbff) --low;
	text[low] = 0; wcscat_s(text, 768, L"...");
}
int MenuDiscoveryWidth() {
	const int available = g_menuClientCw > 80 && g_menuScale > 0.01f
		? static_cast<int>((g_menuClientCw - 2 * kMenuMargin) / g_menuScale)
		: kMenuDesignW;
	return (std::max)(80, (std::min)(kMenuDesignW, available) - 32);
}
const wchar_t* MenuDiscoveryHeading(const wchar_t* original) {
	if (MenuDiscoveryAnchor() < 0) return original;
	const auto& entry = kMenuDiscoveryEntries[MenuDiscoveryAnchor()];
	if (entry.target.page != g_menuPage || entry.target.sub != g_menuSub) return original;
	static wchar_t heading[768]{};
	static int anchor = -1, epoch = -1, flags = -1, font = -1, width = -1; static float scale = 0; static bool english = false;
	const bool en = g_uiEnglish.load(std::memory_order_relaxed);
	const int budget = MenuDiscoveryWidth();
	if (anchor != MenuDiscoveryAnchor() || epoch != g_sktFontEpoch || flags != g_menuFontFlags || font != g_uiFont || width != budget || scale != g_menuScale || english != en) {
		anchor = MenuDiscoveryAnchor(); font = g_uiFont; epoch = g_sktFontEpoch; flags = g_menuFontFlags; width = budget; scale = g_menuScale; english = en;
		const wchar_t* format = entry.target.row ? UiText(UiId::FindLocatedRow, L"定位到：%s / 本页 [%d]")
			: UiText(UiId::FindLocatedPage, L"定位到：%s / 设置页");
		wchar_t name[768]{}, suffix[128]{};
		wcsncpy_s(name, en ? entry.nameEn : entry.nameZh, _TRUNCATE);
		if (entry.target.row) swprintf_s(suffix, format, L"", entry.target.row); else swprintf_s(suffix, format, L"");
		MenuDiscoveryFit(name, (std::max)(40, budget - MenuTextDesignW(suffix)));
		if (entry.target.row) swprintf_s(heading, format, name, entry.target.row); else swprintf_s(heading, format, name);
	}
	return heading;
}
