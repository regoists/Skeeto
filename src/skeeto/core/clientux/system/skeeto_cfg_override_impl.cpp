#include "clientux/system/skeeto_cfg_override_impl.h"
#include "platform/skeeto_game_paths.h"
#include "bus/helpers/skeeto_cvar.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "bus/skeeto_feature_gate.h"
#include "settings/skeeto_cfg_override_settings.h"
#include "shared/skeeto_runtime.h"
#include "shared/skeeto_fcvar_bits.h"
#include <Windows.h>
#include <cstdlib>
#include <cstdio>
#include <cstring>

static constexpr int kCfgOvMaxFileBytes = 64 * 1024;
static constexpr int kCfgOvMaxTracked = 96;
static CfgOverridePresets s_presets{};
const CfgOverridePresets& g_cfgPresets = s_presets;
static bool g_cfgOvNeedScan = true;
static bool g_cfgOvLoaded = false;
static bool g_cfgOvApplying = false;
static int g_cfgOvApplyLogLeft = 8;
struct CfgOvTouch {
	char name[64];
	CvarValueSnapshot baseline;
};
static CfgOvTouch g_cfgOvTouched[kCfgOvMaxTracked]{};
static int g_cfgOvTouchedCount = 0;

void CfgOvLoadPresetSetting(const char* value) {
	if (!value) return;
	while (*value == ' ' || *value == '\t') ++value;
	const char* end = value + strlen(value);
	while (end > value && (end[-1] == '\r' || end[-1] == '\n' || end[-1] == ' ' || end[-1] == '\t')) --end;
	const size_t valueLen = (size_t)(end - value);
	const size_t copyLen = valueLen < sizeof(g_cfgOvStatus.preset) - 1 ? valueLen : sizeof(g_cfgOvStatus.preset) - 1;
	memcpy(g_cfgOvStatus.preset, value, copyLen);
	g_cfgOvStatus.preset[copyLen] = 0;
	g_cfgOvNeedScan = true;
	g_cfgOvLoaded = false;
}

void CfgOvResetForSettings() {
	g_cfgOvStatus.preset[0] = 0;
	g_cfgOvNeedScan = true;
	g_cfgOvLoaded = false;
	s_presets.lineCount = 0;
	s_presets.count = 0;
	g_cfgOvStatus.presetIndex = -1;
	g_cfgOvTouchedCount = 0;
}

static bool CfgOvSafeIdChar(char c) {
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')
		|| (c >= '0' && c <= '9') || c == '_' || c == '-';
}

static bool CfgOvLooksLikeCfgName(const char* leaf) {
	if (!leaf || _strnicmp(leaf, "skeeto_", 7) != 0) return false;
	const size_t len = strlen(leaf);
	if (len <= 11 || len >= (size_t)kCfgOvIdMax + 4) return false;
	if (_stricmp(leaf + len - 4, ".cfg") != 0) return false;
	for (size_t i = 0; i + 4 < len; ++i) {
		if (!CfgOvSafeIdChar(leaf[i])) return false;
	}
	return true;
}

static void CfgOvAddPresetLeaf(const char* leaf) {
	if (s_presets.count >= kCfgOvMaxPresets) return;
	if (!CfgOvLooksLikeCfgName(leaf)) return;
	char id[kCfgOvIdMax]{};
	const size_t stemLen = strlen(leaf) - 4;
	if (stemLen == 0 || stemLen >= sizeof(id)) return;
	memcpy(id, leaf, stemLen);
	id[stemLen] = 0;
	for (int i = 0; i < s_presets.count; ++i) {
		if (!_stricmp(s_presets.ids[i], id)) return;
	}
	strncpy(s_presets.ids[s_presets.count], id, sizeof(s_presets.ids[0]) - 1);
	s_presets.ids[s_presets.count][sizeof(s_presets.ids[0]) - 1] = 0;
	++s_presets.count;
}

