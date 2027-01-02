"""Share the production action state with isolated menu and Paint replays."""
from test_support.harness import locate


def notice_state(*, services=False):
    source = locate("skeeto_mainui_dispatch.cpp").read_text(encoding="utf-8-sig")
    end = "static MainUiHitList s_homeHits" if services else "void MainUiReportService("
    return ('#include "ui_main/skeeto_mainui_dispatch.h"\n' +
            source[source.index("static MainUiNotice s_notice"):source.index(end)])
