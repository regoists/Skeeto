"""Every failing step of the production settings save keeps the original bytes.

Open, read of the original, write/close and replace are each made to fail on
temporary files. A restart then reads the untouched values, and neither a pending
file nor a backup is left behind.
"""
import _fixture_paths  # noqa: F401
from pathlib import Path
import tempfile

from test_support.harness import CORE, CPP17, check_fixture, compile_cpp, write_cpp

PROGRAM = r'''
#include <Windows.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <io.h>
#include <stdlib.h>
#include <string>
#include "settings/skeeto_settings_file_read.h"
#include "settings/skeeto_settings_file_save.h"

void Log(const char*, ...) {}

static bool s_readFault = false;
static int FaultFgetc(FILE* f) {
    if (s_readFault) _close(_fileno(f));
    return fgetc(f);
}
#define fgetc FaultFgetc
#include "settings/skeeto_settings_file_save.cpp"
#undef fgetc

static const char* kPath = "skeeto_setting.ini";
static const char* kPending = "skeeto_setting.ini.tmp";
static const std::string kOriginal = "# player note\r\nhud_nudge_step=4\r\n";

static void Write(const char* path, const std::string& text) {
    FILE* f = fopen(path, "wb");
    assert(f && fwrite(text.data(), 1, text.size(), f) == text.size() && fclose(f) == 0);
}
static std::string Read(const char* path) {
    FILE* f = fopen(path, "rb");
    assert(f);
    std::string text;
    int c;
    while ((c = fgetc(f)) != EOF) text += static_cast<char>(c);
    fclose(f);
    return text;
}
static bool Exists(const char* path) { return GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES; }

// The next start reads the values that were there before the failed save.
static void Restart() {
    assert(Read(kPath) == kOriginal);
    SettingsFileRead reader;
    assert(reader.Open(kPath));
    const char* line = reader.Next();
    assert(line && !strcmp(line, "hud_nudge_step=4\n") && !reader.Next() && !reader.ReadFailed());
}
static void NoLeftovers() {
    assert(!Exists(kPending));
    assert(!Exists("skeeto_setting.ini.bak") && !Exists("skeeto_setting.ini.before-key-cleanup.bak"));
}

static void Fill(SettingsFileSave& save) {
    SkeetoSettingsSnapshot snapshot;
    snapshot.Print("hud_nudge_step=7\n");
    assert(save.Write(snapshot));
}

int main() {
    _set_abort_behavior(0, _WRITE_ABORT_MSG);
    _set_invalid_parameter_handler([](const wchar_t*, const wchar_t*, const wchar_t*, unsigned, uintptr_t) {});

    Write(kPath, kOriginal);
    // Never publish a prefix. A reused buffer must forget past failures
    // and must not write the tail of a longer, earlier save.
    {
        SkeetoSettingsSnapshot snapshot;
        assert(CommitSettingsSnapshot(kPath, snapshot) == SettingsCommitResult::WriteFailed);
        snapshot.Print("%0*d", int(snapshot.kCapacity - 1), 42);
        assert(snapshot.Valid() && snapshot.Size() == snapshot.kCapacity - 1);
        snapshot.Print("\n");
        assert(!snapshot.Valid());
        snapshot.Print("ignored=1\n");
        assert(CommitSettingsSnapshot(kPath, snapshot) == SettingsCommitResult::WriteFailed);
        Restart();
        NoLeftovers();
        snapshot.Reset();
        snapshot.Print("hud_nudge_step=%d\n", 4);
        assert(CommitSettingsSnapshot(kPath, snapshot) == SettingsCommitResult::Saved);
        Restart();
        NoLeftovers();
    }
    // Open: the pending name cannot be created.
    assert(CreateDirectoryA(kPending, nullptr));
    {
        SettingsFileSave save(kPath);
        assert(!save.Stream());
    }
    assert(RemoveDirectoryA(kPending));
    Restart();
    NoLeftovers();

    // Open: the original is held exclusively, so its notes cannot be read.
    {
        HANDLE held = CreateFileA(kPath, GENERIC_READ, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        assert(held != INVALID_HANDLE_VALUE);
        SettingsFileSave save(kPath);
        assert(!save.Stream());
        CloseHandle(held);
    }
    Restart();
    NoLeftovers();

    // Read: the original fails partway through.
    s_readFault = true;
    {
        SettingsFileSave save(kPath);
        assert(!save.Stream());
    }
    s_readFault = false;
    Restart();
    NoLeftovers();

    // Write and close: the descriptor is gone before the buffered data lands.
    {
        SettingsFileSave save(kPath);
        assert(save.Stream());
        Fill(save);
        _close(_fileno(save.Stream()));
        assert(!save.Commit());
    }
    Restart();
    NoLeftovers();

    // Write: the stream already carries an error when committing.
    {
        SettingsFileSave save(kPath);
        assert(save.Stream());
        Fill(save);
        const int descriptor = _fileno(save.Stream());
        const int copy = _dup(descriptor);
        _close(descriptor);
        fflush(save.Stream());
        assert(ferror(save.Stream()));
        _dup2(copy, descriptor);
        _close(copy);
        assert(!save.Commit());
    }
    Restart();
    NoLeftovers();

    // Replace: the target refuses to be replaced.
    assert(SetFileAttributesA(kPath, FILE_ATTRIBUTE_READONLY));
    {
        SettingsFileSave save(kPath);
        assert(save.Stream());
        Fill(save);
        assert(!save.Commit());
    }
    assert(SetFileAttributesA(kPath, FILE_ATTRIBUTE_NORMAL));
    Restart();
    NoLeftovers();

    // Abandoned before commit (serialization refused): the pending file is removed.
    {
        SettingsFileSave save(kPath);
        assert(save.Stream());
        Fill(save);
    }
    Restart();
    NoLeftovers();

    // None of these failures blocks the session; a healthy save then lands.
    {
        SettingsFileSave save(kPath);
        assert(!SettingsSavesBlocked() && save.Stream());
        Fill(save);
        assert(save.Commit());
    }
    assert(Read(kPath) == "# player note\r\nhud_nudge_step=7\r\n");
    NoLeftovers();
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="skeeto-save-failures-") as temp:
        work = Path(temp)
        exe = work / "fixture.exe"
        compile_cpp([write_cpp(work / "fixture.cpp", PROGRAM), CORE / "settings/skeeto_settings_file_read.cpp"],
                    exe, flags=(*CPP17, "/D_CRT_SECURE_NO_WARNINGS"), includes=[CORE])
        check_fixture(exe, work)
    print("PASS settings save failures: open, read, write, close and replace keep the original")


if __name__ == "__main__":
    main()