static int CfgOvPresetIndexOf(const char* id) {
	if (!id || !id[0]) return -1;
	for (int i = 0; i < s_presets.count; ++i) {
		if (!_stricmp(s_presets.ids[i], id)) return i;
	}
	return -1;
}

static bool CfgOvDiskPath(char* out, size_t outN, const char* stem) {
	if (!out || outN < 8 || !stem || !stem[0] || !g_gameL4d2Dir[0]) return false;
	const int n = snprintf(out, outN, "%s\\cfg\\%s.cfg", g_gameL4d2Dir, stem);
	return n > 0 && (size_t)n < outN;
}

// Loose cfg/skeeto_*.cfg only — same path Host_Exec_f uses (exec <stem>).
static void CfgOvScanPresets() {
	s_presets.count = 0;
	g_cfgOvStatus.presetIndex = -1;
	g_cfgOvNeedScan = false;
	if (g_gameL4d2Dir[0]) {
		char pat[MAX_PATH]{};
		snprintf(pat, sizeof(pat), "%s\\cfg\\skeeto_*.cfg", g_gameL4d2Dir);
		WIN32_FIND_DATAA fd{};
		HANDLE h = FindFirstFileA(pat, &fd);
		if (h != INVALID_HANDLE_VALUE) {
			do {
				if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
				CfgOvAddPresetLeaf(fd.cFileName);
			} while (FindNextFileA(h, &fd) && s_presets.count < kCfgOvMaxPresets);
			FindClose(h);
		}
	}
	for (int i = 0; i + 1 < s_presets.count; ++i) {
		for (int j = i + 1; j < s_presets.count; ++j) {
			if (_stricmp(s_presets.ids[j], s_presets.ids[i]) < 0) {
				char tmp[kCfgOvIdMax]{};
				strncpy(tmp, s_presets.ids[i], sizeof(tmp) - 1);
				strncpy(s_presets.ids[i], s_presets.ids[j], sizeof(s_presets.ids[i]) - 1);
				strncpy(s_presets.ids[j], tmp, sizeof(s_presets.ids[j]) - 1);
			}
		}
	}
	g_cfgOvStatus.presetIndex = CfgOvPresetIndexOf(g_cfgOvStatus.preset);
	if (s_presets.count == 0) {
		g_cfgOvStatus.preset[0] = 0;
	} else if (g_cfgOvStatus.presetIndex < 0) {
		g_cfgOvStatus.presetIndex = 0;
		strcpy_s(g_cfgOvStatus.preset, s_presets.ids[0]);
	}
	g_cfgOvLoaded = false;
	s_presets.lineCount = 0;
	Log("cfg_override: scanned %d preset(s), current=%s",
		s_presets.count, g_cfgOvStatus.preset[0] ? g_cfgOvStatus.preset : "(none)");
}

// Menu preview only — raw file lines, no format filtering.
// On any open/read failure still mark loaded so the menu Paint path does not
// fopen every frame; rescanning invalidates the preview.
static void CfgOvLoadCurrent() {
	s_presets.lineCount = 0;
	g_cfgOvLoaded = false;
	if (!g_cfgOvStatus.preset[0]) return;
	char path[MAX_PATH]{};
	if (!CfgOvDiskPath(path, sizeof(path), g_cfgOvStatus.preset)) return;
	FILE* f = fopen(path, "rb");
	if (!f) {
		g_cfgOvLoaded = true;
		Log("cfg_override: read failed %s", path);
		return;
	}
	char* text = (char*)malloc(kCfgOvMaxFileBytes + 1);
	if (!text) {
		fclose(f);
		g_cfgOvLoaded = true;
		return;
	}
	const size_t rd = fread(text, 1, kCfgOvMaxFileBytes, f);
	fclose(f);
	text[rd] = 0;
	char* body = text;
	int size = (int)rd;
	if (size >= 3 && (unsigned char)body[0] == 0xEF
		&& (unsigned char)body[1] == 0xBB && (unsigned char)body[2] == 0xBF) {
		body += 3;
		size -= 3;
	}
	int cursor = 0;
	while (cursor < size && s_presets.lineCount < kCfgOvMaxLines) {
		int lineStart = cursor;
		while (cursor < size && body[cursor] != '\n' && body[cursor] != '\r') ++cursor;
		const int lineLen = cursor - lineStart;
		if (cursor < size && body[cursor] == '\r') ++cursor;
		if (cursor < size && body[cursor] == '\n') ++cursor;
		if (lineLen <= 0) continue;
		const int copy = lineLen < (kCfgOvLineMax - 1) ? lineLen : (kCfgOvLineMax - 1);
		memcpy(s_presets.lines[s_presets.lineCount], body + lineStart, (size_t)copy);
		s_presets.lines[s_presets.lineCount][copy] = 0;
		++s_presets.lineCount;
	}
	free(text);
	g_cfgOvLoaded = true;
	Log("cfg_override: preview %s lines=%d", g_cfgOvStatus.preset, s_presets.lineCount);
}

