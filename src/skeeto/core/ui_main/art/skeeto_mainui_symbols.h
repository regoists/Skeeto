#pragma once

namespace Gdiplus { class Graphics; }

namespace skmainart {
// Use the layout action and slot ID. For native flyout rows 300+i, pass
// the flyout number as id. Index 0 leaves the label unadorned.
int Symbol(int action, int id);
void DrawSymbol(Gdiplus::Graphics& g, int index);
}
