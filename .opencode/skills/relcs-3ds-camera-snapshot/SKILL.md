---
name: relcs-3ds-camera-snapshot
description: How the camera weapon (photo flash), weapon switching and sniper-mode firing interact in reLCS stories. Use it when a weapon changes or fires right after the last photo. Use it when you edit CPlayerPed::ProcessWeaponSwitch or PlayerControlM16. Use it for timed effects that count rendered frames.
---

# Camera photo flash and weapon switching (reLCS stories)

Case: in the "See the Sight Before your Flight" mission, the last photo
switched Toni to the sniper rifle and fired one shot. PS2 fires nothing.
Spec: `docs/superpowers/specs/2026-11-30-sight-flight-sniper-shot-design.md`.
For PS2 disassembly, use the `ps2-lcs-decompilation` skill.

## How the bug happens

1. The camera (weapon 36, slot 9) has no ammo after the last photo.
   `CPlayerPed::ProcessWeaponSwitch` (`stories/src/peds/PlayerPed.cpp`)
   selects the next lower slot that has ammo. Slot 8 is the sniper rifle.
2. In `PED_SNIPER_MODE`, the ped dispatch sends only the sniper rifle and the
   laser scope to `PlayerControlSniper`. Every other weapon, the camera
   included, goes to `PlayerControlM16`.
3. `PlayerControlM16` calls `ProcessWeaponSwitch` first. Then it calls `Fire`
   when the fire button is held. It reads a held state, not a press edge. The
   current weapon is now the sniper rifle, so it fires.

## The gate

PS2 `0x34c4ac` stops the weapon change while `CSpecialFX::bSnapShotActive` is
set. reLCS now has the same term in the `switchDetectDone` block of
`ProcessWeaponSwitch`. If you add another state term, put it in that block.

`ProcessWeaponSwitch` has three call sites in `PlayerPed.cpp`. Search for
`ProcessWeaponSwitch(padUsed)`. The gate is inside the function, so one edit
covers all three.

## Timing of the flash

- `bSnapShotActive` is set when the camera takes a photo
  (`stories/src/weapons/Weapon.cpp`).
- `CSpecialFX::Render2DFXs` counts `SnapShotFrames` and clears the flag after
  the 21st frame (`SpecialFX.cpp`). The only call is in `Render2dStuff`
  (`stories/src/core/main.cpp`).
- The counter therefore counts rendered frames. A frame that skips
  `Render2dStuff` does not advance it, so the flash can span more than 21
  logic frames.
- `CTimer::SetTimeScale(0)` holds the game time while the flash runs.
- `CSpecialFX::Init` clears the flag.

## Behaviour that matches PS2 on purpose

The player can hold both aim and fire for the whole flash. The ped then
switches to the sniper rifle when the flash ends, and `PlayerControlM16`
fires it. PS2 `0x34a358` does the same. Do not "fix" this.

`CWeapon::Fire` calls `CPad::GetPad(0)->Clear(false)` when the camera's last
shot leaves it with no ammo. The clear is not the cause of the bug. The next
pad update reads the held button again.

## Test

`scripts/tests/test_snapshot_weapon_switch.py`. See
`git log --grep="camera flash"`.
