#pragma once
#include "macro/model.h"
#include <string>

namespace skmacro {
// UTF-8 on disk and for sharing. Only the file document can carry a master switch.
std::string EncodeLibrary(const Library& lib);
bool DecodeLibrary(const std::string& bytes, Library& lib);
std::string EncodeItem(const Macro& m);
bool DecodeItem(const std::string& bytes, Macro& m);
}
