// CF 生化/挑战击杀反馈 · 运行时实现（移植自旧 2.2.23-1 skeeto_cf_feedback_hud.h）。
// 状态与绘制都在 Paint 线程；伤害事件生产者只追加一个有界小任务。
#include "clientux/combat/skeeto_cf_feedback_runtime.h"

#include "bus/skeeto_proxy_bridge.h"
#include "bus/skeeto_host.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/commands/skeeto_skcmd_visual_bus_externs.h"
#include "bus/commands/skeeto_skcmd_diag_bus_externs.h"
#include "clientux/combat/skeeto_damage_events_queue_bus_externs.h"
#include "clientux/system/skeeto_catalog_precache.h"
#include "clientux/system/skeeto_catalog_precache_externs.h"
#include "clientux/system/skeeto_netvars.h"
#include "clientux/listen/skeeto_listen_local_externs.h"
#include "menu/shell/skeeto_menu_shell_externs.h"
#include "menu/shell/skeeto_menu_page_ids.h"
#include "view/skeeto_xhair_runtime_state.h"
#include "shared/skeeto_ui_text.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <algorithm>

// --- 可调设置（菜单修改、settings 持久化）---
int g_cfFeedbackMode = 0, g_cfFeedbackScope = 0;
int g_cfBioStarSize = 100, g_cfBioFlightSpeed = 100;
int g_cfChallengeStarSize = 100, g_cfChallengeFlightSpeed = 100;
int g_cfSideSize = 100, g_cfSideX = 97, g_cfSideY = 38;
int g_cfEnergySize = 180, g_cfEnergyX = 29, g_cfEnergyY = 100;
int g_cfBadgeSize = 100, g_cfBadgeX = 50, g_cfBadgeY = 80;
bool g_cfDefense = false;

// 需求/状态信号（Paint 写、事件组件与命令读）。
std::atomic_int g_cfFeedbackDemand{0}, g_cfFeedbackTargetDemand{0};
std::atomic_bool g_cfBoostRequest{false}, g_cfBoostArmed{false}, g_cfHudReset{false};

// --- 事件队列 ---
struct CfHudEvent { int kind, target, damage, special, burn, cat; unsigned epoch; };
static SRWLOCK g_cfHudLock = SRWLOCK_INIT;
static CfHudEvent g_cfHudJobs[64]{};
static int g_cfHudJobCount = 0;
static std::atomic_int g_cfHudDropped{0}, g_cfHudHostEvents{0}, g_cfHudClientEvents{0},
	g_cfHudChargeStatus{0};

static skcfhud::State g_cfHud{}, g_cfHudDemo{};
static DWORD g_cfHudDemoUntil = 0;
static std::atomic<DWORD> g_cfHudHostAt{0};
static std::atomic_int g_cfHudHostEpoch{0};
static unsigned g_cfHudGameEpoch = ~0u;

// 生产者依据 demand 信号判断是否需要入队；demand 由 Paint 综合 mode/icon/feature/inGame 计算。
bool CfFeedbackWanted() { return g_cfFeedbackDemand.load(std::memory_order_relaxed) > 0; }
// TargetDemand 承载 scope（0/1/2），决定普感/特感是否被接受。
bool CfFeedbackAccepts(bool special) {
	int scope = g_cfFeedbackTargetDemand.load(std::memory_order_relaxed);
	return !scope || (scope == 1 && !special) || (scope == 2 && special);
}

void CfFeedbackEnqueue(int kind, int target, int damage, int special, int burn, int cat) {
	if (!CfFeedbackWanted() || !g_run.load(std::memory_order_relaxed)
		|| (kind != 0 && !CfFeedbackAccepts(special != 0))) return;
	if (!TryAcquireSRWLockExclusive(&g_cfHudLock)) { ++g_cfHudDropped; return; }
	if (g_cfHudJobCount < 64)
		g_cfHudJobs[g_cfHudJobCount++] =
			CfHudEvent{kind, target, damage, special, burn, cat,
				g_feedbackQueueEpoch.load(std::memory_order_relaxed)};
	else ++g_cfHudDropped;
	ReleaseSRWLockExclusive(&g_cfHudLock);
}

