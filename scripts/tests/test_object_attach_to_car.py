#!/usr/bin/env python3
"""Regression test: ATTACH_OBJECT_TO_CAR must keep a script object at its offset
inside the car, like PS2 (SLES_541.35 0x221b70/0x221c30/0x221c40, CWorld::Process
0x176ce0). The opcode was a no-op, so the three bombs in the "Bringing the House
Down" van (DONH5) stayed at (0, 0, 99) and the cargo area was empty."""
import re
import unittest

from cpptest import Program, extract_function, harness, read_source, strip_comments

SCENARIOS = [
    "attach_places_and_unstatics",
    "attach_null_does_nothing",
    "attach_twice_one_reference",
    "attach_to_second_car_releases_first",
    "car_deleted_stops_following",
    "follows_vehicle_and_copies_speed",
    "detach_clears",
    "detach_unattached_noop",
]


def method(src, name):
    return "void\n" + extract_function(src, f"CObject::{name}(")


class TestObjectAttachToCar(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        src = read_source("stories/src/objects/Object.cpp")
        methods = "".join(method(src, n) for n in
                          ("AttachObjectToEntity", "DettachObjectFromEntity", "PositionAttachedObject"))
        cls.program = Program(harness("object_attach_to_car.cpp", METHODS=methods))

    @classmethod
    def tearDownClass(cls):
        cls.program.close()

    def test_scenarios(self):
        for name in SCENARIOS:
            with self.subTest(name):
                self.assertEqual(self.program.run(name).strip(), "ok")


class TestObjectAttachWiring(unittest.TestCase):
    def test_script_opcodes_call_methods(self):
        src = strip_comments(read_source("stories/src/control/Script10.cpp"))
        attach = src[src.index("case COMMAND_ATTACH_OBJECT_TO_CAR:"):src.index("case COMMAND_DETACH_OBJECT_FROM_CAR:")]
        detach = src[src.index("case COMMAND_DETACH_OBJECT_FROM_CAR:"):src.index("case COMMAND_SET_PAD_STICKS_MULTIPLIER:")]
        self.assertIn("pObject->AttachObjectToEntity(pVehicle, offset);", attach)
        self.assertIn("pObject->DettachObjectFromEntity();", detach)

    def test_process_control_skips_attached_objects(self):
        body = strip_comments(extract_function(read_source("stories/src/objects/Object.cpp"),
                                               "CObject::ProcessControl(void)"))
        guard = re.search(r"if\s*\(m_pAttachedTo\)\s*return;", body)
        self.assertIsNotNone(guard, "PS2 0x2202c8 returns at once for an attached object")
        self.assertLess(guard.start(), body.index("CPhysical::ProcessControl();"))

    def test_attachment_cleared_and_released(self):
        src = strip_comments(read_source("stories/src/objects/Object.cpp"))
        self.assertIn("m_pAttachedTo = nil;", extract_function(src, "CObject::CObject(void)"))
        self.assertIn("m_pAttachedTo = nil;", extract_function(src, "CObject::Init(void)"))
        self.assertIn("CleanUpOldReference(&m_pAttachedTo)", extract_function(src, "CObject::~CObject(void)"))

    def test_world_process_positions_attached_objects(self):
        body = strip_comments(extract_function(read_source("stories/src/core/World.cpp"), "CWorld::Process(void)"))
        # After the collision and shift passes, so the bombs follow the van's final position.
        self.assertGreater(body.index("PositionAttachedObject();"), body.rindex("ProcessShift();"))


if __name__ == "__main__":
    unittest.main()
