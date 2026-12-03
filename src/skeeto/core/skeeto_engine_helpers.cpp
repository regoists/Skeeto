// Platform engine / cvar helpers (Phase F wave 1). Decls in skeeto_engine_helpers.h.
#include "skeeto_engine_helpers.h"
#include "skeeto_fcvar_bits.h"
#include "skeeto_host.h"
#include "skeeto_memread.h"
#include "skeeto_runtime.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

using ClientCmdFn = void(__thiscall*)(void*, const char*);
using FindCmdBaseFn = void*(__thiscall*)(void*, const char*);
using RemoveFlagsFn = void(__thiscall*)(void*, int);
using AddFlagsFn = void(__thiscall*)(void*, int);
using GetFlagsFn = int(__thiscall*)(void*);

static bool g_overlayCmdUnlocked = false;

__declspec(noinline) bool IfaceAlive(void* inst) {
	const uintptr_t site = (uintptr_t)_ReturnAddress();
	void** vt = nullptr;
	if (!skmem::CopyAt(&vt, inst, sizeof(vt), site)) return false;
	void* fn0 = nullptr;
	if (!skmem::CopyAt(&fn0, vt, sizeof(fn0), site)) return false;
	return skmem::ExecutableAt(fn0, site);
}

int EngLocal() {
	if (!g_engine) return 0;
	using Fn = int(__thiscall*)(void*);
	static Fn s_fn = nullptr;
	if (!s_fn) {
		if (!IfaceAlive(g_engine)) return 0;
		s_fn = (Fn)VGet(g_engine, 12);
		if (!s_fn || !IsExec((void*)s_fn)) {
			s_fn = nullptr;
			return 0;
		}
	}
	return s_fn(g_engine);
}
float EngLastTimeStamp() {
	if (!g_engine) return 0.f;
	using Fn = float(__thiscall*)(void*);
	static Fn s_fn = nullptr;
	if (!s_fn) {
		if (!IfaceAlive(g_engine)) return 0.f;
		s_fn = (Fn)VGet(g_engine, 15); // GetLastTimeStamp
		if (!s_fn || !IsExec((void*)s_fn)) {
			s_fn = nullptr;
			return 0.f;
		}
	}
	return s_fn(g_engine);
}
int EngPlayerForUserID(int id) {
	using Fn = int(__thiscall*)(void*, int);
	return ((Fn)VGet(g_engine, 9))(g_engine, id);
}
bool EngInGame() {
	if (!g_engine) return false;
	using Fn = bool(__thiscall*)(void*);
	static Fn s_fn = nullptr;
	if (!s_fn) {
		if (!IfaceAlive(g_engine)) return false;
		s_fn = (Fn)VGet(g_engine, 26);
		if (!s_fn || !IsExec((void*)s_fn)) {
			s_fn = nullptr;
			return false;
		}
	}
	return s_fn(g_engine);
}
bool EngDrawingLoading() {
	if (!g_engine) return false;
	using Fn = bool(__thiscall*)(void*);
	static Fn s_fn = nullptr;
	if (!s_fn) {
		if (!IfaceAlive(g_engine)) return false;
		s_fn = (Fn)VGet(g_engine, 28); // IsDrawingLoadingImage
		if (!s_fn || !IsExec((void*)s_fn)) {
			s_fn = nullptr;
			return false;
		}
	}
	return s_fn(g_engine);
}
bool EngConnected() {
	if (!g_engine) return false;
	using Fn = bool(__thiscall*)(void*);
	static Fn s_fn = nullptr;
	if (!s_fn) {
		if (!IfaceAlive(g_engine)) return false;
		s_fn = (Fn)VGet(g_engine, 27);
		if (!s_fn || !IsExec((void*)s_fn)) {
			s_fn = nullptr;
			return false;
		}
	}
	return s_fn(g_engine);
}

int ConVarReadIntBounded(void* var, int lo, int hi) {
	if (!var) return lo - 1;
	// L4D2 ConVar: ConCommandBase (flags @ 0x14) + IConVar vptr, then m_pParent / m_Value.m_nValue.
	static const int kParentOff[] = { 0x1C, 0x18 };
	static const int kValueOff[] = { 0x30, 0x2C };
	for (int i = 0; i < 2; ++i) {
		void* parent = *(void**)((uint8_t*)var + kParentOff[i]);
		if (!parent) parent = var;
		// Callers poll this every Paint or every 100 ms: a guarded read, never a page query.
		int v = 0;
		if (!skmem::Copy(&v, (uint8_t*)parent + kValueOff[i], sizeof(v))) continue;
		if (v >= lo && v <= hi) return v;
	}
	return lo - 1;
}

