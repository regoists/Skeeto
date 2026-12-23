"""Every supported settings key has one owner, and field tables keep their contract.

The static half reads production sources: keys declared in field tables, literal
keys in save format strings and literal keys matched by custom parsers. Keys
composed at run time (indexed navigation, radar and mark kinds) are not visible
here. Run with --write-keys after adding or retiring a setting.
"""
import _fixture_paths
import re
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import CORE, CPP17, ROOT, block, check_fixture, compile_cpp, write_cpp

KEYS = ROOT / "tools/tests/settings_written_keys.txt"
HOST = "bus/skeeto_client_runtime.cpp"
ROW = re.compile(r'Skeeto(?:Accessor)?Field(?:<[^>\n]*>)?\("(\w+)"[^\n]*')
REGISTRATION = re.compile(r'SkeetoSettingsRegister(?:Fields)?\(\s*\{?\s*"(\w+)"')
STRING = re.compile(r'"((?:[^"\\\n]|\\.)*)"')
WRITTEN = re.compile(r'(?:^|\\n)([a-z][a-z0-9_]*)=%')
MATCHED = (
    re.compile(r'\b_?str(?:i)?cmp\(\s*key\s*,\s*"([a-z][a-z0-9_]*)"'),
    re.compile(r'\bsscanf\(\s*line\s*,\s*"([a-z][a-z0-9_]*)=%'),
)


def calls(source: str, name: str):
    """Argument text of each call, skipping over string literals."""
    for start in re.finditer(rf"\b{name}\(", source):
        depth, index = 1, start.end()
        while depth and index < len(source):
            literal = STRING.match(source, index)
            if literal:
                index = literal.end()
                continue
            depth += {"(": 1, ")": -1}.get(source[index], 0)
            index += 1
        yield source[start.end():index]


def written_keys(source: str):
    for arguments in calls(source, "fprintf"):
        # Adjacent literals form one format string.
        text = "".join(STRING.findall(arguments))
        yield from WRITTEN.findall(text)


def inventory(sources: dict):
    """Return (writers, readers): key -> set of owner names."""
    writers, readers = {}, {}
    for path, source in sources.items():
        source = re.sub(r"(?m)^\s*//[^\n]*", "", source)
        if path == HOST:
            owner = "host"
            source = block(source, r"^void SaveSettings\(\)\s*\{")
        else:
            names = REGISTRATION.findall(source)
            if not names:
                continue
            owner = names[0]
        for row in ROW.finditer(source):
            key = row.group(1).lower()
            readers.setdefault(key, set()).add(owner)
            if ".Alias()" not in row.group(0):
                writers.setdefault(key, []).append(owner)
        for key in written_keys(source):
            writers.setdefault(key.lower(), []).append(owner)
        for pattern in MATCHED:
            for key in pattern.findall(source):
                readers.setdefault(key.lower(), set()).add(owner)
    return writers, readers


def conflicts(sources: dict):
    writers, readers = inventory(sources)
    found = []
    for key in sorted(set(writers) | set(readers)):
        owners = set(writers.get(key, ())) | readers.get(key, set())
        if len(owners) > 1:
            found.append(f"key '{key}' is claimed by {' and '.join(sorted(owners))}")
        if len(writers.get(key, ())) > 1:
            found.append(f"key '{key}' is written {len(writers[key])} times ({', '.join(writers[key])})")
    return found


def production_sources():
    sources = {}
    for path in sorted(CORE.rglob("*.cpp")):
        relative = path.relative_to(CORE).as_posix()
        text = path.read_text(encoding="utf-8-sig")
        if relative == HOST or "SkeetoSettingsRegister" in text:
            if not relative.startswith("settings/skeeto_settings_registry"):
                sources[relative] = text
    return sources


def static_checks():
    broken = {
        "a.cpp": 'SkeetoField("shared_key", g_a),\nSkeetoSettingsRegisterFields("alpha", kA);',
        "b.cpp": 'if (!_stricmp(key, "Shared_Key")) {}\n'
                 'fprintf(f, "other=%d\\n" "shared_key=%d\\n", 1, 2);\n'
                 'SkeetoSettingsRegister({ "beta", &Save, &Load });',
    }
    report = conflicts(broken)
    assert any("shared_key" in line and "alpha" in line and "beta" in line for line in report), report

    sources = production_sources()
    report = conflicts(sources)
    assert not report, "\n".join(report)
    writers, _ = inventory(sources)
    keys = "".join(f"{key}\n" for key in sorted(writers))
    if "--write-keys" in sys.argv:
        KEYS.write_text(keys, encoding="utf-8", newline="\n")
    expected = KEYS.read_text(encoding="utf-8")
    added = sorted(set(keys.split()) - set(expected.split()))
    removed = sorted(set(expected.split()) - set(keys.split()))
    assert not added and not removed, f"written settings keys changed; added={added} removed={removed}"
    return len(writers)