// --- skeeto_cf_mode ConVar ---
// 本地房主 VScript 桥接（VPK 内 director_base_addon.nut）读取该 ConVar 判断是否启用，
// 再用 skeeto_cf_host_hit 命令把房主伤害发回。旧版在 RegisterSkeetoMenuCommand 阶段用
// RegisterSkeetoIntConVar 创建；新结构无通用封装，这里按已确认的 L4D2 ConVar 内存布局
// 手动构造并经 ICvar vtable 注册。默认 0、范围 0..2、flags 0（运行时需求信号，不归档）。
static void* g_cfModeVar = nullptr;
static void* CfFeedbackRegisterModeVar() {
	if (g_cfModeVar) return g_cfModeVar;
	if (!g_cvar) return nullptr;
	if (void* existing = CvarFind("skeeto_cf_mode")) { g_cfModeVar = existing; return existing; }
	void* prototype = CvarFind("volume");
	if (!prototype || !PtrCommitted(prototype)) return nullptr;
	uint8_t* mem = (uint8_t*)malloc(96);
	char* value = (char*)malloc(16);
	char* defaultText = (char*)malloc(16);
	if (!mem || !value || !defaultText) {
		if (mem) free(mem);
		if (value) free(value);
		if (defaultText) free(defaultText);
		return nullptr;
	}
	memset(mem, 0, 96);
	const int initial = 0, lo = 0, hi = 2;
	snprintf(value, 16, "%d", initial);
	snprintf(defaultText, 16, "%d", initial);
	*(void**)(mem + 0x00) = *(void**)((uint8_t*)prototype + 0x00);
	*(const char**)(mem + 0x0C) = "skeeto_cf_mode";
	*(const char**)(mem + 0x10) = "CF host event demand";
	*(int*)(mem + 0x14) = 0;
	*(void**)(mem + 0x18) = *(void**)((uint8_t*)prototype + 0x18);
	*(void**)(mem + 0x1C) = mem;
	*(const char**)(mem + 0x20) = defaultText;
	*(char**)(mem + 0x24) = value;
	*(int*)(mem + 0x28) = 16;
	*(float*)(mem + 0x2C) = (float)initial;
	*(int*)(mem + 0x30) = initial;
	*(bool*)(mem + 0x34) = true;
	*(float*)(mem + 0x38) = (float)lo;
	*(bool*)(mem + 0x3C) = true;
	*(float*)(mem + 0x40) = (float)hi;
	using RegisterFn = void(__thiscall*)(void*, void*);
	auto registerFn = (RegisterFn)VGet(g_cvar, 6);
	if (!registerFn || !IsExec((void*)registerFn)) {
		free(defaultText); free(value); free(mem); return nullptr;
	}
	registerFn(g_cvar, mem);
	void* registered = CvarFind("skeeto_cf_mode");
	if (!registered) { free(defaultText); free(value); free(mem); return nullptr; }
	g_cfModeVar = registered;
	Log("cvar 'skeeto_cf_mode' registered range=%d..%d", lo, hi);
	return g_cfModeVar;
}
// 幂等入口：命令注册阶段（早期、g_cvar 已就绪）调用一次。
void CfFeedbackEnsureModeVar() { CfFeedbackRegisterModeVar(); }

