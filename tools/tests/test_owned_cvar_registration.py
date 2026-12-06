"""Offline test of the actual owned-ConVar wrapper using a simulated engine."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import compile_run


FIXTURE = r"""
#include "bus/helpers/skeeto_owned_cvar.cpp"
#include <cassert>
#include <cstdlib>
#include <map>
#include <string>
#include <cstdio>

struct MockVar {
	void** vtable;
	const char* def;
	float current, lo, hi;
	char* value;
};
struct RegEntry { void* object; bool var; };
std::map<std::string, RegEntry> registry;
void* fakeTable[17]{};
MockVar stock{}, foreign{}, foreignCommand{};
void* g_cvar = &registry;
enum class Result { Linked, NotLinked, WrongKind, Replaced };
Result result = Result::Linked;
int constructions = 0, setters = 0, warnings = 0, releases = 0;
bool haveTypedLookup = true, haveBaseLookup = true;

static void Change(MockVar& v, const char* s) {
	// Model engine ownership, not Source runtime: the simulated dispatch
	// allocates and releases its string itself, including growth on console input.
	delete[] v.value;
	++releases;
	v.value = new char[std::strlen(s)+1];
	std::strcpy(v.value, s);
	v.current = std::strtof(s, nullptr);
}
void* __fastcall Constructor(void* self, void*, const char* name, const char* def, int flags,
	const char* help, bool hasMin, float lo, bool hasMax, float hi) {
	++constructions;
	assert(flags == (kFCvarArchive | kFCvarRelease) && hasMin && hasMax && help);
	auto& v = *static_cast<MockVar*>(self);
	v = {fakeTable, def, std::strtof(def, nullptr), lo, hi, nullptr};
	Change(v, def);
	switch (result) {
	case Result::Linked: registry[name] = {self, true}; break;
	case Result::WrongKind: registry[name] = {self, false}; break;
	case Result::Replaced: registry[name] = {&foreign, true}; break;
	default: break;
	}
	return self;
}
void __fastcall SetFloat(void* self, void*, float value) {
	++setters;
	auto& v = *static_cast<MockVar*>(self);
	value = value < v.lo ? v.lo : (value > v.hi ? v.hi : value);
	char s[32]{};
	sprintf_s(s, "%g", value);
	Change(v, s);
}
void* __fastcall LookupBase(void*, void*, const char* name) {
	const auto it = registry.find(name);
	return it == registry.end() ? nullptr : it->second.object;
}
void* __fastcall LookupVar(void*, void*, const char* name) {
	const auto it = registry.find(name);
	return it == registry.end() || !it->second.var ? nullptr : it->second.object;
}
void* VGet(void* obj, int slot) {
	if (obj == g_cvar) {
		if (slot == 10 && haveBaseLookup) return reinterpret_cast<void*>(&LookupBase);
		if (slot == 12 && haveTypedLookup) return reinterpret_cast<void*>(&LookupVar);
		return nullptr;
	}
	return static_cast<MockVar*>(obj)->vtable[slot];
}
bool IsExec(void* p) { return p != nullptr; }
void* CvarFind(const char* key) { return LookupVar(g_cvar, nullptr, key); }
bool CvarReadPair(void* p, int* n, float* f) {
	auto& var = *static_cast<MockVar*>(p);
	*f = var.current;
	*n = static_cast<int>(*f);
	return true;
}
void Log(const char*, ...) { ++warnings; }
int CountPat(const char*, const char*, uintptr_t*, int) { return 0; }

int main() {
	assert(!SkeetoOwnedConVarsReady() && !SkeetoOwnedConVarSetInt(&stock, 2));
	fakeTable[13] = reinterpret_cast<void*>(&SetFloat);
	abi = {reinterpret_cast<Ctor>(&Constructor), fakeTable, reinterpret_cast<Setter>(&SetFloat)};
	abiReady.store(true);
	assert(!SkeetoOwnedConVarsReady()); // anchor absent
	stock.vtable = fakeTable;
	registry["cl_crosshair_red"] = {&stock, true};
	assert(SkeetoOwnedConVarsReady());
	haveBaseLookup = false;
	assert(!SkeetoOwnedConVarsReady());
	haveBaseLookup = true;
	haveTypedLookup = false;
	assert(!RegisterSkeetoOwnedIntConVar("unavailable", "help", 22, "100", 0, 100));
	haveTypedLookup = true;
	registry["takenCmd"] = {&foreignCommand, false};
	registry["takenVar"] = {&foreign, true};
	assert(!RegisterSkeetoOwnedIntConVar("takenCmd","help",22,"100",0,100));
	assert(!RegisterSkeetoOwnedIntConVar("takenVar","help",22,"100",0,100));
	assert(constructions == 0 && setters == 0 && warnings == 2);

	auto* volume = static_cast<MockVar*>(RegisterSkeetoOwnedIntConVar("vol","help",22,"100",0,100));
	assert(volume && CvarFind("vol") == volume && volume->current == 22.f);
	assert(std::strcmp(volume->def, "100") == 0);
	assert(std::strcmp(volume->value, "22") == 0);
	const int before = setters;
	assert(SkeetoOwnedConVarSetInt(volume,22) && setters == before);
	Change(*volume,"22.500000000000000000000");
	assert(std::strlen(volume->value) > 16 && volume->current == 22.5f);
	assert(SkeetoOwnedConVarSetInt(volume,22) && volume->current == 22.f);
	assert(setters == before+1 && releases >= 4);
	assert(!SkeetoOwnedConVarSetInt(volume,101));
	auto* enabled = static_cast<MockVar*>(RegisterSkeetoOwnedIntConVar("enabled","help",30,"0",0,1));
	assert(enabled && enabled->current == 1.f && std::strcmp(enabled->def,"0") == 0);

	const int after = setters;
	result = Result::NotLinked;
	assert(!RegisterSkeetoOwnedIntConVar("notLinked","help",40,"100",0,100));
	result = Result::WrongKind;
	assert(!RegisterSkeetoOwnedIntConVar("wrongKind","help",40,"100",0,100));
	result = Result::Replaced;
	assert(!RegisterSkeetoOwnedIntConVar("replaced","help",40,"100",0,100));
	assert(CvarFind("replaced") == &foreign && foreign.value == nullptr && after == setters);
	for (unsigned i = 0; i < used; ++i) delete[] reinterpret_cast<MockVar*>(objects[i].shell)->value;
	puts("Owned ConVar fixture passed: native constructor defaults and limits, engine-owned string, fractional edits, collision and type/identity rejection.");
}
"""


if __name__ == "__main__":
    with TemporaryDirectory(prefix="skeeto-owned-cvar-") as temp:
        compile_run(FIXTURE, Path(temp))
