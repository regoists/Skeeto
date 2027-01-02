#pragma once

void MapHudInvalidateText();
void MapHudNudgeScreen(int dx, int dy);
void MapHudInvalidateFont();
void MapHudPaintHud();

void MapHudResolveText(const char* text, wchar_t (&out)[64]);
bool MapHudChapterCounts(const char* stem, int* chapter, int* total);
const wchar_t* MapHudMissionName(const char* stem, bool chapterName); // completed current-map cache only
// Paint only. Official chapters resolve one localization token; custom names come from the mission cache.
void MapHudCopyDisplayNames(const char* map, wchar_t* campaign, int campaignCap, wchar_t* chapter, int chapterCap);
void MapHudMissionPump(const char* mode); // null cancels/clears on Paint
void MapHudStem(const char* map, char* out, int outN);
const wchar_t* MapHudCampaignName(int camp);
void MapHudParse(const char* stem, int* camp, int* chap);
