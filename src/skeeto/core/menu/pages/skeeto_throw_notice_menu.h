#pragma once

enum class ThrowNoticeHudMenuAction : unsigned char { Toggle };
struct ThrowNoticeHudMenuItem { ThrowNoticeHudMenuAction action; };
inline constexpr ThrowNoticeHudMenuItem kThrowNoticeHudMenuItems[] = { {ThrowNoticeHudMenuAction::Toggle} };

bool ThrowNoticeHudMenuKey(int digit);

struct MenuPagePaint;
void ThrowNoticeHudMenuPaint(MenuPagePaint& ui);
