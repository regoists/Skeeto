#pragma once
// Navigation owns the current map's BSP metadata: identity, file reader, parser,
// result and cancellation. Route goals, minimap items and the supply radar only
// read the result. Included by skeeto_navigation.cpp after filesystem and Blob;
// game/Paint thread only.
#include "navigation/skeeto_navigation/supply_radar/radar_abi.h"
#include "navigation/skeeto_navigation/performance.h"
namespace supplyradar {
// The parser types keep their radar namespace; its state does not live there.
#include "navigation/skeeto_navigation/supply_radar/items.h"
#include "navigation/skeeto_navigation/supply_radar/map_supply.h"
#include "navigation/skeeto_navigation/supply_radar/map_supply_parser.h"
}

namespace mapmeta {
// What consumers need. Supplies and RouteGoals decide which lumps are read.
enum Mode : int { Supplies = 1, SafehouseTarget = 2, RouteGoals = 4 };

static supplyradar::map_supply::Map data;
static supplyradar::map_supply::Parser parser;
static Blob bytes;
static void* file;
static unsigned readBytes, entityBytes, modelOffset, modelBytes;
static char identity[240];
// requested: the last wish of the consumers. covered: what the loaded data includes.
static int requested = -1, covered = -1;

static void Cancel() {
    parser.Cancel();
    if (file && filesystem) VCall<void(__thiscall*)(void*, void*)>(filesystem, 3)(filesystem, file);
    file = nullptr;
    bytes.Clear();
    readBytes = 0;
    data.Clear();
}

static void Release() {
    Cancel();
    identity[0] = 0;
    requested = covered = -1;
}

static void Open(const char* name) {
    Release();
    if (!skmem::CopyCStr(identity, sizeof identity, name)) { identity[0] = 0; return; }
    for (unsigned i = 0; identity[i]; ++i) {
        if (identity[i] == '\\') identity[i] = '/';
        if (identity[i] == ':' || (identity[i] == '.' && identity[i + 1] == '.')) { identity[0] = 0; return; }
    }
}

static void OpenFile(const char* path) {
    using supplyradar::map_supply::MaxBytes;
    if (!filesystem || !MethodOK(filesystem, 4) || !MethodOK(filesystem, 5)) return;
    auto handle = VCall<void*(__thiscall*)(void*, const char*, const char*, const char*)>(filesystem, 2)(filesystem, path, "rb", "GAME");
    if (!handle) return;
    const unsigned size = VCall<unsigned(__thiscall*)(void*, void*)>(filesystem, 7)(filesystem, handle);
    unsigned char header[1036]{};
    const int got = VCall<int(__thiscall*)(void*, void*, int, void*)>(filesystem, 0)(filesystem, header, sizeof header, handle);
    bool valid = size >= sizeof header && got == sizeof header && *(unsigned*)header == 0x50534256u
        && (*(unsigned*)(header + 4) == 20 || *(unsigned*)(header + 4) == 21);
    int offset = *(int*)(header + 8), length = *(int*)(header + 12);
    const bool reordered = offset < int(sizeof header);
    if (reordered) { offset = *(int*)(header + 12); length = *(int*)(header + 16); }
    valid = valid && offset >= int(sizeof header) && length > 0 && unsigned(length) <= MaxBytes
        && unsigned(offset) <= size && unsigned(length) <= size - unsigned(offset) && !*(unsigned*)(header + 20);
    // LUMP_MODELS (14). Read only for route consumers, using the same
    // bounded file slices as the entity lump. Compressed models are optional.
    entityBytes = unsigned(length);
    modelBytes = 0;
    if (valid && (covered & RouteGoals)) {
        const unsigned char* lump = header + 8 + 14 * 16;
        const unsigned start = *(const unsigned*)(lump + (reordered ? 4 : 0));
        const unsigned count = *(const unsigned*)(lump + (reordered ? 8 : 4));
        if (start >= sizeof header && start <= size && count <= size - start && count <= 4096 * 48
            && !(count % 48) && !*(const unsigned*)(lump + 12)) {
            modelOffset = start;
            modelBytes = count;
        }
    }
    if (valid && bytes.Allocate(entityBytes + modelBytes)) {
        VCall<void(__thiscall*)(void*, void*, int, int)>(filesystem, 4)(filesystem, handle, offset, 0);
        if (VCall<unsigned(__thiscall*)(void*, void*)>(filesystem, 5)(filesystem, handle) == unsigned(offset)) {
            file = handle;
            readBytes = 0;
            return;
        }
    }
    VCall<void(__thiscall*)(void*, void*)>(filesystem, 3)(filesystem, handle);
    bytes.Clear();
}

// Returns true when the consumers' wish changed, so views built on the old one
// should be rebuilt. A narrower wish keeps what is loaded.
static bool Request(int mode) {
    if (mode == requested) return false;
    requested = mode;
    if (covered > 0 && mode && !(mode & ~covered & (Supplies | RouteGoals))) return true;
    covered = mode;
    Cancel();
    if (!mode || !identity[0]) return true;
    char path[256];
    const unsigned n = TextLength(identity);
    unsigned at = 0;
    if (!(n > 5 && identity[0] == 'm' && identity[1] == 'a' && identity[2] == 'p' && identity[3] == 's' && identity[4] == '/')) {
        CopyText(path, sizeof path, "maps/");
        at = 5;
    }
    unsigned length = n;
    if (n >= 4 && Same(identity + n - 4, ".bsp")) length -= 4;
    if (at + length + 5 >= sizeof path) return true;
    for (unsigned i = 0; i < length; ++i) path[at++] = identity[i];
    CopyText(path + at, sizeof(path) - at, ".bsp");
    OpenFile(path);
    return true;
}

// One bounded slice of reading or parsing. Returns true when the parse finishes.
static bool Step() {
    if (!file && !parser.Active()) return false;
    if (file) {
        if (readBytes == entityBytes) {
            VCall<void(__thiscall*)(void*, void*, int, int)>(filesystem, 4)(filesystem, file, int(modelOffset), 0);
            if (VCall<unsigned(__thiscall*)(void*, void*)>(filesystem, 5)(filesystem, file) != modelOffset) modelBytes = 0;
        }
        unsigned size = (readBytes < entityBytes ? entityBytes : entityBytes + modelBytes) - readBytes;
        if (size > 64 * 1024) size = 64 * 1024;
        if (size) {
            const int got = VCall<int(__thiscall*)(void*, void*, int, void*)>(filesystem, 0)(filesystem, bytes.data + readBytes, int(size), file);
            if (got <= 0 || unsigned(got) > size) {
                if (readBytes < entityBytes) { Cancel(); return false; }
                modelBytes = 0;
            } else readBytes += unsigned(got);
            if (readBytes < entityBytes + modelBytes) return false;
        }
        VCall<void(__thiscall*)(void*, void*)>(filesystem, 3)(filesystem, file);
        file = nullptr;
        if (!parser.Begin(data, bytes.data, entityBytes, (covered & Supplies) != 0, bytes.data + entityBytes, modelBytes)) {
            Cancel();
            return false;
        }
    }
    if (!parser.Step()) return false;
    if (data.loaded) data.checkpoint.Resolve(identity);
    parser.Cancel();
    bytes.Clear();
    return true;
}

// Route guidance reads checkpoint hints only from a finished parse.
static const supplyradar::safehouse_target::Map* Checkpoint() {
    return data.loaded && !parser.Active() ? &data.checkpoint : nullptr;
}
}
