#pragma once
#include <cwchar>

namespace hud_text {
// Work on the row's bounded display copy. Keep a UTF-16 pair together and
// measure at most log2(length) prefixes even when a name is much too wide.
template<class Width>
void FitText(wchar_t* text, int limit, Width measure) {
	if (measure(text) <= limit) return;
	int lo = 0, hi = static_cast<int>(std::wcslen(text)) - 1, best = -1;
	while (lo <= hi) {
		const int mid = (lo + hi) / 2;
		const int n = mid > 0 && text[mid - 1] >= 0xD800 && text[mid - 1] <= 0xDBFF ? mid - 1 : mid;
		const wchar_t a = text[n], b = text[n + 1];
		text[n] = L'\u2026';
		text[n + 1] = 0;
		const bool fits = measure(text) <= limit;
		text[n] = a;
		text[n + 1] = b;
		if (fits) { best = n; lo = mid + 1; }
		else hi = mid - 1;
	}
	if (best >= 0) text[best] = L'\u2026';
	text[best + 1] = 0;
}
}
