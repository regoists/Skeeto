#pragma once

// The scan list can be the first and only consumer of the classic icons.
// Index the immutable RLE stream once instead of expanding 35 sprites to get
// one. Runs can straddle sprite boundaries, including the transparent padding.
namespace classic_hud_artwork {
struct SpriteStart { unsigned byte, skip; };

static bool IndexSprites(SpriteStart (&index)[Count]) {
    static_assert(PackedSize % 6 == 0);
    constexpr unsigned tile = Stride / 4;
    unsigned at = 0, next = 0;
    for (unsigned i = 0; i < PackedSize; i += 6) {
        const unsigned n = packed[i] | (unsigned(packed[i + 1]) << 8);
        if (!n || n > Count * tile - at) return false;
        while (next < Count && next * tile < at + n) {
            index[next] = {i, next * tile - at};
            ++next;
        }
        at += n;
    }
    return at == Count * tile;
}

// Paint-thread scratch. The caller resizes/uploads the result before the next
// request. A cache hit never reaches the decoder.
static const unsigned char* ScanSprite(unsigned label) {
    static SpriteStart index[Count]{};
    static bool indexed, valid;
    static unsigned char rgba[Stride];
    if (!indexed) {
        valid = IndexSprites(index);
        indexed = true;
    }
    if (!valid || label >= Count) return nullptr;
    auto start = index[label];
    unsigned at = 0;
    while (at < Stride) {
        const auto* run = packed + start.byte;
        unsigned n = (run[0] | (unsigned(run[1]) << 8)) - start.skip;
        if (n > (Stride - at) / 4) n = (Stride - at) / 4;
        for (unsigned i = 0; i < n; ++i, at += 4) memcpy(rgba + at, run + 2, 4);
        start.byte += 6;
        start.skip = 0;
    }
    return rgba;
}
}
