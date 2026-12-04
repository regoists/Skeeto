#include "clientux/system/skeeto_skt_cvar.h"
#include "clientux/system/skeeto_skt_cvar_bus_externs.h"
#include "shared/skeeto_bootstrap_common.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "ui_esc/skeeto_escui_editor.h"
#include "bus/skeeto_host.h"
#include "clientux/system/skeeto_idle_flashlight.h"
#include "bus/helpers/skeeto_memread.h"
#include <Windows.h>
#include <ShlObj.h>
#include <atomic>
#include <cfloat>
#include <cstdio>
#include <cstring>
#include <cmath>

static void SktCvarApplyLoaded();
static bool SktCvarSetFromString(void* var, const char* name, const char* value);

int CmdArgC(const int* cmd);
const char* CmdArg(const int* cmd, int i);
void ConEcho(const char* s);
void Log(const char* fmt, ...);
bool SkeetoFeaturesOn();
void MenuMarkDirty();
bool UiResolveEnglish(int mode, const char* language);
extern void* g_cvar;
extern bool g_optSktCvarRemember;
extern int g_uiLang;
extern std::atomic_bool g_uiEnglish;
extern std::atomic_bool g_run;

struct SktCvarSlot {
	char name[80];
	char original[64];
	char desired[192];
	bool haveOriginal;
};
static SktCvarSlot g_sktCvarSlots[kSktCvarMax]{};
static int g_sktCvarN = 0;
static bool g_sktCvarSuspended = false;
static bool g_sktCvarLoading = false;
bool g_sktCvarPinsLoaded = false;
DWORD g_sktCvarSaveAt = 0;
struct SktCvarPinJob { int n = 0; char name[kSktCvarMax][80]{}; char desired[kSktCvarMax][192]{}; };
static SktCvarPinJob g_sktCvarJob{};
static std::atomic_int g_sktCvarJobPending{0};

static SktCvarSlot* SktCvarFindSlot(const char* name, bool add) {
	if (!name || !name[0]) return nullptr;
	for (int i = 0; i < g_sktCvarN; ++i) {
		if (!_stricmp(g_sktCvarSlots[i].name, name))
			return &g_sktCvarSlots[i];
	}
	if (!add || g_sktCvarN >= kSktCvarMax) return nullptr;
	SktCvarSlot& s = g_sktCvarSlots[g_sktCvarN++];
	memset(&s, 0, sizeof(s));
	strncpy(s.name, name, sizeof(s.name) - 1);
	return &s;
}

static void SktCvarRemember(const char* name, const char* original, const char* desired) {
	SktCvarSlot* s = SktCvarFindSlot(name, true);
	if (!s) {
		Log("skt_cvar: track table full (%s)", name ? name : "?");
		return;
	}
	if (!s->haveOriginal && original) {
		strncpy(s->original, original, sizeof(s->original) - 1);
		s->haveOriginal = true;
	}
	if (desired)
		strncpy(s->desired, desired, sizeof(s->desired) - 1);
	if (!g_sktCvarLoading && g_optSktCvarRemember)
		g_sktCvarSaveAt = GetTickCount() + 400u;
}

// Table stays process-lifetime. Only the live ConVar is restored while addon-ban
// policy is on; leaving the server writes desired values back.
void SktCvarSuspendLive() {
	if (g_sktCvarSuspended) return;
	g_sktCvarSuspended = true;
	int n = 0;
	for (int i = 0; i < g_sktCvarN; ++i) {
		SktCvarSlot& s = g_sktCvarSlots[i];
		if (!s.haveOriginal || !s.name[0]) continue;
		if(SktCvarSetFromString(nullptr,s.name,s.original))++n;
	}
	if (n)
		Log("skt_cvar: suspended %d poke(s) for mod-ban policy", n);
}

void SktCvarResumeLive() {
	if (!g_sktCvarSuspended) return;
	g_sktCvarSuspended = false;
	int n = 0;
	for (int i = 0; i < g_sktCvarN; ++i) {
		SktCvarSlot& s = g_sktCvarSlots[i];
		if (!s.desired[0] || !s.name[0]) continue;
		if(SktCvarSetFromString(nullptr,s.name,s.desired))++n;
	}
	if (n)
		Log("skt_cvar: resumed %d poke(s)", n);
}

