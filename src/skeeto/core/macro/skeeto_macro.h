#pragma once

struct ClientClass;

namespace skmacro {
// Host entry points. Only Startup and Worker touch files, on the bootstrap thread.
void Startup(const wchar_t* root);
void Worker();
void RegisterCommands();
void ResolveClass(ClientClass* cc);
void OnMedicineUse(int userId);
void Pump(bool live, bool gameUi, unsigned epoch, bool gamePanel);
bool KeyEvent(int key, int event);
bool Enabled();
bool NeedsShotgunCapacity();
bool SetEnabled(bool enabled);
void Stop();
void OpenEditor();
bool EditorWanted();
void SuspendEditorInput(bool nativeHome = false);
bool CapturesMenuKeys();
void DrawEditor(int width, int height);
}
