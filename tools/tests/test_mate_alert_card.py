"""Exercise the production three-slice geometry and text fit."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory
from test_support.harness import CORE, CPP17, compile_cpp, check_fixture, write_cpp

source = r"""
#include "hud/team/skeeto_mate_alert_card.h"
#include <cassert>
#include <cwchar>
int main(){
 using namespace mate_card;
 const auto shortName=Measure(73,100,10,650);
 const auto longName=Measure(73,260,10,650);
 assert(shortName.width+160==longName.width);
 assert(shortName.left==79 && shortName.right==28);
 assert(shortName.left==longName.left && shortName.right==longName.right);
 const auto giant=Measure(73,800,10,240);
 assert(giant.width==240 && giant.textWidth==113);
 assert(giant.width>giant.left+giant.right);
 assert(Measure(73,100,10,120).width==0); // Cannot fit even a narrow text band.
 assert(Measure(146,100,20,650).left==158);
 auto measure=[](const wchar_t* s){return int(wcslen(s))*10;};
 wchar_t fit[12]=L"AB\U0001F600C";
 FitText(fit,30,measure);
 assert(wcscmp(fit,L"AB\u2026")==0); // Do not slice a surrogate pair.
 wchar_t shortText[8]=L"AB";
 FitText(shortText,30,measure);
 assert(wcscmp(shortText,L"AB")==0);
}
"""
with TemporaryDirectory(prefix="skeeto-mate-card-") as tmp:
    root = Path(tmp)
    exe = root / "mate_card.exe"
    compile_cpp([write_cpp(root / "fixture.cpp", source)], exe, flags=CPP17, includes=[CORE])
    check_fixture(exe)
