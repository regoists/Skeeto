#pragma once
// Stock HUD panel hide + IPanel bag search/apply. Paint-thread only.
#include <Windows.h>
#include <cstdint>

constexpr int kHudVguiBagMax = 24;
constexpr int kPanelClientDll = 2;
constexpr int kSurfGetEmbeddedPanel = 6;
constexpr int kIPanelIsVisible = 15;
constexpr int kIPanelIsKeyboardInputEnabled = 33;
constexpr int kIPanelIsMouseInputEnabled = 34;
constexpr int kIPanelGetChildCount = 17;

struct HudVguiBag {
	unsigned int pan[kHudVguiBagMax];
	uint32_t identity[kHudVguiBagMax];
	int n;
	int x[kHudVguiBagMax], y[kHudVguiBagMax], w[kHudVguiBagMax], h[kHudVguiBagMax];
	bool saved[kHudVguiBagMax];
	bool parked[kHudVguiBagMax];
	bool wasVisible[kHudVguiBagMax];
};

extern void* g_ipanel;
extern HudVguiBag g_hvDmgRecord;
extern HudVguiBag g_hvTeam, g_hvWep, g_hvPickup, g_hvScript;
extern HudVguiBag g_hvProgress, g_hvTips, g_hvTargetId;
extern bool g_hvPanelFaulted;
extern bool g_hvRepairNeeded;
extern bool g_hvUnparkScanned;
extern DWORD g_hvSearchAt;
extern unsigned int g_hvChapterSearches;
extern unsigned int g_hvChapterFaults;
extern unsigned int g_hvChapterVisibleCalls;
extern unsigned int g_hvIdentityDropsTotal;
extern int g_killFeedRecordTries;
extern DWORD g_killFeedRecordSearchAt;
extern bool g_killFeedRecordGaveUp;

void HudHideTick();
void HudHideSyncMaster();
void HudHideRestore();
void HudHideInvalidate();

bool HudVguiReady();
void* HudVguiMethod(int slot);
uint32_t HudVguiPanelIdentity(unsigned int p);
unsigned int HudVguiEnginePanel(int type);
unsigned int HudVguiEmbedded();
unsigned int HudVguiParent(unsigned int p);
unsigned int HudVguiChild(unsigned int p, int i);
int HudVguiChildCount(unsigned int p);
const char* HudVguiName(unsigned int p);
const char* HudVguiClass(unsigned int p);
bool HudVguiIsVisible(unsigned int p);
void HudVguiSetVisible(unsigned int p, bool vis);
void HudVguiGetPos(unsigned int p, int* x, int* y);
void HudVguiSetPos(unsigned int p, int x, int y);
void HudVguiSetSize(unsigned int p, int w, int h);
void HudVguiGetSize(unsigned int p, int* w, int* h);
void HudVguiBagClear(HudVguiBag* b);
void HudVguiBagAdd(HudVguiBag* b, unsigned int p);
void HudVguiApplyBag(HudVguiBag* b, bool hide);
void HudVguiVisitViewportLeaves(unsigned int root, void (*fn)(unsigned int));
bool HudVguiSearchContextOk();
bool HudVguiApplyContextOk();
bool HudVguiTraverseContextOk();

extern int g_hvSearchTries;
extern bool g_hvSearchGaveUpLog;
extern int g_hvFaultAttempts;
extern bool g_hvFaultBlocked;
extern DWORD g_hvFaultRetryAt;

int HudVguiFillKids(unsigned int root, unsigned int* out, int maxOut);
void HudVguiApplyNow();

void IdleSwapHudClearQuiet();
void IdleSwapHudBeginQuiet(const char* why, DWORD ms);
void IdleSwapHudOnSwapEvent(const char* evName, int playerUid, int botUid);
bool IdleSwapHudQuietActive();
bool IdleSwapDeferEntityHud(bool menuPreview);
void HudPostMissionQuietBegin(const char* why);
void HudPostMissionQuietClear(const char* why);
void HudMapEnterStableArm(const char* why);
