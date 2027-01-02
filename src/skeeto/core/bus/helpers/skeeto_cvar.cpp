#include "bus/helpers/skeeto_cvar.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "shared/skeeto_fcvar_bits.h"
#include "bus/helpers/skeeto_memread.h"
#include "shared/skeeto_runtime.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

using FindCmdBaseFn = void*(__thiscall*)(void*, const char*);
using RemoveFlagsFn = void(__thiscall*)(void*, int);
using AddFlagsFn = void(__thiscall*)(void*, int);
using GetFlagsFn = int(__thiscall*)(void*);

static bool g_overlayCmdUnlocked = false;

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

// Retail x86 layout, corroborated by the stock ConVar constructor and
// public string setter in engine.dll/client.dll/server.dll/materialsystem.dll.
namespace {
constexpr ptrdiff_t kCvarFlags = 0x14;
constexpr ptrdiff_t kCvarIConVar = 0x18;
constexpr ptrdiff_t kCvarParent = 0x1c;
constexpr ptrdiff_t kCvarString = 0x24;
constexpr ptrdiff_t kCvarStringCapacity = 0x28;
constexpr ptrdiff_t kCvarFloat = 0x2c;
constexpr ptrdiff_t kCvarInt = 0x30;
constexpr int kCvarProtected = 1 << 5;
constexpr int kCvarNeverAsString = 1 << 12;
// Engine dispatch handles these policies/transformations before SetValue.
// Do not duplicate or bypass them in the direct ordinary-client path.
constexpr int kCvarNeedsEnginePolicy = kFCvarDevOnly | kFCvarGameDll | kFCvarHidden
	| kCvarProtected | (1 << 6) /* SPONLY */ | (1 << 8) /* NOTIFY */
	| (1 << 9) /* USERINFO */ | (1 << 10) /* PRINTABLEONLY */ | kCvarNeverAsString
	| kFCvarReplicated | kFCvarCheat | (1 << 15) /* SS */ | (1 << 18) /* SS_ADDED */
	| (1 << 20) /* RELOAD_MATERIALS */ | (1 << 21) /* RELOAD_TEXTURES */
	| (1 << 22) /* NOT_CONNECTED */ | (1 << 23) /* MATERIAL_SYSTEM_THREAD */;
constexpr int kCvarIConVarSetStringSlot = 3;
constexpr int kCvarInternalSetStringSlot = 12;
using CvarStringSetter = void(__thiscall*)(void*, const char*);

bool CvarReadNativeTarget(void* var, uint8_t*& root, int& flags) {
	if (!var) return false;
	const auto* bytes = static_cast<const uint8_t*>(var);
	if (!skmem::Copy(&root, bytes + kCvarParent, sizeof(root)) || !root
		|| !skmem::Copy(&flags, bytes + kCvarFlags, sizeof(flags)))
		return false;
	if (root != bytes) {
		uint8_t* canonical = nullptr;
		int rootFlags = 0;
		if (!skmem::Copy(&canonical, root + kCvarParent, sizeof(canonical)) || canonical != root
			|| !skmem::Copy(&rootFlags, root + kCvarFlags, sizeof(rootFlags)))
			return false;
		flags |= rootFlags;
	}
	return true;
}

bool CvarReadNativeValue(const uint8_t* root, char* out, size_t cap) {
	const char* str = nullptr;
	int allocated = 0;
	if (!skmem::Copy(&str, root + kCvarString, sizeof(str)) || !str
		|| !skmem::Copy(&allocated, root + kCvarStringCapacity, sizeof(allocated)) || allocated <= 0)
		return false;
	const size_t count = static_cast<size_t>(allocated) < cap ? static_cast<size_t>(allocated) : cap;
	if (skmem::Copy(out, str, count) && std::memchr(out, 0, count)) return true;
	out[0] = 0;
	return false;
}

bool CvarReadNativeNumeric(const uint8_t* root, CvarValueSnapshot& value) {
	return skmem::Copy(&value.number, root + kCvarFloat, sizeof(value.number))
		&& skmem::Copy(&value.integer, root + kCvarInt, sizeof(value.integer));
}
bool CvarNumericMatches(const uint8_t* root, const CvarValueSnapshot& baseline) {
	CvarValueSnapshot observed;
	return CvarReadNativeNumeric(root, observed)
		&& observed.number == baseline.number && observed.integer == baseline.integer;
}

CvarStringSetter CvarVerifiedStringSetter(void* iconvar, const uint8_t* root) {
	void** secondary = nullptr;
	void** primary = nullptr;
	void* setter = nullptr;
	void* internal = nullptr;
	if (!skmem::Copy(&secondary, iconvar, sizeof(secondary)) || !secondary
		|| !skmem::Copy(&setter, secondary + kCvarIConVarSetStringSlot, sizeof(setter))
		|| !setter || !IsExec(setter)
		|| !skmem::Copy(&primary, root, sizeof(primary)) || !primary
		|| !skmem::Copy(&internal, primary + kCvarInternalSetStringSlot, sizeof(internal))
		|| !internal || !IsExec(internal))
		return nullptr;
	// IConVar thunk reads m_pParent and tail-calls slot 12; the implementation
	// consumes a string pointer and tests the material thread flags.
	constexpr uint8_t thunk[]{0x55,0x8b,0xec,0x8b,0x49,0x04,0x8b,0x01,0x8b,0x40,0x30,0x5d,0xff,0xe0};
	constexpr uint8_t body[]{0x56,0x8b,0xf1,0x8b,0x06,0x8b,0x50,0x08,0x57,0x8b,0x7d,0x08,0x68,0x00,0x00,0xb0,0x00,0xff,0xd2};
	uint8_t shape[sizeof(body)]{};
	if (!skmem::Copy(shape, setter, sizeof(thunk)) || std::memcmp(shape, thunk, sizeof(thunk))
		|| !skmem::Copy(shape, static_cast<const uint8_t*>(internal) + 0x10, sizeof(body))
		|| std::memcmp(shape, body, sizeof(body)))
		return nullptr;
	return reinterpret_cast<CvarStringSetter>(setter);
}
}

