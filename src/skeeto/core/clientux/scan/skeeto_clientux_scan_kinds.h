#pragma once

#include "skeeto_scan_outline_settings.h"
#include "skeeto_ui_text.h"

struct SupplyScanKindDef {
	int weaponId;
	const char* cls;
	const char* cls2;
	uint8_t group;
	uint8_t cat;
	UiId nameId;
	const wchar_t* name;
	const char* stem = nullptr;
};

extern const SupplyScanKindDef kSupplyScanKinds[kSupplyScanKindCount];