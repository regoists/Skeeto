#pragma once
// Menu page descriptors: discovery/generators should converge here so MenuPaint
// eventually dispatches by page id instead of one giant switch.
// Full MenuPaintEngine migration stays deferred (proxy-decomposition.md).
#include <cstdint>

using SkeetoMenuPaintFn = void (*)(int page);
using SkeetoMenuInputFn = bool (*)(int page, int key);

struct SkeetoMenuPageDesc {
	int pageId;
	const char* name;
	SkeetoMenuPaintFn paint; // null = still handled by MenuPaintEngine
	SkeetoMenuInputFn input; // null = default input path
};

constexpr int kSkeetoMenuPageMax = 256;

bool SkeetoMenuPageRegister(const SkeetoMenuPageDesc& desc);
const SkeetoMenuPageDesc* SkeetoMenuPageFind(int pageId);
int SkeetoMenuPageCount();
