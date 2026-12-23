#pragma once

#include <Windows.h>
#include <cstdio>
#include <string>

// Session latch for a settings file that exists but could not be loaded.
void BlockSettingsSaves();
bool SettingsSavesBlocked();

// Owns the pending stream for one settings save. Call WritePreservedNotes and
// Commit only after Stream succeeds. Until Commit, the original is untouched.
class SettingsFileSave {
public:
	explicit SettingsFileSave(const char* path);
	~SettingsFileSave();

	SettingsFileSave(const SettingsFileSave&) = delete;
	SettingsFileSave& operator=(const SettingsFileSave&) = delete;

	FILE* Stream() const { return stream_; }
	void WritePreservedNotes() const;
	bool Commit();

private:
	char path_[MAX_PATH]{};
	char pending_[MAX_PATH]{};
	std::string notes_;
	FILE* stream_ = nullptr;
};
