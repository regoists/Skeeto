// Vocalizer data and disk fixtures. Runs in an empty scratch directory.
#include "clientux/system/skeeto_vocalizer_data.h"
#include "clientux/system/skeeto_vocalizer_files.h"
#include "clientux/system/skeeto_vocalizer_redirect.h"
#include <Windows.h>
#include <cstdio>

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAIL line %d: %s\n", __LINE__, #x); ++failures; } } while (0)

static const char kRadial[] =
	"\"RadialMenu\"\n{\n \"Orders,Survivor,Alive\"\n {\n  \"owner\" \"me\"\n  \"North\"\n  {\n"
	"   \"command\" \"vocalize PlayerLook\" [$WIN32]\n   \"label\" \"My label\"\n   \"text\" \"Look\"\n   \"owner\" \"nick\"\n  }\n }\n}\n";

static voc::Reader Files(std::map<std::string, std::string> files) {
	return [files](const std::string& path, std::string& out) {
		auto found = files.find(path);
		if (found == files.end()) return false;
		out = found->second;
		return true;
	};
}

static std::string Text(const std::string& path) {
	std::string out;
	CHECK(voc::DiskRead(path, out) == voc::DiskState::Ok);
	return out;
}

static void SlotFields() {
	voc::Profile profile;
	voc::Load(profile, Files({ { "scripts/radialmenu.txt", kRadial } }));
	voc::Edits edits;
	edits.slots["Orders,Survivor,Alive|North"] = { "", "vocalize PlayerYes", "Yes", {} };
	std::vector<std::string> warnings;
	const std::string out = voc::Export(profile, edits, warnings)["scripts/radialmenu.txt"];
	for (const char* kept : { "\"owner\" \"me\"", "\"owner\" \"nick\"", "\"label\" \"My label\"", "\"command\" \"vocalize PlayerYes\"" })
		CHECK(out.find(kept) != std::string::npos);
	voc::Profile again;
	voc::Load(again, Files({ { "scripts/radialmenu.txt", out } }));
	CHECK(again.wheels.size() == 1 && again.wheels[0].extra.size() == 1 && again.wheels[0].slots[0].extra.size() == 2);
}

static void ExportStaysInside() {
	CHECK(voc::SafeRelative("scripts/talker/a.txt") && voc::SafeRelative("addoninfo.txt"));
	for (const char* bad : { "", "/a", "\\a", "C:\\a", "a/../../b", "a\\..\\b", "a/.. /b", "a//b" })
		CHECK(!voc::SafeRelative(bad));
	voc::Profile profile;
	voc::Load(profile, Files({
		{ "scripts/talker/terror_player.txt", "#include \"talker/requires_dlc1.txt\"\n" },
		{ "scripts/talker/requires_dlc1.txt", "#include \"../../../evil.txt\"\n" },
		{ "scripts/../../../evil.txt", "\n" } }));
	std::vector<std::string> warnings;
	for (auto& file : voc::Export(profile, {}, warnings)) CHECK(voc::SafeRelative(file.first));
	CHECK(!warnings.empty());
}

