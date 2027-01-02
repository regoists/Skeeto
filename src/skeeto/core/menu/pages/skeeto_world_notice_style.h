#pragma once
#include "hud/world/skeeto_world_notice.h"
#include "shared/ui_ids/common.generated.h"

inline const wchar_t* WorldNoticeStyleName(WorldNoticeBadge badge) {
	return (g_worldNoticeTextureStyles & WorldNoticeBadgeBit(badge))
		? UiText(UiId::WorldNoticeStyleTexture, L"贴图")
		: UiText(UiId::WorldNoticeStyleClassic, L"原版绘制");
}
