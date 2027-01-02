#pragma once
#include "shared/ui_ids/crosshair.generated.h"

enum class CfXhairMenuAction : unsigned char {
	Toggle,
	Style,
	Color,
	Size,
	Gap,
	ShotgunGap,
	ShotgunRing,
	Length,
	Thick,
	HitArt,
	HitTime,
	Reset,
};
struct CfXhairMenuItem {
	UiToken id;
	const wchar_t* text;
	CfXhairMenuAction action;
};
inline constexpr CfXhairMenuItem kCfXhairMenuItems[] = {
	{UiId::CfXhairToggle,    L"[1] CF 动态准星 %s",        CfXhairMenuAction::Toggle},
	{UiId::CfXhairHitArt,    L"[2] CF 原版命中贴图 %s",    CfXhairMenuAction::HitArt},
	{UiId::CfXhairStyle,     L"[3] 准星样式【%s】",         CfXhairMenuAction::Style},
	{UiId::CfXhairColor,     L"[4] 颜色【%s】",            CfXhairMenuAction::Color},
	{UiId::CfXhairSize,      L"[5] 大小【%d%%】",          CfXhairMenuAction::Size},
	{UiId::CfXhairGap,       L"[6] 基础间隙【%d】",         CfXhairMenuAction::Gap},
	{UiId::CfXhairShotgunGap,L"[7] 霰弹枪额外间隙【%d】",   CfXhairMenuAction::ShotgunGap},
	{UiId::CfXhairShotgunRing,L"[8] 霰弹圆形准星大小【%d%%】", CfXhairMenuAction::ShotgunRing},
	{UiId::CfXhairLength,    L"[9] 十字长度【%d】",         CfXhairMenuAction::Length},
	{UiId::CfXhairThick,     L"[1] 十字粗细【%d】",         CfXhairMenuAction::Thick},
	{UiId::CfXhairHitTime,   L"[2] 命中变红保持【%d 毫秒】", CfXhairMenuAction::HitTime},
	{UiId::CfXhairReset,     L"[3] 重置 CF 动态准星参数",   CfXhairMenuAction::Reset},
};

bool CfXhairMenuKey(int digit);
bool CfXhairMenuAdjust(int dir);

struct MenuPagePaint;
void CfXhairMenuPaint(MenuPagePaint& ui);
