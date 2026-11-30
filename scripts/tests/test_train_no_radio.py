#!/usr/bin/env python3
"""Regression test: in a train the music manager must treat the player as on
foot, so no radio plays and the station cannot be changed. PS2
cMusicManager::PlayerInCar (0x16a050) returns false for MI_TRAIN (0xc5),
MI_RHINO (0xa2) and while the player has bKnockedUpIntoAir or bKnockedOffBike.
See docs/superpowers/specs/2026-11-30-subway-train-parity-design.md."""
import unittest

from cpptest import Program, extract_function, harness, read_source


class TestTrainNoRadio(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        src = read_source("stories/src/audio/MusicManager.cpp")
        func = extract_function(src, "bool8\ncMusicManager::PlayerInCar(")
        cls.program = Program(harness("music_player_in_car.cpp", FUNC=func))

    @classmethod
    def tearDownClass(cls):
        cls.program.close()

    def _scenario(self, name):
        self.assertEqual(self.program.run(name).strip(), "ok")

    def test_train_is_not_car(self):
        self._scenario("train_is_not_car")

    def test_car_is_car(self):
        self._scenario("car_is_car")

    def test_wrecked_is_not_car(self):
        self._scenario("wrecked_is_not_car")

    def test_rhino_is_not_car(self):
        self._scenario("rhino_is_not_car")

    def test_knocked_into_air_is_not_car(self):
        self._scenario("knocked_into_air_is_not_car")

    def test_knocked_off_bike_is_not_car(self):
        self._scenario("knocked_off_bike_is_not_car")


if __name__ == "__main__":
    unittest.main()
