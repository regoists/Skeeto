#include "macro/document.h"
#include <Windows.h>
#include <charconv>

namespace skmacro {
namespace {
void Quoted(std::string& out, const char* p) {
    out += '"';
    for (; *p; ++p) {
        if (*p == '"' || *p == '\\') out += '\\';
        out += *p;
    }
    out += '"';
}

// Small schema reader. No recursive JSON tree, unbounded nesting, or coercion
// of bad values into an active binding. Accept field order and UTF-16 escapes.
class Reader {
    const char* p;
    const char* end;
    void Space() {
        while (p < end && (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t')) ++p;
    }
    bool Char(char c) {
        Space();
        if (p >= end || *p != c) return false;
        ++p;
        return true;
    }
    bool Hex(wchar_t& v) {
        v = 0;
        if (end - p < 4) return false;
        for (int i = 0; i < 4; ++i) {
            int c = (unsigned char)*p++;
            int n = c >= '0' && c <= '9' ? c - '0' : (c | 32) - 'a' + 10;
            if (!(c >= '0' && c <= '9') && (n < 10 || n > 15)) return false;
            v = (wchar_t)(v * 16 + n);
        }
        return true;
    }
public:
    explicit Reader(const std::string& bytes) : p(bytes.data()), end(p + bytes.size()) {
        if (end - p >= 3 && !memcmp(p, "\xef\xbb\xbf", 3)) p += 3;
    }
    bool Done() { Space(); return p == end; }
    bool String(std::string& value) {
        if (!Char('"')) return false;
        value.clear();
        while (p < end && value.size() < 256) {
            unsigned char c = *p++;
            if (c == '"') return true;
            if (c < 32) return false;
            if (c != '\\') { value += (char)c; continue; }
            if (p == end) return false;
            c = *p++;
            if (c == '"' || c == '/' || c == '\\') { value += (char)c; continue; }
            wchar_t pair[2]{};
            if (c != 'u' || !Hex(pair[0]) || pair[0] < 32) return false;
            int n = 1;
            if (pair[0] >= 0xd800 && pair[0] <= 0xdbff) {
                if (end - p < 6 || p[0] != '\\' || p[1] != 'u') return false;
                p += 2;
                if (!Hex(pair[1])) return false;
                n = 2;
            }
            char utf8[4]{};
            int len = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, pair, n, utf8, 4, nullptr, nullptr);
            if (!len) return false;
            value.append(utf8, len);
        }
        return false;
    }
    bool Num(int& n) {
        Space();
        if (p == end || *p < '0' || *p > '9') return false;
        auto read = std::from_chars(p, end, n);
        if (read.ec != std::errc{} || (*p == '0' && read.ptr != p + 1)) return false;
        p = read.ptr;
        return true;
    }
    template<class E> bool Enum(E& e) {
        int i;
        if (!Num(i)) return false;
        e = (E)i;
        return true;
    }
    bool Flag(bool& value) {
        Space();
        if (end - p >= 4 && !memcmp(p, "true", 4)) { value = true; p += 4; return true; }
        if (end - p >= 5 && !memcmp(p, "false", 5)) { value = false; p += 5; return true; }
        return false;
    }
    template<class F> bool Fields(std::initializer_list<const char*> fields, F read) {
        if (!Char('{')) return false;
        unsigned seen = 0;
        std::string name;
        do {
            if (!String(name) || !Char(':')) return false;
            const auto key = std::find(fields.begin(), fields.end(), name);
            if (key == fields.end()) return false;
            const unsigned bit = 1u << (key - fields.begin());
            if (seen & bit || !read(name)) return false;
            seen |= bit;
        } while (Char(','));
        return Char('}') && seen == (1u << fields.size()) - 1u;
    }
    template<class F> bool Array(int max, F read) {
        if (!Char('[')) return false;
        if (Char(']')) return true;
        int i = 0;
        do {
            if (i >= max || !read(i++)) return false;
        } while (Char(','));
        return Char(']');
    }
};

bool ReadStep(Reader& r, Step& s) {
    return r.Fields({"at","hold","jitter","holdJitter","key","command"}, [&](const std::string& k) {
        if (k == "at") return r.Num(s.at);
        if (k == "hold") return r.Num(s.duration);
        if (k == "jitter") return r.Num(s.jitter);
        if (k == "holdJitter") return r.Num(s.durationJitter);
        if (k == "key") return r.Num(s.key);
        std::string cmd;
        if (!r.String(cmd) || cmd.size() >= sizeof(s.command)) return false;
        if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, cmd.c_str(), -1, nullptr, 0)) return false;
        strcpy_s(s.command, cmd.c_str());
        return true;
    });
}

bool ReadItem(Reader& r, Macro& m) {
    bool rebind = false;
    if (!r.Fields({"id","name","enabled","pass","trigger","mode","times","gap","gapJitter",
        "team","actor","state","weapon","server","steps"}, [&](const std::string& k) -> bool {
        if (k == "id") return r.Num(m.id);
        if (k == "name") {
            std::string name;
            return r.String(name) && MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                name.c_str(), -1, m.name, _countof(m.name)) > 0;
        }
        if (k == "enabled") return r.Flag(m.enabled);
        if (k == "pass") return r.Flag(m.pass);
        if (k == "trigger") return r.Array(MaxKeys, [&](int) {
            int key;
            if (!r.Num(key)) return false;
            // A retired shortcut in a v1 library must not invalidate unrelated macros.
            if (key >= 256 && key <= 314) { rebind = true; return true; }
            return m.chord.Append(key);
        });
        if (k == "mode") return r.Enum(m.mode);
        if (k == "times") return r.Num(m.times);
        if (k == "gap") return r.Num(m.gap);
        if (k == "gapJitter") return r.Num(m.gapJitter);
        if (k == "team") return r.Enum(m.team);
        if (k == "actor") return r.Num(m.actor);
        if (k == "state") return r.Enum(m.state);
        if (k == "weapon") return r.Enum(m.weapon);
        if (k == "server") return r.Enum(m.server);
        return r.Array(MaxSteps, [&](int) { return ReadStep(r, m.steps[m.count++]); });
    })) return false;
    // Retain the user's steps and shortcut, but never run the removed
    // automatic reload condition as a generic repeating command on load.
    if ((int)m.weapon == 11) {
        m.weapon = Weapon::Shotgun;
        m.enabled = false;
    }
    if (!ValidMacro(m)) return false;
    if (rebind) {
        m.chord = {}; // Never turn the rest of a chord into a live shortcut.
        m.enabled = false;
    }
    // Earlier idle-reload presets stored a click. Upgrade just that gesture in
    // memory, preserving the user's shortcut, edits, timing and original file.
    if (m.count == 3 && (m.steps[0].key == 28 || !_stricmp(m.steps[0].command,"+reload"))
        && !_stricmp(m.steps[1].command,"go_away_from_keyboard")
        && (m.steps[2].key == Mouse1 || !_stricmp(m.steps[2].command,"+attack"))) {
        m.steps[2].key = 0;
        strcpy_s(m.steps[2].command,"spec_next");
    }
    return true;
}
const char* Bool(bool value) { return value ? "true" : "false"; }
}

