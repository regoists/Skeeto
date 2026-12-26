#pragma once

namespace Gdiplus { class Graphics; }

namespace skmainart {
// Transparent 560 x 96 stamp. The caller owns the atlas and its transform.
void Masthead(Gdiplus::Graphics& g, int theme);
}