static void WheelFile() {
	const std::string path = ".\\game\\live\\scripts\\radialmenu.txt";
	std::string unused;
	CHECK(voc::DiskRead(path, unused) == voc::DiskState::Missing);
	CHECK(!voc::DiskRemove(path));
	CHECK(voc::DiskWrite(path, "first")); // creates the folders
	CHECK(voc::DiskWrite(path, "second"));
	CHECK(Text(path) == "second");

	// A file that cannot be read is an error, not a missing file.
	const HANDLE hold = CreateFileA(path.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
	CHECK(voc::DiskRead(path, unused) == voc::DiskState::Error);
	CloseHandle(hold);
	// A failed replacement keeps the old file.
	SetFileAttributesA(path.c_str(), FILE_ATTRIBUTE_READONLY);
	CHECK(!voc::DiskWrite(path, "third"));
	CHECK(Text(path) == "second");
	SetFileAttributesA(path.c_str(), FILE_ATTRIBUTE_NORMAL);

	CHECK(voc::DiskRemove(path));
	CHECK(voc::DiskRead(path, unused) == voc::DiskState::Missing);
}

// Back after a restore must not reach into a shorter or empty wheel list.
static void HistoryAfterReload() {
	voc::Profile before, after, empty;
	voc::Load(before, Files({ { "scripts/radialmenu.txt", "\"RadialMenu\" { \"A\" {} \"B\" {} }" } }));
	voc::Load(after, Files({ { "scripts/radialmenu.txt", "\"RadialMenu\" { \"A\" {} }" } }));
	voc::Load(empty, Files({}));
	CHECK(voc::WheelNamed(before, "B") == 1 && voc::WheelNamed(after, "A") == 0);
	CHECK(voc::WheelNamed(after, "B") == -1);
	CHECK(empty.wheels.empty() && voc::WheelNamed(empty, "A") == -1);
}

static void LineList() {
	voc::Profile profile;
	voc::Load(profile, Files({ { "scripts/talker/terror_player.txt",
		"criterion \"IsCoach\" \"who\" \"Coach\"\n"
		"Response R\n{\n scene \"scenes/b.vcd\"\n scene \"scenes/a.vcd\"\n scene \"scenes/B.vcd\"\n}\n"
		"Rule One\n{\n criteria IsCoach\n response R\n}\nRule Two\n{\n criteria IsCoach\n response R\n}\n" } }));
	CHECK(voc::SurvivorLines(profile, "Coach").size() == 2);
	CHECK(voc::SurvivorLines(profile, "Gambler").empty());
}

// Stands in for the IBaseFileSystem vtable: Read, Write, Open.
struct FakeFileSystem {
	std::string opened, missing;
	virtual int Read() { return 0; }
	virtual int Write() { return 0; }
	virtual void* Open(const char* name, const char*, const char*) {
		opened = name;
		return missing == name ? nullptr : this;
	}
};

static void Redirect() {
	FakeFileSystem fake;
	FakeFileSystem* volatile fs = &fake; // keeps the calls virtual
	auto open = [&](const char* name, const char* options) {
		CHECK(fs->Open(name, options, nullptr) != nullptr);
		return fake.opened;
	};
	CHECK(voc::StartRedirect(&fake, "scripts/radialmenu.txt", "C:\\mine.txt"));
	CHECK(open("scripts/RadialMenu.txt", "rb") == "C:\\mine.txt");
	CHECK(open("scripts/other.txt", "rb") == "scripts/other.txt");
	CHECK(open("scripts/radialmenu.txt", "wb") == "scripts/radialmenu.txt");
	fake.missing = "C:\\mine.txt"; // our copy is gone: the game's file still opens
	CHECK(open("scripts/radialmenu.txt", "rb") == "scripts/radialmenu.txt");
	fake.missing.clear();
	{
		voc::RedirectBypass bypass; // Skeeto reading the game's own wheels
		CHECK(open("scripts/radialmenu.txt", "rb") == "scripts/radialmenu.txt");
	}
	CHECK(open("scripts/radialmenu.txt", "rb") == "C:\\mine.txt");
	voc::StopRedirect();
	CHECK(open("scripts/radialmenu.txt", "rb") == "scripts/radialmenu.txt");
	CHECK(voc::StartRedirect(&fake, "scripts/radialmenu.txt", "C:\\mine.txt"));
	CHECK(open("scripts/radialmenu.txt", "rb") == "C:\\mine.txt");
	voc::StopRedirect();
}

int main() {
	Redirect();
	LineList();
	HistoryAfterReload();
	SlotFields();
	ExportStaysInside();
	WheelFile();
	std::printf("%s vocalizer\n", failures ? "FAIL" : "PASS");
	return failures != 0;
}
