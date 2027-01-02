#pragma once
#include <cstdint>

// Bootstrap may resolve the entry point while binding client properties.
// Entity reads and model metadata belong to the existing game/Paint callers.
namespace sequence_activity {
void ResolveOnce();
bool Available();

struct Sample {
	int id;
	bool fault;
	int PositiveId() const { return id > 0 ? id : 0; }
};

// Never scans or retries. Preserve the engine result, including ACT_INVALID.
Sample Read(void* animating, int sequence);

int StudioHeaderOffset();
using SequenceDescFn = const std::uint8_t* (__thiscall*)(void*, int);
// For the viewmodel reader after StudioHeaderOffset. Does not resolve again.
SequenceDescFn FindSequenceDescriptor();
}