bool CvarReadNativeText(void* var, char* out, size_t cap) {
	if (!out || cap == 0) return false;
	out[0] = 0;
	uint8_t* root = nullptr;
	int flags = 0;
	return CvarReadNativeTarget(var, root, flags) && !(flags & (kCvarProtected | kCvarNeverAsString))
		&& CvarReadNativeValue(root, out, cap);
}

bool CvarReadValueSnapshot(void* var, CvarValueSnapshot& snapshot) {
	uint8_t* root = nullptr;
	int flags = 0;
	return CvarReadNativeTarget(var, root, flags) && !(flags & (kCvarProtected | kCvarNeverAsString))
		&& CvarReadNativeValue(root, snapshot.text, sizeof(snapshot.text))
		&& CvarReadNativeNumeric(root, snapshot);
}

bool CvarMatchesNumericSnapshot(void* var, const CvarValueSnapshot& snapshot) {
	uint8_t* root = nullptr;
	int flags = 0;
	return CvarReadNativeTarget(var, root, flags) && !(flags & (kCvarProtected | kCvarNeverAsString))
		&& CvarNumericMatches(root, snapshot);
}

bool CvarCanSetNativeClientText(void* var) {
	uint8_t* root = nullptr;
	int flags = 0;
	return CvarReadNativeTarget(var, root, flags) && !(flags & kCvarNeedsEnginePolicy)
		&& CvarVerifiedStringSetter(static_cast<uint8_t*>(var) + kCvarIConVar, root);
}

static CvarTextResult CvarSetNativeClientTextImpl(void* var, const char* value, char* actual, size_t cap,
	const CvarValueSnapshot* baseline) {
	if (!actual || cap == 0) return CvarTextResult::Unavailable;
	actual[0] = 0;
	if (!value || strnlen_s(value, kCvarNativeTextCapacity) >= kCvarNativeTextCapacity)
		return CvarTextResult::Unavailable;
	uint8_t* root = nullptr;
	int flags = 0;
	if (!CvarReadNativeTarget(var, root, flags))
		return CvarTextResult::Unavailable;
	if (flags & kCvarNeedsEnginePolicy)
		return CvarTextResult::Restricted;
	if (!CvarReadNativeValue(root, actual, cap))
		return CvarTextResult::Unavailable;
	// A legacy numeric write can leave the old text behind even after flags change.
	if (std::strcmp(value, actual) != 0 || (baseline && !CvarNumericMatches(root, *baseline))) {
		auto* iconvar = static_cast<uint8_t*>(var) + kCvarIConVar;
		const auto setter = CvarVerifiedStringSetter(iconvar, root);
		if (!setter) return CvarTextResult::Unavailable;
		setter(iconvar, value);
		if (!CvarReadNativeText(var, actual, cap))
			return CvarTextResult::Unavailable;
	}
	if (baseline && (std::strcmp(value, actual) != 0 || !CvarMatchesNumericSnapshot(var, *baseline)))
		return CvarTextResult::Unavailable;
	return CvarTextResult::Applied;
}

CvarTextResult CvarSetNativeClientText(void* var, const char* value, char* actual, size_t cap) {
	return CvarSetNativeClientTextImpl(var, value, actual, cap, nullptr);
}

CvarTextResult CvarRestoreNativeClientValue(void* var, const CvarValueSnapshot& baseline) {
	char actual[kCvarNativeTextCapacity]{};
	return CvarSetNativeClientTextImpl(var, baseline.text, actual, sizeof(actual), &baseline);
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
