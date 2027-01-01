#pragma once
// Vocalizer disk access. A read error is never treated as a missing file, and every
// write goes through a temporary file, so a failure leaves the old file in place.
#include <string>

namespace voc {
enum class DiskState { Ok, Missing, Error };
DiskState DiskRead(const std::string& path, std::string& out);
bool DiskWrite(const std::string& path, const std::string& text); // creates folders

// Loose radialmenu.txt. The user's own file is kept as <path>.skeeto_backup.
// Both return null on success, else what went wrong.
const char* WriteWheels(const std::string& path, const std::string& radial);
const char* RestoreWheels(const std::string& path);
}
