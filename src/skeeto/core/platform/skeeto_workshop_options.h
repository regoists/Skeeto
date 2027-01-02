#pragma once

// Written only by startup settings before creating any notification or update
// thread. Once published, these options are read-only for the process lifetime.
struct WorkshopOptions {
	bool enabled;
	char id[24];
};

inline constexpr WorkshopOptions kWorkshopDefaults{true, "3787239937"};
extern WorkshopOptions g_workshopOptions;