// --- 本地房主命中控制台命令（原生事件组件发送，6 参数含 epoch）---
void SkCmd_CfHostHit(int* cmd) {
	if (!ListenIsHost() || CmdArgC(cmd) != 6 || !CfFeedbackWanted()) return;
	int epoch = atoi(CmdArg(cmd, 1)), cat = atoi(CmdArg(cmd, 2)),
		key = atoi(CmdArg(cmd, 3)), damage = atoi(CmdArg(cmd, 4)),
		burn = atoi(CmdArg(cmd, 5));
	if (epoch <= 0 || cat < 0 || cat > 8 || key < 0 || damage < 0 || damage > 10000000) return;
	if (epoch != g_cfHudHostEpoch.exchange(epoch, std::memory_order_acq_rel))
		CfFeedbackEnqueue(0, 0, 0, 0, 0, 0);
	g_cfHudHostAt = GetTickCount(); ++g_cfHudHostEvents;
	CfFeedbackEnqueue(3, key, damage, cat != 0, burn != 0, cat);
}

// --- 挑战模式能量爆发请求 ---
void SkCmd_CfBoost(int*) { g_cfBoostRequest.store(true, std::memory_order_release); }

// --- 素材表（25 个，全部保留 cf_skeeto 命名与 UV 裁剪）---
struct CfHudArt { const char* name; float u, v; };
static const CfHudArt kCfHudArt[] = {
	{"star_yellow", 54.f / 64, 54.f / 64}, {"yellow_fx", 56.f / 64, 50.f / 64},
	{"side100", 56.f / 64, 50.f / 64}, {"side500", 56.f / 64, 50.f / 64},
	{"nano1", 122.f / 128, 100.f / 128}, {"nano2", 122.f / 128, 100.f / 128},
	{"nano3", 122.f / 128, 100.f / 128}, {"nano4", 122.f / 128, 100.f / 128},
	{"nano5", 122.f / 128, 100.f / 128}, {"nano6", 122.f / 128, 100.f / 128},
	{"nano7", 122.f / 128, 100.f / 128}, {"nano8", 122.f / 128, 100.f / 128},
	{"nano9", 122.f / 128, 100.f / 128}, {"nano10", 122.f / 128, 100.f / 128},
	{"star_blue", 1, 1}, {"bar_bg", 173.f / 256, 46.f / 64},
	{"bar1", 173.f / 256, 46.f / 64}, {"bar2", 173.f / 256, 46.f / 64},
	{"bar3", 173.f / 256, 46.f / 64}, {"bar_fx", 173.f / 256, 46.f / 64},
	{"key_idle", 1, 1}, {"key_ready", 1, 1},
	{"sprint_base", 801.f / 1024, 600.f / 1024}, {"sprint_fx", 801.f / 1024, 600.f / 1024},
	{"defense_nano", 1, 1}};

static void CfHudImage(int art, float x, float y, float w, float h, float alpha = 1, float crop = 1) {
	if (alpha <= 0 || w <= 0 || h <= 0) return;
	char path[96]{};
	snprintf(path, sizeof(path), "cf_skeeto/hud/%s", kCfHudArt[art].name);
	int texture = SurfHudMat(path);
	if (texture < 0) return;
	SurfColor(255, 255, 255, int(skcfhud::clamp(alpha) * 255));
	SurfDrawTexturedUv(int(x), int(y), int(x + w * crop), int(y + h), texture, 0, 0,
		kCfHudArt[art].u * crop, kCfHudArt[art].v);
}

// 在 Paint 线程读取本地幸存者血量快照；offset/实体未就绪时返回 false，调用方清空防化服快照。
static bool CfLocalSurvivorHealth(int& ent, int& hp, int& maxhp, bool& alive) {
	ent = 0; hp = 0; maxhp = 0; alive = false;
	if (!g_engine || !g_entlist || !EngInGame()) return false;
	if (g_offHealth < 0 || g_offHealth > 0x4000 || g_offMaxHealth < 0 || g_offMaxHealth > 0x4000
		|| g_offLifeState < 0 || g_offLifeState > 0x4000) return false;
	int idx = EngLocal();
	if (idx <= 0 || idx > 32) return false;
	void* me = EntGet(idx);
	if (!EntReadable(me)) return false;
	hp = *(int*)((uint8_t*)me + g_offHealth);
	maxhp = *(int*)((uint8_t*)me + g_offMaxHealth);
	std::uint8_t life = *(std::uint8_t*)((uint8_t*)me + g_offLifeState);
	alive = life == 0; ent = idx; return true;
}

