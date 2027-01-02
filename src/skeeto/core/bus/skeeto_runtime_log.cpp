#include "bus/skeeto_runtime_log.h"
#include "settings/skeeto_menu_shell_settings.h"
#include "shared/skeeto_runtime.h"
#include "bus/skeeto_runtime_log.h"
#include "platform/skeeto_game_paths.h"
#include <Windows.h>
#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <io.h>
#include <fcntl.h>
#include <cstring>
#include "skeeto_version.generated.h"

static FILE* g_log = nullptr;
int g_debugLogLaunch = 0; // Process-only override.
static std::atomic<int> s_logMode{0};
bool DebugLogWanted() { return s_logMode.load(std::memory_order_relaxed) == 1; }

static SRWLOCK s_logLock = SRWLOCK_INIT;
// Producers never wait for IO. Only the worker (or crash flush) owns the file.
static SRWLOCK s_queueLock = SRWLOCK_INIT;
struct LogBatch {
	char lines[128][1024];
	SYSTEMTIME times[128];
	unsigned count;
};
static LogBatch s_batches[2];
static unsigned s_activeBatch;
static std::atomic<unsigned> s_dropped{0}, s_contended{0};
static std::atomic<int> s_requested{-1};
static std::atomic<LogState> s_state{LogState::Off};
static DWORD s_logStart, s_lastEventAt;
static std::atomic<LogState> s_lastEnd{LogState::Off};
LogState LastLogEnd() { return s_lastEnd.load(); }

LogState RuntimeLogState() {
	return s_requested.load() >= 0 ? LogState::Pending : s_state.load();
}

int RuntimeLogSelectedMode() {
	return g_debugLogLaunch ? g_debugLogLaunch : g_optDebugLog;
}

bool RuntimeLogCycleMode() {
	if (g_debugLogLaunch) return false;
	// Off, light, full. Only the worker consumes the pending request.
	g_optDebugLog = g_optDebugLog == 0 ? 2 : g_optDebugLog == 2 ? 1 : 0;
	s_requested.store(g_optDebugLog);
	return true;
}

static bool BeginLine(bool full) {
	const int initial = s_logMode.load();
	if (!initial || (full && initial != 1) || s_requested.load() >= 0) return false;
	if (!TryAcquireSRWLockExclusive(&s_queueLock)) { ++s_contended; return false; }
	const int mode = s_logMode.load();
	if (mode && (!full || mode == 1) && s_requested.load() < 0) return true;
	ReleaseSRWLockExclusive(&s_queueLock);
	return false;
}

static void Enqueue(const char* line, bool crash = false, bool event = false) {
	auto& batch = s_batches[s_activeBatch];
	// Reserve eight event slots and one crash slot during debug bursts.
	const unsigned reserve = crash ? 0 : event ? 1 : 9;
	if (batch.count >= _countof(batch.lines) - reserve) { ++s_dropped; return; }
	GetLocalTime(&batch.times[batch.count]);
	strcpy_s(batch.lines[batch.count++], 1024, line);
}
static char s_lastEvent[128];
static unsigned s_logLines;
static char s_stem[MAX_PATH], s_session[192];
static unsigned s_logLimit, s_logBytes, s_part, s_sequence, s_processBytes;
static constexpr unsigned kProcessBudget = 128u*1024*1024;

static bool LogDirectory(const char* path) {
	if (!CreateDirectoryA(path,nullptr) && GetLastError()!=ERROR_ALREADY_EXISTS) return false;
	const DWORD a=GetFileAttributesA(path);
	return a!=INVALID_FILE_ATTRIBUTES && (a&FILE_ATTRIBUTE_DIRECTORY) && !(a&FILE_ATTRIBUTE_REPARSE_POINT);
}

static void StopWriter(LogState state = LogState::Failed) {
	s_logMode.store(0);
	if (g_log && fclose(g_log) != 0) state = LogState::Failed;
	g_log = nullptr;
	s_lastEnd.store(state);
	s_state.store(state);
}

