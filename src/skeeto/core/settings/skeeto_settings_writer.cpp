#include "settings/skeeto_settings_writer.h"
#include "settings/skeeto_settings_file_save.h"
#include "settings/skeeto_settings_registry.h"
#include "shared/skeeto_runtime.h"

#include <atomic>

namespace {
// Single producer and single consumer. Each holds one private buffer. The
// third changes hands via slot, with a pending bit when it contains a newer
// complete save. Publication and close share the same atomic ordering.
constexpr unsigned kPending = 4;
constexpr unsigned kClosed = 8;
SkeetoSettingsSnapshot buffers[3];
unsigned producer = 0;
unsigned consumer = 1;
std::atomic<unsigned> slot{2};

// Worker only. Keep the failed snapshot until success, replacement or close.
// A busy device gets bounded retries. Persistent failure waits for a new
// edit or an orderly shutdown rather than logging forever.
constexpr DWORD retryDelays[] = { 1000, 5000, 30000 };
unsigned failures = 0;
DWORD retryAt = 0;
} // namespace

bool QueueSettingsSave() {
	if (!SkeetoSettingsSaveAll(buffers[producer])) {
		RuntimeEvent("Settings", "write-failed");
		return false;
	}

	unsigned previous = slot.load(std::memory_order_relaxed);
	for (;;) {
		if (previous == kClosed) return false;
		// At most one take and a close can intervene. A take with no
		// pending publication never touches the slot.
		if (slot.compare_exchange_strong(previous, producer | kPending, std::memory_order_acq_rel)) {
			producer = previous & ~kPending;
			return true;
		}
	}
}

void SettingsWriterPump(const char* path, bool closing) {
	unsigned taken;
	if (closing) {
		taken = slot.exchange(kClosed, std::memory_order_acq_rel);
		if (taken == kClosed) return;
	} else {
		taken = slot.load(std::memory_order_acquire);
		if (taken == kClosed) return;
		if (failures && failures <= _countof(retryDelays) && static_cast<LONG>(GetTickCount() - retryAt) < 0) return;
		if (taken & kPending)
			taken = slot.exchange(consumer, std::memory_order_acq_rel);
		else if (failures > _countof(retryDelays))
			return;
	}

	if (taken & kPending) {
		consumer = taken & ~kPending;
		failures = 0;
	} else if (!failures)
		return;

	const auto result = CommitSettingsSnapshot(path, buffers[consumer]);
	if (result == SettingsCommitResult::Saved) {
		failures = 0;
		Log("settings: saved");
		return;
	}

	if (failures < _countof(retryDelays)) retryAt = GetTickCount() + retryDelays[failures];
	++failures;
	switch (result) {
	case SettingsCommitResult::Unavailable: RuntimeEvent("Settings", "save-unavailable"); break;
	case SettingsCommitResult::WriteFailed: RuntimeEvent("Settings", "write-failed"); break;
	case SettingsCommitResult::CommitFailed: RuntimeEvent("Settings", "commit-failed"); break;
	case SettingsCommitResult::Saved: break;
	}
}
