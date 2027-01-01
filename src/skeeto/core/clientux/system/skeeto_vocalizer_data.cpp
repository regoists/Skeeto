#include "clientux/system/skeeto_vocalizer_data.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <sstream>

namespace voc {
std::string Lower(std::string s) {
	for (char& c : s) c = (char)std::tolower((unsigned char)c);
	return s;
}

namespace {
std::string Trim(const std::string& s) {
	const size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
	return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
}
size_t CommentAt(const std::string& s) {
	bool quoted = false;
	for (size_t i = 0; i + 1 < s.size(); ++i) {
		if (s[i] == '"') quoted = !quoted;
		else if (!quoted && s[i] == '/' && s[i + 1] == '/') return i;
	}
	return std::string::npos;
}
std::string Code(const std::string& s) { return Trim(s.substr(0, CommentAt(s))); }
std::vector<std::string> Tokens(const std::string& s) {
	std::vector<std::string> out;
	for (size_t i = 0; i < s.size();) {
		if (std::isspace((unsigned char)s[i])) { ++i; continue; }
		if (s[i] == '"') {
			size_t e = s.find('"', i + 1);
			if (e == std::string::npos) e = s.size();
			out.push_back(s.substr(i + 1, e - i - 1));
			i = e + 1;
		} else if (s[i] == '{' || s[i] == '}') {
			out.push_back(s.substr(i++, 1));
		} else {
			size_t e = i;
			while (e < s.size() && !std::isspace((unsigned char)s[e]) && s[e] != '{' && s[e] != '}' && s[e] != '"') ++e;
			out.push_back(s.substr(i, e - i));
			i = e;
		}
	}
	return out;
}

void ParseRadial(const std::string& text, std::vector<Wheel>& wheels) {
	std::vector<std::string> t;
	std::istringstream in(text);
	for (std::string line; std::getline(in, line);)
		for (auto& token : Tokens(Code(line)))
			if (token.rfind("[$", 0) != 0 && token.rfind("[!$", 0) != 0) t.push_back(token); // platform conditions
	int depth = 0;
	for (size_t i = 0; i < t.size(); ++i) {
		if (t[i] == "{") { ++depth; continue; }
		if (t[i] == "}") { --depth; continue; }
		if (i + 1 >= t.size() || (wheels.empty() && depth != 1)) continue;
		const bool block = t[i + 1] == "{", pair = !block && t[i + 1] != "}";
		if (depth == 1 && block) wheels.push_back({ t[i], {}, {} });
		else if (depth == 2 && block) wheels.back().slots.push_back({ t[i], "", "", {} });
		else if (depth == 2 && pair) {
			wheels.back().extra.push_back({ t[i], t[i + 1] });
			++i;
		} else if (depth == 3 && pair && !wheels.back().slots.empty()) {
			Slot& s = wheels.back().slots.back();
			const std::string key = Lower(t[i]);
			if (key == "command") s.command = t[++i];
			else if (key == "text") s.text = t[++i];
			else {
				s.extra.push_back({ t[i], t[i + 1] });
				++i;
			}
		}
	}
}

void ParseTalker(Profile& p, const Reader& read, const std::string& path, std::set<std::string>& seen, bool addon) {
	const std::string key = Lower(path);
	if (!seen.insert(key).second) return;
	std::string text;
	if (!read(path, text)) { p.warnings.push_back("missing file: " + path); return; }
	addon = addon || key.find("requires_dlc1.txt") != std::string::npos;
	if (addon) p.addonFiles.push_back({ path, text });

	std::istringstream in(text);
	std::string raw, pendingKind, pendingName;
	Response response;
	Rule rule;
	int open = 0; // 1 response, 2 rule
	while (std::getline(in, raw)) {
		const std::string code = Code(raw);
		if (code.empty()) continue;
		auto t = Tokens(code);
		const std::string head = Lower(t[0]);
		if (open) {
			if (t[0] == "{") continue;
			if (t[0] == "}") {
				if (open == 1) {
					p.responses[Lower(response.name)] = response;
				} else {
					bool valid = true;
					for (auto& c : rule.criteria) {
						auto it = p.criteria.find(Lower(c));
						if (it == p.criteria.end()) {
							p.warnings.push_back("rule " + rule.name + " dropped, undefined criterion " + c);
							valid = false;
							break;
						}
						if (Lower(it->second.key) == "concept") rule.speech = it->second.value;
						if (Lower(it->second.key) == "who") rule.who = it->second.value;
					}
					if (valid) p.rules.push_back(rule);
				}
				open = 0;
				continue;
			}
			if (open == 1) {
				if (head == "scene") response.scenes.push_back(Trim(Trim(raw).substr(5)));
				else response.other.push_back(code);
			} else if (head == "criteria") {
				rule.criteria.insert(rule.criteria.end(), t.begin() + 1, t.end());
			} else if (head == "response") {
				rule.responses.insert(rule.responses.end(), t.begin() + 1, t.end());
			} else {
				rule.body.push_back(code);
			}
			continue;
		}
		if (head == "#include" && t.size() > 1) {
			const std::string next = "scripts/" + t[1];
			if (Lower(next).find("skeeto_overrides") == std::string::npos) ParseTalker(p, read, next, seen, addon);
		} else if (head == "criterion" || head == "criteria") {
			if (t.size() >= 4) p.criteria.insert({ Lower(t[1]), { t[2], t[3], code } }); // first definition wins
		} else if ((head == "response" || head == "rule") && t.size() > 1) {
			open = head == "rule" ? 2 : 1;
			response = { t[1], {}, {} };
			rule = {};
			rule.name = t[1];
		}
	}
}

std::string WithoutRuleTag(const std::string& line) { return Lower(Tokens(line)[0]); }
}

std::string ScenePath(const std::string& scene) {
	auto t = Tokens(Code(scene));
	return t.empty() ? std::string() : t[0];
}

std::string SceneText(const std::string& scene) {
	const size_t at = CommentAt(scene);
	std::string text = at == std::string::npos ? std::string() : Trim(scene.substr(at + 2));
	if (text.empty()) {
		text = ScenePath(scene);
		const size_t slash = text.find_last_of('/');
		if (slash != std::string::npos) text.erase(0, slash + 1);
	}
	return text;
}

std::vector<std::string> Followups(const std::string& scene) {
	auto t = Tokens(Code(scene));
	for (size_t i = 0; i + 2 < t.size(); ++i)
		if (Lower(t[i]) == "then")
			return { t[i + 1], t[i + 2], i + 4 < t.size() ? t[i + 4] : std::string("0") };
	return {};
}

void VpkConcepts(const std::string& dirVpk, const ReadAt& read, std::set<std::string>& out) {
	std::string head, tree;
	auto number = [](const std::string& s, size_t at, int bytes) {
		unsigned value = 0;
		for (int i = bytes - 1; i >= 0; --i) value = value << 8 | (unsigned char)s[at + i];
		return value;
	};
	if (dirVpk.size() < 8 || !read(dirVpk, 0, 12, head) || number(head, 0, 4) != 0x55aa1234u) return;
	const unsigned version = number(head, 4, 4), treeSize = number(head, 8, 4);
	const size_t headerSize = version == 2 ? 28 : 12;
	if (treeSize > 16u * 1024u * 1024u || !read(dirVpk, headerSize, treeSize, tree)) return;

	size_t at = 0;
	auto word = [&](std::string& s) {
		const size_t end = tree.find('\0', at);
		if (end == std::string::npos) return false;
		s = tree.substr(at, end - at);
		at = end + 1;
		return !s.empty();
	};
	std::string ext, path, name, data, rest;
	while (word(ext))
		while (word(path))
			while (word(name)) {
				if (at + 18 > tree.size()) return;
				const unsigned preload = number(tree, at + 4, 2), archive = number(tree, at + 6, 2);
				const unsigned offset = number(tree, at + 8, 4), length = number(tree, at + 12, 4);
				at += 18;
				if (at + preload > tree.size()) return;
				data = tree.substr(at, preload);
				at += preload;
				if (Lower(ext) != "txt" || Lower(path) != "scripts/talker" || length > 8u * 1024u * 1024u) continue;
				if (length) {
					char suffix[16];
					snprintf(suffix, sizeof(suffix), "%03u.vpk", archive);
					const bool inside = archive == 0x7fff; // stored after the tree
					const std::string file = inside ? dirVpk : dirVpk.substr(0, dirVpk.size() - 7) + suffix;
					if (!read(file, inside ? headerSize + treeSize + offset : offset, length, rest)) continue;
					data += rest;
				}
				std::istringstream in(data);
				for (std::string line; std::getline(in, line);) {
					auto t = Tokens(Code(line));
					if (t.size() >= 4 && Lower(t[0]).rfind("criteri", 0) == 0 && Lower(t[2]) == "concept") out.insert(Lower(t[3]));
				}
			}
}

std::vector<Reply> Conversation(const Profile& p, const std::string& scene, const std::string& speaker) {
	static const char* const kSurvivors[] = { "Gambler", "Producer", "Coach", "Mechanic", "NamVet", "TeenGirl", "Biker", "Manager" };
	std::vector<Reply> out;
	std::set<std::string> visited;
	std::vector<std::string> then = Followups(scene);
	std::string current = speaker;
	while (!then.empty() && out.size() < 32) {
		const std::string target = Lower(then[0]), concept_ = then[1];
		bool named = false;
		for (const char* who : kSurvivors) named = named || target == Lower(who);
		std::vector<std::string> next;
		std::string nextSpeaker;
		for (const char* who : kSurvivors) {
			// A name or "self" picks one survivor; "any" and "all" mean anyone else.
			const bool match = named ? target == Lower(who)
				: target == "self" ? Lower(current) == Lower(who) : Lower(current) != Lower(who);
			if (!match || !visited.insert(Lower(concept_) + "|" + who).second) continue;
			const auto rules = RulesFor(p, concept_, who);
			if (rules.empty()) continue;
			const auto scenes = Scenes(p, *rules[0]);
			if (scenes.empty()) continue;
			out.push_back({ who, scenes[0] });
			for (auto& line : scenes)
				if (next.empty() && !Followups(line).empty()) next = Followups(line), nextSpeaker = who;
		}
		then = next;
		current = nextSpeaker;
	}
	return out;
}

bool Load(Profile& p, const Reader& read) {
	p = Profile{};
	std::string radial;
	if (read("scripts/radialmenu.txt", radial)) ParseRadial(radial, p.wheels);
	else p.warnings.push_back("missing file: scripts/radialmenu.txt");
	// Every position can be assigned, so give unused ones an empty slot.
	for (auto& w : p.wheels)
		for (const char* dir : { "Center", "North", "NorthEast", "East", "SouthEast", "South", "SouthWest", "West", "NorthWest" }) {
			bool present = false;
			for (auto& s : w.slots) present = present || Lower(s.dir) == Lower(dir);
			if (!present) w.slots.push_back({ dir, "", "", {} });
		}
	std::set<std::string> seen;
	ParseTalker(p, read, "scripts/talker/terror_player.txt", seen, false);
	std::set<std::string> names;
	for (auto& r : p.rules)
		if (!names.insert(Lower(r.name)).second) p.warnings.push_back("duplicate rule name: " + r.name);
	for (size_t i = 0; i < p.rules.size(); ++i)
		p.index[Lower(p.rules[i].speech) + "|" + Lower(p.rules[i].who)].push_back(i);
	for (auto& entry : p.index)
		std::stable_sort(entry.second.begin(), entry.second.end(), [&p](size_t a, size_t b) { return p.rules[a].criteria.size() < p.rules[b].criteria.size(); });
	return !p.wheels.empty() || !p.rules.empty();
}

int WheelNamed(const Profile& p, const std::string& name) {
	for (size_t i = 0; i < p.wheels.size(); ++i)
		if (p.wheels[i].name == name) return (int)i;
	return -1;
}

std::vector<const Rule*> RulesFor(const Profile& p, const std::string& concept_, const std::string& who) {
	std::vector<const Rule*> out;
	auto found = p.index.find(Lower(concept_) + "|" + Lower(who));
	if (found != p.index.end())
		for (size_t i : found->second) out.push_back(&p.rules[i]);
	return out;
}

namespace {
// How the engine judges a criterion when the request carries no value for its key.
bool MatchesMissing(const std::string& value) {
	auto number = [](const std::string& s) { return !s.empty() && s.find_first_not_of("0123456789.-") == std::string::npos; };
	if (value.rfind("!=", 0) == 0) return !number(value.substr(2)) || std::atof(value.c_str() + 2) != 0.0;
	if (!value.empty() && (value[0] == '<' || value[0] == '>')) {
		std::istringstream parts(value);
		for (std::string part; std::getline(parts, part, ',');) {
			if (part.size() < 2) return false;
			const bool equals = part[1] == '=';
			const double limit = std::atof(part.c_str() + (equals ? 2 : 1));
			const bool ok = part[0] == '<' ? (equals ? 0 <= limit : 0 < limit) : (equals ? 0 >= limit : 0 > limit);
			if (!ok) return false;
		}
		return true;
	}
	return number(value) && std::atof(value.c_str()) == 0.0;
}
}

std::string Blocker(const Profile& p, const Rule& r, const std::string& map) {
	// Sent only by game code along with the event itself (pickups, damage, deaths...).
	static const char* const kEventKeys[] = { "itempickedup", "item", "itemdonor", "damagetype", "painlevel",
		"smartlooktype", "specialtype", "weapon", "subject", "subjectteam", "subjectisa", "scenarioname",
		"deadcharacter", "distance" };
	for (auto& name : r.criteria) {
		auto it = p.criteria.find(Lower(name));
		if (it == p.criteria.end() || Lower(it->second.definition).find("required") == std::string::npos) continue;
		const std::string key = Lower(it->second.key), value = it->second.value;
		if (key == "map" && !map.empty()) {
			const bool negated = value.rfind("!=", 0) == 0;
			if ((Lower(negated ? value.substr(2) : value) == Lower(map)) == negated) return "other map (" + value + ")";
		}
		for (const char* event : kEventKeys)
			if (key == event && !MatchesMissing(value)) return "needs " + it->second.key;
	}
	return {};
}

std::string LinkedMenu(const std::string& command) {
	const size_t at = command.find("+mouse_menu ");
	if (at == std::string::npos) return {};
	const size_t start = at + 12;
	return command.substr(start, command.find_first_of(" ;\"", start) - start);
}

std::vector<std::string> SurvivorLines(const Profile& p, const std::string& who) {
	std::map<std::string, std::string> unique;
	for (auto& r : p.rules)
		if (r.who == who)
			for (auto& scene : Scenes(p, r)) unique.insert({ Lower(ScenePath(scene)), scene });
	std::vector<std::string> out;
	for (auto& line : unique) out.push_back(line.second);
	return out;
}

bool SafeRelative(const std::string& path) {
	if (path.find(':') != std::string::npos) return false;
	for (size_t start = 0;;) {
		const size_t end = path.find_first_of("/\\", start);
		const std::string part = path.substr(start, end - start);
		// Rejects "..", and the trailing dots and spaces Windows strips from names.
		if (part.empty() || part.back() == '.' || part.back() == ' ') return false;
		if (end == std::string::npos) return true;
		start = end + 1;
	}
}

std::vector<std::string> Scenes(const Profile& p, const Rule& r) {
	std::vector<std::string> out;
	for (auto& name : r.responses) {
		auto it = p.responses.find(Lower(name));
		if (it != p.responses.end()) out.insert(out.end(), it->second.scenes.begin(), it->second.scenes.end());
	}
	return out;
}

void ApplySlotEdits(Profile& p, const Edits& e) {
	for (auto& w : p.wheels)
		for (auto& s : w.slots) {
			auto it = e.slots.find(w.name + "|" + s.dir);
			if (it != e.slots.end()) { s.command = it->second.command; s.text = it->second.text; }
		}
}

std::string SaveEdits(const Edits& e) {
	std::string out;
	for (auto& r : e.rules) {
		out += "rule\t" + r.first + "\t" + std::to_string(r.second.delay) + "\n";
		for (auto& scene : r.second.scenes) out += "scene\t" + scene + "\n";
	}
	for (auto& s : e.slots) out += "slot\t" + s.first + "\t" + s.second.command + "\t" + s.second.text + "\n";
	return out;
}

Edits LoadEdits(const std::string& text) {
	Edits e;
	std::istringstream in(text);
	std::string line, current;
	while (std::getline(in, line)) {
		if (!line.empty() && line.back() == '\r') line.pop_back();
		const size_t a = line.find('\t');
		if (a == std::string::npos) continue;
		const std::string kind = line.substr(0, a), rest = line.substr(a + 1);
		const size_t b = rest.find('\t');
		if (kind == "scene" && !current.empty()) {
			e.rules[current].scenes.push_back(rest); // a scene line may contain tabs
		} else if (kind == "rule" && b != std::string::npos) {
			current = rest.substr(0, b);
			e.rules[current].delay = std::atoi(rest.c_str() + b + 1);
		} else if (kind == "slot" && b != std::string::npos) {
			const size_t c = rest.find('\t', b + 1);
			if (c != std::string::npos)
				e.slots[rest.substr(0, b)] = { "", rest.substr(b + 1, c - b - 1), rest.substr(c + 1) };
		}
	}
	return e;
}

std::map<std::string, std::string> Export(const Profile& source, const Edits& edits, std::vector<std::string>& warnings) {
	Profile p = source;
	ApplySlotEdits(p, edits);
	std::map<std::string, std::string> files;
	files["addoninfo.txt"] = "\"AddonInfo\"\n{\n\tAddonTitle \"Skeeto vocalizer\"\n\tAddonVersion \"1\"\n\tAddonSteamAppID 550\n\tAddonContent_Script 1\n}\n";

	std::string radial = "\"RadialMenu\"\n{\n";
	for (auto& w : p.wheels) {
		radial += "\t\"" + w.name + "\"\n\t{\n";
		auto field = [&radial](const char* indent, const std::string& key, const std::string& value) {
			radial += indent + ("\"" + key + "\" \"" + value + "\"\n");
		};
		for (auto& f : w.extra) field("\t\t", f.first, f.second);
		for (auto& s : w.slots) {
			if (s.command.empty() && s.text.empty() && s.extra.empty()) continue;
			radial += "\t\t\"" + s.dir + "\"\n\t\t{\n";
			if (!s.command.empty() || s.extra.empty()) field("\t\t\t", "command", s.command);
			if (!s.text.empty() || s.extra.empty()) field("\t\t\t", "text", s.text);
			for (auto& f : s.extra) field("\t\t\t", f.first, f.second);
			radial += "\t\t}\n";
		}
		radial += "\t}\n";
	}
	files["scripts/radialmenu.txt"] = radial + "}\n";

	std::string out = "// Generated by Skeeto. Each rule outscores the one it replaces.\n";
	int n = 0;
	std::set<std::string> defined;
	for (auto& edit : edits.rules) {
		const Rule* r = nullptr;
		for (auto& candidate : p.rules)
			if (candidate.name == edit.first) { r = &candidate; break; }
		if (!r || r->speech.empty()) { warnings.push_back("skipped, rule not found: " + edit.first); continue; }
		if (edit.second.scenes.empty()) { warnings.push_back("skipped, no lines selected: " + edit.first); continue; }

		const std::string name = "skeeto_" + r->name, boost = "skeeto_boost" + std::to_string(++n);
		// Our file loads before some character files, so define the rule's criteria here.
		// The engine keeps the first definition and ignores the identical later one.
		out += "\n";
		for (auto& c : r->criteria) {
			auto it = p.criteria.find(Lower(c));
			if (it != p.criteria.end() && defined.insert(Lower(c)).second) out += it->second.definition + "\n";
		}
		out += "Criterion \"" + boost + "\" \"Concept\" \"" + r->speech + "\" required\n";
		out += "Response " + name + "\n{\n";
		for (auto& responseName : r->responses) {
			auto it = p.responses.find(Lower(responseName));
			if (it != p.responses.end())
				for (auto& line : it->second.other) out += "\t" + line + "\n";
		}
		for (auto& scene : edit.second.scenes) out += "\tscene " + scene + "\n";
		out += "}\nRule " + name + "\n{\n\tcriteria";
		for (auto& c : r->criteria) out += " " + c;
		out += " " + boost + "\n";

		std::string talkKey;
		for (auto& c : r->criteria) {
			auto it = p.criteria.find(Lower(c));
			if (it != p.criteria.end() && Lower(it->second.key).rfind("talk", 0) == 0 && Lower(it->second.key) != "talk")
				talkKey = it->second.key;
		}
		std::string context;
		for (auto& line : r->body) {
			const std::string tag = WithoutRuleTag(line);
			auto t = Tokens(line);
			if (tag == "forceweight" && t.size() > 1) out += "\tforceweight " + std::to_string(std::atoi(t[1].c_str()) + 1) + "\n";
			else if (tag == "applycontext" && t.size() > 1) context = t[1];
			else out += "\t" + line + "\n";
		}
		if (edit.second.delay > 0) {
			if (talkKey.empty()) warnings.push_back("no talk timer on " + r->name + ", delay ignored");
			else {
				std::string kept, part;
				std::istringstream parts(context);
				while (std::getline(parts, part, ','))
					if (Lower(part).rfind(Lower(talkKey) + ":", 0) != 0) kept += part + ",";
				context = kept + talkKey + ":1:" + std::to_string(edit.second.delay);
			}
		}
		if (!context.empty()) out += "\tApplyContext \"" + context + "\"\n";
		out += "\tResponse " + name + "\n}\n";
	}
	files["scripts/talker/skeeto_overrides.txt"] = out;

	// Keep what the installed vocalizer already loads, then add our file last.
	std::string hook;
	for (auto& file : p.addonFiles) {
		if (Lower(file.first).find("requires_dlc1.txt") == std::string::npos) { files[file.first] = file.second; continue; }
		std::istringstream in(file.second);
		for (std::string line; std::getline(in, line);)
			if (Lower(line).find("skeeto_overrides") == std::string::npos) hook += line + "\n";
	}
	if (p.addonFiles.empty()) warnings.push_back("requires_dlc1.txt not found, export may drop stock DLC content");
	files["scripts/talker/requires_dlc1.txt"] = hook + "#include \"talker/skeeto_overrides.txt\"\n";
	// Include paths come from addon files, so keep every destination inside the export folder.
	for (auto it = files.begin(); it != files.end();) {
		if (SafeRelative(it->first)) { ++it; continue; }
		warnings.push_back("skipped, path leaves the export folder: " + it->first);
		it = files.erase(it);
	}
	return files;
}
}
