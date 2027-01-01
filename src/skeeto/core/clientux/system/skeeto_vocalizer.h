#pragma once
// Vocalizer runtime and editor. All calls are on the game thread unless noted.
#include <string>

namespace voc { struct Profile; struct Edits; }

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
void VocalizerExport(std::string& report);

// True for concepts the unmodified game defines, so every server has them.
bool VocalizerStock(const std::string& concept_);
// Saves the edited wheels, redirects the game to them and reloads its radial menu.
std::string VocalizerApplyWheelsFile();
bool VocalizerUndoWheelsFile(std::string& message); // true if the files were reloaded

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
