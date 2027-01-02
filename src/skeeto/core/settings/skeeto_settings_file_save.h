#pragma once

#include <Windows.h>
#include <cstdio>
#include <string>

// Session latch for a settings file that exists but could not be loaded.
void BlockSettingsSaves();
bool SettingsSavesBlocked();

class SkeetoSettingsSnapshot;
enum class SettingsCommitResult { Saved, Unavailable, WriteFailed, CommitFailed };
SettingsCommitResult CommitSettingsSnapshot(const char* path, const SkeetoSettingsSnapshot& snapshot);

// A save owns its stream until the complete snapshot and notes can be
// published atomically. Abandoned pending files are removed on destruction.
class SettingsFileSave {
public:
	explicit SettingsFileSave(const char* path);
	~SettingsFileSave();

	SettingsFileSave(const SettingsFileSave&) = delete;
	SettingsFileSave& operator=(const SettingsFileSave&) = delete;

	FILE* Stream() const { return stream_; }
	bool Write(const SkeetoSettingsSnapshot& snapshot);
	bool Commit();

private:
	char path_[MAX_PATH]{};
	char pending_[MAX_PATH]{};
	std::string notes_;
	FILE* stream_ = nullptr;
};