static void CfHudDraw(skcfhud::State& st, DWORD now, int sw, int sh, bool preview) {
	const float unit = sh / 600.f, side = unit * g_cfSideSize / 100.f;
	const float ix = (sw - 56 * side) * g_cfSideX / 100.f,
		iy = (sh - 250 * side) * g_cfSideY / 100.f;
	const float height = sh * .044f * g_cfEnergySize / 100.f, u = height / 46.f;
	const float footprint = 173 * u + height * 58 / 53 + height * .05f;
	const float bx = (sw - footprint) * g_cfEnergyX / 100.f,
		by = (sh - height) * g_cfEnergyY / 100.f;
	if (st.mode == 1) {
		int units = st.displayed / 100 % 10, records = units / 5 + units % 5;
		float pulse = skcfhud::smooth(float(DWORD(now - st.recordAt)) / 290.f);
		for (int i = 0; i < records; ++i) {
			int oldRecords = st.oldUnits / 5 + st.oldUnits % 5;
			bool fresh = i >= oldRecords || (st.oldUnits < 5 && units >= 5) || st.oldUnits > units;
			CfHudImage(i == 0 && units >= 5 ? 3 : 2, ix, iy + i * 50 * side,
				56 * side, 50 * side, fresh ? .5f + .5f * pulse : 1);
			if (fresh && pulse < 1)
				CfHudImage(1, ix, iy + i * 50 * side, 56 * side, 50 * side, .8f * (1 - pulse));
		}
		for (int c = 0; c < 9; ++c) {
			const skcfhud::BadgeTrack& bt = st.badges[c];
			if (!bt.showLevel || !bt.at || int(now - bt.at) < 0
				|| (g_overlayClearAt && int(g_overlayClearAt - now) > 0)) continue;
			float t = float(DWORD(now - bt.at)) * .001f;
			if (t >= 1.4f) continue;
			float scale = .82f + .18f * skcfhud::smooth(t / .12f),
				b = unit * g_cfBadgeSize / 100.f;
			float w = 122 * b, h = 100 * b,
				x = sw * g_cfBadgeX / 100.f - w * .5f,
				y = sh * g_cfBadgeY / 100.f - h * .5f;
			CfHudImage(4 + (bt.showLevel - 1) % 10,
				x + (w - w * scale) * .5f, y + (h - h * scale) * .5f,
				w * scale, h * scale,
				skcfhud::smooth(t / .12f) * skcfhud::smooth((1.4f - t) / .5f));
		}
	} else if (st.mode == 2) {
		float sec = now * .001f,
			glow = st.charge >= 40 && st.shown >= 39.875f && !st.boosting
				? std::fmod(sec * 18, 30.f) : -1;
		if (st.boosting) {
			float age = float(DWORD(now - st.boostAt)) * .001f, left = 15 - age;
			float alpha = .82f * skcfhud::smooth(age / .9f) * skcfhud::smooth(left / 1.5f);
			CfHudImage(22, 0, 0, float(sw), float(sh), alpha);
			CfHudImage(23, 0, 0, float(sw), float(sh),
				alpha * (.2f + .6f * (.5f - .5f * std::cos(2 * 3.14159265f * age / 3.2f))));
		}
		CfHudImage(15, bx, by, 173 * u, height);
		float crop = (5 + 154 * skcfhud::clamp(st.shown / 40)) / 173.f;
		int frame = glow < 0 ? 0 : int(glow) / 10;
		if (st.shown > 0) {
			CfHudImage(16 + frame, bx, by, 173 * u, height, 1, crop);
			if (glow >= 0)
				CfHudImage(16 + (frame + 1) % 3, bx, by, 173 * u, height,
					skcfhud::smooth(std::fmod(glow, 10.f) / 10), crop);
		}
		if (glow >= 0)
			CfHudImage(19, bx, by, 173 * u, height,
				.18f + .8f * (.5f - .5f * std::cos(2 * 3.14159265f * glow / 30)));
		CfHudImage(glow >= 0 && int(sec * 100) % 40 >= 20 ? 21 : 20,
			bx + 159 * u, by - 4 * u, 64 * u, 64 * u);
	}
	for (const auto& s : st.stars) if (s.active) {
		float t = skcfhud::clamp(float(DWORD(now - s.at)) / s.duration),
			angle = s.lane * 2.39996f;
		float sx = sw * .5f + std::cos(angle) * sh * .026f,
			sy = sh * .5f + std::sin(angle) * sh * .027f, x = 0, y = 0, size = 0, alpha = 0;
		if (st.mode == 1) {
			int dest = (std::max)(0, s.units / 5 + s.units % 5 - 1);
			float p = skcfhud::bioProgress(t), e = t * .29f;
			x = sx + (ix + 28 * side - sx) * p;
			y = sy + (iy + (dest + .5f) * 50 * side - sy) * p;
			size = 54 * unit * g_cfBioStarSize / 100.f
				* (.4f + .9f * skcfhud::clamp(e / .12f)
					- .9f * skcfhud::clamp((e - .19f) / .10f));
			alpha = skcfhud::smooth(e / .12f)
				* (1 - .5f * skcfhud::smooth((e - .19f) / .10f));
			CfHudImage(0, x - size / 2, y - size / 2, size, size, alpha);
			CfHudImage(1, x - size / 2, y - size / 2, size, size, alpha * .8f * (1 - t));
		} else {
			float p = skcfhud::blueProgress(t);
			x = sx + (bx + (5 + 154 * st.shown / 40) * u - sx) * p
				+ sh * .022f * std::sin(angle) * std::sin(3.14159265f * t);
			y = sy + (by + height * .5f - sy) * p
				- sh * (.07f + .025f * std::cos(angle)) * std::sin(3.14159265f * t);
			size = sh * .0115f * .75f * g_cfChallengeStarSize / 100.f * 2.6f;
			alpha = skcfhud::smooth((p - .12f) / .43f)
				* skcfhud::smooth((1 - t) / .09f);
			CfHudImage(14, x - size / 2, y - size / 2, size, size, alpha);
		}
	}
	// 防化服提示：独立开关，所有反馈模式均生效，中心/动画/时长与连杀徽章(nano)对齐。
	// defense_nano 为 256 纹理，盾牌不透明内容 113×130（源图带透明边距）；令内容高度
	// 显示为 100*b（与连杀徽章同高），整张正方形纹理边长 edge=100*b*256/130。
	if (st.defenseAt) {
		float t = float(DWORD(now - st.defenseAt)) * .001f;
		if (t < 1.4f) {
			float b = unit * g_cfBadgeSize / 100.f;
			float edge = 100.f * b * 256.f / 130.f;
			float x = sw * g_cfBadgeX / 100.f - edge * .5f,
				y = sh * g_cfBadgeY / 100.f - edge * .5f;
			float scale = .82f + .18f * skcfhud::smooth(t / .12f);
			float alpha = skcfhud::smooth(t / .12f) * skcfhud::smooth((1.4f - t) / .5f);
			CfHudImage(24, x + (edge - edge * scale) * .5f,
				y + (edge - edge * scale) * .5f, edge * scale, edge * scale, alpha);
		}
	}
	(void)preview;
}

