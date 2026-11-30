// Harness for test_subway_visibility.py: CCullZones::Update, FindAttributesForCoors and
// AddCullZone from stories/src/core/ZoneCull.cpp, and the real class from ZoneCull.h,
// are pasted in at the markers below.
#include "stubs.h"
#include "scenarios.h"

#define NUMATTRIBZONES 2000

// FindAttributesForCoors calls Max on an int32 and an int16.
static inline int32 Max(int32 a, int32 b) { return a > b ? a : b; }

/*@HEADER@*/

// The subway pieces are drawn unless the last MarkSubwayAsInvisible call hid them.
static bool subwayDrawn = true;
void CCullZones::MarkSubwayAsInvisible(bool visible) { subwayDrawn = visible; }
void CCullZones::UpdateAtBeachForAudio(void) {}

struct CTimer {
	static uint32 frame;
	static uint32 GetFrameCounter() { return frame; }
};
uint32 CTimer::frame;
struct CCamera {
	CVector gameCam;
	bool m_bCameraJustRestored;
	CVector GetGameCamPosition() const { return gameCam; }
} TheCamera;
static CVector FindPlayerCoors() { return CVector(); }

int32 CCullZones::NumAttributeZones;
CAttributeZone CCullZones::aAttributeZones[NUMATTRIBZONES];
int32 CCullZones::CurrentWantedLevelDrop_Player;
int32 CCullZones::CurrentFlags_Camera;
int32 CCullZones::CurrentFlags_Player;
bool CCullZones::bCurrentSubwayIsInvisible;
bool CCullZones::bAtBeachForAudio;

/*@INIT@*/
/*@ADDCULLZONE@*/
/*@FINDATTRIBS@*/
/*@UPDATE@*/

// The ATTRZONE_SUBWAYVISIBLE (0x80) zones around the Shoreside Vale station in
// DATA/Maps/CULL.IPL: min x/y/z, then max x/y/z. Flag 0x80 is in each one.
static const float shoresideZones[][6] = {
	{ -865.603f, -887.26f, 9.94341f, -565.603f, -777.26f, 24.9434f },
	{ -789.721f, -777.638f, 5.86173f, -639.721f, -667.638f, 30.8617f },
	{ -642.561f, -777.638f, 5.86173f, -492.561f, -667.638f, 30.8617f },
	{ -753.241f, -922.093f, -15.2947f, -703.241f, -808.093f, -5.29474f },
	{ -669.488f, -771.051f, 4.07093f, -635.514f, -757.051f, 19.0709f },
	{ -684.277f, -771.051f, 2.83819f, -669.277f, -757.051f, 12.8382f },
	{ -753.241f, -742.325f, -15.2947f, -703.241f, -643.325f, -5.29474f },
	{ -766.893f, -813.264f, -7.483f, -683.593f, -737.464f, 22.517f },
};

static void setup() {
	CCullZones::Init();
	for (const auto &z : shoresideZones)
		CCullZones::AddCullZone(CVector(), z[0], z[3], z[1], z[4], z[2], z[5], 0x80, 0);
	subwayDrawn = true;
	CTimer::frame = 2;
}

// One game frame on which the camera attributes refresh.
static void cameraAt(float x, float y, float z) {
	TheCamera.gameCam = CVector(x, y, z);
	CCullZones::Update();
}

// Platform floor under the main zone box, then the east end of Sub_stationA.
// No 0x80 zone covers the east end, which is below the street.
static void underground_keeps_subway_outside_zones() {
	setup();
	cameraAt(-725.0f, -775.0f, -2.0f);
	assert(subwayDrawn);
	cameraAt(-670.0f, -780.0f, -5.0f);
	assert(subwayDrawn);
}

static void street_hides_subway() {
	setup();
	cameraAt(-725.0f, -775.0f, -2.0f);
	assert(subwayDrawn);
	cameraAt(-500.0f, -600.0f, 10.0f);
	assert(!subwayDrawn);
}

static void subway_zone_shows_subway() {
	setup();
	cameraAt(-500.0f, -600.0f, 10.0f);
	cameraAt(-725.0f, -775.0f, -2.0f);
	assert(subwayDrawn);
}

int main(int argc, char **argv) {
	SCENARIOS_BEGIN
	SCENARIO(underground_keeps_subway_outside_zones)
	SCENARIO(street_hides_subway)
	SCENARIO(subway_zone_shows_subway)
	SCENARIOS_END
}
