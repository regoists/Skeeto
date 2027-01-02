// Compiled only in the extension exercise's isolated core mirror.
#include "menu/pages/skeeto_exercise_hud_menu.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "settings/skeeto_settings_registry.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "shared/ui_ids/exercise.generated.h"

namespace {
bool enabled = false;
int count = 3, posX = 0, posY = 0;
const SkeetoSettingsField fields[] = {
	SkeetoField("exercise_toggle", enabled),
	SkeetoField("exercise_count", count).Clamp(1, 9),
	SkeetoField("exercise_x", posX),
	SkeetoField("exercise_y", posY),
};
const bool registered = SkeetoSettingsRegisterFields("exercise", fields);

enum class Action { Toggle, Count };
struct ExerciseHudMenuItem {
	UiToken label;
	const wchar_t* chinese;
	Action action;
};
constexpr ExerciseHudMenuItem kExerciseHudMenuItems[] = {
	{UiId::ExerciseHudToggle, L"[1] 练习开关 %s", Action::Toggle},
	{UiId::ExerciseHudCount, L"[2] 练习数量 %d", Action::Count},
};
} // namespace

int ExerciseHudMenuPages() {
	return MenuRowPages(kExerciseHudMenuItems);
}

void ExerciseHudMenuPaint(MenuPagePaint& ui) {
	wchar_t text[128]{};
	int y = 52;
	for (int i = MenuRowBegin(kExerciseHudMenuItems, g_menuSub); i < MenuRowEnd(kExerciseHudMenuItems, g_menuSub); ++i) {
		const auto& row = kExerciseHudMenuItems[i];
		const auto* label = UiText(row.label, row.chinese);
		const int digit = MenuRowDigit(i);
		MenuRowStyle style = ui.cText;
		switch (row.action) {
		case Action::Toggle:
			swprintf_s(text, label, MenuOnOff(enabled));
			style = MenuToggleStyle(enabled);
			break;
		case Action::Count:
			swprintf_s(text, label, count);
			style = MenuChoiceLabel(text, _countof(text), digit, ui.cAdjust);
			break;
		}
		MenuRenumberItem(text, _countof(text), digit);
		ui.Line(y, style, text);
		y += 30;
	}
	swprintf_s(text, UiText(UiId::ExercisePosition, L"位置 %d,%d"), posX, posY);
	ui.Line(y, ui.cHint, text);
	ui.PageNav(ExerciseHudMenuPages());
	ui.Footer();
}

void ExerciseHudMenuKey(int digit) {
	if (!digit) {
		MenuNavigate(kMenuPageGameUi);
		return;
	}
	const auto* row = MenuRowAt(kExerciseHudMenuItems, g_menuSub, digit);
	if (!row) return;
	switch (row->action) {
	case Action::Toggle:
		enabled = !enabled;
		SaveSettings();
		break;
	case Action::Count:
		MenuSelectChoice(digit);
		break;
	}
}

void ExerciseHudMenuAdjust(int direction) {
	const auto* row = MenuRowAt(kExerciseHudMenuItems, g_menuSub, MenuChoiceDigit());
	if (!row || row->action != Action::Count) return;
	count = ClampAdd(count, direction, 1, 9);
	SaveSettings();
}

void ExerciseHudNudge(int dx, int dy) {
	posX += dx;
	posY += dy;
	RequestDeferredSettingsSave(GetTickCount() + 400u);
}
