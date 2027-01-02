"""Offline interaction fixture. Count eligibility probes, not frame time."""
from pathlib import Path
import subprocess
import tempfile

def test_interactions():
    core = Path(__file__).resolve().parents[2] / "src/skeeto/core"
    src = (core / "ui_main/skeeto_mainui_dispatch.cpp").read_text(encoding="utf-8")
    code = src[src.index("int MainUiFocusStep(int dir) {"):src.index("bool MainUiMouse(int*")]
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder) / "buttons.cpp"
        path.write_text("""
#include <cassert>
#include <cstdio>
#include "ui_main/skeeto_mainui_hits.h"
static MainUiHitList s_homeHits;
int g_mainUiFocus=2, probes=0;
bool MainUiActionAllowed(int action,bool){++probes;return action!=3;}
""" + code + """
int main(){
    s_homeHits.Add(0,0,10,10,1);
    s_homeHits.Add(0,0,10,10,2);
    s_homeHits.Add(0,0,10,10,3);
    s_homeHits.Add(12,0,15,10,4);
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
    s_homeHits.Clear();
    assert(MainUiFocusStep(0)==-1 && MainUiHit(0,0)==-1);
    for(int i=0; i<kMainUiHitMax; ++i)
        assert(s_homeHits.Add(i,0,i+1,10,100+i));
    assert(!s_homeHits.Add(0,0,1,1,9999));
    assert(s_homeHits.count==kMainUiHitMax && MainUiHit(0,0)==100);
    g_mainUiFocus=100;
    assert(MainUiFocusStep(-1)==99+kMainUiHitMax);
    assert(MainUiHit(kMainUiHitMax-1,9)==99+kMainUiHitMax);
    s_homeHits.Clear();
    s_homeHits.Add(2,3,10,12,20);
    s_homeHits.Add(2,3,242,12,20);
    s_homeHits.Add(2,3,242,12,21);
    double time=-1; float value=-1;
    assert(!s_homeHits.SliderFraction(20,50,time) && time==-1);
    assert(!s_homeHits.SliderFraction(22,50,value) && value==-1);
    for(int x=-12; x<=266; ++x){
        assert(s_homeHits.SliderFraction(21,x,time));
        assert(s_homeHits.SliderFraction(21,x,value));
        assert(time==(x<12?0.:x>232?1.:double(x-12)/220));
        assert(value==(x<12?0.f:x>232?1.f:float(x-12)/220));
    }
}
""", encoding="utf-8")
        exe = path.with_suffix(".exe")
        subprocess.run(["g++", "-std=c++17", "-I", str(core), str(path), "-o", str(exe)], check=True)
        subprocess.run([str(exe)], check=True)

if __name__ == "__main__":
    test_interactions()
