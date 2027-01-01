#pragma once

namespace spread_sight {
struct Sample {
    float error, scatterYaw, fov;
    int radius(int width, int mode) const {
        const float full = width * (error + scatterYaw) * (1.f / fov);
        if (mode == 0) return int(full);
        const int gap = int(full * .4f);
        return gap < 2 ? 2 : gap;
    }
};
bool ReadLocalGun(Sample& sample);
}
