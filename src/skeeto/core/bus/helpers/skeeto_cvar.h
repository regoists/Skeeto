#pragma once

#include <cstddef>

extern void* g_cvar;

int ConVarReadIntBounded(void* var, int lo, int hi);
void* CvarFind(const char* name);
int CvarGetIntRange(const char* name, int lo, int hi, int fallback);
void CvarSetInt(const char* name, int value);
void CvarSetFloatValue(const char* name, float value);
bool CvarReadPair(void* var, int* nOut, float* fOut);
bool CvarWriteValue(const char* name, const char* value);
bool UnlockConCommand(const char* name, int clearFlags, int setFlags);
void UnlockOverlayCommand();
const char* ReadMpGamemode();
void* FindCvarVar(const char* name);
void* CvarParent(void* var);
int CvarFlagsOf(void* var);
void CvarWriteFlags(void* var, int flags);
bool CvarPokePair(void* var, int n, float f);
bool CvarPokeFloatValue(void* var, float v);

// Exact bounded readbacks for user-initiated operations, not hot paths.
// Only ordinary local variables with the verified native setter may be written.
constexpr size_t kCvarNativeTextCapacity = 256;
enum class CvarTextResult { Unavailable, Restricted, Applied };
struct CvarValueSnapshot {
	char text[kCvarNativeTextCapacity];
	float number;
	int integer;
};
bool CvarReadValueSnapshot(void* var, CvarValueSnapshot& snapshot);
bool CvarMatchesNumericSnapshot(void* var, const CvarValueSnapshot& snapshot);
// Applied means both the original text and the numeric fields were verified.
CvarTextResult CvarRestoreNativeClientValue(void* var, const CvarValueSnapshot& baseline);
bool CvarReadNativeText(void* var, char* out, size_t cap);
bool CvarCanSetNativeClientText(void* var);
CvarTextResult CvarSetNativeClientText(void* var, const char* value, char* actual, size_t cap);
