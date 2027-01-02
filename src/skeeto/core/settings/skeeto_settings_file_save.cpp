#include "settings/skeeto_settings_file_save.h"
#include "settings/skeeto_settings_snapshot.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "settings/skeeto_settings_file_read.h"

#include "shared/skeeto_runtime.h"

#include <cstring>
#include <memory>

static bool g_deferredSavePending = false;
static DWORD g_deferredSaveAt = 0;
static bool g_settingsSavesBlocked = false;
static thread_local int t_saveHolds = 0;
static thread_local bool t_saveHeld = false;

bool DeferredSettingsSavePending() { return g_deferredSavePending; }
void CancelDeferredSettingsSave() { g_deferredSavePending = false; }
void BeginSettingsSaveHold() { ++t_saveHolds; }
bool HoldSettingsSave() {
	if (t_saveHolds <= 0) return false;
	t_saveHeld = true;
	return true;
}
bool EndSettingsSaveHold() {
	if (t_saveHolds <= 0 || --t_saveHolds > 0 || !t_saveHeld) return false;
	t_saveHeld = false;
	return true;
}

void BlockSettingsSaves() { g_settingsSavesBlocked = true; }
bool SettingsSavesBlocked() { return g_settingsSavesBlocked; }

void RequestDeferredSettingsSave(std::uint32_t deadline) {
	g_deferredSavePending = true;
	g_deferredSaveAt = deadline;
}

bool ConsumeDeferredSettingsSaveIfDue() {
	if (!g_deferredSavePending) return false;
	if ((LONG)(GetTickCount() - g_deferredSaveAt) < 0) return false;
	g_deferredSavePending = false;
	return true;
}

SettingsFileSave::SettingsFileSave(const char* path) {
	if (g_settingsSavesBlocked) return;
	char staleBackup[MAX_PATH]{};
	if (snprintf(pending_, sizeof(pending_), "%s.tmp", path) >= (int)sizeof(pending_)) {
		Log("settings: path too long for safe save");
		return;
	}
	strcpy_s(path_, path);
	if (snprintf(staleBackup, sizeof(staleBackup), "%s.before-key-cleanup.bak", path) < (int)sizeof(staleBackup))
		DeleteFileA(staleBackup);
	const DWORD originalAttrs = GetFileAttributesA(path);
	const bool hadFile = originalAttrs != INVALID_FILE_ATTRIBUTES;
	const DWORD originalError = hadFile ? ERROR_SUCCESS : GetLastError();
	if ((!hadFile && originalError != ERROR_FILE_NOT_FOUND
		&& originalError != ERROR_PATH_NOT_FOUND)
		|| (hadFile && (originalAttrs & FILE_ATTRIBUTE_DIRECTORY))) {
		Log("settings: cannot inspect original; save cancelled (%s)", path);
		return;
	}
	{
		const std::unique_ptr<FILE, decltype(&fclose)> old(fopen(path, "r"), fclose);
		if (hadFile && !old) {
			Log("settings: cannot read original; save cancelled (%s)", path);
			return;
		}
		if (old) {
			// Retain user notes as whole physical lines, whatever their length;
			// unknown assignments have no effect in this build and must not be
			// copied into the canonical settings file.
			std::string line;
			int c = 0;
			do {
				c = fgetc(old.get());
				if (c != EOF) line.push_back(static_cast<char>(c));
				if (line.empty() || (c != EOF && c != '\n')) continue;
				if (line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3);
				if (SettingsLineIsComment(line.c_str())) {
					notes_ += line;
					if (notes_.back() != '\n') notes_ += '\n';
				}
				line.clear();
			} while (c != EOF);
			const bool readFailed = ferror(old.get()) != 0;
			if (readFailed) {
				Log("settings: original read failed; save cancelled (%s)", path);
				return;
			}
		}
	}
	stream_ = fopen(pending_, "w");
	if (!stream_) {
		Log("settings: save failed (%s)", path);
		return;
	}
}

SettingsFileSave::~SettingsFileSave() {
	if (!stream_) return;
	fclose(stream_);
	DeleteFileA(pending_);
}

bool SettingsFileSave::Write(const SkeetoSettingsSnapshot& snapshot) {
	if (!snapshot.Valid() || !snapshot.Size()) return false;
	if (!notes_.empty() && fwrite(notes_.data(), 1, notes_.size(), stream_) != notes_.size()) return false;
	return fwrite(snapshot.Data(), 1, snapshot.Size(), stream_) == snapshot.Size();
}

SettingsCommitResult CommitSettingsSnapshot(const char* path, const SkeetoSettingsSnapshot& snapshot) {
	SettingsFileSave save(path);
	if (!save.Stream()) return SettingsCommitResult::Unavailable;
	if (!save.Write(snapshot)) return SettingsCommitResult::WriteFailed;
	return save.Commit() ? SettingsCommitResult::Saved : SettingsCommitResult::CommitFailed;
}

bool SettingsFileSave::Commit() {
	const bool writeFailed = ferror(stream_) != 0;
	const int closeResult = fclose(stream_);
	stream_ = nullptr;
	if (closeResult == 0 && !writeFailed
		&& MoveFileExA(pending_, path_, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
		return true;
	}

	DeleteFileA(pending_);
	Log("settings: atomic save failed; original kept (%s)", path_);
	return false;
}