void CfgOvScanIfNeeded() {
	if (g_cfgOvNeedScan) CfgOvScanPresets();
}

void CfgOvLoadPreviewIfNeeded() {
	CfgOvScanIfNeeded();
	if (g_cfgOvStatus.preset[0] && !g_cfgOvLoaded) CfgOvLoadCurrent();
}

static void CfgOvUnlockExec() {
	static bool s_done = false;
	if (s_done || !g_cvar) return;
	// ClientCmd (vtable 7) ignores commands without FCVAR_CLIENTCMD_CAN_EXECUTE.
	// Console typing bypasses that filter — that is why manual `exec` worked.
	s_done = UnlockConCommand("exec", 0, kFCvarClientCmdCanExecute);
}

// ClientCmd("exec x") still filters each line inside the cfg the same way.
// autoexec / console typing do not. Unlock every first token so official cfg
// lines (l4n_cvar, aliases, plain cvars, ...) match console behavior.
static void CfgOvUnlockCommandsInFile(const char* path) {
	FILE* f = fopen(path, "rb");
	if (!f) return;
	char* text = (char*)malloc(kCfgOvMaxFileBytes + 1);
	if (!text) {
		fclose(f);
		return;
	}
	const size_t rd = fread(text, 1, kCfgOvMaxFileBytes, f);
	fclose(f);
	text[rd] = 0;
	char* body = text;
	int size = (int)rd;
	if (size >= 3 && (unsigned char)body[0] == 0xEF
		&& (unsigned char)body[1] == 0xBB && (unsigned char)body[2] == 0xBF) {
		body += 3;
		size -= 3;
	}
	int cursor = 0;
	while (cursor < size) {
		int lineStart = cursor;
		while (cursor < size && body[cursor] != '\n' && body[cursor] != '\r') ++cursor;
		const int lineLen = cursor - lineStart;
		if (cursor < size && body[cursor] == '\r') ++cursor;
		if (cursor < size && body[cursor] == '\n') ++cursor;
		if (lineLen <= 0 || lineLen >= 240) continue;
		char line[256]{};
		memcpy(line, body + lineStart, (size_t)lineLen);
		line[lineLen] = 0;
		char* p = line;
		while (*p == ' ' || *p == '\t') ++p;
		if (!*p || *p == '#' || (*p == '/' && p[1] == '/')) continue;
		char name[64]{};
		int ni = 0;
		while (*p && *p != ' ' && *p != '\t' && ni < (int)sizeof(name) - 1)
			name[ni++] = *p++;
		name[ni] = 0;
		if (name[0])
			UnlockConCommand(name, 0, kFCvarClientCmdCanExecute);
	}
	free(text);
}

void CfgOvToggleRestore() {
	g_cfgOvStatus.restore = !g_cfgOvStatus.restore;
	// Ending tracking leaves live values alone. A later application must
	// capture fresh baselines, including edits made while tracking was off.
	if (!g_cfgOvStatus.restore) g_cfgOvTouchedCount = 0;
}

