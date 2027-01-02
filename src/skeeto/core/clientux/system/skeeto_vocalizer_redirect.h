#pragma once
// Opens one game file from our own copy. The engine searches mounted VPKs before
// any loose folder, so a search path cannot override a file that a VPK holds;
// an absolute path skips that search.

namespace voc {
// baseFileSystem is the IBaseFileSystem interface. Reads of `name` open `target`,
// and fall back to `name` if that fails. False if the slot could not be patched.
bool StartRedirect(void* baseFileSystem, const char* name, const char* target);
void StopRedirect(); // also restores the slot, unless another hook now sits on it

// While one is alive, opens on its thread get the game's own file. Do not nest.
struct RedirectBypass { RedirectBypass(); ~RedirectBypass(); };
}
