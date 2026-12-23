// Drives the whole production numbered menu (every core translation unit) with synthetic
// input. Only the drawing surface, engine commands, logging and desktop side effects are
// replaced; they are linked first so they win over the production definitions.
#include <Windows.h>
#include <shellapi.h>
#include <cstdarg>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "bus/skeeto_proxy_bridge.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_route_dispatch.h"
bool HudLayoutSubPage();
bool HudMenuPage(int page);
#include "menu/shell/skeeto_menu_paint_engine.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "menu/shell/skeeto_menu_return.h"
#include "settings/skeeto_settings_registry.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "shared/skeeto_runtime.h"
#include "menu/shell/skeeto_menu_shell_externs.h"
#include "menu/shell/skeeto_menu_input_bus_externs.h"
#include <atomic>
extern std::atomic_bool g_paintInGame;

extern std::atomic_bool g_run;
extern bool g_menuVisible, g_menuParked;
extern int g_menuPage, g_menuSub;

// ---- recorded effects -------------------------------------------------------------
static int s_saves;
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
	if (fmt && !strncmp(fmt, "settings: saved", 15)) ++s_saves;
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
void SurfEnsureFont(int) {}
unsigned long MenuOutlineTipFont(unsigned long*, int*) { return 1; }
void MenuPaintCrashMark() {}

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
	FILE* f = nullptr;
	tmpfile_s(&f);
	SkeetoSettingsSaveAll(f);
	rewind(f);
	Lines out;
	char line[8192];
	while (fgets(line, sizeof(line), f)) out.push_back(line);
	fclose(f);
	return out;
}
static std::string KeyOf(const std::string& line) { return line.substr(0, line.find('=')); }
static std::string Changed(const Lines& a, const Lines& b) {
	std::multiset<std::string> before(a.begin(), a.end()), after(b.begin(), b.end());
	std::set<std::string> keys;
	for (const auto& l : a) if (after.count(l) != before.count(l)) keys.insert(KeyOf(l));
	for (const auto& l : b) if (after.count(l) != before.count(l)) keys.insert(KeyOf(l));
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
	g_gameHwnd = kGameWindow;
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
	g_gameHwnd = kGameWindow;  // painting looks the real window up again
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
	FILE* f = nullptr;
	fopen_s(&f, (std::string(dir) + "\\skeeto_setting.ini").c_str(), "r");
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
static std::string Output(const SkeetoSettingsModule& m, FILE* f) {
	rewind(f);
	if (m.fields) SkeetoSettingsFieldsSave(f, m.fields, m.fieldCount);
	else if (m.save) m.save(f);
	const long size = ftell(f);
	std::string out((size_t)(size > 0 ? size : 0), '\0');
	rewind(f);
	if (size > 0) out.resize(fread(&out[0], 1, (size_t)size, f));
	return out;
}
static void Feed(const SkeetoSettingsModule& m, const std::string& key, const char* value) {
	SkeetoSettingsFieldsLoad(m.fields, m.fieldCount, key.c_str(), value, m.exactKeys);
	if (m.load) m.load(key.c_str(), value);
}
static void Claims() {
	const int count = SkeetoSettingsModuleCount();
	std::map<std::string, int> owners;  // key -> module that writes it
	FILE* f = nullptr;
	tmpfile_s(&f);
	for (int i = 0; i < count; ++i) {
		const std::string text = Output(*SkeetoSettingsModuleAt(i), f);
		for (size_t at = 0, end; at < text.size(); at = end + 1) {
			end = text.find('\n', at);
			if (end == std::string::npos) end = text.size();
			const size_t eq = text.find('=', at);
			if (eq != std::string::npos && eq < end && eq > at) owners.emplace(text.substr(at, eq - at), i);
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
	if (mode == "claims") {
		Claims();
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