void CfFeedbackPaint() {
	const DWORD now = GetTickCount();
	static bool wasInGame = false, wasEnabled = false;
	static int sentMode = -1; static DWORD lastInGame = 0;
	if (g_cfHudReset.load(std::memory_order_relaxed)
		&& g_cfHudReset.exchange(false, std::memory_order_acq_rel)) {
		g_cfHud.reset(g_cfFeedbackMode, g_cfFeedbackScope);
		g_cfHudHostAt = 0; g_cfHudHostEpoch = 0; lastInGame = 0;
		g_cfBoostRequest = false; g_cfBoostArmed = false;
	}
	const bool nativeInGame = g_paintInGame.load(std::memory_order_relaxed);
	if (nativeInGame && g_cfFeedbackMode) lastInGame = now;
	const bool inGame = nativeInGame
		|| (g_paintConnected.load(std::memory_order_relaxed) && lastInGame
			&& DWORD(now - lastInGame) < 1000);
	const bool demo = g_cfHudDemoUntil && int(g_cfHudDemoUntil - now) > 0
		&& g_menuVisible && g_menuPage == kMenuPageCfFeedback;
	const bool enabled = g_cfFeedbackMode > 0 && (g_optIcon || g_optSound)
		&& SkeetoFeaturesOn() && inGame && !g_optPauseSampling;
	// 防化服独立于反馈模式：竞技模式(mode=0,enabled=false)下，只要开关开启且在游戏内仍检测绘制。
	const bool defenseOn = g_cfDefense && (g_optIcon || demo)
		&& SkeetoFeaturesOn() && inGame && !g_optPauseSampling;
	if (!enabled && !demo && !defenseOn && sentMode == 0 && !wasEnabled
		&& g_cfHud.mode == g_cfFeedbackMode && g_cfHud.scope == g_cfFeedbackScope
		&& g_cfFeedbackTargetDemand.load(std::memory_order_relaxed) == g_cfFeedbackScope) return;

	if (wasInGame && !inGame) {
		g_cfHud.reset(g_cfFeedbackMode, g_cfFeedbackScope); g_cfHudHostAt = 0;
	}
	wasInGame = inGame;
	const int demand = enabled ? g_cfFeedbackMode : 0;
	if (g_cfFeedbackDemand.load(std::memory_order_relaxed) != demand)
		g_cfFeedbackDemand.store(demand, std::memory_order_relaxed);
	if (g_cfFeedbackTargetDemand.load(std::memory_order_relaxed) != g_cfFeedbackScope)
		g_cfFeedbackTargetDemand.store(g_cfFeedbackScope, std::memory_order_relaxed);
	// skeeto_cf_mode 已在命令注册阶段创建（g_cfModeVar）；若早期未成功这里兜底，缺失则安全跳过。
	void* modeVar = g_cfModeVar ? g_cfModeVar : CfFeedbackRegisterModeVar();
	if (modeVar && sentMode != demand) {
		CvarSetInt("skeeto_cf_mode", demand); sentMode = demand;
	}
	if (g_cfHud.mode != g_cfFeedbackMode || g_cfHud.scope != g_cfFeedbackScope)
		g_cfHud.reset(g_cfFeedbackMode, g_cfFeedbackScope);

	if (!enabled && !demo && !defenseOn) {
		if (g_cfBoostArmed.load(std::memory_order_relaxed)) g_cfBoostArmed = false;
		if (wasEnabled) {
			if (TryAcquireSRWLockExclusive(&g_cfHudLock)) {
				g_cfHudJobCount = 0; ReleaseSRWLockExclusive(&g_cfHudLock);
			}
			g_cfBoostRequest = false;
			g_cfHud.reset(g_cfFeedbackMode, g_cfFeedbackScope);
		}
		wasEnabled = false; return;
	}
	wasEnabled = true;
	CfHudEvent jobs[64]; int count = 0;
	if (TryAcquireSRWLockExclusive(&g_cfHudLock)) {
		count = g_cfHudJobCount;
		memcpy(jobs, g_cfHudJobs, count * sizeof(jobs[0]));
		g_cfHudJobCount = 0; ReleaseSRWLockExclusive(&g_cfHudLock);
	}
	const bool host = ListenIsHost();
	for (int i = 0; i < count; ++i) {
		const auto& e = jobs[i];
		if (e.epoch != g_feedbackQueueEpoch.load(std::memory_order_relaxed)) continue;
		if (e.kind == 0) { g_cfHud.reset(g_cfFeedbackMode, g_cfFeedbackScope); continue; }
		if (e.kind == 2) {
			g_cfHud.killed(now);
			// 特感死亡：该类型累计清零，下一只重新从 1KILL 算；普感(special=0)保持累计。
			if (e.special) g_cfHud.specialDeath(e.cat);
			if (host) continue;
		}
		if (e.kind != 3 && host) continue;
		if (e.kind != 3) ++g_cfHudClientEvents;
		const int flightSpeed = (std::max)(1,
			g_cfFeedbackMode == 1 ? g_cfBioFlightSpeed : g_cfChallengeFlightSpeed);
		int duration = int((g_cfFeedbackMode == 1 ? .29f : .56f / 1.5f)
			* 100000 / flightSpeed);
		int orbs = e.kind == 1 && e.target >= 1500000000
			? (std::max)(1, (std::min)(16, e.damage / 100)) : 1;
		int bankKey = e.kind == 1 && e.target >= 1500000000 ? 0 : e.target;
		g_cfHud.hit(now, bankKey, e.damage, orbs, e.special != 0,
			e.burn != 0, e.kind == 3, duration, e.cat);
	}
	if (g_overlayClearAt && int(g_overlayClearAt - g_cfHud.killUntil) > 0)
		g_cfHud.killUntil = g_overlayClearAt;
	// 防化服：开关开启时读取本地幸存者血量做“满血首次掉血”判定，所有模式生效；读取失败清空快照。
	if (g_cfDefense) {
		int dhpEnt, dhp, dmax; bool dalive;
		if (CfLocalSurvivorHealth(dhpEnt, dhp, dmax, dalive))
			g_cfHud.defensePoll(now, dhpEnt, dhp, dmax, dalive);
		else g_cfHud.defensePoll(now, 0, 0, 0, false);
	}
	g_cfHud.advance(now);
	if (g_cfHudChargeStatus.load(std::memory_order_relaxed) != g_cfHud.charge)
		g_cfHudChargeStatus.store(g_cfHud.charge, std::memory_order_relaxed);
	if (g_cfHud.mode == 1) {
		for (int c = 0; c < 9; ++c) {
			skcfhud::BadgeTrack& bt = g_cfHud.badges[c];
			if (!bt.sound || !bt.at || int(now - bt.at) < 0) continue;
			bt.sound = false;
			if (enabled && g_optSound && DWORD(now - bt.at) < 1400) {
				const char* sample = NormSoundSample("cf_skeeto/hud/bio_kill.wav");
				if (sample && sample[0])
					EngEmitLocalSfx(sample, (float)g_optSfxVol / 100.f);
			}
		}
	}
	bool request = g_cfBoostRequest.exchange(false, std::memory_order_acq_rel);
	if (request && enabled && inGame && !g_paintGameUiVisible.load()) g_cfHud.boost(now);
	bool armed = enabled && inGame && g_cfHud.mode == 2 && g_cfHud.charge >= 40
		&& g_cfHud.shown >= 39.875f && !g_cfHud.boosting && !g_menuVisible
		&& !g_paintGameUiVisible.load() && g_dbgLifeState.load() == 0
		&& g_dbgLocalTeam.load() == 2;
	if (g_cfBoostArmed.load(std::memory_order_relaxed) != armed)
		g_cfBoostArmed.store(armed, std::memory_order_release);

	if (demo) {
		g_cfHudDemo.advance(now);
		if (g_cfHudDemo.mode == 1) g_cfHudDemo.badges[0].at = now - 200;
	}
	if (!g_run.load() || (!inGame && !demo) || g_paintLoading.load()
		|| (!g_optIcon && !demo) || !MenuEnsureSurf()) return;
	if (g_paintGameUiVisible.load() && !demo) return;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh) || sw < 80 || sh < 80) return;
	SurfDrawingLease drawing;
	if (drawing.ready) CfHudDraw(demo ? g_cfHudDemo : g_cfHud, now, sw, sh, demo);
}

