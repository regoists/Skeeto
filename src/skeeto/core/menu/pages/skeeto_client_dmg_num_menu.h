#pragma once

enum class ClientDmgNumMenuAction : unsigned char { Toggle, CycleSize, CycleCritThresh, CycleCritThresh2, CycleMotion };
struct ClientDmgNumMenuItem { ClientDmgNumMenuAction action; };
inline constexpr ClientDmgNumMenuItem kClientDmgNumMenuItems[] = {
	{ClientDmgNumMenuAction::Toggle}, {ClientDmgNumMenuAction::CycleSize},
	{ClientDmgNumMenuAction::CycleCritThresh}, {ClientDmgNumMenuAction::CycleCritThresh2},
	{ClientDmgNumMenuAction::CycleMotion},
};

bool ClientDmgNumMenuKey(int digit);
bool ClientDmgNumMenuAdjust(int dir);

struct MenuPagePaint;
void ClientDmgNumMenuPaint(MenuPagePaint& ui);