// The engine can reset client ConVars during map loading. Reapply values
// recorded by skt_cvar once on the first ready Paint, never from the worker
// or a per-frame path. Server policy remains the authority while suspended.
void SktCvarReapplyOnMapEnter() {
	SktCvarApplyLoaded();
}
void SktCvarConPrint(const char* line) {
	if (!line || !line[0]) return;
	char safe[280]{};
	int o = 0;
	for (const char* p = line; *p && o < 268; ++p) {
		const char c = *p;
		safe[o++] = (c == '"' || c == ';' || c == '\n' || c == '\r') ? ' ' : c;
	}
	ConEcho(safe);
}

static bool SktCvarNameOk(const char* s) {
	if (!s || !s[0]) return false;
	int n = 0;
	for (; s[n]; ++n) {
		if (n >= 128) return false;
		const unsigned char c = (unsigned char)s[n];
		if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')
			|| (c >= '0' && c <= '9') || c == '_'))
			return false;
	}
	return n >= 1;
}

const char* SktCvarReadCString(void* var) {
	void* parent = CvarParent(var);
	if (!parent) return nullptr;
	const char* str = *(const char**)((uint8_t*)parent + 0x24);
	const int slen = *(int*)((uint8_t*)parent + 0x28);
	if (!str || !PtrCommitted(str) || slen < 0 || slen > 1024) return nullptr;
	return str;
}

void MenuShellLanguagePublish() {
	const bool english = g_uiLang == 2 || (g_uiLang == 0 && g_uiAutoEnglish);
	if (g_uiEnglish.exchange(english, std::memory_order_relaxed) != english) {
		g_mapHudLayoutStem[0] = 0;
		g_botNameMenuStatus[0] = 0;
		MenuMarkDirty();
	}
}

bool UiReadGameLanguage(char (&language)[32]) {
	// Paint thread only. Use the existing ConVar layout; never retain engine strings.
	__try {
		const char* value = SktCvarReadCString(CvarFind("cl_language"));
		if (!value || !value[0]) return false;
		for (size_t i = 0; i < sizeof(language); ++i) {
			language[i] = value[i];
			if (!language[i]) return true;
		}
	} __except (EXCEPTION_EXECUTE_HANDLER) {}
	language[0] = 0;
	return false;
}

void UiLanguagePump() {
	if (g_uiLanguageReady || !g_run.load(std::memory_order_relaxed)) return;
	static DWORD nextAttempt = 0;
	static unsigned attempts = 0;
	const DWORD now = GetTickCount();
	if (nextAttempt && (LONG)(now - nextAttempt) < 0) return;
	nextAttempt = now + 500;
	char language[32]{};
	const bool found = g_cvar && UiReadGameLanguage(language);
	if (found || ++attempts >= 20) {
		g_uiAutoEnglish = found && UiResolveEnglish(0, language);
		g_uiLanguageReady = true;
		MenuShellLanguagePublish();
	}
}

// Numeric fields are source of truth. m_pszString may stay stale when the buffer is
// shorter than the new digits (fog_end 99999 still showing "1").
void SktCvarFormatValue(void* var, char* out, int outN) {
	if (!out || outN <= 0) return;
	out[0] = 0;
	int n = 0;
	float f = 0.f;
	if (CvarReadPair(var, &n, &f)) {
		if (f == f && fabsf(f - (float)n) < 0.0001f)
			snprintf(out, outN, "%d", n);
		else
			snprintf(out, outN, "%g", (double)f);
		return;
	}
	const char* str = SktCvarReadCString(var);
	snprintf(out, outN, "%s", (str && str[0]) ? str : "?");
}

// L4N/skt_cvar write path lives in CvarWriteValue.
static bool SktCvarSetFromString(void* var, const char* name, const char* value) {
    (void)var;
    if(!_stricmp(name,"r_flashlightbrightness")){
        char* end=nullptr;float number=strtof(value,&end);
        if(end==value||*end||!_finite(number)||!CvarFind(name))return false;
        IdleFlashlightBrightWrite(number);return true;
    }
    return CvarWriteValue(name,value);
}

static void SktCvarPrintValue(const char* name, void* var) {
	char cur[64]{};
	SktCvarFormatValue(var, cur, (int)sizeof(cur));
	char line[280]{};
	snprintf(line, sizeof(line), "%s: %s", name, cur);
	SktCvarConPrint(line);
}

