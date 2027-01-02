#pragma once
#include "shared/ui_ids/hud_status.generated.h"

enum class DamageKillHudAction { Toggle, Mode, DamageStyle, SpecialOnly, Counter, CounterMode, Rings, ResetPosition };
struct DamageKillHudMenuItem {
    UiToken id;
    const wchar_t* text;
    DamageKillHudAction action;
};

inline constexpr DamageKillHudMenuItem kDamageKillHudMenuItems[] = {
    {UiId::ScriptDamageKillToggle, L"3D 伤害与击杀", DamageKillHudAction::Toggle},
    {UiId::ScriptDamageKillMode, L"飘字内容", DamageKillHudAction::Mode},
    {UiId::ScriptDamageKillStyle, L"伤害显示方式", DamageKillHudAction::DamageStyle},
    {UiId::ScriptDamageKillSpecialOnly, L"仅显示特感伤害", DamageKillHudAction::SpecialOnly},
    {UiId::ScriptDamageKillCounter, L"击杀统计栏", DamageKillHudAction::Counter},
    {UiId::ScriptDamageKillCounterMode, L"击杀统计模式", DamageKillHudAction::CounterMode},
    {UiId::ScriptDamageKillRings, L"特感与 Boss 血量环", DamageKillHudAction::Rings},
    {UiId::ScriptDamageKillResetPosition, L"重置击杀栏位置", DamageKillHudAction::ResetPosition},
};

bool DamageKillHudMenuKey(int digit);
bool DamageKillHudMenuAdjust(int dir);

struct MenuPagePaint;
void DamageKillHudMenuPaint(MenuPagePaint& ui);
