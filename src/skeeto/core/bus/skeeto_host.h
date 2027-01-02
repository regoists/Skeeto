#pragma once
#include "shared/skeeto_ui_text.h"
#include "shared/skeeto_runtime.h"
#include <Windows.h>
#include <cstdint>
#include <cstddef>
#include <atomic>

// Shared kernel decls. Definitions stay in proxy. Not a toolbox.
// Do not add modules, HUD, xhair tables, or debug vars here.

struct PlayerInfo {
	char pad0[0x8];
	char name[32];
	int userid;
	char pad1[0x150];
};
static_assert(offsetof(PlayerInfo, pad1) == 44, "unexpected L4D2 PlayerInfo layout");
inline bool PlayerInfoIsBot(const PlayerInfo& pi) {
	return (unsigned char)pi.pad1[72] != 0;
}

extern void* g_engine;
extern void* g_entlist;
extern bool g_menuVisible, g_menuParked;
extern bool g_optPauseSampling;
extern int g_hudResolutionScalePct;

bool HudMenuPage(int page);
bool HudWantsDraw(bool opt, int page);
void HudClampFont(int* font);
void ClampHud6(int* align, int* ox, int* oy, int* font, bool abs);
int HudFontPx(int base);
void HudPlaceAbs(int sw, int sh, int pw, int ph, int ox, int oy, int* x, int* y);
void HudNudgeAbs(bool* abs, int* ox, int* oy, int align, int dx, int dy);
bool MenuEnsureSurf();

bool SurfGetScreenSize(int* sw, int* sh);
void SurfColor(int r, int g, int b, int a);
void SurfFill(int x0, int y0, int x1, int y1);
void SurfLine(int x0, int y0, int x1, int y1);
void SurfOutline(int x0, int y0, int x1, int y1);
void SurfTextAt(unsigned long font, int x, int y, COLORREF rgb, const wchar_t* text);
int SurfTextWFont(unsigned long font, const wchar_t* text);
void SurfEnsureHudFont();
int SurfHudMat(const char* mat);
bool SurfHudMatSize(int id, int* tw, int* th);
bool SurfDrawTexturedUv(int x0, int y0, int x1, int y1, int id, float s0, float t0, float s1, float t1);
void SurfDrawTextured(int x0, int y0, int x1, int y1, int id);
void SurfDrawArc(int cx, int cy, int r, float a0, float a1, int segs, int rr, int gg, int bb, int aa);

void* EntGet(int i);
bool EntReadable(void* e);
void* EntNetworkable(int i);
int EntIndexFromHandle(int h);
void* EntFromHandle(int h);
void* EntFromHandleStrict(int h); // game/Paint only; requires the exact current handle
int EntGetRefHandle(void* entity); // game/Paint only; returns 0 when unavailable
bool HandleLookupUsable();
bool VtProtectWrite(void** slot, void* neu, void** prevOut);
int EntHighestIndex();
const char* EntNetClassName(int i);
int EngLocal();
bool EngInGame();
bool EngDrawingLoading();
bool EngConnected();
float EngLastTimeStamp();
float EngClientCurTime();
bool EngPlayerInfo(int ent, PlayerInfo* out);
void* CvarFind(const char* name);
bool CvarReadPair(void* var, int* nOut, float* fOut);
int CvarGetIntRange(const char* name, int lo, int hi, int fallback);
void CvarSetInt(const char* name, int value);

constexpr int kHudFontMin = 10;
constexpr int kHudFontMax = 72;
constexpr int kHudFontStep = 2;
constexpr int kHudScaleMin = 50;
constexpr int kHudScaleMax = 200;
constexpr int kHudScaleStep = 5;
constexpr int kFontFlagAntiAlias = 0x010;
constexpr int kFontFlagDropShadow = 0x080;
constexpr int kFontFlagOutline = 0x200;

int EngPlayerForUserID(int id);
bool EvBool(void* ev, const char* k, bool def = false);
float EvFloat(void* ev, const char* k, float def = 0.f);
int EvInt(void* ev, const char* k, int def = 0);
const char* EvStr(void* ev, const char* k, const char* def = "");
void* GetIface(const char* mod, const char* name);
int HudClampScale(int s);
void HudFinalizePos(bool* abs, int* ox, int* oy, int align, int sw, int sh, int pw, int ph, int* x, int* y);
bool HudLayoutPeer(bool opt, int page);
bool HudLayoutSubPage();
bool HudMenuCustomPaintPage();
bool ListenPtrLooksObject(void* inst);
int HudScalePx(int base, int scalePct);
int HudSmLayoutBase(int layoutMain);
bool IfaceAlive(void* inst);
bool IsExec(void* p);
bool LocalPlayWorldToScreen(const float* world, float* outSx, float* outSy, int sw, int sh);
bool PtrCommitted(const void* p);
uintptr_t FindPat(const char* module, const char* pattern);
bool SkeetoFeaturesOn();
void* VGet(void* inst, int idx);
extern std::atomic<int> g_dbgLifeState;
extern std::atomic<int> g_dbgLocalTeam;
extern std::atomic<int> g_dbgObsMode;
extern unsigned long g_hudSubFont;
extern int g_hudSubFontTall;
