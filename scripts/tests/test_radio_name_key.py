#!/usr/bin/env python3
"""Regression test: the top-of-screen radio name. PS2 prints a name for
stations 0-9 and "RADIO OFF" for tracks 10-22 only (jump table 0x3aca00,
FEA_NON at 0x16aafc). Police and taxi vehicles (tracks 24, 25) print nothing,
where reLCS printed "RADIO OFF".
See docs/superpowers/specs/2026-11-30-subway-train-parity-design.md."""
import unittest

from cpptest import Program, extract_function, harness, read_source


class TestRadioNameKey(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        src = read_source("stories/src/audio/MusicManager.cpp")
        func = extract_function(src, "static const char *\nGetRadioNameKey(")
        cls.program = Program(harness("radio_name_key.cpp", FUNC=func))

    @classmethod
    def tearDownClass(cls):
        cls.program.close()

    def _scenario(self, name):
        self.assertEqual(self.program.run(name).strip(), "ok")

    def test_stations_show_their_name(self):
        self._scenario("stations_show_their_name")

    def test_off_and_ambient_show_radio_off(self):
        self._scenario("off_and_ambient_show_radio_off")

    def test_police_taxi_and_rest_show_nothing(self):
        self._scenario("police_taxi_and_rest_show_nothing")


if __name__ == "__main__":
    unittest.main()