// Paint action edge only. Reuse skt_cvar policy and the same bounded
// session table; unlike the console command, a dragged value produces no log IO.
int SktCvarMenuWrite(const char* name,float value){
    void* var=CvarFind(name);if(!var)return 0;
    auto* slot=SktCvarFindSlot(name,false);if(!slot&&g_sktCvarN>=kSktCvarMax)return 0;
    char original[64]{},desired[48]{};
    if(!slot)SktCvarFormatValue(var,original,(int)sizeof(original));
    snprintf(desired,sizeof(desired),"%.9g",double(value));
    if(g_pureSuppress.load(std::memory_order_relaxed)){
        SktCvarRemember(name,slot?nullptr:original,desired);return 2;
    }
    if(!SktCvarSetFromString(var,name,desired))return 0;
    SktCvarRemember(name,slot?nullptr:original,desired);return 1;
}

void SkCmd_Cvar(int* cmd) {
	if (CmdArgC(cmd) < 2) {
		SktCvarConPrint("[Skeeto] skt_cvar <name> [value]");
		return;
	}
	const char* name = CmdArg(cmd, 1);
	if (!SktCvarNameOk(name)) {
		SktCvarConPrint("[Skeeto] skt_cvar: bad ConVar name");
		return;
	}
	void* var = CvarFind(name);
	if (!var) {
		char line[280]{};
		snprintf(line, sizeof(line), "[Skeeto] skt_cvar: ConVar not found: %s", name);
		SktCvarConPrint(line);
		return;
	}
	if (CmdArgC(cmd) < 3) {
		SktCvarPrintValue(name, var);
		return;
	}
	char value[192]{};
	int o = 0;
	for (int i = 2; i < CmdArgC(cmd); ++i) {
		const char* a = CmdArg(cmd, i);
		if (!a || !a[0]) continue;
		if (o && o < (int)sizeof(value) - 1)
			value[o++] = ' ';
		for (const char* p = a; *p && o < (int)sizeof(value) - 1; ++p)
			value[o++] = *p;
	}
	value[o] = 0;
	if (!value[0]) {
		SktCvarPrintValue(name, var);
		return;
	}
	char oldVal[64]{};
	SktCvarFormatValue(var, oldVal, (int)sizeof(oldVal));
	if (g_pureSuppress.load(std::memory_order_relaxed)) {
		SktCvarRemember(name, oldVal, value);
		char line[280]{};
		snprintf(line, sizeof(line), "%s: recorded %s (inactive on addon-ban server)", name, value);
		SktCvarConPrint(line);
		Log("skt_cvar %s: recorded %s (policy lock)", name, value);
		return;
	}
	if (!SktCvarSetFromString(var, name, value)) {
		SktCvarConPrint("skt_cvar: set failed");
		return;
	}
	SktCvarRemember(name, oldVal, value);
	char newVal[64]{};
	SktCvarFormatValue(var, newVal, (int)sizeof(newVal));
	char line[280]{};
	snprintf(line, sizeof(line), "%s: %s -> %s", name, oldVal, newVal);
	SktCvarConPrint(line);
	Log("skt_cvar %s: %s -> %s", name, oldVal, newVal);
}
void SktCvarPinPath(wchar_t* out, int cap) {
	if (!out || cap < 8) return;
	out[0] = 0;
	const wchar_t* directory = EscUiConfigDirectory();
	if (!directory[0]) return;
	swprintf_s(out, cap, L"%s\\skt_cvar_pins.txt", directory);
}

void SktCvarEnsureLoaded() {
	if (g_sktCvarPinsLoaded || !g_optSktCvarRemember || !EscUiConfigDirectory()[0]) return;
	g_sktCvarPinsLoaded = true;
	wchar_t path[SKT_PATH_CAP]{};
	SktCvarPinPath(path, SKT_PATH_CAP);
	if (!path[0]) return;
	FILE* f = _wfopen(path, L"rb");
	if (!f) return;
	g_sktCvarLoading = true;
	char line[320]{};
	while (fgets(line, (int)sizeof(line), f)) {
		char* eq = strchr(line, '=');
		if (!eq || eq == line) continue;
		*eq = 0;
		char* val = eq + 1;
		val[strcspn(val, "\r\n")] = 0;
		if (!SktCvarNameOk(line) || strlen(line) >= 80 || strlen(val) >= 192 || !val[0]) continue;
		SktCvarRemember(line, nullptr, val);
	}
	fclose(f);
	g_sktCvarLoading = false;
	g_sktCvarSaveAt = 0;
}

