#pragma once
#include <cstdarg>
#include <cstddef>
#include <cstdio>

// The canonical keys are bounded by the registered modules, including up to
// 256 texture presets. User comments remain in the file layer outside this cap.
// A failed format or overflow invalidates the entire snapshot.
class SkeetoSettingsSnapshot {
public:
	static constexpr std::size_t kCapacity = 128 * 1024;

	SkeetoSettingsSnapshot() = default;
	SkeetoSettingsSnapshot(const SkeetoSettingsSnapshot&) = delete;
	SkeetoSettingsSnapshot& operator=(const SkeetoSettingsSnapshot&) = delete;

	void Reset() {
		size_ = 0;
		valid_ = true;
	}

	void Print(const char* format, ...) {
		if (!valid_) return;
		const auto remaining = kCapacity - size_;
		va_list args;
		va_start(args, format);
		const int written = std::vsnprintf(bytes_ + size_, remaining, format, args);
		va_end(args);
		if (written < 0 || static_cast<std::size_t>(written) >= remaining) {
			valid_ = false;
			return;
		}
		size_ += static_cast<std::size_t>(written);
	}

	bool Valid() const { return valid_; }
	const char* Data() const { return bytes_; }
	std::size_t Size() const { return size_; }

private:
	char bytes_[kCapacity];
	std::size_t size_ = 0;
	bool valid_ = true;
};
