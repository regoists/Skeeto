#pragma once
#include "settings/skeeto_settings_snapshot.h"
// One row per conventional bool/int setting. A module's table is the single
// definition of the key, its storage, its range and its position in the file.
// The default is the storage's static initializer, captured when the table is
// built, so tables must live in the registering TU, above the registrar.
// Strings, lists, masks, migrations and normalized groups stay in callbacks.
#include <atomic>
#include <cstdio>

struct SkeetoSettingsField {
	enum class Range : unsigned char { Any, Clamp, Reject, Flag };

	const char* key = nullptr; // null: custom output position
	void* storage = nullptr;
	int (*get)(const void*) = nullptr;
	void (*set)(void*, int) = nullptr;
	int (*normalize)(int) = nullptr;
	void (*onSet)() = nullptr;
	void (*write)(SkeetoSettingsSnapshot&) = nullptr;
	int fallback = 0;
	int lo = 0;
	int hi = 0;
	Range range = Range::Any;
	bool alias = false;          // accepted on load only; not reset or written
	bool normalizeOnSave = false;
	bool keepOnReset = false;    // a reload without the key keeps the current value

	// Saturate into [low, high].
	SkeetoSettingsField Clamp(int low, int high) const { return Ranged(Range::Clamp, low, high); }
	// Ignore a value outside [low, high] and keep the current one.
	SkeetoSettingsField Reject(int low, int high) const { return Ranged(Range::Reject, low, high); }
	// int storage that only holds 0 or 1.
	SkeetoSettingsField Flag() const { return Ranged(Range::Flag, 0, 1); }
	SkeetoSettingsField Normalize(int (*fn)(int), bool alsoOnSave = false) const {
		SkeetoSettingsField f = *this;
		f.normalize = fn;
		f.normalizeOnSave = alsoOnSave;
		return f;
	}
	// Runs after each successfully parsed value.
	SkeetoSettingsField OnSet(void (*fn)()) const {
		SkeetoSettingsField f = *this;
		f.onSet = fn;
		return f;
	}
	SkeetoSettingsField KeepOnReset() const {
		SkeetoSettingsField f = *this;
		f.keepOnReset = true;
		return f;
	}
	SkeetoSettingsField Alias() const {
		SkeetoSettingsField f = *this;
		f.alias = true;
		return f;
	}

private:
	SkeetoSettingsField Ranged(Range kind, int low, int high) const {
		SkeetoSettingsField f = *this;
		f.range = kind;
		f.lo = low;
		f.hi = high;
		return f;
	}
};

// Works for bool, integer and enum storage.
template <class T>
SkeetoSettingsField SkeetoField(const char* key, T& storage) {
	SkeetoSettingsField f;
	f.key = key;
	f.storage = &storage;
	f.get = [](const void* p) { return static_cast<int>(static_cast<T>(*static_cast<const T*>(p))); };
	f.set = [](void* p, int v) { *static_cast<T*>(p) = static_cast<T>(v); };
	f.fallback = f.get(f.storage);
	return f;
}

inline SkeetoSettingsField SkeetoField(const char* key, bool& storage) {
	SkeetoSettingsField f;
	f.key = key;
	f.storage = &storage;
	f.get = [](const void* p) { return *static_cast<const bool*>(p) ? 1 : 0; };
	f.set = [](void* p, int v) { *static_cast<bool*>(p) = v != 0; };
	f.fallback = f.get(f.storage);
	return f;
}

inline SkeetoSettingsField SkeetoField(const char* key, std::atomic_bool& storage) {
	SkeetoSettingsField f;
	f.key = key;
	f.storage = &storage;
	f.get = [](const void* p) { return static_cast<const std::atomic_bool*>(p)->load(std::memory_order_relaxed) ? 1 : 0; };
	f.set = [](void* p, int v) { static_cast<std::atomic_bool*>(p)->store(v != 0, std::memory_order_relaxed); };
	f.fallback = f.get(f.storage);
	return f;
}

// For a switch whose owner only exposes accessors.
template <bool (*Get)(), void (*Set)(bool)>
SkeetoSettingsField SkeetoAccessorField(const char* key) {
	SkeetoSettingsField f;
	f.key = key;
	f.get = [](const void*) { return Get() ? 1 : 0; };
	f.set = [](void*, int v) { Set(v != 0); };
	f.fallback = f.get(nullptr);
	return f;
}

// Emits the module's special lines at this position of the table.
inline SkeetoSettingsField SkeetoCustomLines(void (*write)(SkeetoSettingsSnapshot&)) {
	SkeetoSettingsField f;
	f.write = write;
	return f;
}

void SkeetoSettingsFieldsReset(const SkeetoSettingsField* fields, int count);
void SkeetoSettingsFieldsSave(SkeetoSettingsSnapshot& out, const SkeetoSettingsField* fields, int count);
void SkeetoSettingsFieldsLoad(const SkeetoSettingsField* fields, int count,
	const char* key, const char* value, bool exactKeys);