std::string EncodeItem(const Macro& m) {
    using std::to_string;
    char name[4 * _countof(m.name)]{};
    WideCharToMultiByte(CP_UTF8, 0, m.name, -1, name, sizeof(name), nullptr, nullptr);
    std::string out = "{\"id\":" + to_string(m.id) + ",\"name\":";
    Quoted(out, name);
    out += ",\"enabled\":";
    out += Bool(m.enabled);
    out += ",\"pass\":";
    out += Bool(m.pass);
    out += ",\"trigger\":[";
    for (int i = 0; i < m.chord.size; ++i) {
        if (i) out += ',';
        out += to_string(m.chord.keys[i]);
    }
    out += "],\"mode\":" + to_string((int)m.mode) + ",\"times\":" + to_string(m.times)
        + ",\"gap\":" + to_string(m.gap) + ",\"gapJitter\":" + to_string(m.gapJitter)
        + ",\"team\":" + to_string((int)m.team) + ",\"actor\":" + to_string(m.actor)
        + ",\"state\":" + to_string((int)m.state) + ",\"weapon\":" + to_string((int)m.weapon)
        + ",\"server\":" + to_string((int)m.server) + ",\"steps\":[";
    for (int i = 0; i < m.count; ++i) {
        const Step& s = m.steps[i];
        if (i) out += ',';
        out += "\n  {\"at\":" + to_string(s.at) + ",\"hold\":" + to_string(s.duration)
            + ",\"jitter\":" + to_string(s.jitter) + ",\"holdJitter\":" + to_string(s.durationJitter)
            + ",\"key\":" + to_string(s.key) + ",\"command\":";
        Quoted(out, s.command);
        out += '}';
    }
    out += "]}";
    return out;
}

bool DecodeItem(const std::string& bytes, Macro& m) {
    Reader r(bytes);
    Macro item;
    if (!ReadItem(r, item) || !r.Done()) return false;
    item.enabled = false; // Sharing never activates another player's binding.
    m = item;
    return true;
}

std::string EncodeLibrary(const Library& lib) {
    std::string out = "{\"version\":1,\"enabled\":";
    out += Bool(lib.enabled);
    out += ",\"next\":" + std::to_string(lib.next) + ",\"macros\":[";
    bool first = true;
    for (const auto& m : lib.list) {
        if (!first) out += ',';
        first = false;
        out += '\n';
        out += EncodeItem(m);
    }
    return out + "]}\n";
}

bool DecodeLibrary(const std::string& bytes, Library& lib) {
    Reader r(bytes);
    Library parsed;
    if (!r.Fields({"version","enabled","next","macros"}, [&](const std::string& k) {
        if (k == "version") { int v; return r.Num(v) && v == 1; }
        if (k == "enabled") return r.Flag(parsed.enabled);
        if (k == "next") return r.Num(parsed.next);
        return r.Array(MaxMacros, [&](int) {
            Macro m;
            if (!ReadItem(r, m) || parsed.Index(m.id) >= 0) return false;
            parsed.list.push_back(m);
            return true;
        });
    }) || !r.Done() || parsed.next < 1 || parsed.next > MaxId + 1) return false;
    for (const Macro& m : parsed.list) if (m.id >= parsed.next) return false;
    lib = std::move(parsed);
    return true;
}
}
