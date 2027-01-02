#include "platform/skeeto_inline_edit_state.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include <algorithm>
#include <cwchar>

namespace skedit {
namespace {
void Fill(int x, int y, int w, int h, COLORREF color, int alpha) {
    if (w <= 0 || h <= 0) return;
    SurfColor(GetRValue(color), GetGValue(color), GetBValue(color), alpha);
    SurfFill(x, y, x + w, y + h);
}

// Keep both ends on UTF-16 boundaries. Measure substrings with the actual
// menu font so proportionally spaced CJK, Latin and digits can share a line.
struct Line {
    unsigned long font;
    wchar_t text[768]{};
    int Width(int first, int end) {
        if (end <= first) return 0;
        const wchar_t save = text[end];
        text[end] = 0;
        const int width = SurfTextWFont(font, text + first);
        text[end] = save;
        return width;
    }
    int Fit(int first, int end, int space, bool suffix) {
        if (Width(first, end) <= space) return suffix ? first : end;
        int lo = first, hi = end;
        while (lo + 1 < hi) {
            const int mid = (lo + hi) / 2;
            if (suffix ? Width(mid, end) > space : Width(first, mid) <= space) lo = mid;
            else hi = mid;
        }
        int pos = suffix ? hi : lo;
        if (IS_LOW_SURROGATE(text[pos])) pos += suffix ? 1 : -1;
        return std::clamp(pos, first, end);
    }
};
}

void Paint(unsigned ticket, int x, int y, int w, int h, unsigned long font, int tall,
           COLORREF ink, COLORREF accent, const wchar_t* placeholder) {
    View view{};
    if (!Snapshot(ticket, view)) return;
    const int edge = (std::max)(1, h / 20), pad = (std::max)(6, h / 3);
    const int tx = x + pad, ty = y + (h - tall) / 2;
    const int budget = w - 2 * pad - edge;
    if (budget <= 0) return;
    Fill(x, y, w, h, RGB(7, 13, 23), 226);
    Fill(x, y, w, h, accent, 15);
    Fill(x, y, w, 1, accent, 62);
    Fill(x, y + h - edge, w, edge, accent, 210);
    Fill(x, y, edge, h - edge, accent, 158);

    Line line{font};
    const int pre = static_cast<int>(wcslen(view.preedit));
    if (pre) {
        wcsncpy_s(line.text, view.text, view.start);
        wcscat_s(line.text, view.preedit);
        wcscat_s(line.text, view.text + view.end);
        view.caret = view.end = view.start + pre;
    } else wcscpy_s(line.text, view.text);
    const bool empty = !*line.text;
    if (empty && placeholder) wcsncpy_s(line.text, placeholder, _TRUNCATE);
    const int length = static_cast<int>(wcslen(line.text));
    const int left = line.Fit(0, view.caret, budget, true);
    const int right = line.Fit(left, length, budget, false);
    const int caret = tx + line.Width(left, view.caret);
    if (view.start != view.end) {
        const int a = tx + line.Width(left, (std::min)(right, view.start));
        const int b = tx + line.Width(left, (std::min)(right, view.end));
        if (pre) Fill(a, ty + tall, b - a, edge, accent, 255);
        else Fill(a, ty - 1, b - a, tall + 2, accent, 95);
    }
    line.text[right] = 0;
    SurfTextAt(font, tx + (empty ? edge * 2 : 0), ty,
               empty ? RGB(157, 173, 191) : ink, line.text + left);
    if ((pre || view.start == view.end) && (GetTickCount() % 1000 < 620 || pre))
        Fill(caret, ty, edge, tall, accent, 255);
    Position(ticket, caret, y + h);
}
}
