#pragma once

// Loading an existing file restores only the saved fields. Even defaultDone=0
// must not queue a bind over the player's custom key on a later launch.
struct MenuBracketBinding {
	bool defaultDone = false;
	bool force = true;

	void QueueDefault();
	void ToggleForce();
	void PumpOnPaint() { if (pending) ApplyDefault(); }

private:
	bool pending = false;
	void ApplyDefault();
};

extern MenuBracketBinding g_menuBinding;
