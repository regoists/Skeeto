// Mouse editor drawn over the game UI. Immediate mode: every frame draws and handles clicks.
#include "clientux/system/skeeto_vocalizer.h"
#include "clientux/system/skeeto_vocalizer_data.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/skeeto_game_window.h"
#include "bus/skeeto_host.h"
#include "bus/skeeto_level_init_bus_externs.h"
#include "bus/skeeto_proxy_bridge.h"
#include "shared/skeeto_runtime.h"
#include "ui_main/skeeto_mainui_background.h"
#include <Windows.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <sstream>
#include <set>

namespace {
enum class View { Lines, AddLine, Assign };
const char* const kWho[] = { "Gambler", "Producer", "Coach", "Mechanic", "NamVet", "TeenGirl", "Biker", "Manager" };
const char* const kName[] = { "Nick", "Rochelle", "Coach", "Ellis", "Bill", "Zoey", "Francis", "Louis" };
constexpr COLORREF kText = RGB(232, 236, 240), kDim = RGB(140, 152, 165), kAccent = RGB(255, 167, 98),
	kGood = RGB(102, 220, 160), kBad = RGB(240, 110, 100);

struct State {
	bool open = false, drawn = false, down = false, click = false;
	DWORD openedAt = 0;
	View view = View::Lines;
	int who = 0, wheel = 0, slot = 0, ruleIndex = 0, wheelTop = 0, listTop = 0, replyTop = 0;
	std::string message;
	int mx = 0, my = 0;
	float scale = 1.f;
	int ox = 0, oy = 0;
	unsigned long font = 0;
	bool showAll = false;           // include rules a vocalize cannot reach
	int survivor = -1;              // who was being played at the last open
	std::string map, wheelName;
	std::vector<std::string> history; // wheels left through a menu link, by name
	int toggleKey = 0;          // VK of the key bound to skeeto_voc_editor
	bool toggleDown = true;
} s;

// Binds do not fire while the game UI is up, so the editor polls the bound key itself.
int BoundKey() {
	const char* name = EngLookupBinding("skeeto_voc_editor");
	if (!name || !*name) return 0;
	if (!name[1]) { const SHORT vk = VkKeyScanA(name[0]); return vk == -1 ? 0 : LOBYTE(vk); }
	if ((name[0] == 'F' || name[0] == 'f') && atoi(name + 1) >= 1 && atoi(name + 1) <= 12) return VK_F1 + atoi(name + 1) - 1;
	if (!_stricmp(name, "MOUSE3")) return VK_MBUTTON;
	if (!_stricmp(name, "MOUSE4")) return VK_XBUTTON1;
	if (!_stricmp(name, "MOUSE5")) return VK_XBUTTON2;
	if (!_stricmp(name, "INS")) return VK_INSERT;
	if (!_stricmp(name, "DEL")) return VK_DELETE;
	if (!_stricmp(name, "HOME")) return VK_HOME;
	if (!_stricmp(name, "END")) return VK_END;
	return 0;
}

// Wheel texts such as #L4D_rosetta_look live in the game's UTF-16 language file.
std::string Label(const std::string& text) {
	if (text.empty() || text[0] != '#') return text;
	static std::map<std::string, std::string> words;
	static bool read = false;
	if (!read) {
		read = true;
		std::wstring wide;
		FILE* file = nullptr;
		const std::string path = std::string(g_gameL4d2Dir) + "\\resource\\left4dead2_english.txt";
		if (!fopen_s(&file, path.c_str(), "rb") && file) {
			wchar_t chunk[2048];
			for (size_t n; (n = fread(chunk, sizeof(wchar_t), 2048, file)) > 0;) wide.append(chunk, n);
			fclose(file);
		}
		std::wistringstream lines(wide);
		for (std::wstring line; std::getline(lines, line);) {
			const size_t a = line.find(L'"'), b = line.find(L'"', a + 1), c = line.find(L'"', b + 1), d = line.find(L'"', c + 1);
			if (a == std::wstring::npos || b == std::wstring::npos || c == std::wstring::npos || d == std::wstring::npos) continue;
			char key[128]{}, value[192]{};
			WideCharToMultiByte(CP_UTF8, 0, line.substr(a + 1, b - a - 1).c_str(), -1, key, 127, nullptr, nullptr);
			WideCharToMultiByte(CP_UTF8, 0, line.substr(c + 1, d - c - 1).c_str(), -1, value, 191, nullptr, nullptr);
			words[voc::Lower(key)] = value;
		}
	}
	auto found = words.find(voc::Lower(text.substr(1)));
	return found == words.end() ? text.substr(1) : found->second;
}

std::wstring Wide(const std::string& text) {
	wchar_t out[256]{};
	if (!MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, out, 255))
		MultiByteToWideChar(CP_ACP, 0, text.c_str(), -1, out, 255);
	return out;
}
int X(int v) { return s.ox + (int)(v * s.scale); }
int Y(int v) { return s.oy + (int)(v * s.scale); }
void Box(int x, int y, int w, int h, int r, int g, int b, int a) {
	SurfColor(r, g, b, a);
	SurfFill(X(x), Y(y), X(x + w), Y(y + h));
}
// Draws text clipped to a width in layout units.
void Text(int x, int y, int w, const std::string& text, COLORREF color) {
	std::wstring line = Wide(text);
	const int limit = (int)(w * s.scale);
	while (line.size() > 4 && SurfTextWFont(s.font, line.c_str()) > limit) line.resize(line.size() - 4), line += L"...";
	SurfTextAt(s.font, X(x), Y(y), color, line.c_str());
}
bool Button(int x, int y, int w, const std::string& label, bool active = false, COLORREF color = kText) {
	const bool over = s.mx >= X(x) && s.mx < X(x + w) && s.my >= Y(y) && s.my < Y(y + 26);
	Box(x, y, w, 26, active ? 90 : 40, active ? 62 : 48, active ? 40 : 58, over ? 255 : 215);
	Text(x + 8, y + 4, w - 14, label, color);
	if (!over || !s.click) return false;
	s.click = false;
	return true;
}
void Scroll(int x, int y, int& top, int count, int page) {
	if (Button(x, y, 40, " ^")) top = (std::max)(0, top - page);
	if (Button(x + 46, y, 40, " v") && top + page < count) top += page;
	top = (std::max)(0, (std::min)(top, count - 1));
}

