#pragma once
#include "platform/skeeto_inline_edit.h"

namespace skedit {
struct View {
    wchar_t text[384], preedit[384];
    int start, end, caret;
};
bool Snapshot(unsigned ticket, View& view);
void Position(unsigned ticket, int x, int y);
}
