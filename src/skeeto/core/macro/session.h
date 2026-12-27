#pragma once
#include "macro/timeline.h"
#include "macro/storage.h"

namespace skmacro {
Time Now();
bool InputReady();
bool Down(int key);
int PressTick(int key);
const char* Binding(int key);
bool InPlay();
bool Foreground();
struct PlayerReads {
    bool weapon = false, server = false, rapid = false, reload = false;
};
bool ReadPlayer(Player& p, const PlayerReads& needs, bool allowIdle);
bool Apply(const Library& draft);
void CloseEditor();
void Record();
void SessionCommand(int id, int source, bool release);
void Status();
namespace editor {
void Open(const Library& lib, bool resume);
void ResetView();
void Suspend();
void End();
void Back();
void Notify(storage::Result result, Macro& item);
void Recorded(const Take& take);
void RecordingHud(int steps, Time elapsed);
}
}
