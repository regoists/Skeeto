#include "shared/ui_ids/menu.generated.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_style.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "menu/shell/skeeto_menu_discovery_runtime.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "menu/shell/skeeto_menu_discovery.h"
#include "menu/shell/skeeto_menu_discovery_descriptions.h"
#include "menu/shell/skeeto_menu_catalog.generated.inc"
#include "menu/shell/skeeto_menu_chrome.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "platform/skeeto_inline_edit.h"
#include "menu/pages/skeeto_supply_radar_menu.h"
#include "menu/pages/skeeto_sound_volume_menu.h"
#include "view/skeeto_xhair_texture.h"
#include "platform/skeeto_career.h"
#include <algorithm>
#include <atomic>

using MenuSearchIndex = skmenufind::Index<_countof(kMenuDiscoveryEntries)>;

// Only the edit ticket is shared with shutdown. Results, layout and text caches
// belong to Paint. Aborting an edit never replaces the committed query.
static int g_menuSearchRows = kMenuDiscoveryPerPage;
static bool g_menuSearchNewRequest = false;
static MenuSearchIndex g_menuSearch(kMenuDiscoveryEntries), s_preview(kMenuDiscoveryEntries);
static wchar_t s_draft[skmenufind::kQueryLimit + 1]{};
static std::atomic_uint g_menuSearchRequest{0};
static unsigned g_menuDiscoveryRevision = 0;
static ULONGLONG s_noticeUntil = 0;
static bool s_inputFailed = false;

void MenuDiscoveryCopyQuery(wchar_t* out, size_t cap) {
	if (!out || cap == 0) return;
	wcsncpy_s(out, cap, g_menuSearch.query, _TRUNCATE);
}

int MenuDiscoveryPageCount() {
	return (std::max)(1, (g_menuSearch.count + g_menuSearchRows - 1) / g_menuSearchRows);
}

static void MenuDiscoveryLayout() {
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
	s_inputFailed = failed;
	s_noticeUntil = GetTickCount64() + 4000;
}

bool MenuDiscoveryRequest(bool newSearch) {
	if (g_menuSearchRequest) { MenuDiscoveryNotice(false); return false; }
	const auto ticket = skedit::Begin(g_menuSearch.query, skmenufind::kQueryLimit);
	if (!ticket) { MenuDiscoveryNotice(false); return false; }
	s_noticeUntil = 0;
	wcscpy_s(s_draft, g_menuSearch.query);
	s_preview.Search(s_draft);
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
		frame.parentPage == kMenuPageSearch ? -1 : frame.discoveryAnchor);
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
		if (wcscmp(text, s_draft)) {
			s_noticeUntil = 0;
			wcscpy_s(s_draft, text);
			s_preview.Search(s_draft);
			++g_menuDiscoveryRevision;
		}
		return;
	}
	unsigned expected = ticket;
	if (!g_menuSearchRequest.compare_exchange_strong(expected, 0)) return;
	skedit::End(ticket);
	s_noticeUntil = 0;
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
	if (target.page == kMenuPageSoundVolume) SoundVolumeMenuResetSelection();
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
	const int result = g_menuSub * g_menuSearchRows + row;
	if (row < 0 || row >= g_menuSearchRows || result >= g_menuSearch.count) return;
	MenuDiscoveryJump(g_menuSearch.results[result].index);
}

