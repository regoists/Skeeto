#pragma once

constexpr int kBotNameCount = 8;
constexpr int kBotNameMaxUnits = 23;
extern bool g_optClientBotNames;

struct BotNameDef {
	const char* setting;
	const wchar_t* role;
	const char* localizeToken;
};

extern const BotNameDef kBotNameDefs[kBotNameCount];

struct PlayerInfo;
// The caller of CopyForRole has already identified a survivor and resolved
// its canonical portrait. The other two entry points sample the current pawn.
// False leaves the original display path and its buffer untouched.
bool BotNameCopyForRole(int role, const PlayerInfo& info, wchar_t* out, int cap);
bool BotNameCopyDisplay(int ent, const PlayerInfo& info, wchar_t* out, int cap);
bool BotNameCopyDisplayForUser(int userid, wchar_t* out, int cap);

void BotNameRuntimePump();
void BotNameRuntimeStop();

void BotNameResetSettings();
void BotNameLoadUtf8Value(int role, const char* value);
void BotNameToUtf8(int role, char* out, int outN);
bool BotNameRefreshUtf8(int role);
void BotNameSaveEnabled(bool enabled);
bool BotNameAssignUtf8Value(int role, const char* value);
void BotNameResetValue(int role);

// Borrowed for the current menu paint. The edit target survives navigation
// and language changes, while the translated feedback line is dismissed.
struct BotNameEditView {
	const BotNameDef& definition;
	const wchar_t* name;
	const wchar_t* status;
};

BotNameEditView BotNameCurrentEdit();
void BotNameBeginEdit(int role);
void BotNameDismissMenuStatus();
bool BotNameApplyClipboard();
void BotNameResetEditedName();
