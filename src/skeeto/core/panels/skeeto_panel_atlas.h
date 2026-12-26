#pragma once
#include "panels/skeeto_panel_draw.h"

// Fixed storage per theme. Small renditions share the texture so changing a
// panel's scale or the number of players never starts a new GDI+ job.
namespace panel_ui::atlas {
struct Tile { int x, y, w, h; };
constexpr int Width = 1024, Height = 256;
constexpr Tile Banner{2,2,640,144}, SmallBanner{2,150,320,72};
constexpr Tile Crest{646,2,96,96}, SmallCrest{646,102,48,48};
constexpr Tile Fleck{748,2,48,48}, SmallFleck{748,54,16,16};
constexpr Tile Slab{646,156,192,96}, Fade{2,228,320,10};
constexpr Tile Cap48{844,156,96,48}, Cap32{948,156,64,32};
constexpr Tile Cap24{844,208,48,24}, Cap12{896,208,24,12};
constexpr Tile Field{326,150,312,102}, Flare{804,2,96,96}, Spark{772,52,24,24};
int Texture(PanelTheme theme, bool quiet);
}
