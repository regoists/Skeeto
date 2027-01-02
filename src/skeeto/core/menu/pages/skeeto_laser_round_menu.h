#pragma once
#include "shared/ui_ids/combat.generated.h"

enum class LaserRoundNoticeMenuAction : unsigned char { Toggle, AdjustScale, ResetPosition };
struct LaserRoundNoticeMenuItem {
	LaserRoundNoticeMenuAction action;
	UiToken id;
	const wchar_t* text;
};
inline constexpr LaserRoundNoticeMenuItem kLaserRoundNoticeMenuItems[] = {
	{LaserRoundNoticeMenuAction::Toggle, UiId::LaserRoundNoticeEnabled, L"[1] 显示红点局提示 %s"},
	{LaserRoundNoticeMenuAction::AdjustScale, UiId::LaserRoundNoticeSize, L"[2] 整体 【%d%%】  `-`/`=`；Shift 调字号 【%d】"},
	{LaserRoundNoticeMenuAction::ResetPosition, UiId::LaserRoundNoticeReset, L"[3] 复位位置（上中）"},
};

bool LaserRoundNoticeMenuKey(int digit);
bool LaserRoundNoticeMenuAdjust(int dir);

struct MenuPagePaint;
void LaserRoundNoticeMenuPaint(MenuPagePaint& ui);