void CfFeedbackPreview() {
	DWORD now = GetTickCount();
	g_cfHudDemo.reset(g_cfFeedbackMode ? g_cfFeedbackMode : 2, g_cfFeedbackScope);
	g_cfHudDemo.charge = 40; g_cfHudDemo.shown = 40;
	bool special = g_cfFeedbackScope == 2;
	g_cfHudDemo.hit(now - 700, 0, 400, 0, special, false, false, 1, 0);
	g_cfHudDemo.advance(now - 1);
	for (int i = 0; i < 4; ++i)
		g_cfHudDemo.hit(now, 0, 100, 1, special, false, false, 600 + i * 40, 0);
	g_cfHudDemo.badges[0].level = 1; g_cfHudDemo.badges[0].showLevel = 1;
	g_cfHudDemo.badges[0].at = now;
	g_cfHudDemo.badges[0].sound = false;
	g_cfHudDemoUntil = now + 10000; MenuMarkDirty();
}

const wchar_t* CfFeedbackDataLabel() {
	if (!g_paintInGame.load(std::memory_order_relaxed))
		return UiText(UiId::CfHudNotInGame, L"未进入地图；可在此预览布局");
	if (!g_cfFeedbackMode)
		return UiText(UiId::CfHudDataOff, L"原有竞技反馈；CF 星点与能量关闭");
	if (ListenIsHost())
		return g_cfHudHostAt
			? UiText(UiId::CfHudHost, L"本地房主事件：真实伤害")
			: UiText(UiId::CfHudHostWait, L"本地房：等待原生事件组件首次命中");
	return UiText(UiId::CfHudClient,
		L"公共服：实杀 + 特感命中估计 / Tank、Witch 同步实伤");
}