void Close() {
	s.open = false;
	EngClientCmdUnrestricted("gameui_hide");
}

std::string ConceptOf(const std::string& command) {
	if (command.rfind("vocalize ", 0) != 0) return {};
	const std::string rest = command.substr(9);
	return rest.substr(0, rest.find_first_of(" ;#"));
}
// Plays the line for the local player only. Assumes the wav is named like its scene.
void Play(const std::string& scene) {
	std::string path = voc::Lower(voc::ScenePath(scene));
	for (char& c : path) if (c == '\\') c = '/';
	if (path.rfind("scenes/", 0) != 0 || path.size() < 12 || path.substr(path.size() - 4) != ".vcd") return;
	path = path.substr(7, path.size() - 11);
	for (char c : path)
		if (!isalnum((unsigned char)c) && c != '_' && c != '/' && c != '-') return; // addon text, keep it out of the console
	const std::string command = "play player/survivor/voice/" + path + ".wav";
	EngClientCmdUnrestricted(command.c_str());
	s.message = command;
}
void Changed() {
	if (!VocalizerSave()) s.message = "Could not save edits";
}

std::string CurrentMap() {
	if (!g_engine || !IfaceAlive(g_engine)) return {};
	void* fn = VGet(g_engine, 52); // IVEngineClient::GetLevelName
	if (!fn || !IsExec(fn)) return {};
	const char* level = ((const char*(__thiscall*)(void*))fn)(g_engine);
	if (!level) return {};
	std::string name = level;
	const size_t slash = name.find_last_of("/\\");
	if (slash != std::string::npos) name.erase(0, slash + 1);
	return name.substr(0, name.find('.'));
}

std::vector<const voc::Rule*> Usable(const voc::Profile& profile, const std::string& concept_) {
	std::vector<const voc::Rule*> out;
	for (const voc::Rule* rule : voc::RulesFor(profile, concept_, kWho[s.who]))
		if (voc::Blocker(profile, *rule, s.map).empty()) out.push_back(rule);
	return out;
}

void SelectWheel(const voc::Profile& profile, int wheel) {
	s.wheel = wheel;
	s.wheelName = profile.wheels[wheel].name;
	s.wheelTop = wheel / 18 * 18;
	s.slot = s.ruleIndex = s.listTop = s.replyTop = 0;
	s.view = View::Lines;
}

