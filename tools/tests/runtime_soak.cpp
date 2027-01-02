// One Paint producer and one worker, in the same process for the entire run.
#include <Windows.h>
#include <Psapi.h>
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <thread>
#include "settings/skeeto_settings_file_save.h"
#include "settings/skeeto_settings_registry.h"
#include "settings/skeeto_settings_writer.h"

void BeginSession(unsigned cycle);
void WorkerFocus();
void FinishSession(unsigned cycle);

static constexpr unsigned batch = 64;
static constexpr char file[] = "soak.ini"; // The harness supplies a fresh scratch directory.
static HANDLE request, held, resume, published, drained;
static DWORD paint;
static std::atomic<DWORD> clockMs{0xfffffff0u};
static std::atomic_bool stopping;
static bool closeDuringCapture, delayFirstCommit;
static unsigned edit, saved, attempts, retries, diskWrites, errors;

static void Wait(HANDLE event, const char* stage) {
    if (WaitForSingleObject(event, 15000) == WAIT_OBJECT_0) return;
    fprintf(stderr, "Handoff timed out at %s\n", stage);
    abort();
}

void Log(const char*, ...) {}
void RuntimeEvent(const char*, const char*) { ++errors; }
static DWORD Clock() { return clockMs.load(); }

static void Emit(SkeetoSettingsSnapshot& out) {
    assert(GetCurrentThreadId() == paint);
    out.Print("edit=%u\n", edit);
    if (closeDuringCapture) {
        closeDuringCapture = false;
        stopping = true;
        SetEvent(request);
        Wait(drained, "final close");
    }
    out.Print("mirror=%u\n", edit);
}

static void Claims(void* ctx, SkeetoSettingsVisitFn visit) {
    visit(ctx, "edit");
    visit(ctx, "mirror");
}

static void VerifyFile(unsigned id) {
    std::ifstream in(file, std::ios::binary);
    const std::string bytes(std::istreambuf_iterator<char>(in), {});
    const auto number = std::to_string(id);
    assert(bytes == "# retained note\r\nedit=" + number + "\r\nmirror=" + number + "\r\n");
    assert(GetFileAttributesA("soak.ini.tmp") == INVALID_FILE_ATTRIBUTES);
}

static SettingsCommitResult Commit(const char* path, const SkeetoSettingsSnapshot& snapshot) {
    assert(GetCurrentThreadId() != paint);
    ++attempts;
    const std::string before(snapshot.Data(), snapshot.Size());
    unsigned id, mirror;
    assert(sscanf(before.c_str(), "edit=%u\nmirror=%u", &id, &mirror) == 2 && id == mirror && id > saved);
    if (delayFirstCommit) {
        delayFirstCommit = false;
        SetEvent(held);
        Wait(resume, "Paint during a stalled commit");
        assert(before == std::string(snapshot.Data(), snapshot.Size()));
        if ((id - 1) % (16 * batch) == 0) return SettingsCommitResult::CommitFailed;
    }
    // Exercise the real atomic file replacement periodically, keeping disk I/O bounded.
    if (id == batch || id % (64 * batch) == 0 || stopping) {
        assert(CommitSettingsSnapshot(path, snapshot) == SettingsCommitResult::Saved);
        VerifyFile(id);
        ++diskWrites;
    }
    saved = id;
    return SettingsCommitResult::Saved;
}

#define GetTickCount Clock
#define CommitSettingsSnapshot Commit
#include "settings/skeeto_settings_writer.cpp"
#undef CommitSettingsSnapshot
#undef GetTickCount

static void Worker() {
    for (unsigned cycle = 1;; ++cycle) {
        Wait(request, "start");
        if (stopping) {
            SettingsWriterPump(file, true);
            SettingsWriterPump(file, true);
            SetEvent(drained);
            return;
        }
        WorkerFocus();
        delayFirstCommit = true;
        SettingsWriterPump(file);
        assert(!delayFirstCommit);
        if (cycle % 16 == 1) {
            const auto tries = attempts;
            clockMs += 999;
            SettingsWriterPump(file);
            assert(attempts == tries);
            clockMs += 1;
            SettingsWriterPump(file);
            assert(attempts == tries + 1);
            ++retries;
        }
        for (int i = 0; i < 16; ++i) SettingsWriterPump(file);
        Wait(published, "last publication");
        SettingsWriterPump(file);
        assert(saved == cycle * batch && retries == errors);
        SetEvent(drained);
    }
}

