#pragma once
#include <emmintrin.h>

// Convert a complete GDI+ BGRA sheet to Surface RGBA in place. All menu
// sheets have power-of-two row widths, so there are no trailing pixels.
inline void AtlasBgraToRgba(unsigned char* pixels, int count) {
    const auto lowByte = _mm_set1_epi32(0xff);
    for (int i=0; i<count; i+=4) {
        auto* block = reinterpret_cast<__m128i*>(pixels+4*i);
        const auto bgra = _mm_loadu_si128(block);
        const auto delta = _mm_and_si128(_mm_xor_si128(bgra,_mm_srli_epi32(bgra,16)),lowByte);
        _mm_storeu_si128(block,_mm_xor_si128(bgra,_mm_or_si128(delta,_mm_slli_epi32(delta,16))));
    }
}
