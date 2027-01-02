#include "macro/skeeto_macro.h"
#include "macro/storage.h"
#include "macro/document.h"
#include "shared/skeeto_bootstrap_common.h"
#include "bus/skeeto_game_window.h"
#include <ShlObj.h>
#include <atomic>

namespace skmacro {
namespace {
enum class Job { None, Save, Copy, Paste };
struct Task {
    std::atomic<Job> request{Job::None};
    std::atomic<storage::Result> result{storage::Result::None};
    bool busy = false; // game thread owns this and the visible library
    Library snapshot;
    Macro item;
    void Post(Job j) {
        busy = true;
        request.store(j, std::memory_order_release);
    }
};
Task task;
wchar_t directory[SKT_PATH_CAP]{}, path[SKT_PATH_CAP]{};
bool writable = false;

bool ReadFileLibrary(Library& lib) {
    HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return GetLastError() == ERROR_FILE_NOT_FOUND || GetLastError() == ERROR_PATH_NOT_FOUND;
    LARGE_INTEGER size{};
    DWORD count = 0;
    std::string bytes;
    if (GetFileSizeEx(file, &size) && size.QuadPart > 0 && size.QuadPart <= 2 * 1024 * 1024) bytes.resize(size.LowPart);
    bool ok = !bytes.empty() && ReadFile(file, bytes.data(), (DWORD)bytes.size(), &count, nullptr) && count == bytes.size();
    CloseHandle(file);
    return ok && DecodeLibrary(bytes, lib);
}

bool WriteFileLibrary() {
    int made = SHCreateDirectoryExW(nullptr, directory, nullptr);
    if (made != ERROR_SUCCESS && made != ERROR_FILE_EXISTS && made != ERROR_ALREADY_EXISTS) return false;
    const auto bytes = EncodeLibrary(task.snapshot);
    wchar_t tmp[SKT_PATH_CAP + 4]{};
    swprintf_s(tmp, L"%s.tmp", path);
    HANDLE file = CreateFileW(tmp, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    DWORD count = 0;
    bool ok = WriteFile(file, bytes.data(), (DWORD)bytes.size(), &count, nullptr)
        && count == bytes.size() && FlushFileBuffers(file);
    if (!CloseHandle(file)) ok = false;
    if (ok) ok = MoveFileExW(tmp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
    if (!ok) DeleteFileW(tmp);
    return ok;
}

bool Copy() {
    std::string json = EncodeItem(task.item);
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, json.c_str(), -1, nullptr, 0);
    if (!n) return false;
    HGLOBAL block = GlobalAlloc(GMEM_MOVEABLE, n * sizeof(wchar_t));
    if (!block) return false;
    auto p = (wchar_t*)GlobalLock(block);
    if (p) {
        MultiByteToWideChar(CP_UTF8, 0, json.c_str(), -1, p, n);
        GlobalUnlock(block);
        const HWND owner = ResolveGameWindow(GameWindowLookup::Verified);
        if (owner && OpenClipboard(owner)) {
            if (EmptyClipboard() && SetClipboardData(CF_UNICODETEXT, block)) block = nullptr;
            CloseClipboard();
        }
    }
    if (block) GlobalFree(block);
    return !block;
}

bool Paste() {
    const HWND owner = ResolveGameWindow(GameWindowLookup::Verified);
    if (!owner || !OpenClipboard(owner)) return false;
    HANDLE block = GetClipboardData(CF_UNICODETEXT);
    std::string json;
    if (block) {
        size_t cap = GlobalSize(block) / sizeof(wchar_t);
        const wchar_t* p = (const wchar_t*)GlobalLock(block);
        if (p) {
            size_t len = wcsnlen(p, std::min<size_t>(cap, 65536));
            if (len && len < cap && len < 65536) {
                int n = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, p, (int)len, nullptr, 0, nullptr, nullptr);
                json.resize(n);
                if (n) WideCharToMultiByte(CP_UTF8, 0, p, (int)len, json.data(), n, nullptr, nullptr);
            }
            GlobalUnlock(block);
        }
    }
    CloseClipboard();
    return DecodeItem(json, task.item);
}
}

namespace storage {
void Load(const wchar_t* root, Library& lib) {
    writable = SktJoinPath(root, L"left4dead2\\skeeto\\macros", directory)
        && SktJoinPath(directory, L"current.json", path) && ReadFileLibrary(lib);
}
bool Writable() { return writable; }
bool Busy() { return task.busy; }
bool Save(const Library& lib) {
    if (!writable || task.busy) return false;
    task.snapshot = lib;
    task.Post(Job::Save);
    return true;
}
bool Share(const Macro* m) {
    if (task.busy) return false;
    if (m) task.item = *m;
    task.Post(m ? Job::Copy : Job::Paste);
    return true;
}
Result Poll(Macro& imported) {
    if (!task.busy) return Result::None;
    Result r = task.result.exchange(Result::None, std::memory_order_acq_rel);
    if (r != Result::None) {
        task.busy = false;
        if (r == Result::Imported) imported = task.item;
    }
    return r;
}
}

void Worker() {
    using storage::Result;
    Job job = task.request.exchange(Job::None, std::memory_order_acquire);
    if (job == Job::None) return;
    Result r = job == Job::Save ? (WriteFileLibrary() ? Result::Saved : Result::SaveFailed)
        : job == Job::Copy ? (Copy() ? Result::Copied : Result::CopyFailed)
        : (Paste() ? Result::Imported : Result::Invalid);
    task.result.store(r, std::memory_order_release);
}
}
