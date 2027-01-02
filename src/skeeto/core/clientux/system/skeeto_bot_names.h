#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

constexpr int kBotNameCount = 8;
constexpr int kBotNameMaxUnits = 23;
extern bool g_optClientBotNames;
extern wchar_t g_clientBotNames[kBotNameCount][kBotNameMaxUnits + 1];

struct PlayerInfo;
// The caller of CopyForRole has already identified a survivor and resolved
// its canonical portrait. The other two entry points sample the current pawn.
// False leaves the original display path and its buffer untouched.
bool BotNameCopyForRole(int role, const PlayerInfo& info, wchar_t* out, int cap);
bool BotNameCopyDisplay(int ent, const PlayerInfo& info, wchar_t* out, int cap);
bool BotNameCopyDisplayForUser(int userid, wchar_t* out, int cap);

// Menu / clipboard feedback line owned by the bot-names feature.
extern wchar_t g_botNameMenuStatus[128];

void BotNameRuntimePump();
void BotNameRuntimeStop();
void BotNameResetLocalizationCaches();
bool BotNameRefreshUtf8(int role);
bool BotNameAssignUtf8Value(int role, const char* value);
void BotNameResetValue(int role);
bool BotNameApplyClipboard(int role);