// "alias +x +mouse_menu Name" leads to the wheel of that name, preferring the same team.
void Follow(const voc::Profile& profile, const std::string& menu) {
	const std::string& from = profile.wheels[s.wheel].name;
	const std::string team = from.substr((std::min)(from.find(','), from.size()));
	int found = -1;
	for (int i = 0; i < (int)profile.wheels.size(); ++i) {
		const std::string& name = profile.wheels[i].name;
		if (voc::Lower(name.substr(0, name.find(','))) != voc::Lower(menu)) continue;
		if (found < 0 || name.substr((std::min)(name.find(','), name.size())) == team) found = i;
	}
	if (found < 0) { s.message = "No wheel called " + menu; return; }
	s.history.push_back(from);
	SelectWheel(profile, found);
}

// Indices into the old profile mean nothing after a reload.
void ResetNavigation() {
	s.history.clear();
	s.wheelName.clear();
	s.wheel = s.slot = s.ruleIndex = s.wheelTop = s.listTop = s.replyTop = 0;
	s.view = View::Lines;
}

void WheelColumn(voc::Profile& profile) {
	const int count = (int)profile.wheels.size(), page = 18;
	for (int i = 0; i < page && s.wheelTop + i < count; ++i) {
		const int n = s.wheelTop + i;
		// "Orders,Survivor,Alive,c13m1" shows as "Orders c13m1".
		std::string name = profile.wheels[n].name;
		for (const char* common : { ",Survivor", ",Alive" }) {
			const size_t at = name.find(common);
			if (at != std::string::npos) name.erase(at, strlen(common));
		}
		std::replace(name.begin(), name.end(), ',', ' ');
		if (Button(20, 90 + i * 30, 180, name, n == s.wheel)) {
			s.history.clear();
			SelectWheel(profile, n);
		}
	}
	Scroll(20, 640, s.wheelTop, count, page);
}

// The selected wheel, laid out like the in-game radial menu.
// False if the profile was reloaded, which ends this draw pass.
bool Wheel(voc::Profile& profile, voc::Edits& edits) {
	struct Place { const char* dir; int x, y; };
	static constexpr Place kPlaces[] = { {"center",0,0}, {"north",0,-190}, {"northeast",145,-125}, {"east",180,0},
		{"southeast",145,125}, {"south",0,190}, {"southwest",-145,125}, {"west",-180,0}, {"northwest",-145,-125} };
	voc::Wheel& wheel = profile.wheels[s.wheel];
	for (int i = 0; i < (int)wheel.slots.size(); ++i) {
		voc::Slot shown = wheel.slots[i];
		auto edit = edits.slots.find(wheel.name + "|" + shown.dir);
		if (edit != edits.slots.end()) { shown.command = edit->second.command; shown.text = edit->second.text; }
		const Place* place = nullptr;
		for (auto& p : kPlaces)
			if (voc::Lower(shown.dir) == p.dir) place = &p;
		if (!place) continue;
		const std::string concept_ = ConceptOf(shown.command);
		// Stock lines need no mark; custom ones are coloured by what the server did.
		COLORREF color = kText;
		const bool link = !voc::LinkedMenu(shown.command).empty();
		if (concept_.empty()) color = link ? kText : kDim;
		else if (Usable(profile, concept_).empty()) color = kDim; // nothing this survivor can say
		else if (!VocalizerStock(concept_)) {
			const int status = VocalizerStatus(concept_);
			color = status == 1 ? kGood : status == 2 ? kBad : kAccent;
		}
		const std::string label = !shown.text.empty() ? Label(shown.text)
			: !concept_.empty() ? concept_ : !shown.command.empty() ? shown.command : std::string("+ empty");
		if (Button(465 + place->x - 75, 340 + place->y - 13, 150, link ? label + "  >>" : label, i == s.slot, color)) {
			s.slot = i;
			s.ruleIndex = s.listTop = s.replyTop = 0;
			s.view = View::Lines;
		}
	}
	Text(220, 575, 490, "Orange untested, green answered, red no reply, grey not sayable", kDim);
	if (!s.history.empty() && Button(220, 90, 90, "< Back")) {
		const int back = voc::WheelNamed(profile, s.history.back());
		s.history.pop_back();
		if (back >= 0) SelectWheel(profile, back);
	}
	if (Button(220, 605, 150, "Apply wheels")) s.message = VocalizerApplyWheelsFile();
	if (Button(380, 605, 150, "Undo apply") && VocalizerUndoWheelsFile(s.message)) {
		ResetNavigation();
		return false;
	}
	return true;
}

