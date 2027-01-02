#pragma once
#include "settings/skeeto_settings_registry.h"

#include <cstdio>
#include <cstdlib>

// Keep the read-back and reload assertions of file-based owner fixtures while
// exercising exactly the same in-memory callbacks as the live registry.
inline bool WriteSnapshotForFixture(FILE* file, const SkeetoSettingsSnapshot& snapshot) {
    return snapshot.Valid() && fwrite(snapshot.Data(), 1, snapshot.Size(), file) == snapshot.Size();
}

inline void WriteSettingFieldsForFixture(FILE* file, const SkeetoSettingsField* fields, int count) {
    SkeetoSettingsSnapshot snapshot;
    SkeetoSettingsFieldsSave(snapshot, fields, count);
    if (!WriteSnapshotForFixture(file, snapshot)) std::abort();
}

inline bool WriteRegisteredSettingsForFixture(FILE* file) {
    SkeetoSettingsSnapshot snapshot;
    return SkeetoSettingsSaveAll(snapshot) && WriteSnapshotForFixture(file, snapshot);
}
