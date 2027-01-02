#pragma once

enum class CareerArchiveSection : unsigned char {
	Overview,
	Team,
	Weapons,
	SurvivorsAndModes,
	Invalid,
};
static constexpr CareerArchiveSection kCareerArchiveSections[] = {
	CareerArchiveSection::Overview,
	CareerArchiveSection::Team,
	CareerArchiveSection::Weapons,
	CareerArchiveSection::SurvivorsAndModes,
};
static constexpr int CareerArchiveSectionCount() {
	return static_cast<int>(sizeof(kCareerArchiveSections) / sizeof(kCareerArchiveSections[0]));
}
static_assert(CareerArchiveSectionCount() == 4, "career archive pages must stay aligned with the renderer");
static_assert(kCareerArchiveSections[0] == CareerArchiveSection::Overview
	&& kCareerArchiveSections[1] == CareerArchiveSection::Team
	&& kCareerArchiveSections[2] == CareerArchiveSection::Weapons
	&& kCareerArchiveSections[3] == CareerArchiveSection::SurvivorsAndModes,
	"career archive section order must match its displayed page order");
inline CareerArchiveSection CareerArchiveSectionAt(int subpage) {
	return subpage >= 0 && subpage < CareerArchiveSectionCount()
		? kCareerArchiveSections[subpage] : CareerArchiveSection::Invalid;
}

// The same action rows close every section page.
enum class CareerArchiveMenuAction : unsigned char { Refresh };
struct CareerArchiveMenuItem { CareerArchiveMenuAction action; };
static constexpr CareerArchiveMenuItem kCareerArchiveMenuItems[] = { {CareerArchiveMenuAction::Refresh} };

bool CareerArchiveMenuKey(int digit);

struct MenuPagePaint;
void CareerArchiveMenuPaint(MenuPagePaint& ui);