void EngGetViewAngles(float* pitchYawRoll) {
	if (!g_engine || !pitchYawRoll) return;
	using Fn = void(__thiscall*)(void*, float*);
	static Fn s_fn = nullptr;
	if (!s_fn) {
		s_fn = (Fn)VGet(g_engine, 19);
		if (!s_fn || !IsExec((void*)s_fn)) {
			s_fn = nullptr;
			return;
		}
	}
	s_fn(g_engine, pitchYawRoll);
}
void EngSetViewAngles(const float* pitchYawRoll) {
	if (!g_engine || !pitchYawRoll) return;
	using Fn = void(__thiscall*)(void*, const float*);
	static Fn s_fn = nullptr;
	if (!s_fn) {
		s_fn = (Fn)VGet(g_engine, 20);
		if (!s_fn || !IsExec((void*)s_fn)) { s_fn = nullptr; return; }
	}
	s_fn(g_engine, pitchYawRoll);
}
void EngClientCmd(const char* cmd) {
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!g_engine || !IfaceAlive(g_engine) || !cmd || !cmd[0]) return;
	auto fn = (ClientCmdFn)VGet(g_engine, 7);
	if (fn && IsExec((void*)fn))
		fn(g_engine, cmd);
}

void EngClientCmdUnrestricted(const char* cmd) {
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!g_engine || !IfaceAlive(g_engine) || !cmd || !cmd[0]) return;
	static int s_idx = 107;
	auto fn = (ClientCmdFn)VGet(g_engine, s_idx);
	if ((!fn || !IsExec((void*)fn)) && s_idx == 107) {
		static const int kAlt[] = { 105, 106, 108, 104 };
		for (int i = 0; i < 4; ++i) {
			auto altFn = (ClientCmdFn)VGet(g_engine, kAlt[i]);
			if (altFn && IsExec((void*)altFn)) {
				s_idx = kAlt[i];
				fn = altFn;
				Log("engine: ClientCmd_Unrestricted idx=%d", s_idx);
				break;
			}
		}
	}
	if (fn && IsExec((void*)fn))
		fn(g_engine, cmd);
}

const char* EngLookupBinding(const char* binding) {
	if (!g_run.load(std::memory_order_relaxed)) return nullptr;
	if (!g_engine || !IfaceAlive(g_engine) || !binding || !binding[0]) return nullptr;
	using Fn = const char*(__thiscall*)(void*, const char*);
	auto fn = (Fn)VGet(g_engine, 22); // IVEngineClient::Key_LookupBinding
	return (fn && IsExec((void*)fn)) ? fn(g_engine, binding) : nullptr;
}
bool UnlockConCommand(const char* name, int clearFlags, int setFlags) {
	if (!g_cvar || !name || !name[0]) return false;
	auto findFn = (FindCmdBaseFn)VGet(g_cvar, 10);
	if (!findFn || !IsExec((void*)findFn)) {
		Log("UnlockCmd(%s): FindCommandBase invalid", name);
		return false;
	}
	void* cmd = findFn(g_cvar, name);
	if (!cmd) {
		Log("UnlockCmd(%s): not found", name);
		return false;
	}
	auto getFlags = (GetFlagsFn)VGet(cmd, 5);
	auto removeFlags = (RemoveFlagsFn)VGet(cmd, 4);
	auto addFlags = (AddFlagsFn)VGet(cmd, 3);
	int before = (getFlags && IsExec((void*)getFlags)) ? getFlags(cmd) : -1;
	if (before >= 0 && !(before & clearFlags) && (!setFlags || (before & setFlags)))
		return true;
	if (clearFlags && removeFlags && IsExec((void*)removeFlags))
		removeFlags(cmd, clearFlags);
	if (setFlags && addFlags && IsExec((void*)addFlags))
		addFlags(cmd, setFlags);
	// Fallback direct flag poke if virtuals look wrong
	if (before >= 0 && getFlags && IsExec((void*)getFlags)) {
		int mid = getFlags(cmd);
		if (clearFlags && (mid & clearFlags)) {
			int* pFlags = (int*)((uint8_t*)cmd + 0x14);
			*pFlags &= ~clearFlags;
		}
		if (setFlags && !(getFlags(cmd) & setFlags)) {
			int* pFlags = (int*)((uint8_t*)cmd + 0x14);
			*pFlags |= setFlags;
		}
	}
	int after = (getFlags && IsExec((void*)getFlags)) ? getFlags(cmd) : -1;
	Log("UnlockCmd(%s): flags 0x%X -> 0x%X", name, before, after);
	return true;
}

