// Drives the whole production numbered menu (every core translation unit) with synthetic
// input. Only the drawing surface, engine commands, logging and desktop side effects are
// replaced; they are linked first so they win over the production definitions.
#include <Windows.h>
#include <shellapi.h>
#include <cstdarg>
#include <cstdio>
#include <map>
#include <unordered_map>
#include <string_view>
#include <set>
#include <algorithm>
#include <string>
#include <vector>

#include "bus/helpers/skeeto_engine_commands.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/skeeto_paint_snapshot.h"
#include "bus/skeeto_paint_thread.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "menu/shell/skeeto_menu_hud_preview.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_route_dispatch.h"
#include "menu/shell/skeeto_menu_paint_engine.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "bus/skeeto_game_window.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "menu/shell/skeeto_menu_return.h"
#include "settings/skeeto_settings_registry.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "settings/skeeto_settings_writer.h"
#include "shared/skeeto_runtime.h"
#include "platform/skeeto_game_paths.h"
#include "menu/shell/art/skeeto_menu_themes.h"
#include "menu/shell/skeeto_menu_input_bus_externs.h"
#include "menu/shell/skeeto_menu_discovery_runtime.h"
#include "menu/shell/skeeto_menu_discovery.h"
#include "menu/shell/skeeto_menu_discovery_descriptions.h"
#include "menu/shell/skeeto_menu_catalog.generated.inc"
#include "menu/pages/skeeto_supply_scan_menu.h"
#include "clientux/listen/skeeto_silent_si.h"
#include "settings/skeeto_scan_outline_settings.h"
#include "settings/skeeto_elim_hud_settings.h"
#include "hud/satellite/skeeto_notice_hud_externs.h"
#include "ui_main/skeeto_mainui_paint_state.h"
#include "ui_main/skeeto_mainui_shell_state.h"
#include "menu/shell/skeeto_menu_style.h"
#include "settings/skeeto_menu_shell_settings.h"
#include "menu/shell/skeeto_menu_language.h"
#include "menu/shell/art/skeeto_menu_themes.h"
#include "menu/pages/skeeto_elim_menu.h"
#include "menu/pages/skeeto_supply_radar_menu.h"
#include "clientux/system/skeeto_tongue_cut.h"
#include "clientux/system/skeeto_skt_cvar.h"
#include "bus/skeeto_feature_gate.h"
#include <atomic>
extern std::atomic_bool g_paintInGame;

extern std::atomic_bool g_run;

// ---- recorded effects -------------------------------------------------------------
static int s_saves;
// The driver supplies the result of the server policy, just like engine input.
// The actual policy and its transitions run in the server-session fixture.
static bool s_featuresEnabled = true;
bool SkeetoFeaturesOn() { return s_featuresEnabled; }

static std::vector<std::string> s_cmds;
static std::map<int, std::wstring> s_lines;  // screen y -> text drawn on it

static std::string Utf8(const std::wstring& w) {
	if (w.empty()) return {};
	const int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
	std::string s((size_t)n, '\0');
	WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &s[0], n, nullptr, nullptr);
	return s;
}
static std::string Json(const std::string& s) {
	std::string out = "\"";
	for (char c : s) {
		if (c == '"' || c == '\\') { out += '\\'; out += c; }
		else if ((unsigned char)c < 0x20) { char b[8]; sprintf_s(b, "\\u%04x", c); out += b; }
		else out += c;
	}
	return out + '"';
}

// ---- replaced boundaries ----------------------------------------------------------
void Log(const char* fmt, ...) {
	if (fmt && !strcmp(fmt, "settings: queued")) ++s_saves;
}
void EngClientCmd(const char* cmd) { if (cmd) s_cmds.push_back(cmd); }
void EngClientCmdUnrestricted(const char* cmd) { if (cmd) s_cmds.push_back(cmd); }
void SurfText(int, int y, COLORREF, const wchar_t* text) { if (text) s_lines[y] += text; }
void SurfTextAt(unsigned long, int, int, COLORREF, const wchar_t*) {}
int SurfTextW(const wchar_t* text) { return text ? (int)wcslen(text) * 8 : 0; }
int SurfTextWFont(unsigned long, const wchar_t* text) { return text ? (int)wcslen(text) * 8 : 0; }
int SurfWrapDesign(int y, COLORREF, const wchar_t*, int) { return y + 20; }
void SurfColor(int, int, int, int) {}
void SurfLine(int, int, int, int) {}
void SurfFill(int, int, int, int) {}
void SurfOutline(int, int, int, int) {}
bool MenuEnsureSurf() { return true; }
void MenuShellEnsureFont(int) {}
unsigned long MenuOutlineTipFont() { return 1; }

// ---- desktop side effects never leave the fixture ----------------------------------
static int WINAPI NoMessageBoxW(HWND, LPCWSTR, LPCWSTR, UINT) { return IDNO; }
static int WINAPI NoMessageBoxA(HWND, LPCSTR, LPCSTR, UINT) { return IDNO; }
static HINSTANCE WINAPI NoShellExecuteW(HWND, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, INT) { return (HINSTANCE)2; }
static HINSTANCE WINAPI NoShellExecuteA(HWND, LPCSTR, LPCSTR, LPCSTR, LPCSTR, INT) { return (HINSTANCE)2; }
static BOOL WINAPI NoShellExecuteExW(SHELLEXECUTEINFOW*) { return FALSE; }
static BOOL WINAPI NoCreateProcessW(LPCWSTR, LPWSTR, LPSECURITY_ATTRIBUTES, LPSECURITY_ATTRIBUTES, BOOL, DWORD,
	LPVOID, LPCWSTR, LPSTARTUPINFOW, LPPROCESS_INFORMATION) { SetLastError(ERROR_ACCESS_DENIED); return FALSE; }
static BOOL WINAPI NoCreateProcessA(LPCSTR, LPSTR, LPSECURITY_ATTRIBUTES, LPSECURITY_ATTRIBUTES, BOOL, DWORD,
	LPVOID, LPCSTR, LPSTARTUPINFOA, LPPROCESS_INFORMATION) { SetLastError(ERROR_ACCESS_DENIED); return FALSE; }
static BOOL WINAPI NoOpenClipboard(HWND) { return FALSE; }
static UINT WINAPI NoSendInput(UINT, LPINPUT, int) { return 0; }
static std::set<int> s_down;  // synthetic physical keys
static SHORT WINAPI FakeAsyncKeyState(int vk) { return s_down.count(vk) ? (SHORT)0x8000 : 0; }
static HWND const kGameWindow = (HWND)(INT_PTR)0x1234;
static HWND WINAPI FakeForegroundWindow() { return kGameWindow; }
static HWND WINAPI FakeFindWindowA(LPCSTR name, LPCSTR) {
	return name && !strcmp(name, "Valve001") ? kGameWindow : nullptr;
}
static DWORD WINAPI FakeWindowThread(HWND w, DWORD* pid) {
	if (w != kGameWindow) return 0;
	if (pid) *pid = GetCurrentProcessId();
	return GetCurrentThreadId();
}
static BOOL WINAPI FakeIsWindow(HWND w) { return w == kGameWindow; }

