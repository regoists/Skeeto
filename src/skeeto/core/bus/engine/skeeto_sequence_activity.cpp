#include "bus/engine/skeeto_sequence_activity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "shared/skeeto_runtime.h"
#include "bus/helpers/skeeto_memread.h"

#include <cstring>

namespace sequence_activity {
namespace {
using ActivityFn = int(__thiscall*)(void*, int);
ActivityFn query = nullptr;
bool tried = false;
}

void ResolveOnce() {
	if (tried) return;
	tried = true;
	uintptr_t hits[2]{};
	const int n = CountPat("client.dll",
		"55 8B EC 56 57 8B 7D 08 8B F1 83 FF FF 75 09 5F 83 C8 FF 5E 5D C2 04 00",
		hits, 2);
	if (n == 1 && IsExec(reinterpret_cast<void*>(hits[0])))
		query = reinterpret_cast<ActivityFn>(hits[0]);
	Log("staggerhud sequence-activity resolver hits=%d fn=%p", n, reinterpret_cast<void*>(query));
}

bool Available() {
	return query != nullptr;
}

Sample Read(void* animating, int sequence) {
	if (!query || !animating || sequence < 0 || sequence > 4096) return {};
	__try {
		return {query(animating, sequence), false};
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		// All readers share the same entry point. A fault disables it for this DLL lifetime.
		query = nullptr;
		return {0, true};
	}
}

int StudioHeaderOffset() {
	static int off = -2;
	if (off != -2) return off;
	off = -1;
	ResolveOnce();
	const auto* f = reinterpret_cast<const uint8_t*>(query);
	if (f && PtrCommitted(f) && PtrCommitted(f + 0x1E)) {
		// 83 BE imm32 00 : cmp dword ptr [esi+m_pStudioHdr], 0
		unsigned char op[7]{};
		if (skmem::Copy(op, f + 0x18, sizeof(op)) && op[0] == 0x83 && op[1] == 0xBE && op[6] == 0x00) {
			int v;
			std::memcpy(&v, op + 2, sizeof(v));
			if (v >= 0x100 && v <= 0x3000) off = v;
		}
	}
	return off;
}

SequenceDescFn FindSequenceDescriptor() {
	const auto* f = reinterpret_cast<const uint8_t*>(query);
	if (f && PtrCommitted(f) && PtrCommitted(f + 0x50)) {
		if (f[0x4A] == 0xE8) {
			const uint8_t* gsa = f + 0x4F + *(const int32_t*)(f + 0x4B);
			static const uint8_t kGsa[] = { 0x55, 0x8B, 0xEC, 0x57, 0x8B, 0x7D, 0x08, 0x85, 0xFF, 0x74 };
			if (IsExec((void*)gsa) && PtrCommitted(gsa + 0x32) && !memcmp(gsa, kGsa, sizeof(kGsa)) && gsa[0x2D] == 0xE8) {
				const uint8_t* sd = gsa + 0x32 + *(const int32_t*)(gsa + 0x2E);
				static const uint8_t kSd[] = { 0x55, 0x8B, 0xEC, 0x8B, 0x45, 0x08, 0x56, 0x8B, 0xF1, 0x85, 0xC0, 0x78 };
				if (IsExec((void*)sd) && PtrCommitted(sd + 12) && !memcmp(sd, kSd, sizeof(kSd)))
					return reinterpret_cast<SequenceDescFn>(sd);
			}
		}
	}
	return nullptr;
}
}
