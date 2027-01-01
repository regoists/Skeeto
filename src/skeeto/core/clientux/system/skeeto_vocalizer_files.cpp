#include "clientux/system/skeeto_vocalizer_files.h"
#include <Windows.h>

namespace voc {
namespace {
constexpr char kMarker[] = "// Written by Skeeto"; // no newline: an editor may save CRLF

bool Ours(const std::string& text) { return text.rfind(kMarker, 0) == 0; }
}

DiskState DiskRead(const std::string& path, std::string& out) {
	out.clear();
	const HANDLE file = CreateFileA(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
		nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (file == INVALID_HANDLE_VALUE) {
		const DWORD error = GetLastError();
		return error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND ? DiskState::Missing : DiskState::Error;
	}
	char chunk[4096];
	DWORD got = 0;
	BOOL ok;
	while ((ok = ReadFile(file, chunk, sizeof(chunk), &got, nullptr)) && got) out.append(chunk, got);
	CloseHandle(file);
	return ok ? DiskState::Ok : DiskState::Error;
}

bool DiskWrite(const std::string& path, const std::string& text) {
	for (size_t i = path.find_first_of("\\/", 3); i != std::string::npos; i = path.find_first_of("\\/", i + 1))
		CreateDirectoryA(path.substr(0, i).c_str(), nullptr);
	const std::string temp = path + ".skeeto_tmp";
	const HANDLE file = CreateFileA(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (file == INVALID_HANDLE_VALUE) return false;
	DWORD written = 0;
	bool ok = WriteFile(file, text.data(), (DWORD)text.size(), &written, nullptr) && written == text.size()
		&& FlushFileBuffers(file);
	ok = CloseHandle(file) && ok;
	ok = ok && MoveFileExA(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
	if (!ok) DeleteFileA(temp.c_str());
	return ok;
}

const char* WriteWheels(const std::string& path, const std::string& radial) {
	std::string old;
	const DiskState state = DiskRead(path, old);
	if (state == DiskState::Error) return "Not applied: could not read your radialmenu.txt";
	if (state == DiskState::Ok && !Ours(old) && !DiskWrite(path + ".skeeto_backup", old))
		return "Not applied: could not back up your radialmenu.txt";
	if (!DiskWrite(path, std::string(kMarker) + "\n" + radial)) return "Not applied: could not write scripts/radialmenu.txt";
	return nullptr;
}

const char* RestoreWheels(const std::string& path) {
	const std::string backup = path + ".skeeto_backup";
	std::string text;
	const DiskState state = DiskRead(path, text);
	if (state == DiskState::Error) return "Not undone: could not read radialmenu.txt";
	if (state == DiskState::Missing || !Ours(text)) return "Nothing to undo";
	switch (DiskRead(backup, text)) {
	case DiskState::Error: return "Not undone: could not read the backup";
	case DiskState::Missing: return DeleteFileA(path.c_str()) ? nullptr : "Not undone: could not remove radialmenu.txt";
	default:
		if (!DiskWrite(path, text)) return "Not undone: could not restore radialmenu.txt";
		DeleteFileA(backup.c_str()); // only after the replacement succeeded
		return nullptr;
	}
}
}
