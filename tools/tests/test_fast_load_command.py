"""Exercise named commands and legacy masks against the production settings loader."""
import test_fast_load as native
from skeeto_core_paths import locate
from test_support.harness import block

pump = locate("skeeto_fastload_game_pump.cpp").read_text(encoding="utf-8")
commands = locate("skeeto_skcmd_background.cpp").read_text(encoding="utf-8")
table = pump[pump.index("struct FastLoadOption {"):pump.index("static std::atomic_bool g_fastLoadReport")]
inbox = pump[pump.index("\tconst unsigned reportFields"):pump.index("\tconst bool wantTransition=")]
report = "\tif (reportFields) PrintFastLoadOptions(reportFields);"
assert report in pump
requests = "\n".join(block(pump, pattern) for pattern in (
    r"^static void FastLoadPumpIfOwner\(", r"^void FastLoadSetCommand\(",
    r"^bool FastLoadOptionCommand\(",
))

native.FIXTURE = r'''
#define NOMINMAX
#define _CRT_SECURE_NO_WARNINGS
#include "clientux/loading/skeeto_fastload_game_pump.h"
#include "bus/commands/skeeto_skcmd_helpers.h"
#include "settings/skeeto_settings_registry.cpp"
#include "settings/skeeto_settings_fields.cpp"
#include "test_support/settings_capture.h"
#include "settings/skeeto_fast_load_settings.cpp"
// Registry behaviour for one owner: field rows first, then its custom parser.
static void FastLoadSaveSettings(FILE* f) { WriteSettingFieldsForFixture(f, kFastLoadFields, static_cast<int>(sizeof(kFastLoadFields) / sizeof(kFastLoadFields[0]))); }
static void FastLoadResetSettings() { SkeetoSettingsFieldsReset(kFastLoadFields, static_cast<int>(sizeof(kFastLoadFields) / sizeof(kFastLoadFields[0]))); FastLoadSettingsReset(); }
static bool FastLoadLoadSetting(const char* line) {
    const char* eq = strchr(line, '=');
    char key[64]{};
    if (!eq || eq <= line || static_cast<size_t>(eq - line) >= sizeof(key)) return false;
    memcpy(key, line, eq - line);
    bool known = !strcmp(key, "fast_load_master") || !strcmp(key, "fast_load_async");
    for (const SkeetoSettingsField& field : kFastLoadFields)
        if (field.key && !strcmp(field.key, key)) known = true;
    SkeetoSettingsFieldsLoad(kFastLoadFields, static_cast<int>(sizeof(kFastLoadFields) / sizeof(kFastLoadFields[0])), key, eq + 1, false);
    FastLoadCustomLoad(key, eq + 1);
    return known;
}
#include <Windows.h>
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <initializer_list>
#include <string>

static std::string output;
void ConEcho(const char* line){output+=line;output+='\n';}
static std::initializer_list<const char*> args;
int CmdArgC(const int*) { return static_cast<int>(args.size()); }
const char* CmdArg(const int* cmd, int i) { return i>=0 && i<CmdArgC(cmd) ? args.begin()[i] : ""; }
namespace skload {
static unsigned g_requestedMode=0;
static DWORD g_ownerThread=GetCurrentThreadId();
static bool g_inside=false;
}
''' + table + '''
void FastLoadGamePump() {
''' + inbox + report + '''
}
''' + requests + "\n" + block(commands, r"^void SkCmd_FastLoad\(") + r'''
static void Run(std::initializer_list<const char*> words){
    args=words;
    output.clear();
    SkCmd_FastLoad(nullptr);
}
static void Check(bool ok,const char* message){
    if (!ok){std::fprintf(stderr,"FAIL %s\n",message);std::exit(1);}
}
static std::string Saved(){
    FILE* file=nullptr;
    Check(tmpfile_s(&file)==0,"open round trip fixture");
    FastLoadSaveSettings(file);
    std::rewind(file);
    std::string result;
    char line[96];
    while(std::fgets(line,sizeof(line),file))result+=line;
    std::fclose(file);
    return result;
}
int main(){
    FastLoadResetSettings();
    for(const char* line:{"fast_load_master=1","fast_load_repeat_path=1","fast_load_async_mesh=1",
        "fast_load_async_collide=0","fast_load_async_anims=1","fast_load_background_wait=1",
        "fast_load_local_transition_wait=1","fast_load_measure=1","fast_load_chat_time=0",
        "fast_load_map_packs=1","fast_load_less_texture_warmup=1"})
        Check(FastLoadLoadSetting(line),"load 2.2.27 settings");
    Check(g_fastLoadSettings.enabled && g_fastLoadSettings.pathReuse && g_fastLoadSettings.asyncMesh
        && !g_fastLoadSettings.asyncCollide && g_fastLoadSettings.asyncAnims && g_fastLoadSettings.wait
        && g_fastLoadSettings.localTransition && g_fastLoadSettings.diag && !g_fastLoadSettings.chatTime
        && g_fastLoadSettings.mapPacks && g_fastLoadSettings.lessTextureWarmup
        && !g_fastLoadSettings.readAhead,"load old values and keep missing-key defaults");
    const auto before=Saved();
    Run({"skeeto_fast_load"});
    for(const auto& option:kFastLoadOptions)
        Check(output.find(std::string(option.name)+" = ")!=std::string::npos,"list every name");
    Check(output.find("async_collide = off (mask bit 8)")!=std::string::npos && Saved()==before,"list configured state without edits");
    Run({"skeeto_fast_load","read_ahead"});
    Check(output=="read_ahead = off (mask bit 524288)\n" && Saved()==before,"read a single setting");
    Run({"skeeto_fast_load","read_ahead","on"});
    auto expected=before;
    expected.at(expected.find("fast_load_read_ahead=0")+std::strlen("fast_load_read_ahead="))='1';
    Check(Saved()==expected && output=="read_ahead = on (mask bit 524288)\n","change only the requested setting immediately");
    Run({"skeeto_fast_load","read_ahead","off"});
    Check(Saved()==before,"turn named option back off");
    Run({"skeeto_fast_load","read_ahead","maybe"});
    Check(output.compare(0,6,"Usage:")==0 && Saved()==before,"invalid value leaves settings intact");
    Run({"skeeto_fast_load","unknown","on"});
    Check(output.compare(0,6,"Usage:")==0 && Saved()==before,"unknown name leaves settings intact");
    for(const auto* invalid:{"","-1","1048576","123junk","42 ","99999999999999999999"}){
        Run({"skeeto_fast_load",invalid});
        Check(output.compare(0,6,"Usage:")==0 && Saved()==before,"reject malformed and out-of-range masks");
    }
    Run({"skeeto_fast_load","1048575"});
    for(const auto& option:kFastLoadOptions)
        if(option.legacyBit)Check(g_fastLoadSettings.*option.field,"legacy max mask enables all legacy settings");
    Check(skload::g_requestedMode==~0u && g_fastLoadSettings.diag && !g_fastLoadSettings.chatTime,
        "legacy mask still retries configuration and preserves probe and chat values");
    skload::g_inside=true;
    Run({"skeeto_fast_load","9"});
    Run({"skeeto_fast_load","async_mesh","off"});
    Run({"skeeto_fast_load","read_ahead","on"});
    Run({"skeeto_fast_load","async_mesh","on"});
    Run({"skeeto_fast_load","async_mesh","off"});
    Check(g_fastLoadSettings.asyncMesh,"defer writes inside native draw");
    skload::g_inside=false;
    FastLoadGamePump();
    Check(g_fastLoadSettings.enabled && !g_fastLoadSettings.asyncMesh && g_fastLoadSettings.asyncCollide
        && g_fastLoadSettings.readAhead && !g_fastLoadSettings.pathReuse && !g_fastLoadSettings.keepIndex,
        "legacy mask and subsequent named edits retain order when deferred");
    Run({"skeeto_fast_load","0"});
    for(const auto& option:kFastLoadOptions)
        if(option.legacyBit)Check(!(g_fastLoadSettings.*option.field),"legacy zero clears all legacy settings");
    FastLoadResetSettings();
    Check(FastLoadLoadSetting("fast_load_async=0") && !g_fastLoadSettings.asyncMesh
        && !g_fastLoadSettings.asyncCollide && !g_fastLoadSettings.asyncAnims,"read pre-split async key");
    Check(FastLoadLoadSetting("fast_load_async_mesh=1") && FastLoadLoadSetting("fast_load_async=0")
        && g_fastLoadSettings.asyncMesh && !g_fastLoadSettings.asyncCollide,"read split keys with original precedence");
    std::puts("PASS named commands, legacy masks, deferred edits and old settings");
}
'''

if __name__ == "__main__":
    native.main()