void UnlockOverlayCommand() {
	if (g_overlayCmdUnlocked || !g_cvar) return;
	bool a = UnlockConCommand("r_screenoverlay", kFCvarCheat, kFCvarClientCmdCanExecute);
	bool b = UnlockConCommand("play", kFCvarCheat, kFCvarClientCmdCanExecute);
	UnlockConCommand("playvol", kFCvarCheat, kFCvarClientCmdCanExecute);
	g_overlayCmdUnlocked = a || b;
}


void CvarSetInt(const char* name, int value) {
	if (!name || !name[0]) return;
	char buf[48]{};
	snprintf(buf, sizeof(buf), "%d", value);
	CvarWriteValue(name, buf);
}

void CvarSetFloatValue(const char* name, float value) {
	if (!name || !name[0]) return;
	char buf[48]{};
	snprintf(buf, sizeof(buf), "%g", (double)value);
	CvarWriteValue(name, buf);
}

void* CvarFind(const char* name) {
	if (!g_cvar || !name || !name[0]) return nullptr;
	using FindVarFn = void*(__thiscall*)(void*, const char*);
	auto fn = (FindVarFn)VGet(g_cvar, 12);
	if (!fn || !IsExec((void*)fn)) return nullptr;
	return fn(g_cvar, name);
}

int CvarGetIntRange(const char* name, int lo, int hi, int fallback) {
	int v = ConVarReadIntBounded(CvarFind(name), lo, hi);
	if (v < lo || v > hi) return fallback;
	return v;
}

void* CvarParent(void* var) {
	if (!var) return nullptr;
	static const int kParentOff[] = { 0x1C, 0x18 };
	for (int i = 0; i < 2; ++i) {
		void* parent = *(void**)((uint8_t*)var + kParentOff[i]);
		if (parent && PtrCommitted(parent))
			return parent;
	}
	return var;
}

int CvarFlagsOf(void* var) {
	if (!var || !PtrCommitted(var)) return 0;
	if (IfaceAlive(var)) {
		auto getFlags = (GetFlagsFn)VGet(var, 5);
		if (getFlags && IsExec((void*)getFlags))
			return getFlags(var);
	}
	return *(int*)((uint8_t*)var + 0x14);
}

void CvarWriteFlags(void* var, int flags) {
	if (var && PtrCommitted(var))
		*(int*)((uint8_t*)var + 0x14) = flags;
	void* parent = CvarParent(var);
	if (parent && parent != var && PtrCommitted(parent))
		*(int*)((uint8_t*)parent + 0x14) = flags;
}
static int CvarPickValueLayout(void* parent) {
	if (!parent) return 0;
	static const int kNOff[] = { 0x30, 0x2C };
	static const int kFOff[] = { 0x2C, 0x28 };
	for (int i = 0; i < 2; ++i) {
		if (!PtrCommitted((uint8_t*)parent + kNOff[i]) || !PtrCommitted((uint8_t*)parent + kFOff[i]))
			continue;
		const float f = *(float*)((uint8_t*)parent + kFOff[i]);
		if (f == f && f > -1.0e8f && f < 1.0e8f)
			return i;
	}
	return 0;
}

bool CvarReadPair(void* var, int* nOut, float* fOut) {
	void* parent = CvarParent(var);
	if (!parent) return false;
	static const int kNOff[] = { 0x30, 0x2C };
	static const int kFOff[] = { 0x2C, 0x28 };
	const int i = CvarPickValueLayout(parent);
	if (!PtrCommitted((uint8_t*)parent + kNOff[i]) || !PtrCommitted((uint8_t*)parent + kFOff[i]))
		return false;
	if (nOut) *nOut = *(int*)((uint8_t*)parent + kNOff[i]);
	if (fOut) *fOut = *(float*)((uint8_t*)parent + kFOff[i]);
	return true;
}

