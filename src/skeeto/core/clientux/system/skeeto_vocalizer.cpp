#include "clientux/system/skeeto_vocalizer.h"
#include "clientux/system/skeeto_vocalizer_data.h"
#include "clientux/system/skeeto_netvars.h"
#include "hud/satellite/skeeto_hud.h"
#include "bus/commands/skeeto_skcmd_register.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/helpers/skeeto_memread.h"
#include "bus/skeeto_host.h"
#include "bus/skeeto_level_init_bus_externs.h"
#include "platform/skeeto_game_files_internal.h"
#include "shared/skeeto_filesystem.h"
#include <Windows.h>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <map>
#include <mutex>
#include <set>

bool g_optVocalizerAuto = false;

namespace {
// Wheel prefix per canonical survivor index: Nick, Rochelle, Coach, Ellis, Bill, Zoey, Francis, Louis.
constexpr char kWheel[] = { 'N', 'R', 'C', 'E', 'B', 'Z', 'F', 'L' };
const char* const kWho[] = { "Gambler", "Producer", "Coach", "Mechanic", "NamVet", "TeenGirl", "Biker", "Manager" };
int g_applied = -1;
DWORD g_next = 0;

voc::Profile g_profile;
voc::Edits g_edits;
bool g_loaded = false;
std::map<std::string, int> g_status;

// The pending test. g_wanted is read by the sound thread under g_lock.
std::mutex g_lock;
std::set<std::string> g_wanted;          // expected wav base names
std::string g_pending;
DWORD g_deadline = 0;
std::atomic<bool> g_heard{ false }, g_listen{ false };

std::string Folder() { return std::string(g_gameL4d2Dir) + "\\skeeto_vocalizer"; }

bool GameRead(const std::string& path, std::string& out) {
	IFileSystem* fs = FsGet();
	if (!fs) return false;
	FileHandle_t file = fs->Open(path.c_str(), "rb", "GAME");
	if (file == SKEETO_FS_INVALID_HANDLE) return false;
	const unsigned size = fs->Size(file);
	bool ok = size < 8u * 1024u * 1024u;
	if (ok) {
		out.resize(size);
		ok = !size || fs->Read(&out[0], (int)size, file) == (int)size;
	}
	fs->Close(file);
	return ok;
}

bool DiskRead(const std::string& path, std::string& out) {
	FILE* file = nullptr;
	if (fopen_s(&file, path.c_str(), "rb") || !file) return false;
	out.clear();
	char chunk[4096];
	for (size_t n; (n = fread(chunk, 1, sizeof(chunk), file)) > 0;) out.append(chunk, n);
	fclose(file);
	return true;
}

bool DiskWrite(const std::string& path, const std::string& text) {
	for (size_t i = path.find_first_of("\\/", 3); i != std::string::npos; i = path.find_first_of("\\/", i + 1))
		CreateDirectoryA(path.substr(0, i).c_str(), nullptr);
	FILE* file = nullptr;
	if (fopen_s(&file, path.c_str(), "wb") || !file) return false;
	const bool ok = fwrite(text.data(), 1, text.size(), file) == text.size();
	fclose(file);
	return ok;
}

bool DiskReadAt(const std::string& path, size_t offset, size_t length, std::string& out) {
	FILE* file = nullptr;
	if (fopen_s(&file, path.c_str(), "rb") || !file) return false;
	out.resize(length);
	const bool ok = !_fseeki64(file, (long long)offset, SEEK_SET) && (!length || fread(&out[0], 1, length, file) == length);
	fclose(file);
	return ok;
}

const std::set<std::string>& StockConcepts() {
	static std::set<std::string> stock;
	static bool read = false;
	if (!read) {
		read = true;
		for (const char* folder : { "left4dead2", "left4dead2_dlc1", "left4dead2_dlc2", "left4dead2_dlc3", "update" })
			voc::VpkConcepts(std::string(g_gameL4d2Dir) + "\\..\\" + folder + "\\pak01_dir.vpk", DiskReadAt, stock);
		if (stock.empty()) ConEcho("Skeeto vocalizer: could not read the game's pak01_dir.vpk files.");
	}
	return stock;
}

std::string Base(std::string path) {
	path = voc::Lower(path);
	const size_t slash = path.find_last_of("\\/");
	if (slash != std::string::npos) path.erase(0, slash + 1);
	return path.substr(0, path.find_last_of('.'));
}

void SayCommand(int* cmd) {
	const char* arg = CmdArg(cmd, 1);
	if (*arg) VocalizerSay(arg);
	else ConEcho("Usage: skeeto_voc_say <concept>");
}
void EditorCommand(int*) { VocEditorOpen(); }

void ApplyWheels(int who) {
	for (int i = 1; i <= 9; ++i) {
		char cmd[64];
		sprintf_s(cmd, "alias +ch%d \"+mouse_menu %c%d\"", i, kWheel[who], i);
		EngClientCmdUnrestricted(cmd);
	}
}
}

