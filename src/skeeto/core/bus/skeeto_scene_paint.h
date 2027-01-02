#pragma once

namespace render_probe { struct Paint; }
struct SuiteInteraction;

// In-game panel pass, after the original engine Paint and before menu input.
// Interaction and stock avatar demand refer to this same Paint invocation.
void PaintGameScene(render_probe::Paint& renderProbe, const SuiteInteraction& interaction,
	bool playableWorld, bool stockHudAvatars, bool hudOverlayFrame);
