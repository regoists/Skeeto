#pragma once

#include "menu/shell/skeeto_menu_page.h"
#include "shared/skeeto_client_perf_types.h"
#include "shared/ui_ids/scan.generated.h"

struct ClientPerfMenuItem {
	UiToken id;
	const wchar_t* text;
	ClientPerfGroup action;
	UiToken detailId;
	const wchar_t* detail;
};
inline constexpr ClientPerfMenuItem kClientPerfMenuItems[] = {
	{UiId::ClientPerfParticles, L"[1] 粒子 / 特效降负载 %s", kClientPerfParticles,
	    UiId::ClientPerfParticlesHint, L"    粒子回退倍率与 mat_reduceparticles。"},
	{UiId::ClientPerfBones, L"[2] 骨骼 / 物理 / 动画降负载 %s", kClientPerfBones,
	    UiId::ClientPerfBonesHint, L"    物理 tick、骨骼混合与 SIMD 相关项。"},
	{UiId::ClientPerfRender, L"[3] 渲染降负载 %s", kClientPerfRender,
	    UiId::ClientPerfRenderHint, L"    阴影 / 雾 / 帧缓冲复制等渲染项。"},
	{UiId::ClientPerfSound, L"[4] 声音优化 %s", kClientPerfSound,
	    UiId::ClientPerfSoundHint, L"    声音异步与 dsp_slow_cpu（可能损听感）。"},
	{UiId::ClientPerfListenNet, L"[5] 本地服网络插值与服端优化 %s", kClientPerfListenNet,
	    UiId::ClientPerfListenNetHint, L"    听服 pure/consistency 与 cl_interp_npcs；不改 tick/nb/lerp 主路径。「允许 0 lerp」优先占用 min_interp_ratio。"},
};
static_assert(_countof(kClientPerfMenuItems) == kClientPerfGroupCount
	&& _countof(kClientPerfMenuItems) <= kMenuItemsPerPage, "client perf menu must match group count");

struct MenuPagePaint;
bool ClientPerfMenuKey(int digit);
void ClientPerfMenuPaint(MenuPagePaint& ui);
