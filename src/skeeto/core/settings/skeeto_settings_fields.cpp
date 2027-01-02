#include "settings/skeeto_settings_fields.h"

#include <cstring>

static int FieldValue(const SkeetoSettingsField& field, int v) {
	if (field.range == SkeetoSettingsField::Range::Flag) return v ? 1 : 0;
	if (field.range == SkeetoSettingsField::Range::Clamp)
		return v < field.lo ? field.lo : v > field.hi ? field.hi : v;
	return v;
}

void SkeetoSettingsFieldsReset(const SkeetoSettingsField* fields, int count) {
	for (int i = 0; i < count; ++i) {
		const SkeetoSettingsField& field = fields[i];
		if (field.key && !field.alias && !field.keepOnReset) field.set(field.storage, field.fallback);
	}
}

void SkeetoSettingsFieldsSave(SkeetoSettingsSnapshot& out, const SkeetoSettingsField* fields, int count) {
	for (int i = 0; i < count; ++i) {
		const SkeetoSettingsField& field = fields[i];
		if (field.write) {
			field.write(out);
			continue;
		}
		if (field.alias) continue;
		int v = field.get(field.storage);
		if (field.range == SkeetoSettingsField::Range::Flag) v = v ? 1 : 0;
		if (field.normalizeOnSave) v = field.normalize(v);
		out.Print("%s=%d\n", field.key, v);
	}
}

void SkeetoSettingsFieldsLoad(const SkeetoSettingsField* fields, int count,
	const char* key, const char* value, bool exactKeys) {
	for (int i = 0; i < count; ++i) {
		const SkeetoSettingsField& field = fields[i];
		if (!field.key || (exactKeys ? strcmp(key, field.key) : _stricmp(key, field.key))) continue;
		int v = 0;
		if (sscanf(value, "%d", &v) != 1) return;
		if (field.range == SkeetoSettingsField::Range::Reject && (v < field.lo || v > field.hi)) return;
		v = FieldValue(field, v);
		if (field.normalize) v = field.normalize(v);
		field.set(field.storage, v);
		if (field.onSet) field.onSet();
		return;
	}
}
