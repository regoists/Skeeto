#pragma once
// Vocalizer disk access. A read error is never treated as a missing file, and every
// write goes through a temporary file, so a failure leaves the old file in place.
#include <string>

namespace voc {
enum class DiskState { Ok, Missing, Error };
DiskState DiskRead(const std::string& path, std::string& out);
bool DiskWrite(const std::string& path, const std::string& text); // creates folders
bool DiskRemove(const std::string& path); // false if there was no file or it stays

}
