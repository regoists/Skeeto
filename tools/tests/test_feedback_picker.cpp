// Run the real picker against a catalog replaced between its input and drawing phases.
#include "menu/pages/skeeto_feedback_picker.h"
#include "menu/shell/skeeto_menu_chrome.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_page_ids.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "platform/skeeto_text_input.h"
#include "clientux/combat/skeeto_style.h"
#include "shared/skeeto_ui_text.h"
#include "ui_main/skeeto_mainui_services.h"
#include <cassert>
#include <string>
#include <vector>

static DlcCatalog catalog{};
static unsigned generation = 1;
static int saves, catalogReads;
static std::string selected;
static std::vector<std::wstring> lines;
int g_menuPage = kMenuPageFeedbackPicker, g_menuSub = 0;
static int measuredRight, drawnRight, widths;
bool g_menuVisible = true, g_menuParked = false, g_menuLayoutDry = false;
bool g_optSiVisual = true, g_optSiSound = true;
void* g_engine = nullptr;
const wchar_t* const g_uiEnglishText[kUiTextCapacity]{};

const DlcCatalog* DlcGetCatalog() { ++catalogReads; return &catalog; }
unsigned DlcCatalogGeneration() { return generation; }
const DlcStyle* DlcFindStyle(const char*) { return nullptr; }
const char* DlcGetSelected(const char*) { return "off"; }
const char* DlcGetSoundSelected(const char*) { return "follow"; }
void DlcSetSelected(const char* channel, const char* id) { assert(!strcmp(channel, "ci")); selected = id; }
void DlcSetSoundSelected(const char*, const char*) { std::abort(); }
void SaveSettings() { ++saves; }
void PrecacheFeedbackSelectionInGame(const char*) {}
void HitFeedbackResetChannelStreak(const char*, bool) {}
void HitFeedbackPreviewFx(const char*, bool) { std::abort(); }
bool SkeetoFeaturesOn() { return true; }
bool EngDrawingLoading() { return false; }
bool EngInGame() { return true; }
void MenuNavigate(int page, int sub, int, int) { g_menuPage = page; g_menuSub = sub; }
bool sktext::Release(Ticket) { return false; }
void MenuPollDialogFocus(unsigned) { std::abort(); }
MainUiTextRequest MainUiServicesText(const wchar_t*, const char*, int) { std::abort(); }
MainUiTextResult MainUiServicesTakeText(MainUiTextRequest, wchar_t*, int) { std::abort(); }

void MenuNoteBottom(int) {}
int MenuDesignLineH() { return 22; }
int MenuTextDesignW(const wchar_t* text) { ++widths; return int(wcslen(text)) * 8; }
void MenuNoteTextDesign(int x, const wchar_t* text) {
	assert(g_menuLayoutDry);
	measuredRight = x + MenuTextDesignW(text);
}
int MenuSx(int x) { return x; }
int MenuSy(int y) { return y; }
void SurfText(int x, int, COLORREF, const wchar_t* text) {
	assert(!g_menuLayoutDry && x >= drawnRight);
	drawnRight = x + int(wcslen(text)) * 8;
}
void MenuPagePaint::Line(int, MenuRowStyle, const wchar_t* text, COLORREF) const { lines.emplace_back(text); }
void MenuPagePaint::Rule() const {}
void MenuPagePaint::Footer() { hasFooter = true; }
void MenuPagePaint::PageNav(int pages) { footerPages = pages; }

static void Add(const char* channel, const char* name) {
	auto entry = std::make_unique<DlcStyle>();
	strcpy_s(entry->channel, channel);
	strcpy_s(entry->id, name);
	strcpy_s(entry->name, name);
	strcpy_s(entry->kill.particle, "badge");
	catalog.styles[catalog.count++] = std::move(entry);
}

static void Paint() {
	lines.clear();
	MenuChrome chrome{};
	const bool themed = false;
	MenuPagePaint ui{chrome, themed, 0, 1, 2, 3, 4, 5, 6, 7, 8};
	FeedbackPickerPaint(ui);
	assert(ui.hasFooter && ui.footerPages == FeedbackPickerPageCount());
}

static void Frame() {
	FeedbackPickerPreparePage();
	const int reads = catalogReads;
	FeedbackPickerPreparePage();
	assert(catalogReads == reads);
	measuredRight = drawnRight = widths = 0;
	g_menuLayoutDry = true;
	Paint();
	const auto measured = lines;
	assert(measuredRight > 14 && widths == 8);
	g_menuLayoutDry = false;
	widths = 0;
	Paint();
	assert(lines == measured && drawnRight == measuredRight && widths == 7);
}

int main() {
	Add("si", "unrelated");
	Add("ci", "old");
	Frame();
	assert(lines.back() == L"[2] old");
	FeedbackPickerPump();
	// The recovery pump can replace the entire directory before key dispatch.
	catalog = {};
	Add("ci", "new");
	Add("si", "wrong-role");
	++generation;
	FeedbackPickerDigit(2);
	assert(!saves && selected.empty());
	Frame();
	assert(lines.back() == L"[2] new");
	FeedbackPickerDigit(2);
	assert(saves == 1 && selected == "new");

	for (int i = 0; i < 16; ++i) Add("ci", "more");
	++generation;
	Frame();
	assert(FeedbackPickerPageCount() == 2);
	assert(FeedbackPickerKey(VK_RIGHT) && g_menuSub == 1);
	FeedbackPickerPump();
	catalog = {};
	for (int i = 0; i < 8; ++i) Add("ci", "last");
	++generation;
	Frame();
	assert(!g_menuSub && FeedbackPickerPageCount() == 1 && lines.back() == L"[9] last");

	FeedbackPickerPump();
	catalog = {};
	++generation;
	Frame();
	assert(lines.back().find(L"[1]") == 0 && FeedbackPickerPageCount() == 1);
	FeedbackPickerDigit(2);
	assert(saves == 1 && selected == "new");
}
