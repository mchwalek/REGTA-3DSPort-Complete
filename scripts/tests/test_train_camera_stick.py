#!/usr/bin/env python3
"""Regression test: in a train the on-foot follow camera must ignore the look
stick. PS2 follow cam 0x281f50 zeroes both look axes while FindPlayerTrain()
is set; the 3DS port read them unconditionally, so the camera turned in a
stopped train. See docs/superpowers/specs/2026-11-30-subway-train-parity-design.md."""
import unittest

from cpptest import Program, between, harness, read_source


class TestTrainCameraStick(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        src = read_source("stories/src/core/Cam.cpp")
        stick = between(src, "\tfloat stickX = -(float)CPad::GetPad(0)->LookAroundLeftRight();", "\t// Step 2a:")
        cls.program = Program(harness("train_stick_gate.cpp", STICK=stick))

    @classmethod
    def tearDownClass(cls):
        cls.program.close()

    def _scenario(self, name):
        self.assertEqual(self.program.run(name).strip(), "ok")

    def test_stick_ignored_in_train(self):
        self._scenario("stick_ignored_in_train")

    def test_stick_used_on_foot(self):
        self._scenario("stick_used_on_foot")

    def test_force_behind_in_train(self):
        self._scenario("force_behind_in_train")


if __name__ == "__main__":
    unittest.main()
