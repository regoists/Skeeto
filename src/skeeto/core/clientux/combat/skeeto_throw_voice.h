#pragma once
// Only unique vanilla throwable callouts. Shared battlecrytank lines also warn
// about Tanks and must not be blanket-muted with the rest of survivor speech.
namespace skthrowvoice {
constexpr char Lower(char c) { return c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c == '\\' ? '/' : c; }
constexpr bool Prefix(const char* p, const char* value) {
	while (*value) { if (Lower(*p) != *value) return false; ++p; ++value; }
	return true;
}
constexpr bool IsCallout(const char* sample) {
	if (!sample || !Prefix(sample, "player/survivor/voice/")) return false;
	const char* p = sample + 22;
	while (*p && Lower(*p) != '/') ++p;
	if (!*p) return false;
	++p;
	if (Prefix(p, "grenade")) p += 7;
	else if (Prefix(p, "boomerjar")) p += 9;
	else return false;
	if (*p < '0' || *p > '9') return false;
	while (*p >= '0' && *p <= '9') ++p;
	return Prefix(p, ".wav") && !p[4];
}
}
