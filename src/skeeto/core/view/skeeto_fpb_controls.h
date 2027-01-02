#pragma once
#include "view/skeeto_fpb_settings.h"

namespace skeeto_fpb {

using Flag = bool Settings::*;
using Value = float Settings::*;

// The menu reads these on the game thread. Do not retain borrowed text between paints.
struct Diagnostics {
	const char* status;
	const char* mode;
	const char* model;
	int shoulder;
	float horizontal, eyeZ;
	bool gateOpen, worldBody, hasProfile;
};

enum class ProfileEdit { Bind, Erase };
enum class ProfileResult { Unavailable, LoadBlocked, SaveFailed, Applied };

extern const Settings& currentSettings;
Diagnostics ReadDiagnostics();
void ToggleOption(Flag field);
void AdjustOption(Value field, int direction);
void ResetPosition();
ProfileResult EditCurrentProfile(ProfileEdit edit);

} // namespace skeeto_fpb
