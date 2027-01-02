#pragma once

// Paint thread. Resolve the methods before probing the file, then bind the
// selected material using that same pair. HUD entries have a separate ID cap.
class SurfFileTextureFactory {
public:
	enum class Budget { Caller, HudCache };
	SurfFileTextureFactory();
	bool Ready() const;
	int CreateBound(const char* material, Budget budget) const;

private:
	using CreateId = int(__thiscall*)(void*, bool);
	using SetFile = void(__thiscall*)(void*, int, const char*, int, bool);
	CreateId create;
	SetFile bind;
};

// Atlas owners compare this counter around a draw to retire a failed texture.
extern unsigned int g_surfTextureDrawFaults;

struct SurfTextureDiagnostics {
	int cached, created;
	unsigned drawFaults, queryFaults, createFaults, invalidations;
};
SurfTextureDiagnostics SurfTextureCounters();