static void CfgOvRestoreTouched() {
	int restored = 0;
	int unavailable = 0;
	for (int i = 0; i < g_cfgOvTouchedCount; ++i) {
		const auto& touched = g_cfgOvTouched[i];
		void* var = CvarFind(touched.name);
		const bool confirmed = CvarRestoreNativeClientValue(var, touched.baseline) == CvarTextResult::Applied;
		if (confirmed) ++restored;
		else ++unavailable;
	}
	if (g_cfgOvTouchedCount && g_cfgOvApplyLogLeft > 0) {
		--g_cfgOvApplyLogLeft;
		Log("cfg_override: %d restored/already matched; %d restricted or not verified", restored, unavailable);
	}
	g_cfgOvTouchedCount = 0;
}

// Track ConVar writes inside a cfg so chapter-edge can undo leftovers the
// engine did not reset (same-chapter switching stays additive on purpose).
static bool CfgOvExtractCvarName(char* line, char* nameOut, size_t nameN) {
	if (!line || !nameOut || nameN < 2) return false;
	while (*line == ' ' || *line == '\t') ++line;
	if (!*line || *line == '#' || (*line == '/' && line[1] == '/')) return false;
	const char* name = line;
	char* tail = line;
	while (*tail && *tail != ' ' && *tail != '\t') ++tail;
	if (!*tail) return false;
	*tail++ = 0;
	while (*tail == ' ' || *tail == '\t') ++tail;
	if (!_stricmp(name, "skt_cvar") || !_stricmp(name, "skeeto_cvar")) {
		name = tail;
		while (*tail && *tail != ' ' && *tail != '\t') ++tail;
		if (!*tail) return false;
		*tail++ = 0;
		while (*tail == ' ' || *tail == '\t') ++tail;
	}
	if (!*tail || *tail == '#' || (*tail == '/' && tail[1] == '/')) return false;
	if (!name[0] || strlen(name) >= nameN) return false;
	strncpy(nameOut, name, nameN - 1);
	nameOut[nameN - 1] = 0;
	return true;
}

static void CfgOvNoteTouchesFromFile(const char* path) {
	FILE* f = fopen(path, "rb");
	if (!f) return;
	char* text = (char*)malloc(kCfgOvMaxFileBytes + 1);
	if (!text) {
		fclose(f);
		return;
	}
	const size_t rd = fread(text, 1, kCfgOvMaxFileBytes, f);
	fclose(f);
	text[rd] = 0;
	char* body = text;
	int size = (int)rd;
	if (size >= 3 && (unsigned char)body[0] == 0xEF
		&& (unsigned char)body[1] == 0xBB && (unsigned char)body[2] == 0xBF) {
		body += 3;
		size -= 3;
	}
	int cursor = 0;
	while (cursor < size && g_cfgOvTouchedCount < kCfgOvMaxTracked) {
		int lineStart = cursor;
		while (cursor < size && body[cursor] != '\n' && body[cursor] != '\r') ++cursor;
		const int lineLen = cursor - lineStart;
		if (cursor < size && body[cursor] == '\r') ++cursor;
		if (cursor < size && body[cursor] == '\n') ++cursor;
		if (lineLen <= 0 || lineLen >= 240) continue;
		char line[256]{};
		memcpy(line, body + lineStart, (size_t)lineLen);
		line[lineLen] = 0;
		char name[64]{};
		if (!CfgOvExtractCvarName(line, name, sizeof(name))) continue;
		bool exists = false;
		for (int i = 0; i < g_cfgOvTouchedCount; ++i) {
			if (!_stricmp(g_cfgOvTouched[i].name, name)) {
				exists = true;
				break;
			}
		}
		if (exists) continue;
		void* var = CvarFind(name);
		if (!var) continue;
		CfgOvTouch& t = g_cfgOvTouched[g_cfgOvTouchedCount];
		if (!CvarReadValueSnapshot(var, t.baseline)) continue;
		strcpy_s(t.name, name);
		++g_cfgOvTouchedCount;
	}
	free(text);
}