bool CvarPokePair(void* var, int n, float f) {
	void* parent = CvarParent(var);
	if (!parent) return false;
	static const int kNOff[] = { 0x30, 0x2C };
	static const int kFOff[] = { 0x2C, 0x28 };
	const int i = CvarPickValueLayout(parent);
	uint8_t* pn = (uint8_t*)parent + kNOff[i];
	uint8_t* pf = (uint8_t*)parent + kFOff[i];
	if (!PtrCommitted(pn) || !PtrCommitted(pf))
		return false;
	DWORD old = 0;
	if (VirtualProtect(pn, 4, PAGE_READWRITE, &old)) {
		*(int*)pn = n;
		DWORD tmp = 0;
		VirtualProtect(pn, 4, old, &tmp);
	} else {
		skmem::NoteFault((uintptr_t)_ReturnAddress());
		return false;
	}
	old = 0;
	if (VirtualProtect(pf, 4, PAGE_READWRITE, &old)) {
		*(float*)pf = f;
		DWORD tmp = 0;
		VirtualProtect(pf, 4, old, &tmp);
	} else {
		skmem::NoteFault((uintptr_t)_ReturnAddress());
		return false;
	}
	return true;
}
static bool ListenPokeFloat(float* slot, float want) {
	if (!slot || !PtrCommitted(slot)) return false;
	DWORD old = 0;
	if (VirtualProtect(slot, 4, PAGE_READWRITE, &old)) {
		*slot = want;
		DWORD tmp = 0;
		VirtualProtect(slot, 4, old, &tmp);
	} else {
		skmem::NoteFault((uintptr_t)_ReturnAddress());
		return false;
	}
	return true;
}
bool CvarPokeFloatValue(void* var, float v) {
	void* parent = CvarParent(var);
	if (!parent || !PtrCommitted(parent)) return false;
	uint8_t* p = (uint8_t*)parent;
	if (!PtrCommitted(p + 0x30)) return false;
	if (!ListenPokeFloat((float*)(p + 0x2C), v)) return false;
	// GetFloat reads +0x2C. Do not smash m_nValue to 0 for 0.066 — only write n for whole numbers.
	if (v == (float)(int)v && PtrCommitted(p + 0x30)) {
		const int ni = (int)v;
		DWORD old = 0;
		if (VirtualProtect(p + 0x30, 4, PAGE_READWRITE, &old)) {
			*(int*)(p + 0x30) = ni;
			DWORD tmp = 0;
			VirtualProtect(p + 0x30, 4, old, &tmp);
		} else {
			skmem::NoteFault((uintptr_t)_ReturnAddress());
			return false;
		}
	}
	const int slen = *(int*)(p + 0x28);
	char* str = *(char**)(p + 0x24);
	if (slen >= 4 && slen <= 64 && str && PtrCommitted(str)) {
		char tmp[32]{};
		snprintf(tmp, sizeof(tmp), "%g", v);
		const size_t n = strlen(tmp);
		if (n + 1 <= (size_t)slen)
			memcpy(str, tmp, n + 1);
	}
	return true;
}
bool CvarWriteValue(const char* name, const char* value) {
	if (!name || !name[0] || !value) return false;
	void* var = CvarFind(name);
	if (!var) return false;
	const int flagsBefore = CvarFlagsOf(var);
	const int clear = kFCvarCheat | kFCvarDevOnly | kFCvarHidden;
	const bool wasBlocked = (flagsBefore & clear) != 0;
	UnlockConCommand(name, clear, kFCvarClientCmdCanExecute);

	char* end = nullptr;
	const float want = strtof(value, &end);
	const bool numeric = end && end != value && *end == '\0' && want == want;

	if (numeric) {
		CvarPokeFloatValue(var, want);
		if (!wasBlocked) {
			char cmd[288]{};
			snprintf(cmd, sizeof(cmd), "%s %s", name, value);
			EngClientCmd(cmd);
			int n = 0;
			float f = 0.f;
			if (!CvarReadPair(var, &n, &f) || fabsf(f - want) > 0.001f)
				CvarPokeFloatValue(var, want);
		}
	} else {
		char cmd[288]{};
		snprintf(cmd, sizeof(cmd), "%s %s", name, value);
		EngClientCmd(cmd);
	}

	CvarWriteFlags(var, flagsBefore);
	return true;
}
void* EntGet(int i) {
	using Fn = void*(__thiscall*)(void*, int);
	return ((Fn)VGet(g_entlist, 3))(g_entlist, i);
}
void* EntNetworkable(int i) {
	using Fn = void*(__thiscall*)(void*, int);
	return ((Fn)VGet(g_entlist, 0))(g_entlist, i);
}
int EntHighestIndex() {
	using Fn = int(__thiscall*)(void*);
	return ((Fn)VGet(g_entlist, 6))(g_entlist);
}