void Assign(voc::Profile& profile, voc::Edits& edits) {
	// Rebuilt only when the choice or the loaded files change.
	static std::set<std::string> concepts;
	static std::string built;
	const std::string key = std::to_string(s.who) + s.map + (s.showAll ? "a" : "u") + std::to_string((size_t)profile.rules.data());
	const bool stale = built != key;
	if (stale) concepts.clear(), built = key;
	if (stale) for (auto& r : profile.rules)
		if (!r.speech.empty() && voc::Lower(r.who) == voc::Lower(kWho[s.who]) && (s.showAll || voc::Blocker(profile, r, s.map).empty()))
			concepts.insert(r.speech);
	const int count = (int)concepts.size(), page = 34;
	Text(730, 90, 510, "Click a concept to put it on the selected slot", kAccent);
	int n = 0;
	for (auto& concept_ : concepts) {
		const int i = n++ - s.listTop;
		if (i < 0 || i >= page) continue;
		if (Button(730 + (i / 17) * 258, 120 + (i % 17) * 30, 250, concept_)) {
			const voc::Wheel& wheel = profile.wheels[s.wheel];
			if (s.slot < (int)wheel.slots.size()) {
				edits.slots[wheel.name + "|" + wheel.slots[s.slot].dir] = { "", "vocalize " + concept_, concept_ };
				Changed();
			}
			s.view = View::Lines;
		}
	}
	Scroll(730, 640, s.listTop, count, page);
}

