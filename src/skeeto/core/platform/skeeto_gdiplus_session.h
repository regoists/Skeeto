#pragma once

// Startup may retry after failure. Shutdown waits for in-flight texture bakes.
void GdiPlusInit();
bool GdiPlusReady();
void GdiPlusShutdown();

// Init before borrowing. Check live before creating any GDI+ objects and
// destroy them before the borrow ends. A readiness check alone does not pin it.
struct GdiPlusBorrow {
	bool live;
	GdiPlusBorrow();
	~GdiPlusBorrow();
	GdiPlusBorrow(const GdiPlusBorrow&) = delete;
	GdiPlusBorrow& operator=(const GdiPlusBorrow&) = delete;
};
