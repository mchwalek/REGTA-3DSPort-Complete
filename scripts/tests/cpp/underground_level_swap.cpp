// Harness for test_underground_level_swap.py: CStreaming::LoadBigBuildingsWhenNeeded
// from stories/src/core/Streaming.cpp is pasted in at the marker below.
#define _3DS
#include "stubs.h"
#include "scenarios.h"

enum eLevelName { LEVEL_GENERIC, LEVEL_INDUSTRIAL, LEVEL_COMMERCIAL, LEVEL_SUBURBAN, LEVEL_UNDERGROUND };

// Each stubbed call appends one letter, so a scenario can check what ran.
static char calls[64];
static void call(char c) { size_t n = strlen(calls); assert(n + 1 < sizeof(calls)); calls[n] = c; calls[n + 1] = '\0'; }

#define ISLAND_LOADING_IS(p)

struct CCutsceneMgr { static bool processing; static bool IsCutsceneProcessing() { return processing; } };
bool CCutsceneMgr::processing;
struct CTheZones { static eLevelName m_CurrLevel; };
eLevelName CTheZones::m_CurrLevel;
struct CGame {
	static eLevelName currLevel;
	static void TidyUpMemory(bool, bool) { call('t'); }
};
eLevelName CGame::currLevel;
struct CTimer { static void Suspend() { call('('); } static void Resume() { call(')'); } };
struct cDMAudio { void SetEffectsFadeVol(uint8) { call('v'); } void Service() {} } DMAudio;
struct CPad { static void StopPadsShaking() {} };
struct CCollision { static void LoadCollisionScreen(eLevelName) { call('c'); } };
struct CReplay { static void EmptyReplayBuffer() {} };
struct CCamera { CVector GetPosition() const { return CVector(); } } TheCamera;
static const char *GetLevelSplashScreen(int) { return "splash"; }
static void LoadSplash(const char *) { call('s'); }

struct CStreaming {
	static eLevelName requested;
	static void RemoveUnusedBigBuildings(eLevelName) { call('B'); }
	static void RemoveUnusedBuildings(eLevelName) { call('b'); }
	static void RemoveUnusedModelsInLoadedList() { call('m'); }
	static void RequestBigBuildings(eLevelName level, const CVector &) { requested = level; call('r'); }
	static void LoadAllRequestedModels(bool) { call('l'); }
	static void LoadBigBuildingsWhenNeeded(void);
};
eLevelName CStreaming::requested;

/*@FUNCTION@*/

static void run(eLevelName zone, eLevelName current) {
	calls[0] = '\0';
	CStreaming::requested = LEVEL_GENERIC;
	CTheZones::m_CurrLevel = zone;
	CGame::currLevel = current;
	CStreaming::LoadBigBuildingsWhenNeeded();
}

// The SD data has no underground world to load. Keep the island that is loaded.
static void underground_keeps_island() {
	run(LEVEL_UNDERGROUND, LEVEL_SUBURBAN);
	assert(CGame::currLevel == LEVEL_SUBURBAN);
	assert(calls[0] == '\0');
}

static void island_change_still_swaps() {
	run(LEVEL_COMMERCIAL, LEVEL_SUBURBAN);
	assert(CGame::currLevel == LEVEL_COMMERCIAL);
	assert(CStreaming::requested == LEVEL_COMMERCIAL);
	assert(strchr(calls, 'B') && strchr(calls, 'b') && strchr(calls, 's') && strchr(calls, 'l'));
}

static void generic_or_same_level_does_nothing() {
	run(LEVEL_GENERIC, LEVEL_SUBURBAN);
	assert(CGame::currLevel == LEVEL_SUBURBAN && calls[0] == '\0');
	run(LEVEL_SUBURBAN, LEVEL_SUBURBAN);
	assert(CGame::currLevel == LEVEL_SUBURBAN && calls[0] == '\0');
}

int main(int argc, char **argv) {
	SCENARIOS_BEGIN
	SCENARIO(underground_keeps_island)
	SCENARIO(island_change_still_swaps)
	SCENARIO(generic_or_same_level_does_nothing)
	SCENARIOS_END
}
