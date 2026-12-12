"""Exercise the local next-chapter predictor and bounded OS cache hint."""
import test_fast_load as native

FIXTURE = r'''
#define NOMINMAX
#include "clientux/loading/skeeto_chapter_read.h"
#include <cassert>
int main(){
    using namespace skchapter;
    Reader r;
    const char* next=R"({"classname" "info_changelevel" "map" "c1m1_hotel" "spawnflags" "2"}
        {"map" "c1m3_mall" "classname" "info_changelevel" "spawnflags" "0"})";
    r.Prepare("c1m2_streets",next,".");
    assert(r.prepared==r.generation.load() && !std::strcmp(r.path,".\\maps\\c1m3_mall.bsp"));
    r.pending=r.prepared;
    r.Cancel();r.Submit();
    assert(!r.jobs && !r.busy);
    r.Prepare("c2m2_fairgrounds",next,".");
    assert(!r.prepared);
    r.Prepare("c1m2_streets",R"({"classname" "info_changelevel" "map" "c1m3_../bad"})",".");
    assert(!r.prepared);
    r.Prepare("c1m2_streets",R"({"classname" "info_changelevel" "map" "c1m3_test"}
        {"classname" "info_changelevel" "map" "c1m3_other"})",".");
    assert(!r.prepared);
    Reader::Job job{&r,nullptr,r.generation.load(),GetTickCount(),"fixture.bsp"};
    assert(!Reader::Read(job));
    FILE* f=nullptr;
    assert(!fopen_s(&f,job.file,"wb"));
    std::fputs("NOT_BSP!",f);std::fclose(f);
    assert(!Reader::Read(job));
    assert(!fopen_s(&f,job.file,"wb"));
    std::fputs("VBSPdata",f);std::fclose(f);
    assert(Reader::Read(job)==8);
    job.start=GetTickCount()-1600;
    assert(!Reader::Read(job));
    job.start=GetTickCount();r.Cancel();
    assert(!Reader::Read(job));
    std::puts("PASS next chapter, exclusions, bounded I/O and cancellation");
}
'''

if __name__ == "__main__":
    native.FIXTURE = FIXTURE
    native.main()
