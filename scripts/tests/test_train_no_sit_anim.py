#!/usr/bin/env python3
"""Regression test: the port-only RestorePlayerVehicleInvariant must leave a
player in a train alone. PS2 PedSetInTrainCB (0x3178f8) adds no seat anim, so
the invariant used to see "no seat anim", call AddInCarAnims and make Toni sit
down in the train. See docs/superpowers/specs/2026-11-30-subway-train-parity-design.md."""
import unittest

from cpptest import Program, extract_function, harness, read_source


class TestTrainNoSitAnim(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        src = read_source("stories/src/peds/PlayerPed.cpp")
        func = extract_function(src, "static void\nRestorePlayerVehicleInvariant(")
        cls.program = Program(harness("player_vehicle_invariant.cpp", FUNC=func))

    @classmethod
    def tearDownClass(cls):
        cls.program.close()

    def _scenario(self, name):
        self.assertEqual(self.program.run(name).strip(), "ok")

    def test_train_passenger_kept(self):
        self._scenario("train_passenger_kept")

    def test_train_exit_state_kept(self):
        self._scenario("train_exit_state_kept")

    def test_car_passenger_repaired(self):
        self._scenario("car_passenger_repaired")


if __name__ == "__main__":
    unittest.main()
