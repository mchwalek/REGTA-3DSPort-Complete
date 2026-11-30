---
name: relcs-train-parity
description: How reLCS stories matches PS2 for the player in the El train and the subway. It covers the seat animation, radio, camera stick, station text and station distances. Also the radio name display and PlayerInCar rules. Use it when the player rides a train, when you edit cMusicManager::PlayerInCar, DisplayRadioStationName, RestorePlayerVehicleInvariant, or CTrain::ProcessControl.
---

# Train, radio and station text parity (reLCS stories)

Case: "Subway train issues" (Trello card 86). Four reports: Toni sat down in a
train, the radio could change, the camera could turn, and the "Next Stop"
text did not appear.
Spec: `docs/superpowers/specs/2026-11-30-subway-train-parity-design.md`. It
holds every PS2 address. For the PS2 side of the radio, use the
`ps2-lcs-decompilation` skill, section "Reference: radio tracks and
PlayerInCar".

All changes are in `stories/`. III and miami are not changed.

## What changed

| Report | PS2 behaviour | reLCS code |
|---|---|---|
| Seat animation | `PedSetInTrainCB` (`0x3178f8`) adds no seat animation. Toni keeps the last pose of `TRAIN_getin`. | `RestorePlayerVehicleInvariant` (`PlayerPed.cpp`) returns at once when `vehicle->IsTrain()`. The function is a port addition with no PS2 counterpart. |
| Radio | `PlayerInCar` (`0x16a050`) returns false for `MI_TRAIN`. | `cMusicManager::PlayerInCar` (`MusicManager.cpp`). |
| Camera | The on-foot follow camera (`0x281f50`) sets both look-stick values to 0 when `FindPlayerTrain()` is not null. | `CCam::Process_FollowPed_Rotation` (`Cam.cpp`, `_3DS` body). |
| Station text | `CTrain::ProcessControl` (`0x323430`) builds and prints it. | `CTrain::ProcessControl` builds it. `CTrain::DrawStationText` draws it from `Render2dStuff`. |

## Rules to keep

- **Train seat repair.** Keep the `IsTrain()` early return in
  `RestorePlayerVehicleInvariant`. Without it, the repair sees a passenger
  with no `CAR_SIT_P` animation and puts Toni in a car seat on the first frame.
  A cutscene that ends with the player in a train would need the same skip in
  the cutscene-end repair (`CutsceneMgr.cpp`). No known cutscene does this.
- **Camera stick.** Zero only `stickX` and `stickY`, after `stickActive` is
  computed. PS2 leaves the whisker flag and the force-behind button live, so
  the whiskers stay off while the stick is held in a stopped train. The edit
  is inside the `_3DS` body. AGENTS.md landmine #18 explains why a bare
  `#ifdef FREE_CAM` is not a 3DS guard.
- **Station text.**
  - It appears only for the player's train and only when `CHud::m_ZoneState`
    is 0, so it never overlaps the zone name.
  - The label is "Next Stop:" (`TRA_NEX`) when the wagon is in the 300 units
    before the midpoint to the next station. It is "Current Stop:"
    (`TRA_CUR`) in the last 30 units before the stop.
  - The text is the label, a space, and the station key. El keys:
    `TRAIN_3`, `TRAIN_2`, `TRAIN_1`. Subway keys: `SUBWAY4`, `SUBWAY2`,
    `SUBWAY1`, `SUBWAY3`.
  - Position and font are in the PSP 480x272 HUD space
    (`PSP_SCREEN_SCALE_*`). AGENTS.md landmine #42 explains the scale.
  - Check every new key against the compiled GXT. AGENTS.md landmine #19
    explains why a missing key draws nothing.
- **Subway station distances.** `StationDist_S` is `{57, 1389.5, 2333.5,
  3988}`, the PS2 table at `0x39a4b0`. It was GTA III's `{55, 1388, 2337,
  3989}`. Stops moved by up to 3.5 m. The track nodes are the same data as
  PS2's, so only the table differs.

## Radio rules (`cMusicManager`)

`PlayerInCar` returns false when any of these is true:

- there is no player vehicle
- the ped state is `PED_DRAG_FROM_CAR`, `PED_EXIT_CAR` or `PED_ARRESTED`
- the vehicle status is `STATUS_WRECKED`
- the model is `MI_RHINO` or `MI_TRAIN`
- the player has `bKnockedUpIntoAir` or `bKnockedOffBike` set

`DisplayRadioStationName` uses a static key lookup (`GetRadioNameKey`). It
returns the station key for tracks 0-9 and `FEA_NON` ("RADIO OFF") for tracks
10-22. It returns nil for every other track, so police, taxi and
`STREAMED_SOUND_AMBSIL_AMBIENT` (track 23) get no name. On nil, the function
clears `pCurrentStation`, so the text appears again when the track changes.
Before this change, the `default` case printed "RADIO OFF" in every police
car and taxi.

## Tests

`test_train_no_sit_anim.py`, `test_train_no_radio.py`,
`test_train_camera_stick.py`, `test_train_station_text.py` and
`test_radio_name_key.py`, with harnesses in `scripts/tests/cpp/`. See
`git log --grep="train"`.
