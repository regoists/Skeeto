"""Offline interaction fixture. Count eligibility probes, not frame time."""
from pathlib import Path
import subprocess
import tempfile

def test_interactions():
    src = (Path(__file__).resolve().parents[2] / "src/skeeto/core/ui_main/skeeto_mainui_dispatch.cpp").read_text(encoding="utf-8")
    code = src[src.index("int MainUiFocusStep(int dir) {"):src.index("bool MainUiMouse(int*")]
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder) / "buttons.cpp"
        path.write_text("""
#include <cassert>
#include <cstdio>
constexpr int kMainUiHitMax=512;
struct Button {int x0,y0,x1,y1,action;};
Button g_mainUiButtons[]={{0,0,10,10,1},{0,0,10,10,2},{0,0,10,10,3},{12,0,15,10,4}};
int g_mainUiButtonCount=4,g_mainUiFocus=2, probes=0;
bool MainUiActionAllowed(int action,bool){++probes;return action!=3;}
""" + code + """
int main(){
    assert(MainUiHit(0,0)==2);
    assert(MainUiHit(10,0)==-1);
    assert(MainUiHit(14,9)==4);
    assert(MainUiFocusStep(1)==4 && MainUiFocusStep(-1)==1);
    probes=0;
    assert(MainUiHit(-1,0)==-1);
    int miss=probes;
    probes=0;
    assert(MainUiFocusStep(0)==2);
    printf("miss probes=%d focus probes=%d\\n",miss,probes);
    assert(!miss && probes==2);
    g_mainUiFocus=4;
    assert(MainUiFocusStep(1)==1);
    g_mainUiButtonCount=0;
    assert(MainUiFocusStep(0)==-1);
}
""", encoding="utf-8")
        exe = path.with_suffix(".exe")
        subprocess.run(["g++", "-std=c++17", str(path), "-o", str(exe)], check=True)
        subprocess.run([str(exe)], check=True)

if __name__ == "__main__":
    test_interactions()
