# Bringing the House Down: attach script objects to cars like PS2

Trello: [[Bringing the House Down] missing bombs in pony model](https://trello.com/c/HX1xozyK/83-bringing-the-house-down-missing-bombs-in-pony-model)

## Problem

In "Bringing the House Down" (Donald Love, script `DONH5`) the van that
carries the explosives has an empty cargo area. On PS2 three bombs sit in
the back of it.

## What the mission does

`main.scm` on the SD card is byte-identical to the PS2 `MAIN.SCM`. `DONH5`
(script offset `0x134314`) sets up the van at `0x136bc0`:

1. `CREATE_CAR 168` stores the van in `$3942`. Model 168 is the Rumpo, not
   the Pony the card names.
2. Three times: `CREATE_OBJECT -291` (`BIGBOMB`) at `(0, 0, 99)`,
   `SET_OBJECT_COLLISION 0`, then `ATTACH_OBJECT_TO_CAR` with offsets
   `(0.1, -2.0, -0.4)`, `(0.2, -1.5, -0.4)` and `(0.05, -1.0, -0.4)`, and
   `DONT_REMOVE_OBJECT`.
3. At `0x1375c8`, when Toni plants the explosives, the script calls
   `DETACH_OBJECT_FROM_CAR` and moves each bomb with
   `SET_OBJECT_COORDINATES`/`SET_OBJECT_ROTATION`, then turns collision back
   on.

Five other missions also use `ATTACH_OBJECT_TO_CAR`: `MAC2` (Big Rumble in
Little China), `MAC4` (Dead Meat), `NEDS2` (The Passion Of The Heist),
`NEDS4` (False Idols) and `SALH5` (The Sicilian Gambit). Every attach site
in all six missions turns the object's collision off with
`SET_OBJECT_COLLISION 0`, before the attach or right after it (`main.scm`
`0xc463e`/`0xc472a`/`0xc4820` MAC2, `0xcb19d` MAC4, `0x113398` NEDS2,
`0x11696f` NEDS4, `0x12849e` SALH5, `0x136c23` DONH5). An attached object
therefore never pushes peds or the player while it rides along.

## Root cause in reLCS

`stories/src/control/Script10.cpp` reads the parameters of
`COMMAND_ATTACH_OBJECT_TO_CAR` and `COMMAND_DETACH_OBJECT_FROM_CAR` and
does nothing with them. The attach call is commented out, and `CObject` has
no attachment state. The bombs stay at `(0, 0, 99)` until the script moves
them at the house, so the van looks empty for the whole drive.

## PS2 behaviour (`SLES_541.35`)

- Opcode 1618 (`0x2736b0`, in `ProcessCommands1600To1699` `0x273140`)
  collects 5 parameters, looks up the object and the vehicle, and calls
  `0x221b70(object, vehicle, &offset)`.
- `0x221b70` (attach): if the entity is not null, it stores it in
  `object+0x1c8`, registers a reference to that field, copies the offset to
  `object+0x1d0`, and also stores the entity in `object+0x1c4`
  (`m_pCollidingEntity`). If `bIsStatic` is set, it clears it and adds the
  object to the moving list. It then calls `0x221c40` once.
- Opcode 1619 (`0x27371c`): if the object is attached, `0x221c30` clears
  `+0x1c4` and `+0x1c8`.
- `0x221c40` (update): returns if not attached. Otherwise it copies the
  entity's matrix, sets the position to
  `entity.pos + Multiply3x3(entity.matrix, offset)`, and writes it with
  `CWorld::Remove` (`0x173710`), matrix assign, `CWorld::Add` (`0x1735c8`).
  If the entity is a vehicle or an object, it copies `m_vecMoveSpeed` and
  `m_vecTurnSpeed` from it.
- `CWorld::Process` (`0x176ce0`), last loop over the moving list: peds in
  vehicles are placed as before; otherwise an attached object gets
  `0x221c40`, `CMatrix::UpdateRW` (`0x26c9d8`) and `UpdateRwFrame`
  (`0x305140`).
- `CObject::ProcessControl` (`0x2202c8`) returns at once while the object
  is attached, so no physics runs on it.
- The constructor (`0x21fab8`) and `CObject::Init` (`0x21ff90`) both clear
  `+0x1c4` and `+0x1c8`.

## Change

Stories only.

- `CObject` (`stories/src/objects/Object.h`) gets `m_pAttachedTo` and
  `m_vecAttachOffset`, after `m_pCollidingEntity` as on PS2, and three
  methods next to the ped versions' names:
  - `AttachObjectToEntity(CEntity *entity, const CVector &offset)` ports
    `0x221b70`.
  - `DettachObjectFromEntity()` ports `0x221c30`.
  - `PositionAttachedObject()` ports `0x221c40`.
- The default constructor and `Init` clear both fields.
- `CObject::ProcessControl` returns at once while `m_pAttachedTo` is set.
- `CWorld::Process` (`stories/src/core/World.cpp`) calls
  `PositionAttachedObject`, `GetMatrix().UpdateRW()` and `UpdateRwFrame()`
  for attached objects in its last moving-list loop, next to
  `PositionAttachedPed`.
- `Script10.cpp` calls the new methods from the two opcodes.

## Rulings

- Ruling: port the general PS2 mechanism instead of a `DONH5`-only fix. Six
  missions use the opcode, and PS2 has one implementation for all of them.
  Cost if wrong: the other five missions change from "object left where it
  was created" to PS2 behaviour; a mission that worked by accident could
  look different.
- Ruling: the van is the Rumpo (model 168), not the Pony. The card text is a
  description, and the script decides the model. Cost if wrong: none, the
  fix does not depend on the model.
- Ruling: update sector lists with `CPhysical::RemoveAndAdd()` instead of
  PS2's `CWorld::Remove`/`CWorld::Add`. The update runs while
  `CWorld::Process` walks the moving list, and `CWorld::Remove` would delete
  the current moving-list node, which reLCS then reads for `node->next`.
  The object is already on the moving list, so the result is the same.
  Cost if wrong: none found; `Remove`/`Add` and `RemoveAndAdd` put the
  object in the same sectors.
- Ruling: `DettachObjectFromEntity` also calls `CleanUpOldReference`, and
  the destructor does the same for an attached object. PS2 only clears the
  fields and leaves the stale reference to `PruneAllReferencesInWorld`.
  Freeing it at once is safe and keeps the reference pool from filling.
  For the same reason, attaching an attached object to a different entity
  frees the reference on the first one. Cost if wrong: none; the observable
  state matches PS2.
- Ruling: keep the attachment out of saves. `CPools::SaveObjectPool` writes
  objects field by field, so the new fields do not change the save format
  (AGENTS.md landmine 17 is about raw `CPed`/`CPlayerPed` blobs). Missions
  cannot be saved mid-run, so no saved object is attached. Cost if wrong: an
  object loaded from a save is not attached; it was not attached before this
  change either.
- Ruling: ignore the fourth word PS2 copies with the offset. It is the
  padding of a 16-byte vector. Cost if wrong: none, it is never read.
- Ruling: no `#ifdef _3DS`. This is PS2 game logic, not a 3DS platform
  feature, like the earlier `GANG7` parity fixes. Cost if wrong: a non-3DS
  stories build gets PS2 behaviour too.

## Test

A host-compiled test (`scripts/tests/test_object_attach_to_car.py` with
`scripts/tests/cpp/object_attach_to_car.cpp`) extracts the real
`AttachObjectToEntity`, `DettachObjectFromEntity` and
`PositionAttachedObject` from `stories/src/objects/Object.cpp` and checks:

- attach with a vehicle: the object is placed at
  `vehicle.pos + vehicle.rotation * offset` with the vehicle's rotation, is
  no longer static, is on the moving list, registers a reference and sets
  `m_pCollidingEntity`.
- attach with a null entity: nothing changes.
- attach to a second vehicle frees the reference on the first.
- when the vehicle is deleted (`ResolveReferences`), `m_pAttachedTo` becomes
  null and the object stops following.
- after the vehicle moves and turns 90 degrees, `PositionAttachedObject`
  places the object at the new rotated offset and copies both speeds.
- detach clears both pointers and the reference; a later
  `PositionAttachedObject` leaves the object where it is.

It also checks that the two `Script10.cpp` cases call the methods, that
`CObject::ProcessControl` returns early for attached objects, and that
`CWorld::Process` calls `PositionAttachedObject` after the last
`ProcessShift`, so the object follows the vehicle's final position.

On hardware: start "Bringing the House Down", get into the van and look
into the cargo area from the follow camera; three bombs must ride along. At
the house the bombs must stay where the script puts them, also after Toni
walks into them. They are no longer static after the detach (PS2 does the
same), so a fall or a tip here would show up as a difference from the old
build. The detach keeps the speed the bombs copied from the van, and
`Teleport` does not clear it, but `DONH5` waits for `IS_PLAYER_STOPPED`
(`0x137448`) before the detach, so that speed is close to zero.
