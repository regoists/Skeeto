#pragma once
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/hud_status.generated.h"
#include "hud/shared/skeeto_interaction_skin.h"

inline const wchar_t* InteractionStyleName(int style) {
    static constexpr const wchar_t* suites[] = {
        L"SIGNAL", L"DEAD PRINT", L"ORBIT", L"KOI", L"VESPER", L"SODA", L"RELAY", L"REGALIA", L"RUSH", L"BLOOM", L"MW4", L"BF6"
    };
    static_assert(_countof(suites) == int(HudSuite::Count) - 1);
    const auto suite = interaction_hud::StyleSuite(style);
    if (suite != HudSuite::Off) return suites[int(suite) - 1];
    if (style == interaction_hud::kPrintStyle) return UiText(UiId::InteractionPrint, L"末日铅印 · 经典");
    if (style == 1) return UiText(UiId::InteractionTexture1, L"贴图样式 1");
    if (style == 2) return UiText(UiId::InteractionTexture2, L"贴图样式 2");
    return UiText(UiId::WorldNoticeStyleClassic, L"原版绘制");
}
