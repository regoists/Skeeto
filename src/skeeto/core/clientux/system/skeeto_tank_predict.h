#pragma once

struct TankPredictSettings {
	bool enabled = false;
	bool timer = true;
	bool facing = true;
	bool range = true;
	bool target = true;
};

extern const TankPredictSettings& g_tankPredict;
enum class TankPredictEdit : unsigned char {
	ToggleMaster, ToggleTimer, ToggleFacing, ToggleRange, ToggleTarget
};
void WorldTankPredictEdit(TankPredictEdit edit);

// One final Paint retires tracked gestures if the world HUD becomes hidden.
bool WorldTankPredictNeedsFrame();
void WorldTankPredictClear();
void WorldTankPredictPaint();