static void Replace(const char* name, void* with) {
	auto base = (BYTE*)GetModuleHandleW(nullptr);
	auto nt = (IMAGE_NT_HEADERS*)(base + ((IMAGE_DOS_HEADER*)base)->e_lfanew);
	auto dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
	for (auto d = (IMAGE_IMPORT_DESCRIPTOR*)(base + dir.VirtualAddress); d->Name; ++d) {
		auto names = (IMAGE_THUNK_DATA*)(base + d->OriginalFirstThunk);
		auto slots = (IMAGE_THUNK_DATA*)(base + d->FirstThunk);
		for (; names->u1.AddressOfData; ++names, ++slots) {
			if (names->u1.Ordinal & IMAGE_ORDINAL_FLAG) continue;
			auto import = (IMAGE_IMPORT_BY_NAME*)(base + names->u1.AddressOfData);
			if (strcmp((const char*)import->Name, name)) continue;
			DWORD old = 0;
			VirtualProtect(slots, sizeof(*slots), PAGE_READWRITE, &old);
			slots->u1.Function = (DWORD_PTR)with;
					VirtualProtect(slots, sizeof(*slots), old, &old);
		}
	}
}

// ---- state ------------------------------------------------------------------------
using Lines = std::vector<std::string>;
static Lines Snapshot() {
	SkeetoSettingsSnapshot snapshot;
	if (!SkeetoSettingsSaveAll(snapshot)) std::abort();
	std::string_view text(snapshot.Data(), snapshot.Size());
	Lines out;
	while (!text.empty()) {
		const auto end = text.find('\n');
		const auto length = end == text.npos ? text.size() : end + 1;
		out.emplace_back(text.substr(0, length));
		text.remove_prefix(length);
	}
	return out;
}
static std::string KeyOf(const std::string& line) { return line.substr(0, line.find('=')); }
static std::string Changed(const Lines& a, const Lines& b) {
	if (a == b) return "[]";
	std::unordered_map<std::string_view, int> counts;
	counts.reserve(a.size());
	for (const auto& line : a) ++counts[line];
	for (const auto& line : b) --counts[line];
	std::set<std::string> keys;
	for (const auto& [line, delta] : counts)
		if (delta) keys.insert(KeyOf(std::string(line)));
	std::string out = "[";
	for (const auto& k : keys) out += (out.size() > 1 ? "," : "") + Json(k);
	return out + "]";
}

static Lines s_start;  // settings every action starts from
static void Load(const Lines& lines) {
	SkeetoSettingsResetAll();
	for (const auto& l : lines) SkeetoSettingsLoadLine(l.c_str());
}
static Lines Perturb(const Lines& defaults) {
	Lines out;
	for (const auto& line : defaults) {
		const size_t eq = line.find('=');
		if (eq == std::string::npos) { out.push_back(line); continue; }
		std::string value = line.substr(eq + 1);
		while (!value.empty() && (value.back() == '\n' || value.back() == '\r')) value.pop_back();
		char* end = nullptr;
		const long v = strtol(value.c_str(), &end, 10);
		if (value.empty() || *end) { out.push_back(line); continue; }
		const long next = v == 0 ? 1 : v == 1 ? 0 : v + 1;
		out.push_back(line.substr(0, eq + 1) + std::to_string(next) + "\n");
	}
	return out;
}

static Lines s_outstanding;  // an unrelated delayed edit that must survive the action

static bool g_withOutstanding, g_numpad;
static void Fresh(int page, int sub) {
	g_run = true;
	g_menuVisible = true;
	g_menuParked = false;
	g_paintInGame = true;
	Load(s_start);
	MenuReturnReset();
	MenuNavigate(0);
	MenuNavigate(page, sub);
	CancelDeferredSettingsSave();
	s_saves = 0;
	s_cmds.clear();
}

static void Paint() {
	s_lines.clear();
	MenuPaintEngine();
}
static std::string PaintedRows() {
	std::string out = "[";
	for (const auto& [y, text] : s_lines) {
		(void)y;
		out += (out.size() > 1 ? "," : "") + Json(Utf8(text));
	}
	return out + "]";
}

