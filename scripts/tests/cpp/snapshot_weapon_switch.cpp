// Harness for test_snapshot_weapon_switch.py: the switchDetectDone block of
// CPlayerPed::ProcessWeaponSwitch (stories/src/peds/PlayerPed.cpp) is pasted
// in at GATE.
#include <cassert>
#include "scenarios.h"

enum { PED_SNIPER_MODE, PED_ATTACK, PED_FIGHT, PED_AIM_GUN };
enum { SLOT_SNIPER = 8, SLOT_CAMERA = 9 };

struct CSpecialFX {
	static bool bSnapShotActive;
};
bool CSpecialFX::bSnapShotActive;

struct CPlayerPed {
	int m_nSelectedWepSlot;
	int m_currentWeapon;
	int m_nPedState;
	bool switched;

	void RemoveWeaponAnims(int, float) {}
	void MakeChangesForNewWeapon(int slot)
	{
		m_currentWeapon = slot;
		switched = true;
	}
	void ProcessWeaponSwitch()
	{
/*@GATE@*/
	}
};

// The frame after the last photo: camera empty, sniper rifle selected by the
// spent-ammo check, ped still in sniper (camera) mode.
static CPlayerPed
CameraToSniper(int pedState)
{
	CPlayerPed ped = { SLOT_SNIPER, SLOT_CAMERA, pedState, false };
	ped.ProcessWeaponSwitch();
	return ped;
}

static void
snapshot_blocks_switch()
{
	CSpecialFX::bSnapShotActive = true;
	CPlayerPed ped = CameraToSniper(PED_SNIPER_MODE);
	assert(!ped.switched);
	assert(ped.m_currentWeapon == SLOT_CAMERA);
}

static void
switches_without_snapshot()
{
	CSpecialFX::bSnapShotActive = false;
	CPlayerPed ped = CameraToSniper(PED_SNIPER_MODE);
	assert(ped.switched);
	assert(ped.m_currentWeapon == SLOT_SNIPER);
}

static void
aim_gun_blocks()
{
	CSpecialFX::bSnapShotActive = false;
	CPlayerPed ped = CameraToSniper(PED_AIM_GUN);
	assert(!ped.switched);
	assert(ped.m_currentWeapon == SLOT_CAMERA);
}

int
main(int argc, char **argv)
{
	SCENARIOS_BEGIN
	SCENARIO(snapshot_blocks_switch)
	SCENARIO(switches_without_snapshot)
	SCENARIO(aim_gun_blocks)
	SCENARIOS_END
}
