// Harness for test_train_camera_stick.py: the stick-reading lines of the _3DS
// CCam::Process_FollowPed_Rotation (stories/src/core/Cam.cpp) are pasted in at
// STICK.
#include "stubs.h"
#include "scenarios.h"

struct CVehicle {};

static int16 stickLeftRight, stickUpDown;
static bool forceBehindHeld;
static CVehicle *playerTrain;

struct CPad {
	int16 LookAroundLeftRight(void) { return stickLeftRight; }
	int16 LookAroundUpDown(void) { return stickUpDown; }
	bool ForceCameraBehindPlayer(void) { return forceBehindHeld; }
	static CPad *GetPad(int) { static CPad pad; return &pad; }
};

static CVehicle *FindPlayerTrain(void) { return playerTrain; }

static void
ReadStick(float &outX, float &outY, bool &outActive)
{
/*@STICK@*/
	outX = stickX;
	outY = stickY;
	outActive = stickActive;
}

static CVehicle train;

// PS2 follow cam 0x281f50 zeroes both look axes while FindPlayerTrain() is set.
static void
stick_ignored_in_train()
{
	stickLeftRight = 60;
	stickUpDown = -40;
	forceBehindHeld = false;
	playerTrain = &train;
	float x, y;
	bool active;
	ReadStick(x, y, active);
	assert(x == 0.0f && y == 0.0f);
	// The whisker flag still reads the stick, as on PS2.
	assert(active);
}

static void
stick_used_on_foot()
{
	stickLeftRight = 60;
	stickUpDown = -40;
	forceBehindHeld = false;
	playerTrain = nil;
	float x, y;
	bool active;
	ReadStick(x, y, active);
	assert(x == -60.0f && y == -40.0f);
	assert(active);
}

static void
force_behind_in_train()
{
	stickLeftRight = 0;
	stickUpDown = 0;
	forceBehindHeld = true;
	playerTrain = &train;
	float x, y;
	bool active;
	ReadStick(x, y, active);
	assert(active);
}

int
main(int argc, char **argv)
{
	SCENARIOS_BEGIN
	SCENARIO(stick_ignored_in_train)
	SCENARIO(stick_used_on_foot)
	SCENARIO(force_behind_in_train)
	SCENARIOS_END
}
