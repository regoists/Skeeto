#pragma once
#include "menu/shell/skeeto_menu_pages.h"

enum class HelpDebugMenuAction : unsigned char { ToggleDebugLog, OpenDisclaimer, OpenDeveloperUrl, OpenOpenSourceUrl, OpenSponsor, OpenLogFolder };
struct HelpDebugMenuItem { HelpDebugMenuAction action; int targetPage; };
static constexpr HelpDebugMenuItem kHelpDebugMenuItems[] = {
	{HelpDebugMenuAction::ToggleDebugLog, -1}, {HelpDebugMenuAction::OpenDisclaimer, -1},
	{HelpDebugMenuAction::OpenDeveloperUrl, -1}, {HelpDebugMenuAction::OpenOpenSourceUrl, -1},
	{HelpDebugMenuAction::OpenSponsor, kMenuPageSponsor},
	{HelpDebugMenuAction::OpenLogFolder, -1},
};

bool HelpDebugMenuKey(int digit);
bool DisclaimerMenuKey(int digit);
bool SponsorMenuKey(int digit);

struct MenuPagePaint;
void SponsorMenuPaint(MenuPagePaint& ui);
void DisclaimerMenuPaint(MenuPagePaint& ui);
void HelpDebugMenuPaint(MenuPagePaint& ui);
