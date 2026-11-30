#!/usr/bin/env python3
"""Tests for the "Next Stop:/Current Stop:" train text, ported from PS2
CTrain::ProcessControl (0x323430), and for the PS2 subway station table
(0x39a4b0). See docs/superpowers/specs/2026-11-30-subway-train-parity-design.md."""
import unittest

from cpptest import Program, between, extract_function, harness, read_source


class TestTrainStationText(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        src = read_source("stories/src/vehicles/Train.cpp")
        tables = "\n".join([
            between(src, "static float StationDist[3]", ";", include_end=True),
            between(src, "static float StationDist_S[4]", ";", include_end=True),
            between(src, "enum { TRAIN_STATION_TEXT_NONE", "};", include_end=True),
            between(src, "static const char *ElStationTextKeys", "};", include_end=True),
            between(src, "static const char *SubwayStationTextKeys", "};", include_end=True),
        ])
        helper = extract_function(src, "static int32\nFindTrainStationText(")
        cls.program = Program(harness("train_station_text.cpp", TABLES=tables, HELPER=helper))

    @classmethod
    def tearDownClass(cls):
        cls.program.close()

    def _scenario(self, name):
        self.assertEqual(self.program.run(name).strip(), "ok")

    def test_subway_table_is_ps2(self):
        self._scenario("subway_table_is_ps2")

    def test_next_stop_window(self):
        self._scenario("next_stop_window")

    def test_current_stop_window(self):
        self._scenario("current_stop_window")

    def test_gap_draws_nothing(self):
        self._scenario("gap_draws_nothing")

    def test_wrap_to_station_zero(self):
        self._scenario("wrap_to_station_zero")

    def test_subway_current_stop(self):
        self._scenario("subway_current_stop")

    def test_station_keys_order(self):
        self._scenario("station_keys_order")


if __name__ == "__main__":
    unittest.main()
