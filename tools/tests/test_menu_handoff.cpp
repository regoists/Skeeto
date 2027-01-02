#include "test_support/menu_handoff_fixture.h"

static void CharacterCommand() {
    g_run=true;
    g_menuVisible=false;
    g_menuParked=false;
    depth=2;
    g_menuCmdStamp=997; g_menuIgnoreOpenUntil=now+50; g_menuBracketPendingAt=998;
    const int before=cancels;
    LocalPlayQueueCharacter(8); // Disabled at enqueue.
    assert(g_charCommandPending==-1);
    for (int gate=0;gate<3;++gate) {
        g_optLocalCharChange=true;
        LocalPlayQueueCharacter(8);
        g_optLocalCharChange=gate!=0; host=gate!=1; inGame=gate!=2;
        LocalPlayPumpCharacterCommand();
        assert(g_charCommandPending==-1 && !g_menuVisible && depth==2 && !sounds);
    }
    host=inGame=true;
    LocalPlayQueueCharacter(7); LocalPlayPumpCharacterCommand();
    assert(changes==1 && !g_menuVisible && !sounds);
    for (bool parked : {false,true}) {
        depth=2; g_menuParked=parked;
        LocalPlayQueueCharacter(8);
        LocalPlayPumpCharacterCommand();
        LocalPlayPumpCharacterCommand();
        assert(g_menuVisible && g_menuParked==parked && sounds==1+int(parked));
        assert(!depth && changes==1 && cancels==before);
        assert(g_menuCmdStamp==997 && g_menuIgnoreOpenUntil==now+50 && g_menuBracketPendingAt==998);
    }
}

static void RestoreHome() {
    g_menuParked=false; g_menuHoldReset=false; g_mainUiMenuContext=false;
    g_mainUiInputReady=true; g_mainUiOwned=true; depth=2;
    g_mainUiPanel=7; g_mainUiFlyout=9; MainUiReportAction(MainUiOperation::ProfileImport, true);
    MainUiRestore();
    assert(g_mainUiPanel==0 && g_mainUiFlyout==-1 && g_mainUiNotice==0);
    assert(!g_menuParked && !g_menuHoldReset && !parkLogs);
    g_mainUiMenuContext=true; g_menuVisible=false;
    g_mainUiPanel=7; g_mainUiFlyout=9; MainUiReportAction(MainUiOperation::ProfileImport, true);
    MainUiRestore();
    assert(g_mainUiPanel==7 && g_mainUiFlyout==9 && g_mainUiNotice==4);
    assert(!g_menuParked && !g_menuHoldReset && !parkLogs);
    g_menuVisible=true;
    MainUiRestore();
    assert(g_menuVisible && g_menuParked && g_menuHoldReset && depth==2 && parkLogs==1);
    g_menuHoldReset=false;
    MainUiRestore();
    assert(g_menuVisible && g_menuParked && g_menuHoldReset && parkLogs==1 && restores==4);
    assert(captureStops==4 && reseeds==1);
}

static void PickerFocus() {
    g_menuPage=kMenuPageFeedbackPicker;
    g_feedbackPickerGeneration=1;
    sktext::Start();
    const auto first = sktext::Reserve();
    assert(first);
    g_feedbackPickerText=first;
    assert(!sktext::TryOpenDialog(first+1));
    profileDialog.window=foreground=&dialog;
    FeedbackPickerPump();
    assert(g_menuParked && reads==1); // Stale dialog.
    assert(sktext::TryOpenDialog(first)); foreground=&other;
    FeedbackPickerPump();
    assert(g_menuParked && reads==2); // Unrelated application.
    foreground=&dialog; assert(sktext::Release(first));
    FeedbackPickerPump();
    assert(g_menuParked && reads==3); // Window outlives its cancelled ticket.
    assert(!sktext::Reserve());
    sktext::DialogClosed();
    const auto second = sktext::Reserve();
    assert(second && second!=first);
    g_feedbackPickerText=second;
    assert(sktext::TryOpenDialog(second));
    FeedbackPickerPump();
    assert(!g_menuParked && g_feedbackPickerText==second && reads==4);
    g_menuParked=true; result=MainUiTextResult::Accepted;
    FeedbackPickerPump();
    assert(!g_menuParked && !g_feedbackPickerText && !wcscmp(g_feedbackPickerQuery,L"role"));
    assert(collects==1 && reads==5);
    g_menuParked=true; g_menuPage=kMenuPageRoot;
    sktext::DialogClosed();
    const auto third = sktext::Reserve();
    assert(third && third!=second);
    g_feedbackPickerText=third;
    assert(sktext::TryOpenDialog(third));
    FeedbackPickerPump();
    assert(g_menuParked && !g_feedbackPickerText && !sktext::Owns(third) && reads==5);
    sktext::DialogClosed();
    sktext::Stop();
}

int main() {
    // Release/acquire steps serialize all ordinary fixture state. Never induce a C++ race.
    std::atomic_int turn{0};
    int foreignWrites=0;
    std::thread worker([&] {
        tid=2;
        for (int i=1;i<=7;i+=2) {
            while (turn.load()!=i) std::this_thread::yield();
            const bool parked=g_menuParked, visible=g_menuVisible;
            const int before=cancels;
            MenuWatchFocus(&game);
            if (parked!=g_menuParked || visible!=g_menuVisible || before!=cancels) ++foreignWrites;
            turn.store(i+1);
        }
    });
    auto sample = [&](int step) {
        turn.store(step);
        while (turn.load()!=step+1) std::this_thread::yield();
    };
    // A focus sample before the first Paint cannot acquire menu ownership.
    foreground=nullptr; MenuWatchFocus(&game);
    assert(!g_menuParked && !moves && !closes);
    foreground=&game; g_paintTid=tid;
    MenuTick();
    right=true; MenuTick(); assert(moves==1);
    // A focus loss and regain between Paints must suppress a held arrow too.
    foreground=nullptr; sample(1); foreground=&game; now+=400; MenuTick();
    assert(!g_menuParked && moves==1);
    foreground=nullptr; sample(3); MenuTick(); assert(g_menuParked);
    now+=400; foreground=&game; MenuTick();
    assert(!g_menuParked && moves==1); // no accumulated repeat
    right=false; MenuTick(); right=true; MenuTick(); assert(moves==2);
    g_paintInGame=false; g_mainUiMenuContext=true;
    MenuTick(); assert(g_menuVisible && g_menuParked);
    g_mainUiInputReady=true; MenuTick(); assert(!g_menuParked);
    g_mainUiMenuContext=false; sample(5); MenuTick();
    assert(!g_menuVisible && !g_menuParked && closes==1 && g_menuPage==kMenuPageRoot);
    now+=500; g_paintInGame=true; g_menuVisible=true; g_menuPage=2;
    MenuTick(); assert(g_menuVisible && moves==2);
    g_run=false; sample(7); worker.join(); // no further frame
    assert(!foreignWrites);
    CharacterCommand();
    RestoreHome();
    PickerFocus();
}
