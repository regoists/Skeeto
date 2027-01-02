"""Run the real settings handoff with a stalled writer, I/O faults and no later Paint."""
import _fixture_paths  # noqa: F401
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import CORE, CPP17, check_fixture, compile_cpp, write_cpp

FIXTURE = r'''
#include <Windows.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <thread>
#include <atomic>
#include "settings/skeeto_settings_file_save.h"
#include "settings/skeeto_settings_registry.h"
#include "settings/skeeto_settings_writer.h"

static DWORD owner;
static DWORD now = 0xfffffff0;
static unsigned value;
static bool overflow, closeDuringCapture;
static int attempts, errors;
static bool fail, stall;
static HANDLE entered, resume;
static constexpr char path[] = "skeeto_setting.ini";

void Log(const char*, ...) {}
void RuntimeEvent(const char*, const char*) { ++errors; }
static DWORD Clock() { return now; }

static void Emit(SkeetoSettingsSnapshot& out) {
    assert(GetCurrentThreadId() == owner);
    out.Print("number=%u\n", value);
    if (overflow) out.Print("%*u", int(out.kCapacity), 1);
    if (closeDuringCapture) {
        closeDuringCapture = false;
        std::thread shutdown([] { SettingsWriterPump(path, true); });
        shutdown.join();
    }
    out.Print("copy=%u\n", value);
}
static void Claims(void* ctx, SkeetoSettingsVisitFn visit) {
    visit(ctx,"number"); visit(ctx,"copy");
}

static SettingsCommitResult Commit(const char* name, const SkeetoSettingsSnapshot& snapshot) {
    assert(GetCurrentThreadId() != owner);
    ++attempts;
    const std::string before(snapshot.Data(), snapshot.Size());
    if (stall) {
        stall = false;
        SetEvent(entered);
        assert(WaitForSingleObject(resume, 30000) == WAIT_OBJECT_0);
        assert(before == std::string(snapshot.Data(), snapshot.Size()));
    }
    unsigned left, right;
    assert(sscanf(before.c_str(), "number=%u\ncopy=%u", &left, &right) == 2 && left == right);
    if (fail) return SettingsCommitResult::CommitFailed;
    return CommitSettingsSnapshot(name, snapshot);
}

#define GetTickCount Clock
#define CommitSettingsSnapshot Commit
#include "settings/skeeto_settings_writer.cpp"
#undef CommitSettingsSnapshot
#undef GetTickCount

static void Check(unsigned expected) {
    std::ifstream file(path, std::ios::binary);
    std::string bytes(std::istreambuf_iterator<char>(file), {});
    const std::string id = std::to_string(expected);
    assert(bytes == "# player note\r\nnumber=" + id + "\r\ncopy=" + id + "\r\n");
    assert(GetFileAttributesA("skeeto_setting.ini.tmp") == INVALID_FILE_ATTRIBUTES);
}

static void Post(unsigned n) {
    value = n;
    assert(QueueSettingsSave());
}

int main() {
    owner = GetCurrentThreadId();
    assert(SkeetoSettingsRegister({"fixture", Emit, nullptr, nullptr, nullptr, 0, false, Claims}));
    std::ofstream(path, std::ios::binary) << "# player note\r\n";
    entered = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    resume = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    assert(entered && resume);

    Post(1);
    stall = true;
    std::thread slow([] { SettingsWriterPump(path); });
    assert(WaitForSingleObject(entered, 30000) == WAIT_OBJECT_0);
    for (unsigned n = 2; n <= 10002; ++n) Post(n);
    overflow = true;
    assert(!QueueSettingsSave());
    overflow = false;
    value = 0; // A writer must never read live fields, even after a failed capture.
    SetEvent(resume);
    slow.join();
    Check(1);
    auto pump = [] { std::thread([] { SettingsWriterPump(path); }).join(); };
    pump();
    Check(10002);
    pump();
    assert(attempts == 2);

    // Through tick wrap, retry the newest complete bytes only. A failed
    // attempt neither destroys the original nor forces another owner callback.
    assert(SetFileAttributesA(path, FILE_ATTRIBUTE_READONLY));
    Post(10003);
    pump();
    assert(SetFileAttributesA(path, FILE_ATTRIBUTE_NORMAL));
    Check(10002);
    Post(10004);
    now += 999;
    pump();
    assert(attempts == 3);
    now++;
    pump();
    assert(attempts == 4);
    Check(10004);

    fail = true;
    Post(10005);
    pump();
    for (DWORD wait : {1000u, 5000u, 30000u}) {
        now += wait;
        pump();
    }
    assert(attempts == 8 && errors == 6);
    now += 60000;
    pump();
    assert(attempts == 8);
    Check(10004);
    fail = false;
    Post(10006);
    pump();
    Check(10006);

    // Reader and owner race for the waiting slot. Held snapshots must stay
    // coherent and the last accepted update must still win after shutdown.
    std::atomic_bool done{false};
    std::thread concurrent([&] {
        while (!done.load(std::memory_order_acquire)) {
            SettingsWriterPump(path);
            SwitchToThread();
        }
    });
    for (unsigned n = 10007; n <= 30000; ++n) Post(n);
    done.store(true, std::memory_order_release);
    concurrent.join();
    pump();
    Check(30000);

    fail = true;
    Post(30001);
    pump();
    Post(30002);
    fail = false;
    closeDuringCapture = true;
    value = 30003;
    assert(!QueueSettingsSave()); // shutdown won before publication
    Check(30002);
    assert(!QueueSettingsSave());
    pump();
    Check(30002);
    CloseHandle(resume);
    CloseHandle(entered);
}
'''


def main():
    with TemporaryDirectory(prefix="skeeto-writer-") as directory:
        work = Path(directory)
        exe = work / "writer.exe"
        sources = [write_cpp(work / "writer.cpp", FIXTURE)]
        sources.extend(CORE / "settings" / f"skeeto_settings_{part}.cpp"
                       for part in ("fields", "registry", "file_save", "file_read"))
        compile_cpp(sources, exe, flags=(*CPP17, "/O2", "/D_CRT_SECURE_NO_WARNINGS"), includes=[CORE])
        check_fixture(exe, work)
    print("PASS settings writer: stall, overflow, coalescing, retry, tick wrap and final drain")


if __name__ == "__main__":
    main()