static void CfgOvExecute(bool chapterEdge) {
	if (!SkeetoFeaturesOn() || g_cfgOvApplying) return;
	CfgOvScanIfNeeded();
	if (!g_cfgOvStatus.preset[0]) return;
	char path[MAX_PATH]{};
	if (!CfgOvDiskPath(path, sizeof(path), g_cfgOvStatus.preset)) return;
	if (GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) {
		if (g_cfgOvApplyLogLeft > 0) {
			--g_cfgOvApplyLogLeft;
			Log("cfg_override: missing %s", path);
		}
		return;
	}
	// Optional: undo ConVars written by earlier presets this session before
	// chapter exec. Default off — cvars that naturally survive chapters stay.
	if (chapterEdge && g_cfgOvStatus.restore)
		CfgOvRestoreTouched();
	if (g_cfgOvStatus.restore)
		CfgOvNoteTouchesFromFile(path);
	CfgOvUnlockExec();
	CfgOvUnlockCommandsInFile(path);
	char cmd[96]{};
	snprintf(cmd, sizeof(cmd), "exec %s", g_cfgOvStatus.preset);
	g_cfgOvApplying = true;
	EngClientCmd(cmd);
	g_cfgOvApplying = false;
	if (g_cfgOvApplyLogLeft > 0) {
		--g_cfgOvApplyLogLeft;
		Log("cfg_override: %s chapter=%d restore=%d touched=%d",
			cmd, chapterEdge ? 1 : 0, g_cfgOvStatus.restore ? 1 : 0, g_cfgOvTouchedCount);
	}
}

void CfgOvOnChapterStart() {
	if (g_cfgOvStatus.enabled) CfgOvExecute(true);
}

void CfgOvSetEnabled(bool enabled) {
	g_cfgOvStatus.enabled = enabled;
	if (enabled) {
		CfgOvLoadCurrent();
		CfgOvExecute(false);
	} else if (g_cfgOvStatus.restore) {
		CfgOvRestoreTouched();
	} else {
		g_cfgOvTouchedCount = 0;
	}
}

void CfgOvRescanPresets(CfgOvRescan mode) {
	CfgOvScanPresets();
	CfgOvLoadCurrent();
	if (mode == CfgOvRescan::ApplyIfEnabled && g_cfgOvStatus.enabled)
		CfgOvExecute(false);
}

bool CfgOvApplyNow() {
	if (!g_cfgOvStatus.preset[0]) return false;
	g_cfgOvStatus.enabled = true;
	CfgOvExecute(false);
	return true;
}

// Cycle and explicit selection both start with a validated catalog index.
static bool CfgOvSelectAndApply(int idx) {
	g_cfgOvStatus.presetIndex = idx;
	strcpy_s(g_cfgOvStatus.preset, s_presets.ids[idx]);
	CfgOvLoadCurrent();
	return CfgOvApplyNow();
}

bool CfgOvCycle(int delta) {
	CfgOvScanIfNeeded();
	if (s_presets.count <= 0) return false;
	int idx = g_cfgOvStatus.presetIndex;
	if (idx < 0) idx = 0;
	else {
		idx += (delta >= 0) ? 1 : -1;
		if (idx < 0) idx = s_presets.count - 1;
		if (idx >= s_presets.count) idx = 0;
	}
	return CfgOvSelectAndApply(idx);
}

bool CfgOvSetById(const char* id) {
	if (!id || !id[0]) return false;
	CfgOvScanIfNeeded();
	char stem[kCfgOvIdMax]{};
	strncpy(stem, id, sizeof(stem) - 1);
	stem[sizeof(stem) - 1] = 0;
	size_t n = strlen(stem);
	if (n > 4 && !_stricmp(stem + n - 4, ".cfg"))
		stem[n - 4] = 0;
	int idx = CfgOvPresetIndexOf(stem);
	if (idx < 0) return false;
	return CfgOvSelectAndApply(idx);
}
