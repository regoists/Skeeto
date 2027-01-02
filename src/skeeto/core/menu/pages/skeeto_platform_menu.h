#pragma once
#include "shared/ui_ids/interface.generated.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "clientux/system/skeeto_back_items.h"

enum class NecolaStartupMenuAction : unsigned char { ToggleAutoload };
struct NecolaStartupMenuItem { NecolaStartupMenuAction action; };
inline constexpr NecolaStartupMenuItem kNecolaStartupMenuItems[] = {
	{NecolaStartupMenuAction::ToggleAutoload},
};

struct ClientBackItemMenuItem {
	bool& setting;
	UiToken labelId;
	const wchar_t* label;
};
inline constexpr ClientBackItemMenuItem kClientBackItemMenuItems[] = {
	{g_optClientHideBackItems, UiId::HideBackMaster, L"[1] 隐藏背部物品总开关 %s"},
	{g_optClientBackItemHidden[(int)ClientBackItemCategory::Medicine], UiId::HideBackMedicine, L"[2] 隐藏药品（药丸 / 针） %s"},
	{g_optClientBackItemHidden[(int)ClientBackItemCategory::Medical], UiId::HideBackMedical, L"[3] 隐藏医疗包 / 电击器 %s"},
	{g_optClientBackItemHidden[(int)ClientBackItemCategory::Throwables], UiId::HideBackThrowables, L"[4] 隐藏投掷物 %s"},
	{g_optClientBackItemHidden[(int)ClientBackItemCategory::Tongue], UiId::HideBackTongue, L"[5] 隐藏 Smoker 舌头挂件 %s"},
};
inline constexpr int ClientBackItemMenuItemCount() {
	return (int)(sizeof(kClientBackItemMenuItems) / sizeof(kClientBackItemMenuItems[0]));
}
static_assert(ClientBackItemMenuItemCount() == (int)ClientBackItemCategory::Count + 1
	&& ClientBackItemMenuItemCount() <= kMenuItemsPerPage, "back-item settings must fit one page");

bool PlatformMenuKey(int digit);

struct MenuPagePaint;
void BackItemsMenuPaint(MenuPagePaint& ui);
void NecolaStartupMenuPaint(MenuPagePaint& ui);