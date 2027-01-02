#pragma once

namespace skesc {
// IDs are persisted in player .hud files. Append above kActionCount.
enum ActionId : int {
    kDecoration=0, kResume=1, kAudio=2, kVideo=3, kKeyboard=4,
    kSkeeto=5, kDisconnect=6, kNative=7, kIdle=8, kInvite=9,
    kBoot=10, kChapter=11, kStats=12, kAddons=13, kCommand=14,
    kSlider=15, kFlyout=16, kPinnedSlider=17, kVote=18, kQuit=19,
    kDifficulty=20, kScenario=21, kRestart=22, kLobby=23, kAllTalk=24,
    kNativeVote=25, kServerInfo=26, kCvarPresets=27, kBattleReport=28, kMapInfo=29,
    kClock=30, kRoundTimer=31, kNativeOptions=32,
    kActionCount
};

struct Item;
const char* NativeCommand(int action);
const wchar_t* ActionLabel(int action);
const wchar_t* ItemLabel(const Item& item, wchar_t (&out)[128]);

// A command's stored choice is independent of a temporary sampling pause.
enum class CommandState { None, Shown, Hidden, Running, Paused, ShownPaused, HiddenPaused };
CommandState ItemCommandState(const Item& item);
const wchar_t* StateLabel(CommandState state);
} // namespace skesc