PROGRAM = r'''
#include <Windows.h>
#include <atomic>
#include <cassert>
#include <cstring>
#include <string>
#include "settings/skeeto_settings_registry.h"
#include "settings/skeeto_settings_file_save.h"

void Log(const char*, ...) {}
static bool g_toggle = true;
static int g_step = 3, g_strict = 5, g_kept = 7, g_sets, g_other;
static int g_atomic = 2;

static const SkeetoSettingsField kFirst[] = {
    SkeetoField("toggle", g_toggle),
    SkeetoField("step", g_step).Clamp(1, 8).OnSet([] { ++g_sets; }),
    SkeetoCustomLines([](FILE* f) { fputs("name=x\n", f); }),
    SkeetoField("strict", g_strict).Reject(0, 9),
    SkeetoField("old_step", g_step).Alias(),
    SkeetoField("kept", g_kept).KeepOnReset(),
    SkeetoField("atomic", g_atomic),
};
static const SkeetoSettingsField kSecond[] = { SkeetoField("STEP", g_other) };

static std::string Saved() {
    FILE* f = nullptr;
    assert(!tmpfile_s(&f) && f);
    assert(SkeetoSettingsSaveAll(f));
    rewind(f);
    char text[512]{};
    fread(text, 1, sizeof(text) - 1, f);
    fclose(f);
    return text;
}

static std::string Read(const char* path) {
    FILE* f = nullptr;
    assert(!fopen_s(&f, path, "rb") && f);
    char text[512]{};
    fread(text, 1, sizeof(text) - 1, f);
    fclose(f);
    return text;
}

int main() {
    assert(SkeetoSettingsRegisterFields("first", kFirst));
    const std::string defaults = Saved();
    // Table order is file order; aliases are never written.
    assert(defaults == "toggle=1\nstep=3\nname=x\nstrict=5\nkept=7\natomic=2\n");

    SkeetoSettingsLoadLine("toggle=0\r\n");
    assert(!g_toggle);
    SkeetoSettingsLoadLine("toggle=-4\n");
    assert(g_toggle);
    SkeetoSettingsLoadLine("STEP=99");
    assert(g_step == 8);
    SkeetoSettingsLoadLine("step=-1");
    assert(g_step == 1);
    SkeetoSettingsLoadLine("step=4");
    SkeetoSettingsLoadLine("step=6abc"); // duplicates: the last parsable line wins
    assert(g_step == 6 && g_sets == 4);
    SkeetoSettingsLoadLine("step=abc");
    SkeetoSettingsLoadLine("step=");
    assert(g_step == 6 && g_sets == 4);
    SkeetoSettingsLoadLine("strict=10");
    SkeetoSettingsLoadLine("strict=-1");
    assert(g_strict == 5);
    SkeetoSettingsLoadLine("old_step=2");
    assert(g_step == 2);
    SkeetoSettingsLoadLine("kept=11");
    SkeetoSettingsLoadLine("atomic=12");
    assert(Saved() == "toggle=1\nstep=2\nname=x\nstrict=5\nkept=11\natomic=12\n");

    SkeetoSettingsResetAll(); // defaults are the static initializers
    assert(g_toggle && g_step == 3 && g_strict == 5 && g_kept == 11 && g_atomic == 2);

    const char* path = "ownership.ini";
    FILE* f = nullptr;
    assert(!fopen_s(&f, path, "wb") && f);
    fputs("step=4\r\nplayer_note=keep\r\n", f);
    fclose(f);
    const std::string original = Read(path);

    assert(!SkeetoSettingsRegisterFields("second", kSecond)); // differs only by case
    const auto failure = SkeetoSettingsFirstRegistrationFailure();
    assert(!strcmp(failure.reason, "duplicate key") && !strcmp(failure.module, "second"));
    assert(!_stricmp(failure.key, "step") && !strcmp(failure.owner, "first"));
    {
        SettingsFileSave save(path);
        assert(save.Stream() && !SkeetoSettingsSaveAll(save.Stream()));
    }
    assert(Read(path) == original);
}
'''


def runtime_checks():
    with TemporaryDirectory(prefix="skeeto-settings-ownership-") as temp:
        work = Path(temp)
        exe = work / "fixture.exe"
        modules = ("skeeto_settings_registry.cpp", "skeeto_settings_fields.cpp", "skeeto_settings_file_save.cpp")
        compile_cpp([write_cpp(work / "fixture.cpp", PROGRAM), *(CORE / "settings" / m for m in modules)],
                    exe, flags=CPP17, includes=[CORE])
        check_fixture(exe, work)


def main():
    count = static_checks()
    runtime_checks()
    print(f"PASS settings ownership: {count} literal written keys, one owner each; field contract and rejected registration")


if __name__ == "__main__":
    main()
