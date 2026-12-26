#pragma once

#include "bus/helpers/skeeto_memread.h"
#include <Windows.h>
#include <cstdint>
#include <cstring>

// Cold checks for retail x86 ClientMode. Verify how the game dispatches the
// calls, without invoking a guessed entry or assuming a PE timestamp is an ABI.
// L4D2 2.2.4.3, build 26770911, client.dll SHA-256
// 4d01ed9fb856d57ce549b8587c386f361083ee581b001295fac0eff4c835d52d.
namespace client_mode_layout {
struct Layout {
	const uint8_t* base = nullptr;
	DWORD image = 0, codeStart = 0, codeEnd = 0, getter = 0;
	void** primary = nullptr;

	bool Code(DWORD rva, size_t n) const {
		return rva >= codeStart && rva < codeEnd && n <= codeEnd - rva;
	}

	// The last small update shifted functions by several instructions. Only
	// inspect a fixed neighborhood, and reject ambiguous instruction matches.
	template<size_t N>
	DWORD Near(DWORD anchor, const uint8_t (&bytes)[N]) const {
		constexpr DWORD radius = 1024;
		uint8_t window[2 * radius + N];
		if (!Code(anchor-radius, sizeof(window))
			|| !skmem::Copy(window, base + anchor-radius, sizeof(window))) return 0;
		DWORD found = 0;
		for (DWORD i = 0; i <= 2*radius; ++i) {
			if (window[i] != bytes[0] || memcmp(window+i, bytes, N)) continue;
			if (found) return 0;
			found = anchor-radius+i;
		}
		return found;
	}

	// Follow a verified call in the image as data. Never call GetClientMode
	// from a foreign thread or enter its indexed-load instruction as a thunk.
	template<size_t N>
	DWORD ModeGetter(DWORD call, const uint8_t (&dispatch)[N], DWORD skip = 5) const {
		const DWORD at = Near(call+skip, dispatch);
		uint8_t op[5];
		if (at < skip || !Code(at-skip, sizeof(op))
			|| !skmem::Copy(op, base+(at-skip), sizeof(op)) || op[0] != 0xe8) return 0;
		DWORD delta;
		memcpy(&delta, op+1, sizeof(delta));
		const DWORD target = at-skip+5+delta;
		return Code(target,24) ? target : 0;
	}

	bool Resolve(const uint8_t* module) {
		*this = {};
		IMAGE_DOS_HEADER dos{};
		IMAGE_NT_HEADERS32 nt{};
		if (!skmem::Copy(&dos,module,sizeof(dos)) || dos.e_magic!=IMAGE_DOS_SIGNATURE
			|| dos.e_lfanew<0 || dos.e_lfanew>3000
			|| !skmem::Copy(&nt,module+dos.e_lfanew,sizeof(nt))
			|| nt.Signature!=IMAGE_NT_SIGNATURE || nt.FileHeader.Machine!=IMAGE_FILE_MACHINE_I386
			|| nt.OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR32_MAGIC) return false;
		base = module;
		image = nt.OptionalHeader.SizeOfImage;
		codeStart = nt.OptionalHeader.BaseOfCode;
		if (!codeStart || codeStart>=image || nt.OptionalHeader.SizeOfCode>image-codeStart
			|| uintptr_t(base)+image<uintptr_t(base)) return false;
		codeEnd = codeStart+nt.OptionalHeader.SizeOfCode;

		// CreateMove(float, CUserCmd*) returns AL and pops eight bytes.
		// The relative call within its prologue is link-dependent.
		constexpr uint8_t start[]{0x55,0x8b,0xec,0x6a,0xff,0xe8};
		constexpr uint8_t tail[]{0x83,0xc4,0x04,0x85,0xc0,0x75,0x06,0xb0,0x01,0x5d,0xc2,0x08,0x00,
			0x8b,0x4d,0x0c,0xd9,0x45,0x08,0x8b,0x10};
		const DWORD body = Near(0xc2daa, tail);
		uint8_t head[10];
		if (body<10 || !Code(body-10,10) || !skmem::Copy(head,base+(body-10),10)
			|| memcmp(head,start,sizeof(start))) return false;
		DWORD delta;
		memcpy(&delta,head+6,4);
		if (!Code(body+delta,1)) return false;

		// in_main.cpp dispatches slot 27 through the primary mode array.
		constexpr uint8_t move[]{0xd9,0x45,0x08,0x8b,0x10,0x56,0x51,0x8b,0xc8,0xd9,0x1c,0x24,0x8b,0x42,0x6c,0xff,0xd0,0x84,0xc0};
		getter = ModeGetter(0x1341f3, move);
		constexpr uint8_t load[]{0x8b,0x01,0x8b,0x90,0xf8,0x01,0,0,0xff,0xd2,0x8b,0x04,0x85};
		uint8_t fn[24];
		if (!getter || !skmem::Copy(fn,base+getter,sizeof(fn)) || fn[0]!=0x8b || fn[1]!=0x0d
			|| memcmp(fn+6,load,sizeof(load)) || fn[23]!=0xc3) return false;
		DWORD cell;
		memcpy(&cell,fn+19,4);
		const uintptr_t rva = cell-uintptr_t(base);
		if (rva<codeEnd || rva>image-sizeof(void*) || cell%sizeof(void*)) return false;
		primary = reinterpret_cast<void**>(cell);
		return true;
	}

	bool View() const {
		// view.cpp: skip the relocated engine-global load after the call.
		constexpr uint8_t view[]{0x8b,0x11,0x89,0x45,0xf8,0x8b,0x82,0xf8,0x01,0,0,0xff,0xd0,
			0x69,0xc0,0xd0,0,0,0,0x8b,0x4d,0xf8,0x8b,0x11,0x8d,0x7c,0x38,0x04,0x8b,0x42,0x4c,0x57,0xff,0xd0};
		return primary && ModeGetter(0x1baa7f,view,11)==getter;
	}
	bool ViewModel() const {
		constexpr uint8_t vm[]{0x8b,0x10,0x8b,0xc8,0x8b,0x42,0x78,0xff,0xd0,0x6a,0xff,0x8a,0xd8};
		return primary && ModeGetter(0x1bbc83,vm)==getter;
	}
};
} // namespace client_mode_layout
