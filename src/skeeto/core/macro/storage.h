#pragma once
#include "macro/model.h"

namespace skmacro::storage {
enum class Result { None, Saved, Copied, Imported, SaveFailed, CopyFailed, Invalid };
void Load(const wchar_t* root, Library& lib);
bool Writable();
bool Busy();
bool Save(const Library& lib);
bool Share(const Macro* copyOrPaste, void* owner);
Result Poll(Macro& imported);
}