// The cache touches only this page's five entries. It is invalidated by actual
// list/page/language/font/scale changes. Measuring and drawing never run the matcher.
static void MenuDiscoveryFit(wchar_t (&text)[768], int width) {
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

static int MenuDiscoveryWidth() {
	const int available = g_menuClientCw > 80 && g_menuScale > 0.01f
		? static_cast<int>((g_menuClientCw - 2 * kMenuMargin) / g_menuScale)
		: kMenuDesignW;
	return (std::max)(80, (std::min)(kMenuDesignW, available) - 32);
}

struct DiscoveryTextMetrics {
	int font, epoch, flags, width;
	float scale;
	bool english;

	bool operator==(const DiscoveryTextMetrics& other) const {
		return font == other.font && epoch == other.epoch && flags == other.flags &&
			width == other.width && scale == other.scale && english == other.english;
	}
};

static DiscoveryTextMetrics DiscoveryMetrics() {
	return {g_menuStyle.font, g_sktFontEpoch, g_surfDefaultText.flags, MenuDiscoveryWidth(),
		g_menuScale, g_uiEnglish.load(std::memory_order_relaxed)};
}

const wchar_t* MenuDiscoveryHeading(const wchar_t* original) {
	if (s_noticeUntil && (g_menuPage == kMenuPageRoot || g_menuPage == kMenuPageSearch)) {
		if (GetTickCount64() < s_noticeUntil)
			return s_inputFailed ? UiText(UiId::FindInputFailed, L"文字输入暂时不可用，请重试。")
				: UiText(UiId::FindInputBusy, L"文字输入正忙，请稍后重试。");
		s_noticeUntil = 0;
	}

	const int anchor = MenuDiscoveryAnchor();
	if (anchor < 0) return original;
	const auto& entry = kMenuDiscoveryEntries[anchor];
	if (entry.target.page != g_menuPage || entry.target.sub != g_menuSub) return original;

	static wchar_t heading[768]{};
	static int lastAnchor = -1;
	static DiscoveryTextMetrics last{};
	const auto metrics = DiscoveryMetrics();
	if (anchor == lastAnchor && metrics == last) return heading;

	lastAnchor = anchor;
	last = metrics;
	const wchar_t* format = entry.target.row ? UiText(UiId::FindLocatedRow, L"定位到：%s / 本页 [%d]")
		: UiText(UiId::FindLocatedPage, L"定位到：%s / 设置页");
	wchar_t name[768]{}, suffix[128]{};
	wcsncpy_s(name, metrics.english ? entry.nameEn : entry.nameZh, _TRUNCATE);
	if (entry.target.row) swprintf_s(suffix, format, L"", entry.target.row);
	else swprintf_s(suffix, format, L"");
	MenuDiscoveryFit(name, (std::max)(40, metrics.width - MenuTextDesignW(suffix)));
	if (entry.target.row) swprintf_s(heading, format, name, entry.target.row);
	else swprintf_s(heading, format, name);
	return heading;
}

static const wchar_t* CommittedQueryLine(const DiscoveryTextMetrics& metrics) {
	static wchar_t line[768]{};
	static unsigned revision = ~0u;
	static DiscoveryTextMetrics last{};
	if (revision != g_menuDiscoveryRevision || !(metrics == last)) {
		revision = g_menuDiscoveryRevision;
		last = metrics;
		swprintf_s(line, UiText(UiId::FindQuery, L"关键词：%s"),
			g_menuSearch.query[0] ? g_menuSearch.query : UiText(UiId::FindEmptyQuery, L"全部功能"));
		MenuDiscoveryFit(line, metrics.width);
	}
	return line;
}

struct DiscoveryRow {
	wchar_t title[768], description[768], path[768];

	void Format(const skmenufind::Entry& item, int digit, const DiscoveryTextMetrics& metrics) {
		wchar_t key[8]{};
		if (digit) swprintf_s(key, L"[%d]", digit);
		swprintf_s(title, L"%s%s%s %s", key,
			item.localOnly ? UiText(UiId::FindLocalTag, L" [仅本地服]") : L"",
			item.experimental ? UiText(UiId::FindExperimentalTag, L" [实验]") : L"",
			metrics.english ? item.nameEn : item.nameZh);
		wcsncpy_s(description, metrics.english ? item.descriptionEn : item.descriptionZh, _TRUNCATE);
		swprintf_s(path, UiText(UiId::FindPath, L"位置：%s"), metrics.english ? item.pathEn : item.pathZh);
		MenuDiscoveryFit(title, metrics.width);
		MenuDiscoveryFit(description, metrics.width);
		MenuDiscoveryFit(path, metrics.width);
	}
};

static void DrawSearchRows(MenuPagePaint& ui, int y, int height, const DiscoveryTextMetrics& metrics,
	const MenuSearchIndex& index, bool editing) {
	static DiscoveryRow rows[kMenuDiscoveryPerPage]{};
	static unsigned revision = ~0u;
	static int lastSub = -1;
	static bool wasEditing = false;
	static DiscoveryTextMetrics last{};
	const int sub = editing ? 0 : g_menuSub;
	const int first = sub * g_menuSearchRows;
	const int count = (std::min)(g_menuSearchRows, index.count - first);
	// A direct menu switch can release the ticket without editing the query.
	// Preview rows lack shortcuts and must never be reused as selectable results.
	if (editing != wasEditing || sub != lastSub || revision != g_menuDiscoveryRevision || !(metrics == last)) {
		wasEditing = editing;
		lastSub = sub;
		revision = g_menuDiscoveryRevision;
		last = metrics;
		for (int row = 0; row < count; ++row) {
			const auto& item = kMenuDiscoveryEntries[index.results[first + row].index];
			rows[row].Format(item, editing ? 0 : row + 2, metrics);
		}
	}
	for (int row = 0; row < count; ++row) {
		ui.Line(y, ui.cText, rows[row].title);
		y += height;
		ui.Line(y, ui.cHint, rows[row].description);
		y += height;
		ui.Line(y, ui.cHint, rows[row].path);
		y += height + 6;
	}
}

void MenuDiscoveryPaint(MenuPagePaint& ui) {
	MenuDiscoveryLayout();
	const unsigned ticket = g_menuSearchRequest.load();
	const auto& index = ticket ? s_preview : g_menuSearch;
	const auto metrics = DiscoveryMetrics();
	wchar_t buffer[768]{};
	if (ticket) swprintf_s(buffer, UiText(UiId::FindPreview, L"搜索功能   /   %d 项"), index.count);
	else swprintf_s(buffer, L"%s (%d/%d)", UiText(UiId::FindSearchTitle, L"搜索功能"),
		g_menuSub + 1, MenuDiscoveryPageCount());
	ui.Line(10, ui.cTitle, buffer);
	ui.Rule();
	const int height = MenuDesignLineH();
	int y = 48;
	if (ticket) {
		ui.chrome.SearchField(ticket, y, height, static_cast<int>(wcslen(s_draft)));
		y += height + 18;
		ui.Line(y, ui.cAccent, L"");
	} else {
		ui.Line(y, ui.cHint, CommittedQueryLine(metrics));
		y += height;
		ui.Line(y, ui.cAccent, UiText(UiId::FindEditQuery, L"[1] 修改关键词（最多 64 字）"));
	}
	y += height + 4;
	if (index.count) DrawSearchRows(ui, y, height, metrics, index, ticket != 0);
	else ui.Line(y, ui.cHint, UiText(UiId::FindNoResults, L"没有结果。请换用功能名称或常用叫法。"));
	if (!ticket) {
		ui.Footer();
		ui.PageNav(MenuDiscoveryPageCount());
	}
}