void SktCvarApplyLoaded() {
	SktCvarEnsureLoaded();
	if (g_sktCvarSuspended || !SkeetoFeaturesOn()) return;
	for (int i = 0; i < g_sktCvarN; ++i) {
		SktCvarSlot& s = g_sktCvarSlots[i];
		if (!s.name[0] || !s.desired[0]) continue;
		void* var = CvarFind(s.name);
		if (!var) {
			Log("skt_cvar: remembered pin skipped, ConVar missing (%s)", s.name);
			continue;
		}
		if (!s.haveOriginal) {
			char original[64]{};
			SktCvarFormatValue(var, original, (int)sizeof(original));
			if (original[0]) {
				strncpy(s.original, original, sizeof(s.original) - 1);
				s.haveOriginal = true;
			}
		}
		SktCvarSetFromString(var, s.name, s.desired);
	}
}

void SktCvarFlushPins(bool force) {
	if (!EscUiConfigDirectory()[0]) return;
	if (!force) {
		if (!g_sktCvarSaveAt || (LONG)(GetTickCount() - g_sktCvarSaveAt) < 0) return;
	} else if (!g_sktCvarSaveAt && !g_sktCvarJobPending.load(std::memory_order_acquire)) {
		return;
	}
	if (g_sktCvarJobPending.load(std::memory_order_acquire)) return;
	g_sktCvarSaveAt = 0;
	if (!g_optSktCvarRemember) return;
	SktCvarPinJob job{};
	job.n = 0;
	for (int i = 0; i < g_sktCvarN && job.n < kSktCvarMax; ++i) {
		const SktCvarSlot& s = g_sktCvarSlots[i];
		if (!s.name[0] || !s.desired[0] || !SktCvarNameOk(s.name)) continue;
		strncpy(job.name[job.n], s.name, 79);
		strncpy(job.desired[job.n], s.desired, 191);
		++job.n;
	}
	g_sktCvarJob = job;
	g_sktCvarJobPending.store(1, std::memory_order_release);
}

void SktCvarClearPins() {
	for (int i = 0; i < g_sktCvarN; ++i) {
		SktCvarSlot& s = g_sktCvarSlots[i];
		if (s.haveOriginal && s.name[0])
			SktCvarSetFromString(nullptr, s.name, s.original);
	}
	g_sktCvarN = 0;
	memset(g_sktCvarSlots, 0, sizeof(g_sktCvarSlots));
	g_sktCvarSaveAt = 0;
	g_sktCvarPinsLoaded = true;
	if (g_sktCvarJobPending.load(std::memory_order_acquire)) return;
	g_sktCvarJob = {};
	g_sktCvarJob.n = -1;
	g_sktCvarJobPending.store(1, std::memory_order_release);
}

void SktCvarWritePinJob() {
	if (!g_sktCvarJobPending.exchange(0, std::memory_order_acq_rel)) return;
	wchar_t path[SKT_PATH_CAP]{};
	SktCvarPinPath(path, SKT_PATH_CAP);
	if (!path[0]) return;
	if (g_sktCvarJob.n < 0) {
		DeleteFileW(path);
		return;
	}
	wchar_t directory[SKT_PATH_CAP]{};
	wcscpy_s(directory, EscUiConfigDirectory());
	const int made = SHCreateDirectoryExW(nullptr, directory, nullptr);
	if (made != ERROR_SUCCESS && made != ERROR_ALREADY_EXISTS && made != ERROR_FILE_EXISTS) {
		Log("skt_cvar: pin directory unavailable");
		return;
	}
	wchar_t temporary[SKT_PATH_CAP + 8]{};
	swprintf_s(temporary, L"%s.tmp", path);
	FILE* f = _wfopen(temporary, L"wb");
	if (!f) {
		Log("skt_cvar: pin file not written");
		return;
	}
	for (int i = 0; i < g_sktCvarJob.n; ++i)
		fprintf(f, "%s=%s\n", g_sktCvarJob.name[i], g_sktCvarJob.desired[i]);
	fclose(f);
	if (!MoveFileExW(temporary, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
		DeleteFileW(temporary);
		Log("skt_cvar: pin file not replaced");
	}
}
