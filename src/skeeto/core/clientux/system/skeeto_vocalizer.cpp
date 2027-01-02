#include "clientux/system/skeeto_vocalizer.h"
#include "clientux/system/skeeto_vocalizer_externs.h"
#include "clientux/system/skeeto_vocalizer_data.h"
#include "clientux/system/skeeto_vocalizer_files.h"
#include "clientux/system/skeeto_vocalizer_redirect.h"
#include "clientux/system/skeeto_netvars.h"
#include "hud/satellite/skeeto_hud.h"
#include "bus/commands/skeeto_skcmd_register.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/helpers/skeeto_memread.h"
#include "bus/skeeto_host.h"
#include "shared/skeeto_runtime.h"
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
bool g_aliased = false; // +ch1..+ch9 currently hold our wheels

voc::Profile g_profile;
voc::Edits g_edits;
bool g_loaded = false;
int g_loadCount = 0;
bool g_editsUnreadable = false; // never save over edits that could not be read
std::map<std::string, int> g_status;

// Applied wheels live in a file of our own, which the game is redirected to.
int g_live = -1; // 1 applied wheels exist, 0 none, -1 not checked yet
bool g_redirected = false;

// The pending test. g_wanted is read by the sound thread under g_lock.
std::mutex g_lock;
std::set<std::string> g_wanted;          // expected wav base names
std::string g_pending;
DWORD g_deadline = 0;
std::atomic<bool> g_heard{ false }, g_listen{ false };

std::string Folder() { return std::string(g_gameL4d2Dir) + "\\skeeto_vocalizer"; }

std::string LiveFile() { return Folder() + "\\live\\scripts\\radialmenu.txt"; }

// Points the game at the applied wheels (or back) and has it read its radial menu again.
bool RedirectWheels(bool on) {
	if (on) {
		IFileSystem* fs = FsGet();
		if (!fs || !voc::StartRedirect(static_cast<IBaseFileSystem*>(fs), "scripts/radialmenu.txt", LiveFile().c_str()))
			return false;
	}
	else voc::StopRedirect();
	g_redirected = on;
	EngClientCmdUnrestricted("cl_engine_reload_rosetta");
	return true;
}

// Brings back wheels applied in an earlier session, and drops them while features are off.
void SyncWheels() {
	if (!g_gameL4d2Dir[0] || !FsGet()) return;
	if (g_live < 0) {
		std::string text;
		g_live = voc::DiskRead(LiveFile(), text) == voc::DiskState::Ok;
	}
	const bool want = g_live == 1 && SkeetoFeaturesOn();
	if (want != g_redirected && !RedirectWheels(want)) {
		ConEcho("Skeeto vocalizer: could not apply your wheels.");
		g_live = 0; // do not retry every frame
	}
}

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