static bool OpenPart() {
	if (g_log) {
		const int result=fclose(g_log);
		g_log=nullptr;
		if (result) return false;
	}
	for (int attempt=0; attempt<16; ++attempt) {
		char path[MAX_PATH];
		const int n=snprintf(path,sizeof(path),"%s_%03u.log",s_stem,++s_part);
		if (n<=0 || n>=MAX_PATH) return false;
		HANDLE file=CreateFileA(path,GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
		if (file==INVALID_HANDLE_VALUE) {
			if (GetLastError()==ERROR_FILE_EXISTS) continue;
			return false;
		}
		const int fd=_open_osfhandle(reinterpret_cast<intptr_t>(file),_O_BINARY|_O_WRONLY);
		if (fd<0) { CloseHandle(file); return false; }
		g_log=_fdopen(fd,"wb");
		if (!g_log) { _close(fd); return false; }
		const int written=fprintf(g_log,"%s part=%u\n",s_session,s_part);
		if (written<0) return false;
		s_logBytes=(unsigned)written;
		s_processBytes+=s_logBytes;
		return true;
	}
	return false;
}

static void WriteLine(const char* text, const SYSTEMTIME* occurred = nullptr) {
	if (!g_log) return;
	SYSTEMTIME t;
	if (occurred) t = *occurred;
	else GetLocalTime(&t);
	char stamp[32];
	const int n=snprintf(stamp,sizeof(stamp),"[%02u:%02u:%02u.%03u] ",t.wHour,t.wMinute,t.wSecond,t.wMilliseconds);
	const unsigned length=(unsigned)strlen(text);
	const unsigned bytes=n+length+1;
	if (s_processBytes+bytes+sizeof(s_session)+32>kProcessBudget) {
		StopWriter(LogState::Limit);
		return;
	}
	if ((s_logBytes+bytes>s_logLimit && !OpenPart()) ||
		fwrite(stamp,1,n,g_log)!=(unsigned)n || fwrite(text,1,length,g_log)!=length ||
		fputc('\n',g_log)==EOF || (++s_logLines%16==0 && fflush(g_log))) {
		StopWriter();
		return;
	}
	s_logBytes+=bytes;
	s_processBytes+=bytes;
}

static FILE* EnvironmentFile(const char* dir, const char* relative) {
	char path[MAX_PATH];
	const int n = snprintf(path, sizeof(path), "%s\\%s", dir, relative);
	return n > 0 && n < MAX_PATH ? fopen(path, "rb") : nullptr;
}

static void EnvironmentSummary(const char* dir, bool full) {
	char line[512], patch[32]="unknown", build[24]="unknown";
	if (FILE* file = EnvironmentFile(dir, "left4dead2\\steam.inf")) {
		for (int i=0; i<64 && fgets(line,sizeof(line),file); ++i)
			if (sscanf(line,"PatchVersion=%31[0-9.]",patch)==1) break;
		fclose(file);
	}
	if (FILE* file = EnvironmentFile(dir, "..\\..\\appmanifest_550.acf")) {
		for (int i=0; i<128 && fgets(line,sizeof(line),file); ++i)
			if (sscanf(line," \"buildid\" \"%23[0-9]",build)==1) break;
		fclose(file);
	}
	snprintf(line,sizeof(line),"[Environment] patch=%s steam-buildid=%s",patch,build);
	WriteLine(line);
	if (!full) return;
	FILE* file = EnvironmentFile(dir, "left4dead2\\addonlist.txt");
	if (!file) { WriteLine("[Addons] configuration unavailable"); return; }
	int enabled=0, disabled=0, skipped=0;
	for (int i=0; i<2048 && fgets(line,sizeof(line),file); ++i) {
		const char* start = line + strspn(line," \t");
		if (*start != '"') continue;
		const char* end = strchr(start+1,'"');
		if (!end) { ++skipped; continue; }
		const char* value = end+1+strspn(end+1," \t");
		if (!strncmp(value,"\"1\"",3)) ++enabled;
		else if (!strncmp(value,"\"0\"",3)) ++disabled;
		else if (end-start!=10 || strncmp(start,"\"AddonList\"",11)) ++skipped;
	}
	const bool partial = !feof(file) || ferror(file) || skipped;
	fclose(file);
	snprintf(line,sizeof(line),"[Addons] configured enabled=%d disabled=%d partial=%d",enabled,disabled,partial?1:0);
	WriteLine(line);
}

void RuntimeEvent(const char* module, const char* event) {
	if (!BeginLine(false)) return;
	{
		const DWORD now = GetTickCount();
		char key[128];
		snprintf(key, sizeof(key), "[%s] %s", module, event);
		if (strcmp(key, s_lastEvent) || now - s_lastEventAt >= 2000) {
			strcpy_s(s_lastEvent, sizeof(s_lastEvent), key);
			s_lastEventAt = now;
			char line[160];
			snprintf(line,sizeof(line),"[+%lu ms] %s",now-s_logStart,key);
			Enqueue(line, false, true);
		}
	}
	ReleaseSRWLockExclusive(&s_queueLock);
}

// A zero-precision string conversion consumes the same argument without
// displaying a name, path or command. Keep the surrounding counters and
// timings. Unknown conversions and dynamic widths fail closed.
static const char* PrivateLogFormat(const char* fmt) {
	static char safe[1024]; // Held under s_queueLock, including formatting.
	const char* from = fmt;
	size_t used = 0;
	for (const char* p = fmt; (p = strchr(p, '%')) != nullptr; ++p) {
		const char* field = p++;
		p += strspn(p, "-+ #0.123456789hljztLI");
		if (!*p) return nullptr;
		if (strchr("diuoxXfFeEgGaAp%", *p)) continue;
		if (*p != 's') return nullptr;
		const char* hidden = p[-1] == 'l' ? "%.0ls[redacted]" : "%.0s[redacted]";
		const size_t keep = field - from, length = strlen(hidden);
		if (used + keep + length >= sizeof(safe)) return nullptr;
		memcpy(safe + used, from, keep);
		memcpy(safe + used + keep, hidden, length);
		used += keep + length;
		from = p + 1;
	}
	if (!used) return fmt;
	const size_t tail = strlen(from);
	if (used + tail >= sizeof(safe)) return nullptr;
	memcpy(safe + used, from, tail + 1);
	return safe;
}

void Log(const char* fmt, ...) {
	if (!BeginLine(true)) return;
	{
		char line[1024];
		const int prefix = snprintf(line,sizeof(line),"[+%lu ms] [Debug] ",GetTickCount()-s_logStart);
		const bool crash = !strncmp(fmt, "crash filter code=", 18);
		const char* format = crash ? fmt : PrivateLogFormat(fmt);
		if (!format) snprintf(line+prefix,sizeof(line)-prefix, "%.*s[details withheld]", int(strcspn(fmt, "%\r\n")), fmt);
		else {
			va_list ap; va_start(ap, fmt);
			vsnprintf(line+prefix,sizeof(line)-prefix,format,ap);
			va_end(ap);
		}
		line[strcspn(line,"\r\n")] = 0;
		Enqueue(line, crash);
	}
	ReleaseSRWLockExclusive(&s_queueLock);
}

static void Drain(bool closing) {
	if (closing) {
		s_logMode.store(0);
		AcquireSRWLockExclusive(&s_queueLock);
	} else if (!TryAcquireSRWLockExclusive(&s_queueLock)) return;
	auto& batch = s_batches[s_activeBatch];
	s_activeBatch ^= 1;
	const unsigned dropped = s_dropped.exchange(0), busy = s_contended.exchange(0);
	ReleaseSRWLockExclusive(&s_queueLock);
	for (unsigned i=0; i<batch.count && g_log; ++i) WriteLine(batch.lines[i], &batch.times[i]);
	batch.count = 0;
	if ((dropped || busy) && g_log) {
		char line[96];
		snprintf(line,sizeof(line),"[Core] dropped=%u full=%u busy=%u",dropped+busy,dropped,busy);
		WriteLine(line);
	}
}

static void FinishSession() {
	Drain(true);
	if (g_log) WriteLine("[Core] session-end");
	if (g_log) StopWriter(LogState::Off);
	s_state.store(LogState::Off);
}

void LogClose() {
	AcquireSRWLockExclusive(&s_logLock);
	FinishSession();
	ReleaseSRWLockExclusive(&s_logLock);
}

// Worker only. Presence by basename is not proof of active UI ownership.
void LogUiModules() {
	if (!DebugLogWanted()) return;
	Log("UI modules gameui=%d serverbrowser=%d zbcore=%d zbcore_core=%d L4D2Evo=%d L4D2Evolved=%d",
		GetModuleHandleA("gameui.dll") != nullptr, GetModuleHandleA("serverbrowser.dll") != nullptr,
		GetModuleHandleA("zbcore.dll") != nullptr, GetModuleHandleA("zbcore_core.dll") != nullptr,
		GetModuleHandleA("L4D2Evo.dll") != nullptr, GetModuleHandleA("L4D2Evolved.dll") != nullptr);
}

static void StartSession(int mode) {
	char dir[MAX_PATH]{}, folder[MAX_PATH], day[MAX_PATH];
	SkeetoGameRoot(dir,sizeof(dir));
	s_state.store(LogState::Failed);
	if (!dir[0]) return;
	if (s_processBytes+1024>kProcessBudget) { s_state.store(LogState::Limit); return; }
	SYSTEMTIME t;
	GetLocalTime(&t);
	char date[16], clock[24];
	snprintf(date,sizeof(date),"%04u-%02u-%02u",t.wYear,t.wMonth,t.wDay);
	snprintf(clock,sizeof(clock),"%02u-%02u-%02u-%03u",t.wHour,t.wMinute,t.wSecond,t.wMilliseconds);
	const char* label=mode==2?"light":"full";
	if ((unsigned)snprintf(folder,sizeof(folder),"%s\\Skeeto_Logs",dir)>=MAX_PATH ||
		(unsigned)snprintf(day,sizeof(day),"%s\\%s",folder,date)>=MAX_PATH ||
		(unsigned)snprintf(s_stem,sizeof(s_stem),"%s\\Skeeto_%s_%s_%s_%lu_%u",day,date,clock,label,GetCurrentProcessId(),++s_sequence)>=MAX_PATH ||
		!LogDirectory(folder) || !LogDirectory(day)) return;
	s_logLimit=(mode==2?4u:16u)*1024*1024;
	s_logStart=GetTickCount();
	s_lastEvent[0]=0;
	s_logLines=s_part=0;
	snprintf(s_session,sizeof(s_session),"[Core] Skeeto %s UI-R8 date=%s local=%s session=%lu-%u mode=%s",
		SKEETO_VERSION,date,clock,GetCurrentProcessId(),s_sequence,label);
	if (!OpenPart()) { StopWriter(); return; }
	EnvironmentSummary(dir,mode==1);
	if (!g_log) return;
	if (fflush(g_log)) { StopWriter(); return; }
	s_logMode.store(mode);
	s_state.store(LogState::Active);
}

void LogOpenIfEnabled() {
	const int mode = RuntimeLogSelectedMode();
	AcquireSRWLockExclusive(&s_logLock);
	FinishSession();
	if (mode==1 || mode==2) StartSession(mode);
	ReleaseSRWLockExclusive(&s_logLock);
}

void LogWorkerPump() {
	if (s_requested.load() < 0 && !s_logMode.load()) return;
	AcquireSRWLockExclusive(&s_logLock);
	static unsigned flushTicks = 0;
	int mode = s_requested.load();
	if (mode >= 0) {
		flushTicks = 0;
		FinishSession();
		if (mode) StartSession(mode);
		if (s_requested.compare_exchange_strong(mode, -1) && mode == 1) LogUiModules();
	} else {
		Drain(false);
		// Reuse the worker lock and drain. Crash flushing remains independent.
		if (++flushTicks == 20) {
			flushTicks = 0;
			if (g_log && fflush(g_log)) StopWriter();
		}
	}
	ReleaseSRWLockExclusive(&s_logLock);
}

void LogFlushPending() {
	if (!s_logMode.load() || !TryAcquireSRWLockExclusive(&s_logLock)) return;
	Drain(false);
	if (g_log && fflush(g_log)) StopWriter();
	ReleaseSRWLockExclusive(&s_logLock);
}
