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
	const std::string out = voc::WheelsText(profile, edits);
	for (const char* kept : { "\"owner\" \"me\"", "\"owner\" \"nick\"", "\"label\" \"My label\"", "\"command\" \"vocalize PlayerYes\"" })
		CHECK(out.find(kept) != std::string::npos);
	voc::Profile again;
	voc::Load(again, Files({ { "scripts/radialmenu.txt", out } }));
	CHECK(again.wheels.size() == 1 && again.wheels[0].extra.size() == 1 && again.wheels[0].slots[0].extra.size() == 2);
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

// edits.txt from a build with line editing still loads its slots.
static void OldEdits() {
	const voc::Edits edits = voc::LoadEdits("rule\tR\t5\nscene\t\"a.vcd\"\nslot\tW|North\tvocalize A\tA\n");
	CHECK(edits.slots.size() == 1 && edits.slots.at("W|North").command == "vocalize A");
	CHECK(voc::SaveEdits(edits) == "slot\tW|North\tvocalize A\tA\n");
}

// A slot is pending until the wheels in use match the draft.
static void Draft() {
	voc::Profile game;
	voc::Load(game, Files({ { "scripts/radialmenu.txt", kRadial } }));
	const std::string name = game.wheels[0].name;
	const voc::Slot original = game.wheels[0].slots[0];
	voc::Edits edits;
	CHECK(!voc::Pending(game.wheels, name, voc::Drafted(edits, name, original)));
	edits.slots[name + "|North"] = { "", "vocalize PlayerYes", "Yes", {} };
	const voc::Slot draft = voc::Drafted(edits, name, original);
	CHECK(voc::Pending(game.wheels, name, draft));
	const auto applied = voc::ParseWheels(voc::WheelsText(game, edits));
	CHECK(!voc::Pending(applied, name, draft));
	CHECK(voc::Pending(applied, name, original)); // discarded, but still applied
	for (auto& slot : game.wheels[0].slots) // untouched and empty slots stay clean
		CHECK(!voc::Pending(applied, name, voc::Drafted(edits, name, slot)));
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
	OldEdits();
	Draft();
	HistoryAfterReload();
	SlotFields();
	WheelFile();
	std::printf("%s vocalizer\n", failures ? "FAIL" : "PASS");
	return failures != 0;
}