void Lines(voc::Profile& profile, voc::Edits& edits) {
	const voc::Wheel& wheel = profile.wheels[s.wheel];
	if (s.slot >= (int)wheel.slots.size()) return;
	voc::Slot slot = wheel.slots[s.slot];
	auto slotEdit = edits.slots.find(wheel.name + "|" + slot.dir);
	if (slotEdit != edits.slots.end()) slot.command = slotEdit->second.command;
	const std::string concept_ = ConceptOf(slot.command);

	if (!concept_.empty() && Button(730, 90, 90, "Test")) {
		VocalizerSay(concept_);
		s.message = "Sent " + concept_ + " (teammates hear it)";
	}
	if (Button(828, 90, 90, "Assign")) { s.view = View::Assign; s.listTop = 0; }
	if (slotEdit != edits.slots.end() && Button(926, 90, 120, "Reset slot")) { edits.slots.erase(slotEdit); Changed(); }
	const std::string menu = voc::LinkedMenu(slot.command);
	if (!menu.empty()) {
		Text(730, 130, 510, "Switches the key to wheel " + menu, kAccent);
		if (Button(730, 160, 160, "Open " + menu)) Follow(profile, menu);
		return;
	}
	if (concept_.empty()) { Text(730, 130, 510, slot.command.empty() ? "Empty slot: press Assign to put a line here" : "This slot is not a vocalize command", kDim); return; }

	const auto all = voc::RulesFor(profile, concept_, kWho[s.who]);
	const auto rules = s.showAll ? all : Usable(profile, concept_);
	const size_t hidden = all.size() - Usable(profile, concept_).size();
	if (hidden && Button(730, 640, 250, s.showAll ? "Hide unreachable rules" : "Show " + std::to_string(hidden) + " unreachable"))
		s.showAll = !s.showAll, s.ruleIndex = s.listTop = s.replyTop = 0;
	if (rules.empty()) {
		Text(730, 130, 510, all.empty() ? std::string("No rule for ") + kName[s.who] + " in the loaded files"
			: std::string("Vocalize cannot make ") + kName[s.who] + " say this: " + voc::Blocker(profile, *all[0], s.map), kBad);
		return;
	}
	s.ruleIndex = (std::min)(s.ruleIndex, (int)rules.size() - 1);
	const voc::Rule& rule = *rules[s.ruleIndex];
	if (rules.size() > 1 && Button(1054, 90, 186, "Rule " + std::to_string(s.ruleIndex + 1) + "/" + std::to_string(rules.size()) + " (next)")) {
		s.ruleIndex = (s.ruleIndex + 1) % (int)rules.size();
		s.listTop = 0;
	}
	const std::string why = voc::Blocker(profile, rule, s.map);
	Text(730, 126, 510, concept_ + (why.empty() ? (VocalizerStock(concept_) ? "  (stock)  " : "  (custom)  ") + rule.name
		: "  " + why + "  " + rule.name), why.empty() ? kAccent : kBad);

	auto found = edits.rules.find(rule.name);
	const bool edited = found != edits.rules.end();
	voc::Edit current = edited ? found->second : voc::Edit{ voc::Scenes(profile, rule), 0 };

	if (s.view == View::AddLine) {
		// Every line this survivor has in the loaded files.
		std::map<std::string, std::string> all;
		for (auto& r : profile.rules)
			if (r.who == kWho[s.who])
				for (auto& scene : voc::Scenes(profile, r)) all.insert({ voc::Lower(voc::ScenePath(scene)), scene });
		int n = 0;
		for (auto& line : all) {
			const int i = n++ - s.listTop;
			if (i < 0 || i >= 16) continue;
			if (Button(730, 154 + i * 30, 40, " >")) Play(line.second);
			if (Button(776, 154 + i * 30, 464, voc::SceneText(line.second))) {
				current.scenes.push_back(line.second);
				edits.rules[rule.name] = current;
				Changed();
				s.view = View::Lines;
				s.listTop = 0;
			}
		}
		Scroll(730, 640, s.listTop, (int)all.size(), 16);
		if (Button(840, 640, 100, "Back")) { s.view = View::Lines; s.listTop = 0; }
		return;
	}

	const int count = (int)current.scenes.size(), page = 9;
	s.listTop = (std::min)(s.listTop, (std::max)(0, count - 1));
	int remove = -1;
	std::string follow;
	for (int i = 0; i < page && s.listTop + i < count; ++i) {
		const std::string& scene = current.scenes[s.listTop + i];
		if (Button(730, 154 + i * 30, 450, ">  " + voc::SceneText(scene))) Play(scene);
		if (Button(1188, 154 + i * 30, 52, "  x")) remove = s.listTop + i;
		const auto then = voc::Followups(scene);
		if (follow.empty() && !then.empty()) follow = then[1];
	}
	Scroll(730, 430, s.listTop, count, page);
	if (Button(826, 430, 100, "Add line")) { s.view = View::AddLine; s.listTop = 0; }
	if (Button(934, 430, 34, " -") && current.delay > 0) { current.delay -= 5; edits.rules[rule.name] = current; Changed(); }
	Text(974, 434, 90, "Delay " + std::to_string(current.delay) + " s", kText);
	if (Button(1066, 430, 34, " +") && current.delay < 60) { current.delay += 5; edits.rules[rule.name] = current; Changed(); }
	if (edited && Button(1108, 430, 132, "Restore")) { edits.rules.erase(rule.name); Changed(); return; }
	if (remove >= 0) {
		current.scenes.erase(current.scenes.begin() + remove);
		edits.rules[rule.name] = current;
		Changed();
	}

	// Interaction preview: the whole exchange that follows this line.
	if (!follow.empty()) {
		std::string first;
		for (auto& scene : current.scenes)
			if (first.empty() && !voc::Followups(scene).empty()) first = scene;
		const auto talk = voc::Conversation(profile, first, kWho[s.who]);
		const int count = (int)talk.size(), page = 5;
		s.replyTop = (std::max)(0, (std::min)(s.replyTop, count - 1));
		Text(730, 468, 400, "Replies  ->  " + follow, kAccent);
		if (count > page) Scroll(1150, 464, s.replyTop, count, page);
		for (int i = 0; i < page && s.replyTop + i < count; ++i) {
			const voc::Reply& reply = talk[s.replyTop + i];
			std::string name = reply.who;
			for (int who = 0; who < 8; ++who)
				if (reply.who == kWho[who]) name = kName[who];
			if (Button(730, 494 + i * 28, 510, ">  " + name + ":  " + voc::SceneText(reply.scene))) Play(reply.scene);
		}
		if (!count) Text(730, 498, 510, "No reply rules in the loaded files", kDim);
	}
}
}

bool VocEditorWanted() { return s.open; }
void VocEditorDismiss() { s.open = false; }

bool VocEditorStalled() {
	// Escape hides the game UI and stops the draw calls, so close from here.
	if (s.open && s.drawn && !EngGameUiVisible()) s.open = false;
	if (!s.open || s.drawn || GetTickCount() - s.openedAt < 3000u) return false;
	s.open = false;
	return true;
}

