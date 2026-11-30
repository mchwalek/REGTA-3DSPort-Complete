# Final camera photo fires the sniper rifle ("See the Sight Before your Flight")

Trello: https://trello.com/c/SfDdf1WP (card 85). Tree: `stories/` only.

## Symptom

The TOURIST side mission ("See the Sight Before your Flight", GXT `TOUR`)
gives Toni the camera (weapon 36) with 3 shots. After the third photo, the
game switches to the sniper rifle and fires one sniper shot. PS2 takes the
photo and fires nothing.

`main.scm` on the SD card is byte-identical to the PS2 EUR one (md5
`241936bb456b8ec29c294f3f130190f3`), so the script is not the cause.

## Root cause

Two pieces of code act on the frame after the last photo:

1. `CPlayerPed::ProcessWeaponSwitch` (`stories/src/peds/PlayerPed.cpp:840`).
   Its spent-ammo check returns early only for the M16, sniper and rocket
   launcher camera modes, not `MODE_CAMERA`. With the camera at 0 ammo it
   selects the next lower slot that has ammo. Camera is slot 9 and the sniper
   rifle is slot 8. The ped is in `PED_SNIPER_MODE`, which the
   `switchDetectDone` gate does not exclude, so `MakeChangesForNewWeapon`
   runs on the same frame. It leaves sniper mode and makes the sniper rifle
   current.
2. `CPlayerPed::PlayerControlM16` (`PlayerPed.cpp:955`). In
   `PED_SNIPER_MODE` every weapon except the sniper rifle and laser scope,
   the camera included, goes to this function (`PlayerPed.cpp:2080-2087`).
   It calls `ProcessWeaponSwitch` first. Then, if the fire button is held
   (`padUsed->GetWeapon()`, a held check, not a press edge), it calls `Fire`
   on the current weapon, which is now the sniper rifle.

`CWeapon::Fire` (`stories/src/weapons/Weapon.cpp:408-415`) also calls
`CPad::GetPad(0)->Clear(false)` when the camera's last shot leaves it with
no ammo in `MODE_CAMERA`. That clear does not cause the bug: the next pad
update reads the held button into `NewState` again, and `GetWeapon()` reads
only `NewState`.

## PS2 reference (`SLES_541.35`)

- `CWeapon::Fire` `0x2a2860` has the same pad clear: when clip and total are
  0 and the active camera mode is `0x2e` (`MODE_CAMERA`), it calls
  `CPad::GetPad(0)` `0x170be0` and `CPad::Clear` `0x16ebb0`. The camera case
  (type `0x24`) calls `TakePhotograph` `0x2abf08`, which sets
  `CSpecialFX::bSnapShotActive` (`0x3d696c`) at `0x2abf6c`.
- `CPlayerPed::ProcessWeaponSwitch` `0x34bfe8` has the same spent-ammo check
  (early return only for modes `0x22`, 7 and 8). Its final switch gate
  (`0x34c478-0x34c4d0`) is:

  ```
  m_attachedTo == nil
  && m_nSelectedWepSlot != m_currentWeapon
  && m_nPedState not in {PED_ATTACK, PED_AIM_GUN, PED_FIGHT}
  && !CSpecialFX::bSnapShotActive          // lw -0x784($gp) at 0x34c4ac
  ```

  Only then does it call `RemoveWeaponAnims(-1000)` `0x1c6778` and
  `MakeChangesForNewWeapon` `0x34c5a8`.
- The `PED_SNIPER_MODE` dispatch (`0x3479c0-0x347a04`) sends the camera
  (type `0x24`) to the `PlayerControlM16` equivalent `0x34a358`. That
  function calls `ProcessWeaponSwitch` `0x34bfe8`, reads the held fire
  button through `0x171a20` (`NewState` only), and calls `CWeapon::Fire` at
  `0x34a578`.
- `CSpecialFX::bSnapShotActive` stays set for 21 render frames
  (`RenderSpecialFX` `0x2465d8`, counter `0x3d6968`). reLCS has the same
  timing (`stories/src/renderer/SpecialFX.cpp:236-238`).

On PS2 the weapon cannot change while the flash runs. `0x34a358` then calls
`Fire` on the camera, which has no ammo, and `CWeapon::Fire` returns without
firing (reLCS `Weapon.cpp:208-210`). The flash lasts about 0.8 s at PS2's
25 fps. A normal press of the fire button is shorter than that.

## Fix

Add `!CSpecialFX::bSnapShotActive` to the `switchDetectDone` gate in
`CPlayerPed::ProcessWeaponSwitch`, as on PS2 `0x34c4ac`. `PlayerPed.cpp`
must include `SpecialFX.h` if it does not already.

## Rulings

- Ruling: keep the `CPad::Clear` in `CWeapon::Fire` — PS2 `0x2a2860` has
  it, and it does not cause this bug — if wrong, nothing changes for this
  mission, because the gate blocks the switch.
- Ruling: add only the `bSnapShotActive` term, not the PS2 `m_attachedTo`
  term of the same gate — the bug does not involve an attached ped, and
  that term changes weapon switching on vehicles and other attachments —
  if wrong, an attached ped can still switch weapons where PS2 does not,
  as before this change.
- Ruling: keep the PS2 behavior after the flag clears. If the player holds
  both aim and fire for the whole flash (21 rendered frames, about 1 s on
  the 3DS), the ped switches to the sniper rifle when the flash ends and
  `PlayerControlM16` fires it on that frame. PS2 `0x34a358` reads the same
  held button and calls `Fire` after the same switch, so PS2 does the same.
  If aim is released, the ped leaves sniper mode and no shot fires — if
  wrong, a player who holds both buttons for a second after the last photo
  still gets a sniper shot.
- Ruling: do not port the other PS2 `bSnapShotActive` checks
  (`CCamera::SetNewPlayerWeaponMode` `0x2931b0`,
  `CCamera::ClearPlayerWeaponMode` `0x28cf20`, ped anim update `0x306990`,
  camera freeze in `0x27d500`) — the gate alone stops the weapon change and
  the shot, and the others change camera and animation behavior that the
  card does not report — if wrong, the 3DS still differs from PS2 in those
  places during the 21-frame flash, as it does today.
- Ruling: do not port the PS2 `HasWeaponAmmoToBeUsed` check and empty-click
  sound (front-end sound `0x3b`) in `PlayerControlSniper` `0x349fa8` — the
  camera does not go through that function, and `CWeapon::Fire` already
  refuses to fire with no ammo — if wrong, the 3DS stays silent where PS2
  clicks with an empty sniper rifle.
- Ruling: fix stories only — III and miami have the same structure but the
  report and PS2 reference are for LCS, and AGENTS.md says the trees are not
  kept in sync — if wrong, the same bug stays in the other two trees.

## Test

A host-compiled test (`scripts/tests/test_snapshot_weapon_switch.py` with
`scripts/tests/cpp/snapshot_weapon_switch.cpp`) extracts the
`switchDetectDone:` block from `CPlayerPed::ProcessWeaponSwitch` and runs it
against a fake `CPlayerPed`:

- snapshot active, camera current, sniper selected: no weapon change.
- snapshot not active: the weapon changes (the gate still lets a normal
  switch through).
- `PED_AIM_GUN`: no weapon change (the existing state terms still hold).

On-device check, in the mission:

1. Press fire normally for each of the 3 photos. No sniper shot fires.
2. Hold aim and fire for 2 s after the last photo. A sniper shot when the
   flash ends is expected (see the Ruling above). Compare with PCSX2 if it
   needs confirmation.
