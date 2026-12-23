#pragma once

#include <cstddef>
#include <cstdio>

// Longest physical record that is parsed, excluding its line ending. The longest
// writer-produced line is a 255-byte music track name; longer lines are skipped whole.
constexpr std::size_t kSettingsMaxRecord = 1023;

// Comment markers after optional blanks. The reader and the note-preserving
// saver must agree on what a comment is.
inline bool SettingsLineIsComment(const char* p) {
	while (*p == ' ' || *p == '\t') ++p;
	return *p == '#' || *p == ';' || (p[0] == '/' && p[1] == '/');
}

// One settings load. Early module parsers may consume a line before duplicate filtering.
class SettingsFileRead {
public:
	SettingsFileRead() = default;
	~SettingsFileRead();
	SettingsFileRead(const SettingsFileRead&) = delete;
	SettingsFileRead& operator=(const SettingsFileRead&) = delete;

	bool Open(const char* path);
	bool IsOpen() const { return stream_ != nullptr; }
	// The last Open failed for a reason other than the file not existing.
	bool Unreadable() const { return unreadable_; }
	// A read failed after Open. Distinct from a clean end of file, including a
	// last line without a newline. Stays set after Close.
	bool ReadFailed() const { return readFailed_; }
	void Close();
	char* Next();
	bool IsDuplicate();
	bool SkippedDuplicates() const { return skippedDuplicates_; }

private:
	FILE* stream_ = nullptr;
	char line_[kSettingsMaxRecord + 2]{};
	char seenKeys_[160][40]{};
	int seenCount_ = 0;
	bool skippedDuplicates_ = false;
	bool unreadable_ = false;
	bool readFailed_ = false;
};
