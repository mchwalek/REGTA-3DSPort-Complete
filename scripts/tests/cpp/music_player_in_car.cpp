// Harness for test_train_no_radio.py: cMusicManager::PlayerInCar from
// stories/src/audio/MusicManager.cpp is pasted in at FUNC.
#include "stubs.h"
#include "scenarios.h"

typedef bool bool8;
#define TRUE true
#define FALSE false

enum { PED_DRIVING, PED_DRAG_FROM_CAR, PED_EXIT_CAR, PED_ARRESTED };
enum { STATUS_PLAYER, STATUS_WRECKED };
enum { MI_SENTINEL = 133, MI_TRAIN = 197 };

struct CVehicle {
	int status;
	int model;
	int GetStatus(void) { return status; }
	int GetModelIndex(void) { return model; }
};

static CVehicle *playerVehicle;
struct cAudioManager {
	CVehicle *FindVehicleOfPlayer(void) { return playerVehicle; }
};
static cAudioManager AudioManager;

struct CPlayerPed {
	int m_nPedState;
};
static CPlayerPed player;
static CPlayerPed *FindPlayerPed(void) { return &player; }

struct cMusicManager {
	bool8 PlayerInCar();
};

/*@FUNC@*/

static CVehicle vehicle;

static bool8
InVehicle(int model, int status)
{
	vehicle.model = model;
	vehicle.status = status;
	playerVehicle = &vehicle;
	player.m_nPedState = PED_DRIVING;
	cMusicManager mm;
	return mm.PlayerInCar();
}

// PS2 cMusicManager::PlayerInCar (0x16a050) returns false for model 0xc5 (MI_TRAIN).
static void
train_is_not_car()
{
	assert(InVehicle(MI_TRAIN, STATUS_PLAYER) == FALSE);
}

static void
car_is_car()
{
	assert(InVehicle(MI_SENTINEL, STATUS_PLAYER) == TRUE);
}

static void
wrecked_is_not_car()
{
	assert(InVehicle(MI_SENTINEL, STATUS_WRECKED) == FALSE);
}

int
main(int argc, char **argv)
{
	SCENARIOS_BEGIN
	SCENARIO(train_is_not_car)
	SCENARIO(car_is_car)
	SCENARIO(wrecked_is_not_car)
	SCENARIOS_END
}