// The game's files as they are without our redirect, so applied wheels never pass for the originals.
bool GameReadOriginal(const std::string& path, std::string& out) {
	voc::RedirectBypass bypass;
	return GameRead(path, out);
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

// Stops listening, which lets the shared sound hooks come out again.
void ReleaseTest() {
	std::lock_guard<std::mutex> hold(g_lock);
	g_listen.store(false);
	g_pending.clear();
	g_wanted.clear();
}

// Records the pending test's result once it is heard or times out.
void FinishTest() {
	{
		std::lock_guard<std::mutex> hold(g_lock);
		const std::string key = voc::Lower(g_pending);
		if (g_heard.load()) g_status[key] = 1;
		else if (LONG(GetTickCount() - g_deadline) < 0) return;
		else if (g_status[key] != 1) g_status[key] = 2;
	}
	ReleaseTest();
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

int VocalizerLoadCount() { return g_loadCount; }

void VocalizerReload() {
	++g_loadCount;
	voc::Load(g_profile, GameReadOriginal);
	std::string text;
	const voc::DiskState state = voc::DiskRead(Folder() + "\\edits.txt", text);
	g_edits = state == voc::DiskState::Ok ? voc::LoadEdits(text) : voc::Edits{};
	g_editsUnreadable = state == voc::DiskState::Error;
	if (g_editsUnreadable) ConEcho("Skeeto vocalizer: could not read edits.txt, edits will not be saved.");
	g_loaded = true;
}

bool VocalizerSave() { return !g_editsUnreadable && voc::DiskWrite(Folder() + "\\edits.txt", voc::SaveEdits(g_edits)); }

void VocalizerExport(std::string& report) {
	std::vector<std::string> warnings;
	int failed = 0;
	for (auto& file : voc::Export(VocalizerProfile(), g_edits, warnings))
		if (!voc::DiskWrite(Folder() + "\\export\\" + file.first, file.second)) ++failed;
	for (auto& w : warnings) ConEcho(("Skeeto vocalizer: " + w).c_str());
	report = failed ? "Export failed, check the folder is writable"
		: "Exported to left4dead2/skeeto_vocalizer/export" + std::string(warnings.empty() ? "" : " (see console warnings)");
}

bool VocalizerStock(const std::string& concept_) {
	const std::string key = voc::Lower(concept_);
	return key == "smartlook" || StockConcepts().count(key) != 0; // smartlook is handled in code
}

std::string VocalizerApplyWheelsFile() {
	if (VocalizerProfile().wheels.empty()) return "Not applied: no wheels are loaded";
	std::vector<std::string> warnings;
	const std::string text = voc::Export(VocalizerProfile(), g_edits, warnings)["scripts/radialmenu.txt"];
	if (!voc::DiskWrite(LiveFile(), text)) return "Not applied: could not write to skeeto_vocalizer/live";
	g_live = 1;
	if (!RedirectWheels(true)) return "Saved, but the game could not be redirected to it";
	std::string seen;
	if (!GameRead("scripts/radialmenu.txt", seen) || seen != text)
		return "Saved, but the game is not reading it";
	return "Wheels applied";
}

bool VocalizerUndoWheelsFile(std::string& message) {
	std::string unused;
	if (voc::DiskRead(LiveFile(), unused) == voc::DiskState::Missing) {
		message = "Nothing to undo";
		return false;
	}
	if (!voc::DiskRemove(LiveFile())) {
		message = "Not undone: could not remove the applied wheels";
		return false;
	}
	g_live = 0;
	RedirectWheels(false);
	VocalizerReload();
	message = "Wheels restored";
	return true;
}

void VocalizerSay(const std::string& concept_) {
	if (!g_run.load() || !SkeetoFeaturesOn()) { ConEcho("Skeeto vocalizer: Skeeto features are off on this server."); return; }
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
		g_listen.store(!g_wanted.empty());
	}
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

// The aliases are undefined until something sets them, so emptying them is the way back.
void ClearWheels() {
	if (!g_aliased) return;
	for (int i = 1; i <= 9; ++i) {
		char cmd[32];
		sprintf_s(cmd, "alias +ch%d \"\"", i);
		EngClientCmdUnrestricted(cmd);
	}
	g_aliased = false;
}

void VocalizerReleaseHooks() { voc::StopRedirect(); }

void VocalizerTick() {
	SyncWheels();
	if (!SkeetoFeaturesOn()) {
		VocEditorDismiss();
		if (g_listen.load()) ReleaseTest();
		ClearWheels();
		g_applied = -1;
		return;
	}
	if (g_listen.load()) FinishTest();
	if (!g_optVocalizerAuto) ClearWheels();
	if (!g_optVocalizerAuto || !EngInGame()) { g_applied = -1; return; }
	const DWORD now = GetTickCount();
	if (g_next && LONG(now - g_next) < 0) return;
	g_next = now + 500u;
	const int who = VocalizerSurvivor();
	if (who < 0 || who == g_applied) return;
	ApplyWheels(who);
	g_aliased = true;
	g_applied = who;
}

void VocalizerResetSession() {
	ReleaseTest();
	g_status.clear();
	g_applied = -1;
	g_next = 0;
}
