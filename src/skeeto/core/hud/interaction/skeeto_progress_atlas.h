#pragma once
#include "hud/suites/common/skeeto_suite_progress_art.h"

namespace interaction_hud {
using hud_suite::Region;
using hud_suite::progress::Layout;
struct Strip {
	Region ground, fill, marker, digits[10], seconds;
	float scale;
	int px(int units) const { return int(units*scale+.5f); }
};
struct Sheet {
	int id, w, h;
	const hud_suite::progress::Art* art;
	Strip strips[5];
};
// One size for the local reading, five native sizes together for the whole
// roster. Moving the camera never regenerates a texture.
const Sheet* ProgressSheet(HudSuite suite,bool overhead,float scale);
}
