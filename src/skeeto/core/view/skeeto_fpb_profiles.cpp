#include "view/skeeto_fpb_profiles.h"
#include "view/skeeto_freecam_fpb.h"

#include <cstring>
#include <cwchar>

wchar_t g_fpbPath[SKT_PATH_CAP]{};

namespace skeeto_fpb {

static bool EnsureDirectory(const wchar_t* path) {
	if (!path || !path[0]) return false;
	if (CreateDirectoryW(path, nullptr)) return true;
	if (GetLastError() != ERROR_ALREADY_EXISTS) return false;
	const DWORD attrs = GetFileAttributesW(path);
	return attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

static bool ReadProfiles(ProfileStore& profiles) {
	profiles.Clear();
	if (!g_fpbPath[0]) return false;
	HANDLE file = CreateFileW(g_fpbPath, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (file == INVALID_HANDLE_VALUE) {
		const DWORD err = GetLastError();
		return err == ERROR_FILE_NOT_FOUND || err == ERROR_PATH_NOT_FOUND;
	}
	LARGE_INTEGER size{};
	DWORD read = 0;
	char buf[256 * 1024 + 1];
	const bool ok = GetFileSizeEx(file, &size) && size.QuadPart >= 0 && size.QuadPart <= 256 * 1024
		&& ReadFile(file, buf, (DWORD)size.QuadPart, &read, nullptr) && read == (DWORD)size.QuadPart;
	CloseHandle(file);
	if (!ok) return false;
	buf[read] = 0;
	// Editors such as Notepad may prepend a UTF-8 BOM; an empty file holds nothing to protect.
	const size_t skip = read >= 3 && !std::memcmp(buf, "\xEF\xBB\xBF", 3) ? 3 : 0;
	ProfileStore parsed{};
	if (read > skip && !ParseProfiles(buf + skip, read - skip, &parsed)) return false;
	profiles = parsed;
	return true;
}

static bool WriteProfiles(const ProfileStore& profiles) {
	char buf[256 * 1024];
	size_t length = 0;
	if (!FormatProfiles(profiles, buf, sizeof(buf), &length) || !length)
		return false;
	wchar_t parent[SKT_PATH_CAP], temporary[SKT_PATH_CAP];
	const size_t pathLength = std::wcslen(g_fpbPath);
	if (pathLength + 5 > _countof(temporary)) return false;
	std::memcpy(temporary, g_fpbPath, pathLength * sizeof(wchar_t));
	std::memcpy(temporary + pathLength, L".tmp", 5 * sizeof(wchar_t));
	std::memcpy(parent, g_fpbPath, (pathLength + 1) * sizeof(wchar_t));
	wchar_t* filename = std::wcsrchr(parent, L'\\');
	if (!filename) return false;
	*filename = 0;
	wchar_t* folder = std::wcsrchr(parent, L'\\');
	if (!folder) return false;
	*folder = 0;
	if (!EnsureDirectory(parent)) return false;
	*folder = L'\\';
	if (!EnsureDirectory(parent)) return false;
	HANDLE file = CreateFileW(temporary, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (file == INVALID_HANDLE_VALUE) return false;
	DWORD written = 0;
	bool ok = WriteFile(file, buf, (DWORD)length, &written, nullptr)
		&& written == length && FlushFileBuffers(file);
	if (!CloseHandle(file)) ok = false;
	if (ok) ok = MoveFileExW(temporary, g_fpbPath, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
	if (!ok) DeleteFileW(temporary);
	return ok;
}

bool ProfileLibrary::Load() {
	loaded_ = ReadProfiles(profiles_);
	return loaded_;
}

ProfileResult ProfileLibrary::Edit(ProfileEdit edit, const StudioInfo& model, Settings& settings) {
	// Retry a failed startup read before editing. Saving an empty cache would erase other models.
	if (!model.modelName[0]) return ProfileResult::Unavailable;
	if (!loaded_ && !Load()) return ProfileResult::LoadBlocked;

	// Publish the calibration and live offsets together, only after a successful replacement.
	ProfileStore pending = profiles_;
	Settings adjusted = settings;
	const bool changed = edit == ProfileEdit::Bind
		? StoreForModel(pending, adjusted, model.modelName, model.checksum)
		: EraseForModel(pending, model.modelName, model.checksum);
	if (!changed) return ProfileResult::Unavailable;
	if (!WriteProfiles(pending)) return ProfileResult::SaveFailed;
	profiles_ = pending;
	settings = adjusted;
	return ProfileResult::Applied;
}

} // namespace skeeto_fpb