void VocalizerRegisterCommands() {
	RegisterEngineCommand("skeeto_voc_editor", (void*)&EditorCommand, "Open the vocalizer editor");
	RegisterEngineCommand("skeeto_voc_say", (void*)&SayCommand, "Vocalize with a server timestamp: skeeto_voc_say <concept>");
}

int VocalizerSurvivor() {
	if (!EngInGame()) return -1;
	void* me = EntGet(EngLocal());
	if (!me || !EntReadable(me)) return -1;
	int team = 0, raw = -1;
	if (g_offTeam < 0 || !EntRead(me, g_offTeam, &team) || team != 2) return -1;
	if (g_offSurvivorCharacter >= 0) EntRead(me, g_offSurvivorCharacter, &raw);
	const int who = TeamHudResolveAvatarProp(me, raw, nullptr);
	return who >= 0 && who < 8 ? who : -1;
}

voc::Profile& VocalizerProfile() {
	if (!g_loaded) VocalizerReload();
	return g_profile;
}
voc::Edits& VocalizerEdits() {
	if (!g_loaded) VocalizerReload();
	return g_edits;
}

void VocalizerReload() {
	voc::Load(g_profile, GameRead);
	std::string text;
	g_edits = DiskRead(Folder() + "\\edits.txt", text) ? voc::LoadEdits(text) : voc::Edits{};
	g_loaded = true;
}

bool VocalizerSave() { return DiskWrite(Folder() + "\\edits.txt", voc::SaveEdits(g_edits)); }

void VocalizerExport(std::string& report) {
	std::vector<std::string> warnings;
	int failed = 0;
	for (auto& file : voc::Export(VocalizerProfile(), g_edits, warnings))
		if (!DiskWrite(Folder() + "\\export\\" + file.first, file.second)) ++failed;
	for (auto& w : warnings) ConEcho(("Skeeto vocalizer: " + w).c_str());
	report = failed ? "Export failed, check the folder is writable"
		: "Exported to left4dead2/skeeto_vocalizer/export" + std::string(warnings.empty() ? "" : " (see console warnings)");
}

bool VocalizerStock(const std::string& concept_) {
	const std::string key = voc::Lower(concept_);
	return key == "smartlook" || StockConcepts().count(key) != 0; // smartlook is handled in code
}

namespace { const char kMarker[] = "// Written by Skeeto\n"; }

std::string VocalizerApplyWheelsFile() {
	std::vector<std::string> warnings;
	const std::string text = kMarker + voc::Export(VocalizerProfile(), g_edits, warnings)["scripts/radialmenu.txt"];
	const std::string path = std::string(g_gameL4d2Dir) + "\\scripts\\radialmenu.txt";
	std::string old;
	if (DiskRead(path, old) && old.rfind(kMarker, 0) != 0 && !DiskWrite(path + ".skeeto_backup", old))
		return "Not applied: could not back up your radialmenu.txt";
	if (!DiskWrite(path, text)) return "Not applied: could not write scripts/radialmenu.txt";
	EngClientCmdUnrestricted("cl_engine_reload_rosetta");
	std::string live;
	if (GameRead("scripts/radialmenu.txt", live) && live != text)
		return "Written, but an addon's radialmenu.txt has priority over it";
	return "Wheels applied";
}

