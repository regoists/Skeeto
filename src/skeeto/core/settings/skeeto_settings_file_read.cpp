#include "settings/skeeto_settings_file_read.h"

#include <cerrno>
#include <cstring>

SettingsFileRead::~SettingsFileRead() {
	Close();
}

bool SettingsFileRead::Open(const char* path) {
	Close();
	stream_ = fopen(path, "r");
	unreadable_ = !stream_ && errno != ENOENT;
	readFailed_ = false;
	seenCount_ = 0;
	skippedDuplicates_ = false;
	// A UTF-8 byte order mark is not part of the first key.
	char mark[3]{};
	if (stream_ && (fread(mark, 1, sizeof(mark), stream_) != sizeof(mark) || memcmp(mark, "\xEF\xBB\xBF", 3)))
		fseek(stream_, 0, SEEK_SET);
	return IsOpen();
}

void SettingsFileRead::Close() {
	if (stream_) {
		if (ferror(stream_))
			readFailed_ = true;
		fclose(stream_);
		stream_ = nullptr;
	}
}

char* SettingsFileRead::Next() {
	while (stream_) {
		std::size_t length = 0;
		bool overlong = false;
		int c = 0;
		while ((c = fgetc(stream_)) != EOF) {
			if (c == '\n') {
				line_[length++] = '\n';
				break;
			}
			if (length < kSettingsMaxRecord) line_[length++] = static_cast<char>(c);
			else overlong = true; // consume the rest: a suffix is never its own record
		}
		line_[length] = 0;
		if (ferror(stream_)) {
			readFailed_ = true; // the current record may be incomplete
			return nullptr;
		}
		if (!length)
			return nullptr;
		if (overlong || line_[0] == '\n' || line_[0] == '\r' || SettingsLineIsComment(line_))
			continue;
		return line_;
	}
	return nullptr;
}

bool SettingsFileRead::IsDuplicate() {
	const char* equal = strchr(line_, '=');
	if (!equal || equal == line_) return false;

	// Retain the legacy first-occurrence filter for the first 160 keys.
	// Keys are compared case-insensitively on at most their first 39 bytes.
	const auto length = static_cast<std::size_t>(equal - line_);
	char key[sizeof(seenKeys_[0])]{};
	const auto capacity = sizeof(key) - 1;
	memcpy(key, line_, length < capacity ? length : capacity);
	for (int i = 0; i < seenCount_; ++i) {
		if (!_stricmp(seenKeys_[i], key)) {
			skippedDuplicates_ = true;
			return true;
		}
	}
	if (seenCount_ < static_cast<int>(sizeof(seenKeys_) / sizeof(seenKeys_[0])))
		memcpy(seenKeys_[seenCount_++], key, sizeof(key));
	return false;
}