struct Usage {
    DWORD handles;
    SIZE_T bytes;
};

static Usage Measure() {
    PROCESS_MEMORY_COUNTERS_EX memory{};
    DWORD handles;
    HANDLE self = GetCurrentProcess();
    assert(GetProcessHandleCount(self, &handles));
    assert(GetProcessMemoryInfo(self, reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&memory), sizeof(memory)));
    return {handles, memory.PrivateUsage};
}

static unsigned long long CpuMs() {
    FILETIME created, exited, kernel, user;
    assert(GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user));
    auto ticks = [](FILETIME t) { return (static_cast<unsigned long long>(t.dwHighDateTime) << 32) | t.dwLowDateTime; };
    return (ticks(kernel) + ticks(user)) / 10000;
}

int main(int argc, char** argv) {
    assert(argc == 3);
    const unsigned seconds = std::strtoul(argv[1], nullptr, 10), limit = std::strtoul(argv[2], nullptr, 10);
    paint = GetCurrentThreadId();
    assert(SkeetoSettingsRegister({"soak", Emit, nullptr, nullptr, nullptr, 0, false, Claims}));
    assert(GetFileAttributesA(file) == INVALID_FILE_ATTRIBUTES);
    std::ofstream(file, std::ios::binary) << "# retained note\r\n";
    const HANDLE events[] = {request = CreateEventW(nullptr, FALSE, FALSE, nullptr),
                             held = CreateEventW(nullptr, FALSE, FALSE, nullptr),
                             resume = CreateEventW(nullptr, FALSE, FALSE, nullptr),
                             published = CreateEventW(nullptr, FALSE, FALSE, nullptr),
                             drained = CreateEventW(nullptr, FALSE, FALSE, nullptr)};
    for (auto event : events) assert(event);
    std::thread worker(Worker);
    const auto start = GetTickCount64();
    auto report = start;
    Usage base{}, peak{};
    unsigned cycles = 0;
    do {
        BeginSession(++cycles);
        ++edit;
        assert(QueueSettingsSave());
        SetEvent(request);
        Wait(held, "first commit");
        FinishSession(cycles);
        for (unsigned i = 1; i < batch; ++i) {
            ++edit;
            assert(QueueSettingsSave());
            if (i == batch / 4) SetEvent(resume); // Race publication with takes after the guaranteed stall.
        }
        SetEvent(published);
        Wait(drained, "latest edit");
        if (cycles == 64) base = peak = Measure();
        if (cycles % 64 == 0) {
            const Usage sample = Measure();
            if (sample.bytes > peak.bytes) peak.bytes = sample.bytes;
            assert(sample.handles == base.handles);
            assert(sample.bytes <= base.bytes + 1024 * 1024);
            const auto now = GetTickCount64();
            if (now - report >= 30000) {
                printf("heartbeat ms=%llu cycles=%u edits=%u disk=%u handles=%lu private_kib=%zu\n",
                       now - start, cycles, edit, diskWrites, sample.handles, sample.bytes / 1024);
                fflush(stdout);
                report = now;
            }
        }
        if (seconds) Sleep(5);
    } while (cycles < 64 || (seconds ? GetTickCount64() - start < 1000ull * seconds : cycles < limit));

    ++edit;
    assert(QueueSettingsSave());
    ++edit;
    closeDuringCapture = true;
    assert(!QueueSettingsSave()); // Close wins during capture, without another Paint.
    worker.join();
    assert(!QueueSettingsSave() && saved == cycles * batch + 1);
    VerifyFile(saved);
    for (auto event : events) assert(CloseHandle(event));
    const Usage end = Measure();
    assert(end.handles < base.handles);
    printf("PASS ms=%llu cpu_ms=%llu cycles=%u edits=%u attempts=%u retries=%u disk=%u "
           "warm_handles=%lu end_handles=%lu warm_kib=%zu peak_kib=%zu end_kib=%zu\n",
           GetTickCount64() - start, CpuMs(), cycles, saved, attempts, retries, diskWrites,
           base.handles, end.handles, base.bytes / 1024, peak.bytes / 1024, end.bytes / 1024);
}