std::string VocalizerUndoWheelsFile() {
	const std::string path = std::string(g_gameL4d2Dir) + "\\scripts\\radialmenu.txt";
	std::string text;
	if (!DiskRead(path, text) || text.rfind(kMarker, 0) != 0) return "Nothing to undo";
	if (DiskRead(path + ".skeeto_backup", text)) {
		if (!DiskWrite(path, text)) return "Could not restore radialmenu.txt";
		DeleteFileA((path + ".skeeto_backup").c_str());
	} else if (!DeleteFileA(path.c_str())) return "Could not remove radialmenu.txt";
	EngClientCmdUnrestricted("cl_engine_reload_rosetta");
	VocalizerReload();
	return "Wheels restored";
}

void VocalizerSay(const std::string& concept_) {
	if (!EngInGame() || concept_.empty()) return;
	for (char c : concept_)
		if (!isalnum((unsigned char)c) && c != '_') return; // never pass a second command through
	const int who = VocalizerSurvivor();
	const voc::Profile& profile = VocalizerProfile();
	std::set<std::string> wanted;
	if (who >= 0)
		for (const voc::Rule* rule : voc::RulesFor(profile, concept_, kWho[who]))
			for (auto& scene : voc::Scenes(profile, *rule)) wanted.insert(Base(voc::ScenePath(scene)));
	{
		std::lock_guard<std::mutex> hold(g_lock);
		g_wanted.swap(wanted);
		g_pending = g_wanted.empty() ? std::string() : concept_; // unknown lines cannot be judged
		g_deadline = GetTickCount() + 3000u;
		g_heard.store(false);
	}
	g_listen.store(true);
	char cmd[160];
	sprintf_s(cmd, "vocalize %.96s #%d", concept_.c_str(), (int)(EngClientCurTime() * 10.f));
	EngClientCmdUnrestricted(cmd);
}

int VocalizerStatus(const std::string& concept_) {
	auto it = g_status.find(voc::Lower(concept_));
	return it == g_status.end() ? 0 : it->second;
}

bool VocalizerListening() { return g_listen.load(std::memory_order_relaxed); }

void VocalizerObserveSound(int emitter, const char* sample) {
	if (!sample || emitter != g_dbgLocalEnt.load(std::memory_order_relaxed) || !g_listen.load()) return;
	std::unique_lock<std::mutex> hold(g_lock, std::try_to_lock);
	if (hold.owns_lock() && !g_pending.empty() && g_wanted.count(Base(sample))) g_heard.store(true);
}

void VocalizerTick() {
	{
		std::lock_guard<std::mutex> hold(g_lock);
		if (!g_pending.empty()) {
			const std::string key = voc::Lower(g_pending);
			if (g_heard.load()) { g_status[key] = 1; g_pending.clear(); }
			else if (LONG(GetTickCount() - g_deadline) >= 0) {
				if (g_status[key] != 1) g_status[key] = 2;
				g_pending.clear();
			}
		}
	}
	static DWORD s_gone = 0;
	if (!EngInGame()) {
		// A long absence means a new server may follow: forget what the last one answered.
		if (!s_gone) s_gone = GetTickCount();
		else if (GetTickCount() - s_gone > 10000u) g_status.clear();
		g_applied = -1;
		return;
	}
	s_gone = 0;
	if (!g_optVocalizerAuto) { g_applied = -1; return; }
	const DWORD now = GetTickCount();
	if (g_next && LONG(now - g_next) < 0) return;
	g_next = now + 500u;
	const int who = VocalizerSurvivor();
	if (who < 0 || who == g_applied) return;
	ApplyWheels(who);
	g_applied = who;
}
