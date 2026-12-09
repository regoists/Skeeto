#pragma once

namespace instrument {
struct Size { int w, h; };
struct Area { int left, top, right, bottom; };
constexpr int Px(int size, int percent) { return size * percent / 100; }

// Reserve a whole readout region, including rounding room at both ends.
constexpr Size Fit(Size s, Area a, int w, int h) {
    const int dw = a.right - a.left, dh = a.bottom - a.top;
    const int rw = ((w + 2) * 100 + dw - 1) / dw;
    const int rh = ((h + 2) * 100 + dh - 1) / dh;
    return {s.w > rw ? s.w : rw, s.h > rh ? s.h : rh};
}
constexpr int CenterX(int x, Size s, Area a, int w) {
    return x + (Px(s.w, a.left) + Px(s.w, a.right) - w) / 2;
}
constexpr int CenterY(int y, Size s, Area a, int h) {
    return y + (Px(s.h, a.top) + Px(s.h, a.bottom) - h) / 2;
}

constexpr Area SpeedDigits{26, 10, 73, 62}, SpeedUnit{76, 10, 92, 62};
constexpr Area TimerDigits{15, 30, 85, 81}, TimerLabel{35, 7, 67, 26};
constexpr Area ClockDigits{19, 17, 93, 60}, ClockDate{14, 66, 89, 85};
}
