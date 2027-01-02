#pragma once
// Radial menu + talker parsing and wheel file output. Portable: no engine or Windows calls.
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace voc {
// Keys Skeeto does not edit ("owner", "label", ...), written back to the wheel file.
using Fields = std::vector<std::pair<std::string, std::string>>;
struct Slot { std::string dir, command, text; Fields extra; };
struct Wheel { std::string name; std::vector<Slot> slots; Fields extra; };
struct Criterion { std::string key, value, definition; };
struct Response { std::string name; std::vector<std::string> scenes; };
struct Rule {
	std::string name, speech, who;
	std::vector<std::string> criteria, responses;
};
struct Profile {
	std::vector<Wheel> wheels;
	std::map<std::string, Criterion> criteria;   // lower-case name
	std::map<std::string, Response> responses;   // lower-case name
	std::vector<Rule> rules;
	std::map<std::string, std::vector<size_t>> index; // "concept|who", general rules first
	std::vector<std::string> warnings;
};
struct Edits {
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
std::vector<std::string> Scenes(const Profile&, const Rule&);
struct Reply { std::string who, scene; };
// The conversation that "then" starts after a line, one entry per possible speaker and step.
std::vector<Reply> Conversation(const Profile&, const std::string& scene, const std::string& speaker);
std::vector<std::string> Followups(const std::string& scene); // {target, concept_, delay}
// The wheels in a radialmenu.txt, every position filled in.
std::vector<Wheel> ParseWheels(const std::string& text);
// The slot as the draft has it: the game's slot with this user's edit on it.
Slot Drafted(const Edits&, const std::string& wheel, Slot slot);
// True if the in-game menu does not yet show the drafted slot.
bool Pending(const std::vector<Wheel>& inUse, const std::string& wheel, const Slot& draft);
void ApplySlotEdits(Profile&, const Edits&);
std::string SaveEdits(const Edits&);
Edits LoadEdits(const std::string& text);
// The radialmenu.txt for the profile's wheels with the edits on them.
std::string WheelsText(const Profile&, const Edits&);
}
