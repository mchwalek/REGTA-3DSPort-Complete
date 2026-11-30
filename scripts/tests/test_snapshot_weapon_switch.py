#!/usr/bin/env python3
"""Regression test: no weapon switch while the camera flash runs
(CSpecialFX::bSnapShotActive), as PS2 CPlayerPed::ProcessWeaponSwitch does
at 0x34c4ac. Without it the last photo of "See the Sight Before your Flight"
switched the empty camera to the sniper rifle, and the fire button that
CWeapon::Fire's pad clear made "just down" again fired a sniper shot.

Extracts the switchDetectDone block of CPlayerPed::ProcessWeaponSwitch from
stories/src/peds/PlayerPed.cpp into cpp/snapshot_weapon_switch.cpp.
"""
import unittest

from cpptest import Program, between, harness, read_source


class TestSnapshotWeaponSwitch(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        src = read_source("stories/src/peds/PlayerPed.cpp")
        src = src[src.index("CPlayerPed::ProcessWeaponSwitch(CPad *padUsed)"):]
        gate = between(src, "switchDetectDone:", "\n}\n")
        cls.program = Program(harness("snapshot_weapon_switch.cpp", GATE=gate))

    @classmethod
    def tearDownClass(cls):
        cls.program.close()

    def _scenario(self, name):
        self.assertEqual(self.program.run(name).strip(), "ok")

    def test_snapshot_blocks_switch(self):
        self._scenario("snapshot_blocks_switch")

    def test_switches_without_snapshot(self):
        self._scenario("switches_without_snapshot")

    def test_aim_gun_blocks(self):
        self._scenario("aim_gun_blocks")


if __name__ == "__main__":
    unittest.main()
