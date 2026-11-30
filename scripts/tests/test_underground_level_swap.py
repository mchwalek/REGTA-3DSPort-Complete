#!/usr/bin/env python3
"""CStreaming::LoadBigBuildingsWhenNeeded must not swap to LEVEL_UNDERGROUND on 3DS.

The subway boxes in GTA3.ZON have level 4. PS2 (SLES_541.35 0x18b760) swaps
to that level and streams the stations from UNDERG.LVZ (0x1fdce0). reLCS has
no underground world: its stations are level-3 IPL instances. The swap
unloaded them and stopped drawing the island's big buildings, so after the
load screen most of the Shoreside Vale station was gone.

The scenarios live in cpp/underground_level_swap.cpp.
"""
import unittest

from cpptest import Program, extract_function, harness, read_source


class UndergroundLevelSwap(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        fn = extract_function(read_source("stories/src/core/Streaming.cpp"),
                              "void\nCStreaming::LoadBigBuildingsWhenNeeded")
        cls.program = Program(harness("underground_level_swap.cpp", FUNCTION=fn))

    @classmethod
    def tearDownClass(cls):
        cls.program.close()

    def _scenario(self, name):
        self.assertEqual(self.program.run(name).strip(), "ok")

    def test_underground_keeps_island(self):
        self._scenario("underground_keeps_island")

    def test_island_change_still_swaps(self):
        self._scenario("island_change_still_swaps")

    def test_generic_or_same_level_does_nothing(self):
        self._scenario("generic_or_same_level_does_nothing")


if __name__ == "__main__":
    unittest.main()
