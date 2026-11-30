---
name: relcs-object-attachment
description: How reLCS stories attaches script objects to cars (ATTACH_OBJECT_TO_CAR, DETACH_OBJECT_FROM_CAR), and the reference, list-order and save rules that the code depends on. Use it when you edit CObject::AttachObjectToEntity, PositionAttachedObject, CWorld::Process object loops, or when a mission object rides on a vehicle.
---

# Objects attached to cars (reLCS stories)

Case: the "Bringing the House Down" van (Rumpo, model 168) had no bombs in the
cargo area. The opcodes read their parameters and did nothing.
Spec: `docs/superpowers/specs/2026-11-30-object-attach-to-car-design.md`.
PS2 facts are in the `ps2-lcs-decompilation` skill, section "Reference:
objects attached to cars".

## Where the code is

| Part | File |
|---|---|
| Fields `m_pAttachedTo`, `m_vecAttachOffset` | `stories/src/objects/Object.h` |
| `AttachObjectToEntity`, `DettachObjectFromEntity`, `PositionAttachedObject` | `stories/src/objects/Object.cpp` |
| Opcodes `COMMAND_ATTACH_OBJECT_TO_CAR`, `COMMAND_DETACH_OBJECT_FROM_CAR` | `stories/src/control/Script10.cpp` |
| Per-frame update | `CWorld::Process`, `stories/src/core/World.cpp` |

The detach method is spelled `Dettach`, as in the ped version. Search for the
exact spelling.

## Rules that the code depends on

- **Update order.** `CWorld::Process` calls `PositionAttachedObject` in its
  last moving-list loop, after the final `ProcessShift`. Call it earlier and
  the object lags one frame behind the vehicle.
- **List safety.** The update uses `RemoveAndAdd()`, not
  `CWorld::Remove`/`Add` as PS2 does. `CWorld::Process` walks the moving list
  at that moment. `CWorld::Remove` would delete the current node, and the
  loop reads `node->next` afterwards.
- **No physics while attached.** `CObject::ProcessControl` returns at once
  when `m_pAttachedTo` is set. Static detection and `ObjectDamage` do not
  run. Only the script opcode `SET_OBJECT_DYNAMIC 0` makes the object static
  again.
- **References.** Attach registers a reference on the vehicle. Detach, a
  re-attach to another entity, and the destructor free it with
  `CleanUpOldReference`. PS2 leaves the stale reference for
  `PruneAllReferencesInWorld`. Freeing it early keeps the reference pool from
  filling.
- **Vehicle deleted.** `CEntity::ResolveReferences` sets `m_pAttachedTo` to
  nil. After that, `PositionAttachedObject` does nothing, and the object
  keeps the last speed that it copied. PS2 does the same.
- **`m_pCollidingEntity`.** Attach sets it, and detach clears it. After a
  vehicle is deleted, it can stay a stale pointer. The collision loops in
  `Physical.cpp` (around lines 1446-1466 and 1757-1800) only compare it and
  never dereference it. A reused pool slot at the same address can at worst
  skip one collision pair. Do not add code that dereferences it.
- **Saves.** `CPools::SaveObjectPool` and `LoadObjectPool` write objects field
  by field, so the new fields do not change the save format. AGENTS.md
  landmine #17 covers only raw `CPed`/`CPlayerPed` blobs. Attachment is not
  saved, and missions cannot be saved mid-run.
- **No `#ifdef _3DS`.** This is PS2 game logic, not a platform change.

## Test

`scripts/tests/test_object_attach_to_car.py`. See
`git log --grep="ATTACH_OBJECT_TO_CAR"`.
