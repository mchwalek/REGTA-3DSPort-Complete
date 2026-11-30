// Harness for test_train_no_sit_anim.py: RestorePlayerVehicleInvariant from
// stories/src/peds/PlayerPed.cpp is pasted in at FUNC.
#include "stubs.h"
#include "scenarios.h"

#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))

enum { PED_IDLE, PED_DRIVING, PED_EXIT_CAR, PED_DRAG_FROM_CAR, PED_ARRESTED, PED_EXIT_TRAIN, PED_NONE };
enum { PEDMOVE_NONE, PEDMOVE_STILL };
enum { OBJECTIVE_NONE, OBJECTIVE_LEAVE_CAR, OBJECTIVE_LEAVE_CAR_AND_DIE };

struct CEntity {};
struct RpClump {};

struct CVehicle : CEntity {
	struct CPlayerPed *pDriver;
	struct CPlayerPed *pPassengers[8];
	bool train;
	bool bIsBus;
	bool IsTrain(void) { return train; }
	void CleanUpOldReference(CEntity **) {}
	void RegisterReference(CEntity **) {}
};

struct CAnimBlendAssociation {};

static bool removedAnims;
static bool addedInCarAnims;

struct CPlayerPed : CEntity {
	CVehicle *m_pMyVehicle;
	int m_nPedState;
	int m_nLastPedState;
	int m_objective;
	int m_nStoredMoveState;
	int m_nMoveState;
	bool bInVehicle;
	bool bUsesCollision, bIsStanding, bWasStanding, bIsInTheAir, bIsLanding;
	bool bRenderPedInCar, bChangedSeat;
	void *m_pArrestingCop;
	float m_fHealth;
	CAnimBlendAssociation *m_pVehicleAnim;
	CVector m_vecMoveSpeed;
	RpClump clump;
	RpClump *GetClump(void) { return &clump; }
	bool DyingOrDead(void) { return false; }
	bool EnteringCar(void) { return false; }
	void SetPedState(int s) { m_nPedState = s; }
	void SetMoveState(int s) { m_nMoveState = s; }
	void RemoveWeaponWhenEnteringVehicle(void) {}
	void AddInCarAnims(CVehicle *, bool) { addedInCarAnims = true; }
	void SetPedPositionInCar(void) {}
};

struct CCutsceneMgr {
	static bool IsRunning(void) { return false; }
	static bool IsCutsceneProcessing(void) { return false; }
};

static CVehicle *vehicleSlots[2];
struct CVehiclePool {
	int32 GetSize(void) { return 2; }
	CVehicle *GetSlot(int32 i) { return vehicleSlots[i]; }
};
static CVehiclePool vehiclePool;
struct CPools {
	static CVehiclePool *GetVehiclePool(void) { return &vehiclePool; }
};

static void RpAnimBlendClumpRemoveAllAssociations(RpClump *) { removedAnims = true; }
static bool HasPlayerVehicleSeatAnim(CPlayerPed *, CVehicle *, bool) { return false; }

/*@FUNC@*/

static CVehicle vehicle;
static CPlayerPed player;

static void
SeatPassenger(bool train, int state)
{
	memset(&vehicle, 0, sizeof(vehicle));
	memset(&player, 0, sizeof(player));
	vehicle.train = train;
	vehicle.pPassengers[0] = &player;
	vehicleSlots[0] = &vehicle;
	player.m_pMyVehicle = &vehicle;
	player.bInVehicle = true;
	player.m_nPedState = state;
	player.m_fHealth = 100.0f;
	removedAnims = addedInCarAnims = false;
}

// PS2 PedSetInTrainCB (0x3178f8) adds no seat anim; Toni keeps the TRAIN_getin pose.
static void
train_passenger_kept()
{
	SeatPassenger(true, PED_DRIVING);
	RestorePlayerVehicleInvariant(&player);
	assert(!removedAnims);
	assert(!addedInCarAnims);
	assert(player.m_nPedState == PED_DRIVING);
}

// During TRAIN_getout the player is still a passenger; the exit must not be undone.
static void
train_exit_state_kept()
{
	SeatPassenger(true, PED_EXIT_TRAIN);
	RestorePlayerVehicleInvariant(&player);
	assert(!removedAnims);
	assert(player.m_nPedState == PED_EXIT_TRAIN);
}

static void
car_passenger_repaired()
{
	SeatPassenger(false, PED_DRIVING);
	RestorePlayerVehicleInvariant(&player);
	assert(removedAnims);
	assert(addedInCarAnims);
	assert(player.m_nPedState == PED_DRIVING);
}

int
main(int argc, char **argv)
{
	SCENARIOS_BEGIN
	SCENARIO(train_passenger_kept)
	SCENARIO(train_exit_state_kept)
	SCENARIO(car_passenger_repaired)
	SCENARIOS_END
}
