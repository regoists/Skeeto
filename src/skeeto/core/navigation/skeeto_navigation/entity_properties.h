#pragma once
#include "navigation/skeeto_navigation/sdk.h"
#include <cstring>

namespace minimap {
// Shared by minimap player, item and enemy reads during one map. Property
// names are string literals. A reset discards hits and misses together.
class EntityProperties {
public:
    void Reset() { count_ = 0; }

    int Offset(nav::ClientClass* cls, const char* name) {
        if (!Readable(cls, sizeof *cls)) return -1;
        for (int i = 0; i < count_; ++i) {
            const Property& entry = entries_[i];
            if (entry.table == cls->table && Same(entry.name, name)) return entry.offset;
        }
        const int offset = FindOffset(cls->table, name, 0);
        if (count_ < Capacity) entries_[count_++] = {cls->table, name, offset};
        return offset;
    }

    template <class T>
    bool Read(void* entity, nav::ClientClass* cls, const char* name, T& value) {
        const int offset = Offset(cls, name);
        if (!entity || offset < 0 || unsigned(offset) > 65536 - sizeof(T)) return false;
        const auto* address = static_cast<const char*>(entity) + offset;
        if (!Readable(address, sizeof(T))) return false;
        std::memcpy(&value, address, sizeof value);
        return true;
    }

private:
    struct Property {
        nav::RecvTable* table;
        const char* name;
        int offset;
    };
    static constexpr int Capacity = 512;
    Property entries_[Capacity]{};
    int count_ = 0;

    static bool NameMatches(const char* actual, const char* wanted) {
        for (unsigned i = 0; i < 160; ++i) {
            if (!Readable(actual + i, 1) || actual[i] != wanted[i]) return false;
            if (!wanted[i]) return true;
        }
        return false;
    }

    static int FindOffset(nav::RecvTable* table, const char* name, int depth) {
        if (!Readable(table, sizeof *table) || depth > 16 || table->count <= 0 || table->count > 4096
            || !Readable(table->props, table->count * sizeof(nav::RecvProp)))
            return -1;
        // Direct fields take precedence over the same name in a child table.
        for (int i = 0; i < table->count; ++i) {
            const auto& field = table->props[i];
            if (field.name && NameMatches(field.name, name)) return field.offset;
        }
        for (int i = 0; i < table->count; ++i) {
            const auto& field = table->props[i];
            if (field.type != 6 || !field.table) continue;
            const int child = FindOffset(field.table, name, depth + 1);
            if (child >= 0 && field.offset >= 0 && field.offset < 65536 - child) return field.offset + child;
        }
        return -1;
    }
};
} // namespace minimap
