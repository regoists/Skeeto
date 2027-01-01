#pragma once
// Radial menu + talker parsing and override export. Portable: no engine or Windows calls.
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace voc {
// Keys Skeeto does not edit ("owner", "label", ...), written back on export.
using Fields = std::vector<std::pair<std::string, std::string>>;
struct Slot { std::string dir, command, text; Fields extra; };
struct Wheel { std::string name; std::vector<Slot> slots; Fields extra; };
struct Criterion { std::string key, value, definition; };
struct Response { std::string name; std::vector<std::string> other, scenes; };
struct Rule {
	std::string name, speech, who;
	std::vector<std::string> criteria, body, responses;
};
struct Edit { std::vector<std::string> scenes; int delay = 0; };
struct Profile {
	std::vector<Wheel> wheels;
	std::map<std::string, Criterion> criteria;   // lower-case name
	std::map<std::string, Response> responses;   // lower-case name
	std::vector<Rule> rules;
	std::map<std::string, std::vector<size_t>> index; // "concept|who", general rules first
	std::vector<std::string> warnings;
	std::vector<std::pair<std::string, std::string>> addonFiles; // requires_dlc1 and its includes
};
struct Edits {
	std::map<std::string, Edit> rules;           // rule name
	std::map<std::string, Slot> slots;           // "wheel|dir"
};
// path is relative to the game directory, e.g. "scripts/radialmenu.txt".
using Reader = std::function<bool(const std::string&, std::string&)>;

std::string Lower(std::string s);
// Reads length bytes at offset of a file on disk; false if unavailable.
using ReadAt = std::function<bool(const std::string&, size_t, size_t, std::string&)>;
// Adds the lower-case concept names used by scripts/talker/*.txt inside a *_dir.vpk.
void VpkConcepts(const std::string& dirVpk, const ReadAt& read, std::set<std::string>& out);
std::string ScenePath(const std::string& scene);
std::string SceneText(const std::string& scene);   // subtitle comment, else file name
bool Load(Profile& out, const Reader& read);
int WheelNamed(const Profile&, const std::string& name); // -1 if the loaded files lack it
std::vector<const Rule*> RulesFor(const Profile&, const std::string& concept_, const std::string& who);
// Empty if a plain "vocalize" can reach the rule on this map, else why not. map may be empty.
std::string Blocker(const Profile&, const Rule&, const std::string& map);
// Wheel name a command re-points a key to ("alias +x +mouse_menu Name"), else empty.
std::string LinkedMenu(const std::string& command);
// True if a relative path cannot leave the folder it is written under.
bool SafeRelative(const std::string& path);
std::vector<std::string> Scenes(const Profile&, const Rule&);
// Every line one survivor has, once each, ordered by path.
std::vector<std::string> SurvivorLines(const Profile&, const std::string& who);
struct Reply { std::string who, scene; };
// The conversation that "then" starts after a line, one entry per possible speaker and step.
std::vector<Reply> Conversation(const Profile&, const std::string& scene, const std::string& speaker);
std::vector<std::string> Followups(const std::string& scene); // {target, concept_, delay}
void ApplySlotEdits(Profile&, const Edits&);
std::string SaveEdits(const Edits&);
Edits LoadEdits(const std::string& text);
// Complete addon layout, ready for vpk.exe: path -> content.
std::map<std::string, std::string> Export(const Profile&, const Edits&, std::vector<std::string>& warnings);
}
