#pragma once
#include <Windows.h>

// Each Paint owner keeps its own previous sample. Copy it before polling and
// commit at that owner's input boundary, including the first (seed) frame.
struct UiMenuKeys {
    struct Button {
        bool held=false, pressed=false, released=false;
        void PollAsync(int vk) {
            const bool current=(GetAsyncKeyState(vk)&0x8000)!=0;
            pressed=current&&!held;
            released=!current&&held;
            held=current;
        }
    };
    Button click, up, down, tab, enter, left, right, back;

    void PollAsync(int backKey,bool pointerOnly=false) {
        click.PollAsync(VK_LBUTTON);
        if(pointerOnly) {
            up=down=tab=enter=left=right=back={};
            return;
        }
        up.PollAsync(VK_UP);
        down.PollAsync(VK_DOWN);
        tab.PollAsync(VK_TAB);
        enter.PollAsync(VK_RETURN);
        left.PollAsync(VK_LEFT);
        right.PollAsync(VK_RIGHT);
        back.PollAsync(backKey);
    }
};
