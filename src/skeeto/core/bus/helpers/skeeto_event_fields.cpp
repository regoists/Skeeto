#include "bus/helpers/skeeto_event_fields.h"

// Borrowed callbacks from the active engine event. Do not retain the event or
// its string fields beyond dispatch.
static void* EvVt(void* ev, int idx) { return (*(void***)ev)[idx]; }

const char* EvName(void* ev) {
	using Fn = const char*(__thiscall*)(void*);
	return ((Fn)EvVt(ev, 1))(ev);
}

int EvInt(void* ev, const char* k, int def) {
	using Fn = int(__thiscall*)(void*, const char*, int);
	return ((Fn)EvVt(ev, 6))(ev, k, def);
}

bool EvBool(void* ev, const char* k, bool def) {
	using Fn = bool(__thiscall*)(void*, const char*, bool);
	return ((Fn)EvVt(ev, 5))(ev, k, def);
}

float EvFloat(void* ev, const char* k, float def) {
	using Fn = float(__thiscall*)(void*, const char*, float);
	return ((Fn)EvVt(ev, 8))(ev, k, def);
}

const char* EvStr(void* ev, const char* k, const char* def) {
	using Fn = const char*(__thiscall*)(void*, const char*, const char*);
	return ((Fn)EvVt(ev, 9))(ev, k, def);
}