template <class F>
static bool Guard(F f) {
	__try { f(); return true; }
	__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// One physical key press through the production polling path: edge down, then released.
static void Tap(int vk, bool shift) {
	s_down.clear();
	MenuPollPaintKeys();
	s_down.insert(vk);
	if (shift) { s_down.insert(VK_SHIFT); s_down.insert(VK_LSHIFT); }
	MenuPollPaintKeys();
	s_down.clear();
	MenuPollPaintKeys();
}

static std::string FileText() {
	char dir[MAX_PATH]{};
	SkeetoGameRoot(dir, sizeof(dir));
	const std::string path = std::string(dir) + "\\skeeto_setting.ini";
	// Flush exactly as the worker would. The input callback may only queue.
	if (GetFileAttributesA(path.c_str()) != INVALID_FILE_ATTRIBUTES) std::abort();
	SettingsWriterPump(path.c_str());
	FILE* f = nullptr;
	fopen_s(&f, path.c_str(), "r");
	if (!f) return {};
	std::string out;
	char buf[4096];
	while (fgets(buf, sizeof(buf), f)) out += buf;
	fclose(f);
	return out;
}
static void DeleteSettingsFile() {
	char dir[MAX_PATH]{};
	SkeetoGameRoot(dir, sizeof(dir));
	DeleteFileA((std::string(dir) + "\\skeeto_setting.ini").c_str());
}

// Digits of the rows that carry the selection marker in the current painting.
static std::string Marked() {
	Guard(Paint);
	std::string out;
	for (const auto& [y, text] : s_lines) {
		(void)y;
		const size_t last = text.find_last_not_of(L' ');
		if (text.size() > 2 && text[0] == L'[' && last != std::wstring::npos && text[last] == L'<') out += (char)text[1];
	}
	return out;
}

static void Record(const char* page, int sub, const char* op, int digit, int vk, bool shift = false) {
	DeleteSettingsFile();
	if (g_withOutstanding) {
		for (const auto& line : s_outstanding) SkeetoSettingsLoadLine(line.c_str());
		RequestDeferredSettingsSave(GetTickCount() + 60000u);
	} else {
		CancelDeferredSettingsSave();
	}
	const std::string markedBefore = Marked();
	const std::string paintedBefore = PaintedRows();
	const Lines before = Snapshot();
	s_saves = 0;
	s_cmds.clear();
	const bool ok = Guard([&] { Tap(vk, shift); });
	const int saves = s_saves;
	const bool deferred = DeferredSettingsSavePending();
	const Lines after = Snapshot();
	// The file the action wrote must reload as the state it left behind.
	int fileMatches = -1, kept = -1;
	if (saves) {
		const std::string file = FileText();
		std::string expected;
		for (const auto& l : after) expected += l;
		fileMatches = file == expected ? 1 : 0;
		if (g_withOutstanding) {
			kept = 1;
			for (const auto& line : s_outstanding)
				if (file.find(line) == std::string::npos) kept = 0;
		}
	}
	const std::string markedAfter = g_menuVisible ? Marked() : std::string();
	const bool repainted = g_menuVisible && PaintedRows() != paintedBefore;
	std::string cmds = "[";
	for (const auto& c : s_cmds) cmds += (cmds.size() > 1 ? "," : "") + Json(c);
	cmds += "]";
	printf("{\"page\":\"%s\",\"sub\":%d,\"op\":\"%s\",\"digit\":%d,\"ok\":%d,\"saves\":%d,\"deferred\":%d,"
		"\"file\":%d,\"kept\":%d,\"changed\":%s,\"dest\":[%d,%d],\"choice\":%d,\"visible\":%d,\"cmds\":%s,\"marked\":[\"%s\",\"%s\"],\"repainted\":%d}\n",
		page, sub, op, digit, ok ? 1 : 0, saves, deferred ? 1 : 0, fileMatches, kept, Changed(before, after).c_str(),
		g_menuPage, g_menuSub, MenuChoiceDigit(), g_menuVisible ? 1 : 0, cmds.c_str(), markedBefore.c_str(), markedAfter.c_str(), repainted ? 1 : 0);
}

// Hold one arrow on a page through the production movement tick, then release.
static void Move(int page, const char* direction, bool shift) {
	Fresh(page, 0);
	g_engine = reinterpret_cast<decltype(g_engine)>(1);  // only its presence is checked
	g_paintTid = GetCurrentThreadId();
	Guard(MenuTick);
	s_down.insert(!strcmp(direction, "right") ? VK_RIGHT : VK_DOWN);
	if (shift) s_down.insert(VK_SHIFT);
	Guard(MenuTick);
	s_down.clear();
	Guard(MenuTick);
	const bool deferred = DeferredSettingsSavePending();
	const int saves = s_saves;
	Guard(Paint);
	printf("{\"op\":\"done\",\"saves\":%d,\"deferred\":%d,\"rows\":%s}\n", saves, deferred ? 1 : 0, PaintedRows().c_str());
}

// Round trip of the exercise settings: defaults, clamp, save, reload, missing keys.
static std::string Exercise() {
	std::string out = "[";
	for (const auto& line : Snapshot())
		if (!line.rfind("exercise_", 0)) out += (out.size() > 1 ? "," : "") + Json(line.substr(0, line.find_last_not_of("\r\n") + 1));
	return out + "]";
}
static void Fields() {
	const std::string defaults = Exercise();
	SkeetoSettingsLoadLine("exercise_toggle=1\n");
	SkeetoSettingsLoadLine("exercise_count=99\n");
	const std::string clamped = Exercise();
	DeleteSettingsFile();
	SaveSettings();
	const std::string file = FileText();
	Lines saved;
	for (size_t at = 0, end; at < file.size(); at = end + 1) {
		end = file.find('\n', at);
		if (end == std::string::npos) end = file.size() - 1;
		saved.push_back(file.substr(at, end - at + 1));
	}
	Load(saved);
	const std::string reloaded = Exercise();
	Lines without;
	for (const auto& line : saved)
		if (line.rfind("exercise_", 0)) without.push_back(line);
	Load(without);
	printf("{\"op\":\"done\",\"defaults\":%s,\"clamped\":%s,\"reloaded\":%s,\"missing\":%s}\n",
		defaults.c_str(), clamped.c_str(), reloaded.c_str(), Exercise().c_str());
}

// One scenario per process so no selection or edge state leaks between digits.
static void Scenario(const char* name, int page, int sub, int digit) {
	Fresh(page, sub);
	const bool ok = Guard(Paint);
	if (digit < 0) {
		printf("{\"page\":\"%s\",\"sub\":%d,\"op\":\"paint\",\"ok\":%d,\"saves\":%d,\"deferred\":%d,\"rows\":%s}\n",
			name, sub, ok ? 1 : 0, s_saves, DeferredSettingsSavePending() ? 1 : 0, PaintedRows().c_str());
		Record(name, sub, "bare+", 0, VK_OEM_PLUS);
		Fresh(page, sub);
		Record(name, sub, "bare-", 0, VK_OEM_MINUS);
		Fresh(page, sub);
		Record(name, sub, "left", 0, VK_LEFT);
		Fresh(page, sub);
		Record(name, sub, "right", 0, VK_RIGHT);
		return;
	}
	if (g_numpad) {
		Record(name, sub, "numpad", digit, VK_NUMPAD0 + digit);
		return;
	}
	Record(name, sub, "press", digit, '0' + digit);
	if (!digit || g_menuPage != page || g_menuSub != sub || !g_menuVisible) return;
	if (MenuChoiceDigit() == digit) {
		Record(name, sub, "adjust+", digit, VK_OEM_PLUS);
		Record(name, sub, "adjust-", digit, VK_SUBTRACT);
		Record(name, sub, "shift+", digit, VK_ADD, true);
		Record(name, sub, "deselect", digit, '0' + digit);
	} else {
		// Specialized pages keep their own selection; drive it after the press.
		Record(name, sub, "after+", digit, VK_OEM_PLUS);
		Record(name, sub, "after-", digit, VK_OEM_MINUS);
		Record(name, sub, "shift+", digit, VK_ADD, true);
		Record(name, sub, "again", digit, '0' + digit);
	}
}

// Every emitted key is fed to every other module's production parser. Any change in any
// module's saved output means a second parser claims the key.
static std::string Output(const SkeetoSettingsModule& m) {
	SkeetoSettingsSnapshot out;
	if (m.fields) SkeetoSettingsFieldsSave(out, m.fields, m.fieldCount);
	else if (m.save) m.save(out);
	if (!out.Valid()) std::abort();
	return std::string(out.Data(), out.Size());
}
static void Feed(const SkeetoSettingsModule& m, const std::string& key, const char* value) {
	SkeetoSettingsFieldsLoad(m.fields, m.fieldCount, key.c_str(), value, m.exactKeys);
	if (m.load) m.load(key.c_str(), value);
}
static void Claims() {
	const int count = SkeetoSettingsModuleCount();
	std::map<std::string, int> owners;  // key -> module that writes it
	for (int i = 0; i < count; ++i) {
		const auto& module = *SkeetoSettingsModuleAt(i);
		std::set<std::string> declared;
		for (int j = 0; j < module.fieldCount; ++j)
			if (module.fields[j].key) declared.insert(module.fields[j].key);
		if (module.claims) module.claims(&declared, [](void* ctx, const char* key) {
			static_cast<std::set<std::string>*>(ctx)->insert(key);
		});
		const std::string text = Output(module);
		for (size_t at = 0, end; at < text.size(); at = end + 1) {
			end = text.find('\n', at);
			if (end == std::string::npos) end = text.size();
			const size_t eq = text.find('=', at);
			if (eq == std::string::npos || eq >= end || eq == at) continue;
			const auto key = text.substr(at, eq - at);
			if (!declared.count(key)) {
				printf("Undeclared settings key %s emitted by %s\n", key.c_str(), module.name);
				exit(1);
			}
			owners.emplace(key, i);
		}
	}
	// A case variant still belongs to the writer; an index far past the range belongs to nobody.
	std::map<std::string, int> variants;
	for (const auto& [key, owner] : owners) {
		std::string upper = key;
		for (char& c : upper) c = (char)toupper((unsigned char)c);
		if (!owners.count(upper)) variants.emplace(upper, owner);
		const size_t stem = key.find_last_not_of("0123456789") + 1;
		if (stem < key.size() && !owners.count(key.substr(0, stem) + "999"))
			variants.emplace(key.substr(0, stem) + "999", -1);
	}
	std::map<std::string, int> probes = owners;
	probes.insert(variants.begin(), variants.end());
	std::map<std::string, std::set<std::string>> claimed;
	for (int j = 0; j < count; ++j) {
		const SkeetoSettingsModule& m = *SkeetoSettingsModuleAt(j);
		for (const char* value : { "1\n", "0\n", "7\n" }) {
			SkeetoSettingsResetAll();
			const Lines base = Snapshot();
			for (const auto& [key, owner] : probes)
				if (owner != j) Feed(m, key, value);
			if (Snapshot() == base) continue;
			for (const auto& [key, owner] : probes) {  // rare: find which keys did it
				if (owner == j) continue;
				SkeetoSettingsResetAll();
				const Lines before = Snapshot();
				Feed(m, key, value);
				if (Snapshot() != before) claimed[key].insert(m.name);
			}
		}
	}
	for (const auto& [key, owner] : probes) {
		std::string others;
		for (const auto& name : claimed[key]) others += (others.empty() ? "" : ",") + Json(name);
		printf("{\"op\":\"claim\",\"key\":%s,\"owner\":%s,\"others\":[%s]}\n",
			Json(key).c_str(), Json(owner < 0 ? "none" : SkeetoSettingsModuleAt(owner)->name).c_str(), others.c_str());
	}
}

static const struct { const char* name; int page; } kPages[] = {
#define SKEETO_MENU_ROUTE(page, ...) { #page, page },
#include "menu/shell/skeeto_menu_routes.inl"
#undef SKEETO_MENU_ROUTE
};

static bool SearchKept(const wchar_t* expected) {
	wchar_t query[skmenufind::kQueryLimit + 1]{};
	MenuDiscoveryCopyQuery(query, _countof(query));
	return !wcscmp(query, expected);
}

static bool OpenSearchTarget(const wchar_t* query, int page, int sub, int row) {
	MenuReturnFrame search{};
	search.parentPage = kMenuPageSearch;
	search.parentNavSelection = search.parentRadarSelection = -1;
	wcscpy_s(search.discoveryQuery, query);
	MenuDiscoveryRestore(search);
	// Derive the expected row independently of the live menu's result cache.
	skmenufind::Index<_countof(kMenuDiscoveryEntries)> index(kMenuDiscoveryEntries);
	if (!index.Search(query) || !SearchKept(index.query)) return false;
	int found = -1;
	for (int i = 0; i < index.count; ++i) {
		const auto& target = kMenuDiscoveryEntries[index.results[i].index].target;
		if (target.page == page && target.sub == sub && target.row == row) { found = i; break; }
	}
	if (found < 0) return false;
	constexpr int rows = kMenuDiscoveryPerPage; // The driver uses the standard-height layout.
	MenuNavigate(kMenuPageSearch, found / rows);
	MenuProcessKey(2 + found % rows);
	return g_menuPage == page;
}

// Follow each catalog link in a page's displayed language. The caller checks
// the strings independently, so a missing translation cannot pass by fallback.
static void CheckPageSearch(int page, bool english) {
	for (const auto& entry : kMenuDiscoveryEntries) {
		const auto& target = entry.target;
		if (target.page != page || !target.row) continue;
		Fresh(kMenuPageRoot, 0);
		g_uiLang = english ? 2 : 1;
		MenuShellLanguagePublish();
		const auto before = Snapshot();
		const auto* query = english ? entry.nameEn : entry.nameZh;
		const bool opened = OpenSearchTarget(query, page, target.sub, target.row)
			&& g_menuSub == target.sub && MenuDiscoveryAnchor() == &entry - kMenuDiscoveryEntries;
		Paint();
		const bool passive = !MenuChoiceDigit() && HudLayoutSubPage() && HudMenuCustomPaintPage();
		MenuProcessKey(0);
		const bool back = g_menuPage == kMenuPageSearch && SearchKept(query);
		const bool clean = !s_saves && !DeferredSettingsSavePending() && Snapshot() == before;
		printf("{\"query\":%s,\"row\":%d,\"opened\":%d,\"passive\":%d,\"back\":%d,\"clean\":%d,\"rows\":%s}\n",
			Json(Utf8(query)).c_str(), target.row, opened, passive, back, clean, PaintedRows().c_str());
	}
}

// Use the real menu entry, hold gate and axis settings. Geometry is the
// last completed frame; the headless driver has no game window to measure.
static void CheckPanelMove() {
	Fresh(kMenuPageMenuStyle, 0);
	const int initial = g_menuStyle.theme;
	MenuProcessKey(1);
	const bool selected = skmenuart::themes[initial].label.id == UiId::MenuRush &&
		MenuChoiceDigit() == 1 && g_menuStyle.theme == initial && !s_saves;
	for (int i = 0; i < initial; ++i) MenuRouteAdjust(-1);
	const Lines classic = Snapshot();
	MenuRouteAdjust(-1);
	const bool wrapped = g_menuStyle.theme == skmenuart::lastTheme;
	Load(classic);
	const bool theme = selected && wrapped && g_menuStyle.theme == 0;
	Fresh(kMenuPageMenuStyle, 0);
	g_menuClientCw = 1920; g_menuClientCh = 1080;
	g_menuW = 600; g_menuH = 440;
	SkeetoSettingsLoadLine("menu_align_x=0\n");
	SkeetoSettingsLoadLine("menu_align_y=1\n");
	SkeetoSettingsLoadLine("menu_pos_x=-1\n");
	SkeetoSettingsLoadLine("menu_pos_y=-1\n");
	MenuPlacePanelXY();
	CancelDeferredSettingsSave();
	s_saves = 0;
	const bool browsing = !MenuRouteMove(g_menuPage);
	MenuProcessKey(3);
	s_down.clear();
	MenuTick();
	s_down.insert(VK_RIGHT);
	MenuPollPaintKeys();
	MenuTick();
	const bool fine = browsing && MenuPositionEditing() && g_menuSub == 0 &&
		g_menuOx == kMenuMargin + 1 && g_menuStyle.posY == -1 && !s_saves && DeferredSettingsSavePending();
	s_down.clear();
	MenuPollPaintKeys();
	MenuTick();
	s_down.insert(VK_SHIFT);
	s_down.insert(VK_DOWN);
	MenuTick();
	s_down.clear();
	MenuTick();
	const bool fast = g_menuOy == 330;
	const int x = g_menuOx, y = g_menuOy;
	g_menuW = 1920; g_menuH = 1080;
	MenuPlacePanelXY();
	const bool full = !g_menuOx && !g_menuOy && !MenuMovePanelBy(1, 1);
	g_menuW = 600; g_menuH = 440;
	MenuPlacePanelXY();
	const bool restored = g_menuOx == x && g_menuOy == y;
	MenuMovePanelBy(1920, 1080);
	g_menuClientCw = 1280; g_menuClientCh = 720;
	MenuPlacePanelXY();
	const bool edge = g_menuOx == 680 && g_menuOy == 280 && !MenuMovePanelBy(1, 1);
	MenuMovePanelBy(-1920, -1080);
	const bool origin = !g_menuOx && !g_menuOy;
	MenuProcessKey(3);
	const bool cancelled = !MenuPositionEditing();
	MenuProcessKey(3);
	MenuProcessKey(0);
	const bool stayed = g_menuPage == kMenuPageMenuStyle && g_menuSub == 0 && !MenuPositionEditing();
	MenuNavigate(kMenuPageMenuStyle, 0);
	MenuProcessKey(4);
	MenuRouteAdjust(1);
	const bool reset = g_menuStyle.posX == -1 && g_menuStyle.posY == 0;
	printf("{\"op\":\"panel\",\"theme\":%d,\"fine\":%d,\"fast\":%d,\"full\":%d,\"restored\":%d,"
		"\"edge\":%d,\"origin\":%d,\"cancel\":%d,\"stay\":%d,\"reset\":%d}\n",
		theme, fine, fast, full, restored, edge, origin, cancelled, stayed, reset);
}

static void CheckInfectedCounts() {
	// Back must restore the source category, including pages that used to
	// override the return subpage in their own key handlers.
	auto roundTrip = [](int sub, int digit, int page) {
		Fresh(kMenuPageCustomHudHub, sub);
		MenuProcessKey(digit);
		const bool opened = g_menuPage == page;
		MenuProcessKey(0);
		return opened && g_menuPage == kMenuPageCustomHudHub && g_menuSub == sub;
	};
	const bool back = roundTrip(3, 3, kMenuPageSiWarningHud)
		&& roundTrip(5, 6, kMenuPageTabBoard) && roundTrip(5, 7, kMenuPageChapStats);
	Fresh(kMenuPageCustomHudHub, 3);
	MenuProcessKey(1);
	const bool opened = g_menuPage == kMenuPageSiPresenceHud;
	auto before = Snapshot();
	MenuProcessKey(3);
	const auto common = Changed(before, Snapshot());
	before = Snapshot();
	MenuProcessKey(4);
	const bool selected = MenuChoiceDigit() == 4 && before == Snapshot();
	MenuRouteAdjust(1);
	const auto scale = Changed(before, Snapshot());
	MenuProcessKey(0);
	const bool returned = g_menuPage == kMenuPageCustomHudHub && g_menuSub == 3;
	printf("{\"op\":\"presence\",\"open\":%d,\"common\":%s,\"selected\":%d,\"scale\":%s,\"back\":%d}\n",
		opened, common.c_str(), selected, scale.c_str(), returned && back);
}

static void CheckSupportPage() {
	Fresh(kMenuPageRoot, 0);
	const Lines before = Snapshot();
	auto shortcut = [](int key, int sub) {
		MenuNavigate(kMenuPageRoot, sub);
		Tap(VK_OEM_MINUS, false);
		if (g_menuPage != kMenuPageRoot) return false;
		Tap(key, false);
		if (g_menuPage != kMenuPageSponsor) return false;
		Tap('1', false);
		Tap(VK_ADD, false);
		if (g_menuPage != kMenuPageSponsor) return false;
		Tap('0', false);
		return g_menuPage == kMenuPageRoot && g_menuSub == sub && !MenuReturnDepth();
	};
	const int last = MenuPageSubCount(kMenuPageRoot) - 1;
	const bool home = shortcut('2', 0) && shortcut(VK_NUMPAD2, 0)
		&& shortcut(VK_OEM_PLUS, 0) && shortcut(VK_ADD, last);
	MenuNavigate(kMenuPageRoot, last);
	Tap('8', false);
	Tap(VK_ADD, false);
	const bool scoped = g_menuPage == kMenuPageHelpDebug;
	Tap('5', false);
	const bool about = g_menuPage == kMenuPageSponsor;
	Tap(VK_NUMPAD0, false);
	const bool back = g_menuPage == kMenuPageHelpDebug;
	auto search = [](const wchar_t* query) {
		if (!OpenSearchTarget(query, kMenuPageSponsor, 0, 0)) return false;
		MenuProcessKey(0);
		return g_menuPage == kMenuPageSearch && SearchKept(query);
	};
	const bool found = search(L"支持作者") && search(L"赞助 Skeeto") && search(L"Support Skeeto");
	MenuNavigate(kMenuPageRoot);
	Tap(VK_ADD, false);
	Tap(VK_ESCAPE, false);
	const bool close = !g_menuVisible && !MenuReturnDepth();
	const bool passive = !s_saves && !DeferredSettingsSavePending() && Snapshot() == before;
	printf("{\"op\":\"support\",\"home\":%d,\"scope\":%d,\"about\":%d,\"back\":%d,\"search\":%d,\"close\":%d,\"passive\":%d}\n",
		home, scoped, about, back, found, close, passive);
}

static void Remediate() {
	g_engine = reinterpret_cast<decltype(g_engine)>(1);
	g_paintTid = GetCurrentThreadId();
	g_paintInGame = true;
	g_menuVisible = true;
	g_menuParked = false;
	g_mainUiMenuContext = false;
	g_mainUiInputReady = true;
	s_saves = 0;
	const unsigned long long filter0 = g_supplyScanFilter;
	const unsigned gate0 = g_supplyScanCatGate;
	MenuNavigate(kMenuPageRoot);
	const int guns = OpenSearchTarget(L"Guns", kMenuPageSupplyScanFilter, 0, 3) ? 1 : 0;
	const int catEnter = g_supplyScanFilterCat;
	MenuProcessKey(3);
	const int catGuns = g_supplyScanFilterCat;
	const int openSame = g_supplyScanFilter == filter0 && g_supplyScanCatGate == gate0 ? 1 : 0;
	const int savesOpen = s_saves;
	MenuProcessKey(0);
	const int pageBack = g_menuPage;
	const int queryKept = SearchKept(L"Guns") ? 1 : 0;
	OpenSearchTarget(L"Guns", kMenuPageSupplyScanFilter, 0, 3);
	const int catAgain = g_supplyScanFilterCat;
	MenuProcessKey(3);
	const int againSame = g_supplyScanFilter == filter0 && g_supplyScanCatGate == gate0 ? 1 : 0;
	const int savesAgain = s_saves;
	printf("{\"op\":\"search\",\"guns\":%d,\"catEnter\":%d,\"catGuns\":%d,\"openSame\":%d,\"savesOpen\":%d,"
		"\"pageBack\":%d,\"queryKept\":%d,\"catAgain\":%d,\"againSame\":%d,\"savesAgain\":%d}\n",
		guns, catEnter, catGuns, openSame, savesOpen, pageBack, queryKept, catAgain, againSame, savesAgain);

	MenuProcessKey(3);
	const int savesToggle = s_saves;
	const unsigned long long filterToggle = g_supplyScanFilter;
	printf("{\"op\":\"toggle\",\"saves\":%d,\"changed\":%d}\n", savesToggle, filterToggle != filter0 ? 1 : 0);

	MenuProcessKey(0);
	MenuForceClose();
	g_menuVisible = true;
	g_menuParked = false;
	const int reopen = OpenSearchTarget(L"Guns", kMenuPageSupplyScanFilter, 0, 3) ? 1 : 0;
	const int catReopen = g_supplyScanFilterCat;
	MenuProcessKey(3);
	const int reopenSame = g_supplyScanFilter == filterToggle ? 1 : 0;
	printf("{\"op\":\"reopen\",\"opened\":%d,\"cat\":%d,\"same\":%d,\"saves\":%d}\n",
		reopen, catReopen, reopenSame, s_saves);

	MenuProcessKey(0);
	const wchar_t* queries[] = { L"Medical", L"Throwables", L"Guns", L"Melee", L"Ammo" };
	for (int row = 1; row <= 5; ++row) {
		const unsigned long long before = g_supplyScanFilter;
		const int openedOk = OpenSearchTarget(queries[row - 1], kMenuPageSupplyScanFilter, 0, row) ? 1 : 0;
		const int enter = g_supplyScanFilterCat;
		MenuProcessKey(row);
		const int opened = g_supplyScanFilterCat;
		MenuProcessKey(0);
		OpenSearchTarget(queries[row - 1], kMenuPageSupplyScanFilter, 0, row);
		const int againEnter = g_supplyScanFilterCat;
		MenuProcessKey(row);
		printf("{\"op\":\"category\",\"row\":%d,\"found\":%d,\"enter\":%d,\"opened\":%d,\"againEnter\":%d,\"again\":%d,\"same\":%d}\n",
			row, openedOk, enter, opened, againEnter, g_supplyScanFilterCat, g_supplyScanFilter == before ? 1 : 0);
	}

	MenuProcessKey(0);
	OpenSearchTarget(L"Guns", kMenuPageSupplyScanFilter, 0, 3);
	MenuProcessKey(3);
	const int detailPages = SupplyScanFilterPageCount();
	unsigned long long beforeDetail = g_supplyScanFilter;
	int detailCat = g_supplyScanFilterCat;
	if (detailPages > 1) {
		MenuNavigate(kMenuPageSupplyScanFilter, 1);
		detailCat = g_supplyScanFilterCat;
		MenuProcessKey(1);
	}
	const unsigned long long afterDetail = g_supplyScanFilter;
	MenuProcessKey(0);
	OpenSearchTarget(L"Guns", kMenuPageSupplyScanFilter, 0, 3);
	const int detailAgain = g_supplyScanFilterCat;
	MenuProcessKey(3);
	printf("{\"op\":\"detail\",\"pages\":%d,\"cat\":%d,\"changed\":%d,\"again\":%d,\"same\":%d}\n",
		detailPages, detailCat, afterDetail != beforeDetail ? 1 : 0, detailAgain,
		g_supplyScanFilter == afterDetail ? 1 : 0);

	const int medical = OpenSearchTarget(L"Medical", kMenuPageSupplyScanFilter, 0, 1) ? 1 : 0;
	const int medicalEnter = g_supplyScanFilterCat;
	printf("{\"op\":\"second\",\"found\":%d,\"cat\":%d}\n", medical, medicalEnter);

	g_uiLang = 2;
	const int en = OpenSearchTarget(L"Guns", kMenuPageSupplyScanFilter, 0, 3) ? 1 : 0;
	g_uiLang = 1;
	const int zh = OpenSearchTarget(L"枪械", kMenuPageSupplyScanFilter, 0, 3) ? 1 : 0;
	g_uiLang = 2;
	const int tab = OpenSearchTarget(L"Background color", kMenuPageTabBoardStyle, 0, 6) ? 1 : 0;
	const int tabPage = g_menuPage;
	g_uiLang = 1;
	const int chapter = OpenSearchTarget(L"背景颜色", kMenuPageChapStatsStyle, 0, 6) ? 1 : 0;
	const int chapterPage = g_menuPage;
	g_uiLang = 0;
	printf("{\"op\":\"language\",\"en\":%d,\"zh\":%d,\"tab\":%d,\"tabPage\":%d,\"chapter\":%d,\"chapterPage\":%d}\n",
		en, zh, tab, tabPage, chapter, chapterPage);

	const Lines beforeStyle = Snapshot();
	MenuNavigate(kMenuPageTabBoardStyle);
	MenuProcessKey(1);
	Tap(VK_OEM_PLUS, false);
	const Lines afterStyle = Snapshot();
	int tabChanged = 0, chapChanged = 0;
	for (const auto& line : afterStyle) {
		const bool inBefore = std::find(beforeStyle.begin(), beforeStyle.end(), line) != beforeStyle.end();
		if (inBefore) continue;
		if (!line.rfind("tab_board_style_", 0)) tabChanged = 1;
		if (!line.rfind("chapter_stats_style_", 0)) chapChanged = 1;
	}
	printf("{\"op\":\"style\",\"tab\":%d,\"chap\":%d}\n", tabChanged, chapChanged);

	MenuNavigate(kMenuPageSupplyScan, 1);
	const int parentEnterPage = g_menuPage;
	MenuProcessKey(2);
	const int parentCat = g_supplyScanFilterCat;
	const int parentPage = g_menuPage;
	MenuProcessKey(3);
	const int parentOpened = g_supplyScanFilterCat;
	MenuProcessKey(0);
	const int parentBack = g_supplyScanFilterCat;
	printf("{\"op\":\"parent\",\"from\":%d,\"enter\":%d,\"page\":%d,\"opened\":%d,\"back\":%d,\"backPage\":%d}\n",
		parentEnterPage, parentCat, parentPage, parentOpened, parentBack, g_menuPage);

	MenuNavigate(kMenuPageSupplyRadar);
	MenuProcessKey(3);
	const int radarSel = RadarMenuSelectionForReturn();
	MenuProcessKey(9);
	const int radarChild = g_menuPage;
	MenuProcessKey(0);
	printf("{\"op\":\"radar\",\"sel\":%d,\"child\":%d,\"back\":%d,\"restored\":%d}\n",
		radarSel, radarChild, g_menuPage, RadarMenuSelectionForReturn());

	MenuForceClose();
	g_menuVisible = true;
	g_menuParked = false;
	g_paintInGame = false;
	g_mainUiMenuContext = true;
	g_mainUiInputReady = true;
	MenuNavigate(kMenuPageSiWarningHud);
	Guard(MenuTick);
	const int x0 = g_siWarningHud.position.x;
	s_down.insert(VK_RIGHT);
	Guard(MenuTick);
	const int x1 = g_siWarningHud.position.x;
	g_mainUiInputReady = false;
	MenuCancelHudHold();
	Sleep(600);
	g_mainUiInputReady = true;
	Guard(MenuTick);
	const int xResume = g_siWarningHud.position.x;
	s_down.clear();
	Guard(MenuTick);
	s_down.insert(VK_RIGHT);
	Guard(MenuTick);
	const int xRepress = g_siWarningHud.position.x;
	s_down.clear();
	Guard(MenuTick);
	printf("{\"op\":\"focus\",\"x0\":%d,\"x1\":%d,\"resume\":%d,\"repress\":%d}\n", x0, x1, xResume, xRepress);

	s_down.insert(VK_RIGHT);
	Guard(MenuTick);
	const int beforePark = g_siWarningHud.position.x;
	g_mainUiInputReady = false;
	Guard(MenuTick);
	Sleep(600);
	g_mainUiInputReady = true;
	Guard(MenuTick);
	const int parkedResume = g_siWarningHud.position.x;
	s_down.clear();
	Guard(MenuTick);
	printf("{\"op\":\"park\",\"before\":%d,\"resume\":%d}\n", beforePark, parkedResume);

	const int held = g_siWarningHud.position.x;
	s_down.insert(VK_LEFT);
	s_down.insert(VK_RIGHT);
	MenuCancelHudHold();
	Guard(MenuTick);
	const int opposed = g_siWarningHud.position.x;
	s_down.clear();
	Guard(MenuTick);
	printf("{\"op\":\"opposed\",\"held\":%d,\"after\":%d}\n", held, opposed);

	s_down.insert(VK_RIGHT);
	Guard(MenuTick);
	MenuForceClose();
	g_menuVisible = true;
	MenuNavigate(kMenuPageSiWarningHud);
	const int beforeReopen = g_siWarningHud.position.x;
	Guard(MenuTick);
	const int reopenMove = g_siWarningHud.position.x;
	s_down.clear();
	Guard(MenuTick);
	printf("{\"op\":\"reopenmove\",\"before\":%d,\"after\":%d}\n", beforeReopen, reopenMove);

	s_down.insert(VK_RIGHT);
	Guard(MenuTick);
	MenuNavigate(kMenuPageTongueCutHud);
	const int tongue0 = g_tongueCutOffX;
	Guard(MenuTick);
	const int tongueHeld = g_tongueCutOffX;
	s_down.clear();
	Guard(MenuTick);
	printf("{\"op\":\"switch\",\"before\":%d,\"after\":%d}\n", tongue0, tongueHeld);

	const DWORD self = GetCurrentThreadId();
	MenuNavigate(kMenuPageSiWarningHud);
	g_paintTid = self + 1;
	s_down.insert(VK_RIGHT);
	const int beforeWorker = g_siWarningHud.position.x;
	Guard(MenuTick);
	const int afterWorker = g_siWarningHud.position.x;
	s_down.clear();
	g_paintTid = self;
	Guard(MenuTick);
	printf("{\"op\":\"worker\",\"before\":%d,\"after\":%d}\n", beforeWorker, afterWorker);

	s_featuresEnabled = false;
	s_down.insert(VK_RIGHT);
	const int beforeMaster = g_siWarningHud.position.x;
	Guard(MenuTick);
	const int afterMaster = g_siWarningHud.position.x;
	const int masterVisible = g_menuVisible ? 1 : 0;
	s_down.clear();
	s_featuresEnabled = true;
	g_menuVisible = true;
	g_menuParked = false;
	printf("{\"op\":\"master\",\"before\":%d,\"after\":%d,\"visible\":%d}\n",
		beforeMaster, afterMaster, masterVisible);

	g_paintInGame = true;
	g_mainUiMenuContext = false;
	MenuNavigate(kMenuPageElimHud);
	s_down.clear();
	Guard(MenuTick);
	const int elim0 = g_elimHud.x;
	Tap(VK_RIGHT, false);
	const int elimPaged = g_menuSub;
	const int elimHeld = g_elimHud.x;
	MenuNavigate(kMenuPageElimHud, 1);
	MenuProcessKey(2);
	const bool editing = MenuPositionEditing();
	s_down.clear();
	Guard(MenuTick);
	s_down.insert(VK_RIGHT);
	Guard(MenuTick);
	const int elimMoved = g_elimHud.x;
	const int elimSub = g_menuSub;
	s_down.clear();
	MenuProcessKey(0);
	// A search parent must not consume the first 0 while editing position.
	if (!OpenSearchTarget(L"Adjust position", kMenuPageElimHud, 1, 2)) abort();
	MenuProcessKey(2);
	if (!MenuPositionEditing()) abort();
	MenuProcessKey(0);
	if (g_menuPage != kMenuPageElimHud || g_menuSub != 1 || MenuPositionEditing()) abort();
	MenuProcessKey(0);
	if (g_menuPage != kMenuPageSearch) abort();
	printf("{\"op\":\"elim\",\"sub\":%d,\"held\":%d,\"editing\":%d,\"moved\":%d,\"editSub\":%d,\"start\":%d,\"editOff\":%d}\n",
		elimPaged, elimHeld, editing ? 1 : 0, elimMoved, elimSub, elim0, MenuPositionEditing() ? 1 : 0);

	MenuNavigate(kMenuPageSafeMusic);
	s_saves = 0;
	MenuProcessKey(4);
	const int volumeSaves = s_saves;
	MenuNavigate(kMenuPageSafeMusic);
	s_saves = 0;
	MenuProcessKey(3);
	printf("{\"op\":\"safemusic\",\"saves\":%d,\"volume\":%d,\"page\":%d}\n", s_saves, volumeSaves, g_menuPage);

	MenuNavigate(kMenuPageTabBoardStyle);
	const int stylePaint = HudMenuCustomPaintPage() ? 1 : 0;
	const int stylePreview = HudLayoutSubPage() ? 1 : 0;
	g_menuParked = true;
	const int styleParked = HudMenuCustomPaintPage() ? 1 : 0;
	g_menuParked = false;
	g_menuVisible = false;
	const int styleClosed = HudMenuCustomPaintPage() ? 1 : 0;
	g_menuVisible = true;
	printf("{\"op\":\"paint\",\"open\":%d,\"preview\":%d,\"parked\":%d,\"closed\":%d}\n",
		stylePaint, stylePreview, styleParked, styleClosed);
	CheckPanelMove();
	CheckInfectedCounts();
	CheckSupportPage();
}

int main(int argc, char** argv) {
	Replace("MessageBoxW", NoMessageBoxW);
	Replace("MessageBoxA", NoMessageBoxA);
	Replace("ShellExecuteW", NoShellExecuteW);
	Replace("ShellExecuteA", NoShellExecuteA);
	Replace("ShellExecuteExW", NoShellExecuteExW);
	Replace("CreateProcessW", NoCreateProcessW);
	Replace("CreateProcessA", NoCreateProcessA);
	Replace("OpenClipboard", NoOpenClipboard);
	Replace("SendInput", NoSendInput);
	Replace("GetAsyncKeyState", FakeAsyncKeyState);
	Replace("GetForegroundWindow", FakeForegroundWindow);
	Replace("IsWindow", FakeIsWindow);
	Replace("FindWindowA", FakeFindWindowA);
	Replace("GetWindowThreadProcessId", FakeWindowThread);
	ResolveGameWindow(GameWindowLookup::Refresh);
	setvbuf(stdout, nullptr, _IONBF, 0);
	g_self = GetModuleHandleW(nullptr);  // the fixture directory is the game root
	g_run = true;
	SkeetoSettingsResetAll();
	const std::string mode = argc > 1 ? argv[1] : "list";
	s_start = Snapshot();
	// Reachable non-default state: a file written by an earlier "walk".
	if (argc > 2 && strcmp(argv[2], "-")) {
		s_start.clear();
		FILE* f = nullptr;
		fopen_s(&f, argv[2], "r");
		char line[8192];
		while (f && fgets(line, sizeof(line), f)) s_start.push_back(line);
		if (f) fclose(f);
	}
	s_outstanding = { "hud_nudge_step=7\n" };
	g_withOutstanding = mode == "outstanding";
	g_numpad = mode == "numpad";
	if (mode == "remediate") {
		Remediate();
	} else if (mode == "claims") {
		Claims();
	} else if (mode == "page-search") {
		CheckPageSearch(atoi(argv[3]), !strcmp(argv[4], "en"));
	} else if (mode == "fields") {
		Fields();
	} else if (mode == "move") {
		for (const auto& p : kPages)
			if (!strcmp(argv[3], p.name)) Move(p.page, argv[4], atoi(argv[5]) != 0);
	} else if (mode == "list") {
		for (const auto& p : kPages) {
			Fresh(p.page, 0);
			printf("{\"page\":\"%s\",\"op\":\"page\",\"id\":%d,\"subs\":%d}\n", p.name, p.page, MenuPageSubCount(p.page));
		}
	} else if (mode == "preview") {
		// Layout preview follows the open page only, and changes no setting.
		for (const auto& p : kPages) {
			Fresh(p.page, 0);
			const Lines before = Snapshot();
			const bool open = HudLayoutSubPage(), own = HudMenuPage(p.page);
			Guard(Paint);
			g_menuParked = true;
			const bool parked = HudLayoutSubPage() || HudMenuPage(p.page);
			g_menuParked = false;
			g_menuVisible = false;
			const bool closed = HudLayoutSubPage() || HudMenuPage(p.page);
			printf("{\"page\":\"%s\",\"op\":\"preview\",\"open\":%d,\"own\":%d,\"parked\":%d,\"closed\":%d,\"saves\":%d,\"deferred\":%d,\"changed\":%s}\n",
				p.name, open ? 1 : 0, own ? 1 : 0, parked ? 1 : 0, closed ? 1 : 0, s_saves,
				DeferredSettingsSavePending() ? 1 : 0, Changed(before, Snapshot()).c_str());
		}
	} else if (mode == "walk") {
		// Press every digit once, keeping the state, then print it.
		for (const auto& p : kPages) {
			Fresh(p.page, 0);
			const int subs = MenuPageSubCount(p.page);
			for (int sub = 0; sub < subs; ++sub)
				for (int digit = 1; digit <= 9; ++digit) {
					Fresh(p.page, sub);
					Guard([&] { Tap('0' + digit, false); if (MenuChoiceDigit()) Tap(VK_OEM_PLUS, false); });
					s_start = Snapshot();
				}
		}
		for (const auto& l : s_start) fputs(l.c_str(), stdout);
	} else {
		const int sub = atoi(argv[4]), digit = atoi(argv[5]);
		for (const auto& p : kPages)
			if (!strcmp(argv[3], p.name)) Scenario(p.name, p.page, sub, digit);
	}
	fflush(stdout);
	ExitProcess(0);  // no production teardown: only menu input and painting are under test
}
