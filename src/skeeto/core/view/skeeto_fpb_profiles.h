#pragma once
#include "view/skeeto_fpb.h"
#include "view/skeeto_fpb_controls.h"

namespace skeeto_fpb {

// The library survives map changes, while each recognized Studio model is session-bound.
class ProfileLibrary {
public:
	bool Load();
	ProfileResult Edit(ProfileEdit edit, const StudioInfo& model, Settings& settings);

	const ModelProfile* Find(const char* model, uint32_t checksum) const {
		return FindProfile(profiles_, model, checksum);
	}

private:
	ProfileStore profiles_{};
	bool loaded_ = false;
};

} // namespace skeeto_fpb
