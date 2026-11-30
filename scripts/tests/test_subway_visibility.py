#!/usr/bin/env python3
"""CCullZones::Update keeps the subway drawn while the camera is underground.

It hides every subway building when the camera is outside a CULL.IPL zone with
ATTRZONE_SUBWAYVISIBLE. At Shoreside Vale no such zone covers the east end of
Sub_stationA, so the platform level and the tunnels vanished there while their
collision stayed. PS2 (SLES_541.35 0x352590) keeps the subway drawn when the
camera is below z 5 at that change.

The scenarios live in cpp/subway_visibility.cpp.
"""
import unittest

from cpptest import Program, extract_function, harness, read_source


class SubwayVisibility(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        src = read_source("stories/src/core/ZoneCull.cpp")
        cls.program = Program(harness(
            "subway_visibility.cpp",
            HEADER=read_source("stories/src/core/ZoneCull.h"),
            INIT=extract_function(src, "void\nCCullZones::Init"),
            ADDCULLZONE=extract_function(src, "void\nCCullZones::AddCullZone"),
            FINDATTRIBS=extract_function(src, "int32\nCCullZones::FindAttributesForCoors"),
            UPDATE=extract_function(src, "void\nCCullZones::Update")))

    @classmethod
    def tearDownClass(cls):
        cls.program.close()

    def _scenario(self, name):
        self.assertEqual(self.program.run(name).strip(), "ok")

    def test_underground_keeps_subway_outside_zones(self):
        self._scenario("underground_keeps_subway_outside_zones")

    def test_street_hides_subway(self):
        self._scenario("street_hides_subway")

    def test_subway_zone_shows_subway(self):
        self._scenario("subway_zone_shows_subway")


if __name__ == "__main__":
    unittest.main()
