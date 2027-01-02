#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/helpers/skeeto_memread.h"
#include "bus/helpers/skeeto_recv_table.h"

#include <cstring>

// The caller owns the current game/Paint lifetime of the entity list.
// Do not cache a borrowed networkable or a class lookup across callbacks.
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

__declspec(noinline) bool EntReadable(void* e) {
	return skmem::ProbeAt(e, (uintptr_t)_ReturnAddress());
}

int EntReadIntOr(const void* entity, int offset, int fallback) {
	int value;
	return EntRead(entity, offset, &value) ? value : fallback;
}

// Keep the class method and the optional name dereference in one guarded call.
static ClientClass* NetworkClass(int i) {
	if (i <= 0 || i >= 2048) return nullptr;
	void* net = EntNetworkable(i);
	if (!net || !IfaceAlive(net)) return nullptr;
	using Fn = ClientClass*(__thiscall*)(void*);
	auto fn = (Fn)VGet(net, 1);
	if (!fn || !IsExec((void*)fn)) return nullptr;
	ClientClass* cc = fn(net);
	return (cc && PtrCommitted(cc)) ? cc : nullptr;
}

ClientClass* EntClientClass(int index) {
	__try {
		return NetworkClass(index);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		skmem::NoteFault((uintptr_t)_ReturnAddress());
		return nullptr;
	}
}

const char* EntNetClassName(int index) {
	__try {
		const auto* cc = NetworkClass(index);
		return cc && cc->name && PtrCommitted(cc->name) ? cc->name : nullptr;
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		skmem::NoteFault((uintptr_t)_ReturnAddress());
		return nullptr;
	}
}

bool EntNetDormant(int index) {
	// IClientNetworkable::IsDormant is slot 7 on the supported L4D2 client ABI.
	void* net = EntNetworkable(index);
	if (!net) return true;
	using Fn = bool(__thiscall*)(void*);
	__try {
		auto fn = (Fn)VGet(net, 7);
		if (!fn || !IsExec((void*)fn)) return false;
		return fn(net);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		return true;
	}
}

bool IsCommonInfectedClass(const char* name) {
	if (!name || !name[0]) return false;
	if (!_stricmp(name, "Infected") || !_stricmp(name, "Witch"))
		return true;
	if (!_stricmp(name, "C_Infected") || !_stricmp(name, "C_Witch"))
		return true;
	return false;
}

bool IsWitchClass(const char* name) {
	if (!name || !name[0]) return false;
	return !_stricmp(name, "Witch") || !_stricmp(name, "C_Witch");
}