void CfFeedbackResetLayout() {
	g_cfBioStarSize = 100; g_cfBioFlightSpeed = 100;
	g_cfChallengeStarSize = 100; g_cfChallengeFlightSpeed = 100;
	g_cfSideSize = 100; g_cfSideX = 97; g_cfSideY = 38;
	g_cfEnergySize = 180; g_cfEnergyX = 29; g_cfEnergyY = 100;
	g_cfBadgeSize = 100; g_cfBadgeX = 50; g_cfBadgeY = 80;
	g_cfHudReset = true;
}

void SkCmd_CfFeedback(int* cmd) {
	const char* arg = CmdArgC(cmd) > 1 ? CmdArg(cmd, 1) : "";
	if (!strcmp(arg, "status")) {
		char text[240]{};
		snprintf(text, sizeof(text),
			"[Skeeto CF] mode=%d host=%d host_events=%d client_events=%d charge=%d/40 dropped=%d",
			g_cfFeedbackMode, ListenIsHost() ? 1 : 0,
			g_cfHudHostEvents.load(), g_cfHudClientEvents.load(),
			g_cfHudChargeStatus.load(), g_cfHudDropped.load());
		ConEcho(text); Log("%s", text); return;
	}
	int next = g_cfFeedbackMode;
	if (!arg[0]) next = (next + 1) % 3;
	else if (!strcmp(arg, "arena") || !strcmp(arg, "0")) next = 0;
	else if (!strcmp(arg, "bio") || !strcmp(arg, "1")) next = 1;
	else if (!strcmp(arg, "challenge") || !strcmp(arg, "2")) next = 2;
	else { ConEcho("skeeto_cf_feedback arena|bio|challenge|status"); return; }
	g_cfFeedbackMode = next;
	g_settingsDirty = true; g_settingsSaveAt = GetTickCount() + 400;
	MenuMarkDirty();
}