void VocEditorOpen() {
	if (s.open) { Close(); return; }
	if (!g_run.load() || !SkeetoFeaturesOn()) { ConEcho("Skeeto vocalizer: Skeeto features are off on this server."); return; }
	if (!EngConnected() || !EngInGame() || EngDrawingLoading()) { ConEcho("Skeeto vocalizer: open the editor after entering a map."); return; }
	ConEcho("Skeeto vocalizer: opening editor.");
	VocalizerReload();
	// Keep the last character choice unless the player switched survivor since.
	const int who = VocalizerSurvivor();
	if (who >= 0 && who != s.survivor) s.who = s.survivor = who;
	s.map = CurrentMap();
	const voc::Profile& profile = VocalizerProfile();
	const int wheels = (int)profile.wheels.size();
	if (wheels && (s.wheel >= wheels || profile.wheels[s.wheel].name != s.wheelName)) {
		// files changed: find the wheel by name
		SelectWheel(profile, (std::max)(0, voc::WheelNamed(profile, s.wheelName)));
		s.history.clear();
	}
	s.open = true;
	s.drawn = false;
	s.toggleKey = BoundKey();
	s.toggleDown = true;
	s.message = VocalizerProfile().warnings.empty() ? "" :
		std::to_string(VocalizerProfile().warnings.size()) + " file warnings (Warnings button prints them)";
	s.openedAt = GetTickCount();
	s.down = false; // a click needs a press seen by the editor
	// Same order as the macro editor.
	MenuForceClose();
	if (BackgroundConsoleOpen()) EngClientCmdUnrestricted("hideconsole");
	if (!EngGameUiVisible()) EngClientCmdUnrestricted("gameui_activate");
}

void VocEditorDraw(int width, int height) {
	const bool toggle = s.toggleKey && (GetAsyncKeyState(s.toggleKey) & 0x8000) != 0 && GetForegroundWindow() == g_gameHwnd;
	if (toggle && !s.toggleDown) { Close(); return; }
	s.toggleDown = toggle;
	if (!MenuEnsureSurf()) return;
	s.drawn = true;
	s.scale = (std::min)(width / 1280.f, height / 720.f) * .96f;
	s.ox = (width - (int)(1260 * s.scale)) / 2;
	s.oy = (height - (int)(690 * s.scale)) / 2;
	static SurfOwnedHudFont font;
	s.font = SurfAcquireOwnedHudFont(font, (std::max)(12, (int)(17 * s.scale)), 500, kFontFlagAntiAlias, "Microsoft YaHei UI");
	if (!s.font) return;

	POINT point{};
	RECT client{};
	if (GetCursorPos(&point) && ScreenToClient(g_gameHwnd, &point) && GetClientRect(g_gameHwnd, &client) && client.right > 0 && client.bottom > 0) {
		s.mx = MulDiv(point.x, width, client.right);
		s.my = MulDiv(point.y, height, client.bottom);
	}
	const bool down = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0 && GetForegroundWindow() == g_gameHwnd;
	s.click = s.down && !down;
	s.down = down;

	voc::Profile& profile = VocalizerProfile();
	voc::Edits& edits = VocalizerEdits();
	Box(0, 0, 1260, 690, 14, 18, 24, 242);
	Text(20, 18, 300, "SKEETO VOCALIZER", kAccent);
	if (Button(220, 14, 200, std::string("Character: ") + kName[s.who])) { s.who = (s.who + 1) % 8; s.ruleIndex = s.listTop = 0; }
	if (Button(440, 14, 110, "Reload")) { VocalizerReload(); ResetNavigation(); s.message = "Reloaded game files"; return; }
	if (Button(560, 14, 110, "Warnings")) {
		for (auto& w : profile.warnings) ConEcho(("Skeeto vocalizer: " + w).c_str());
		s.message = std::to_string(profile.warnings.size()) + " warnings printed to console";
	}
	if (Button(680, 14, 110, "Export")) VocalizerExport(s.message);
	if (Button(1140, 14, 100, "Close")) { Close(); return; }
	Text(20, 52, 1220, s.message, kDim);

	if (profile.wheels.empty()) {
		Text(220, 90, 800, "No scripts/radialmenu.txt found in the game files", kBad);
		return;
	}
	s.wheel = (std::min)(s.wheel, (int)profile.wheels.size() - 1);
	WheelColumn(profile);
	if (!Wheel(profile, edits)) return;
	if (s.view == View::Assign) Assign(profile, edits);
	else Lines(profile, edits);
	Text(20, 670, 1220, "Line edits reach the server only after Export and installing the files there.", kDim);
}
