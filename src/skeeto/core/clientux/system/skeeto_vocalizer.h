#pragma once
// Vocalizer runtime and editor. All calls are on the game thread unless noted.
#include <string>

#include <vector>

namespace voc { struct Profile; struct Edits; struct Wheel; }

extern bool g_optVocalizerAuto;
void VocalizerTick();          // every Paint
void VocalizerReleaseHooks();  // explicit DLL unload, while the game modules are alive
void VocalizerResetSession();  // level load: drop results, pending test and applied wheels
void VocalizerRegisterCommands();
int VocalizerSurvivor();                          // 0..7 (Nick..Louis), -1 unknown

// Profile read from the mounted game files, plus the user's edits.
voc::Profile& VocalizerProfile();
voc::Edits& VocalizerEdits();
void VocalizerReload();
int VocalizerLoadCount(); // changes on every reload, for cached lists
bool VocalizerSave();

// True for concepts the unmodified game defines, so every server has them.
bool VocalizerStock(const std::string& concept_);
// Saves the edited wheels, redirects the game to them and reloads its radial menu.
std::string VocalizerApplyWheelsFile();
std::string VocalizerUseGameWheels(); // removes the applied wheels, keeps the edits
bool VocalizerWheelsApplied();        // the game is redirected to the applied wheels
const std::vector<voc::Wheel>& VocalizerWheelsInUse(); // what the in-game menu shows

// Sends "vocalize <concept>" with the timestamp the server requires and watches for the reply.
void VocalizerSay(const std::string& concept_);
int VocalizerStatus(const std::string& concept_); // 0 untested, 1 heard, 2 no reply
bool VocalizerListening();                        // any thread
void VocalizerObserveSound(int emitter, const char* sample); // sound thread

bool VocEditorWanted();
void VocEditorOpen();
void VocEditorDismiss();
bool VocEditorStalled(); // true once, when an opened editor never got to draw
void VocEditorDraw(int width, int height);
