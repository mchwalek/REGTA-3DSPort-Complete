# Subway and El train parity with PS2

Trello: "Subway train issues" (lcs_3ds board, card 86).

The card lists four problems seen when Toni rides a train on 3DS:

1. Toni plays the "sit in car" animation when he gets into a train.
2. The player can change the radio station in a train.
3. The player can rotate the camera in a train.
4. The "Next Stop: <station>" text does not show.

The card ends with "All of the above is present on PS2". This spec reads that
as "PS2 behaves as expected for all four" and uses the PS2 disc as the
reference (see Rulings).

Stories (`stories/`) only. III and miami are not changed.

All PS2 addresses are in `SLES_541.35` (EUR), read with REA/Ghidra and
`elf_tools.py` (see the `ps2-lcs-decompilation` skill).

## 1. Sit-in-car animation

**PS2.** `CPed::SetEnterTrain` (`0x317980`), `PedSetInTrainCB` (`0x3178f8`),
`LineUpPedWithTrain` (`0x317b58`), `SetExitTrain` (`0x317e48`) and
`PedSetOutTrainCB` (`0x318040`) match reLCS `stories/src/peds/PedAI.cpp`
(about lines 5401-5547). `PedSetInTrainCB` sets `PED_DRIVING` and adds the ped
as a passenger. Nothing adds a seat animation, so Toni keeps the last pose of
`TRAIN_getin` for the whole ride.

**reLCS.** `RestorePlayerVehicleInvariant`
(`stories/src/peds/PlayerPed.cpp:76-164`, called at the top of
`CPlayerPed::ProcessControl`) is a port addition with no PS2 counterpart. It
finds the vehicle that lists the player as an occupant and, unless the player
is in `PED_DRIVING` with a seat animation, removes all of his animations and
calls `AddInCarAnims`. For a train passenger the expected seat animation is
`CAR_SIT_P`, which `PedSetInTrainCB` never adds, so the check fails on the
first frame in the train and Toni sits down.

The same function also treats `PED_EXIT_TRAIN` as a broken state: the player
is still in `pPassengers` during the exit animation, so the next
`ProcessControl` would put him back in `PED_DRIVING`. This was not reported
and is not confirmed on hardware.

**Change.** Return from `RestorePlayerVehicleInvariant` when the vehicle is a
train (`vehicle->IsTrain()`). Train entry and exit then run only the PS2 code.

## 2. Radio in trains

**PS2.** `cMusicManager::ServiceGameMode` (`0x1684c8`) treats the player as
on foot when `cMusicManager::PlayerInCar` (`0x16a050`) returns false.
`PlayerInCar` returns false when:

- there is no player vehicle (`FindVehicleOfPlayer`, `0x19e790`, same as
  reLCS);
- the ped state is `PED_DRAG_FROM_CAR`, `PED_EXIT_CAR` or `PED_ARRESTED`;
- the vehicle status is `STATUS_WRECKED`;
- the vehicle model is 0xa2 (162, `MI_RHINO`) or 0xc5 (197, `MI_TRAIN`);
- two ped flag bits are set (`+0x198 & 0x1000000`, `+0x1a0 & 8`). Section 5
  identifies them.

**reLCS.** `cMusicManager::PlayerInCar`
(`stories/src/audio/MusicManager.cpp:275`) has the first three checks but not
the model checks. In a train the radio keeps playing and the station can be
changed.

**Change.** Return `FALSE` from `PlayerInCar` when the vehicle model is
`MI_TRAIN`. The radio then stops when Toni boards, as it does when he walks.

## 3. Camera rotation

**PS2.** While a train moves between camera nodes,
`CCamera::Process_Train_Camera_Control` (`0x2927d0`) uses fixed track
cameras. It matches reLCS (`stories/src/core/Camera.cpp:4051-4123`, nodes
loaded by the full `LoadTrainCamNodes` parser at line 3941). When the train is
stopped, or no node covers the position, it calls
`TakeControl(player, MODE_FOLLOWPED)`.

The PS2 on-foot follow camera (`0x281f50`) then reads the look stick
(`LookAroundLeftRight`/`LookAroundUpDown`) and sets both values to 0 when
`FindPlayerTrain()` (`0x107318`) is not null. This happens just before the
yaw and pitch speed are computed, so the stick cannot turn the camera. Two
other inputs are not gated by the train:

- the whisker "stick active" flag reads the raw pad axes;
- the force-behind button (`0x171a20`).

**reLCS.** On `_3DS`, `MODE_FOLLOWPED` runs `CCam::Process_FollowPed_Rotation`
(`stories/src/core/Cam.cpp:4997`), the port of `0x281f50`. It reads
`stickX`/`stickY` with no train check, so the camera turns in a stopped train.

**Change.** In the `_3DS` body of `Process_FollowPed_Rotation`, after
`stickActive` is computed, set `stickX` and `stickY` to 0 when
`FindPlayerTrain()` is not null. `stickActive` and `forceBehind` keep reading
the stick and button, as on PS2. The non-`_3DS` `Process_FollowPed` path is
not changed (see AGENTS.md landmine 18).

## 4. Station text

**PS2.** `CTrain::ProcessControl` (`0x323430`) prints the text itself. After
it advances `m_nCurTrackNode` and interpolates the rear position, it runs
the block below only when `this == FindPlayerTrain()` and
`CHud::m_ZoneState == 0` (`gp+0x2e3c` = `0x3d9f2c`; `CHud::Draw` `0x23f540`
reads it as the zone-name state). So the text never overlaps the zone name.

With `rear` = the wagon's rear track position (already wrapped) and
`curT = trackNodes[m_nCurTrackNode].t`:

1. For each station `i`, `pos = StationDist[i] + 15`. For `i == 0` only, if
   `StationDist[0] < curT`, use
   `pos = trackNodes[numNodes - 1].t + StationDist[0] + 1.0` instead (no +15).
2. Pick the station with the smallest positive `pos - curT`. If there is none,
   draw nothing.
3. `prev` is the station before it (the last one for station 0).
   `mid = pos - (pos - StationDist[prev]) * 0.5`.
4. If `mid - 300 < rear + 15 < mid`, the label is `TRA_NEX` ("Next Stop:").
   Otherwise, if `pos - 30 < rear + 15 < pos`, it is `TRA_CUR`
   ("Current Stop:"). Otherwise draw nothing.

The string is the label, a space, then the station name:

| Track | Station index 0 | 1 | 2 | 3 |
|---|---|---|---|---|
| El (`m_nTrackId == 0`) | `TRAIN_3` Baillie Station | `TRAIN_2` Rothwell Station | `TRAIN_1` Kurowski Station | |
| Subway | `SUBWAY4` Shoreside Terminal | `SUBWAY2` Rockford Station | `SUBWAY1` Portland Station | `SUBWAY3` Staunton South Station |

All seven keys and both labels exist in `AMERICAN.GXT` (`MAIN` table),
checked against the SD card file (AGENTS.md landmine 19).

Font state, the same setters the zone name uses:

- `SetJustifyOff`, `SetPropOn`, `SetBackgroundOff`;
- `SetScale(0.45, 0.8448)`, or x 0.36 when `0x3d8db4 == 4` (read as
  `m_PrefsLanguage == LANGUAGE_SPANISH`);
- `SetWrapx(480)`, `SetRightJustifyOn`, `SetRightJustifyWrap(0)`,
  `SetBackGroundOnlyTextOff`;
- `SetDropShadowPosition(2)`, drop colour black, `FONT_BANK`, white text;
- `PrintStringFromBottom(470, 268)` (`0x165838`).

Coordinates and scale are in the PSP 480x272 HUD space, like the zone name
(PS2 draws it at 456,256 with scale 0.4752 x 0.88, which reLCS maps with
`PSP_SCREEN_SCALE_*`, `stories/src/renderer/Hud.cpp:946-963`).

**reLCS.** `CTrain::ProcessControl` (`stories/src/vehicles/Train.cpp:94`)
has no such block, so nothing is drawn.

**Change.**

- A pure helper computes the label and station index from `rear`, `curT`,
  the last node's `t` and the station table. It is the part with branches,
  so it is the part the tests cover.
- `CTrain::ProcessControl` calls it where PS2 does, only for the player's
  train and only when `CHud::m_ZoneState == 0`. It builds the string with
  `TheText.Get` and stores it with the current `CTimer::GetFrameCounter()`.
- A new `CTrain::DrawStationText()` prints the stored string with the font
  state above, using `PSP_SCREEN_SCALE_X/Y` and
  `PSP_SCREEN_SCALE_FROM_RIGHT(10)` / `PSP_SCREEN_SCALE_FROM_BOTTOM(4)`. It
  draws only if the stored frame is the current frame.
  `Render2dStuff` (`stories/src/core/main.cpp`) calls it after
  `CGarages::PrintMessages()`, before `CFont::DrawFonts()`.

PS2 prints straight from `ProcessControl` into the font buffer. reLCS draws
from `Render2dStuff` instead, because that is where every other HUD string is
queued before `CFont::DrawFonts()`, and queuing text during the game update
would depend on when the buffer is flushed. The frame check means the text
shows on the same frames it would on PS2. It does not show while the game is
paused, which PS2 does not do either because `ProcessControl` does not run.

### Subway station distances

PS2's subway table (`0x39a4b0`) is `{57, 1389.5, 2333.5, 3988}`. reLCS
`StationDist_S` is `{55, 1388, 2337, 3989}`, the GTA III values. The El
tables match (`0x39a4a0` = `{873, 1522, 2481}`).

The PS2 subway track nodes (`GAME.DTZ`, 556 nodes at decompressed offset
`0x4165b0`) match the SD card's `DATA/PATHS/TRACKS2.DAT` after its 0.9
centering (max x/y difference 0.0002, `t` difference 0.06). So the different
table is an LCS change, not a data mismatch. PS2 uses it both for the stop
positions (`ReadAndInterpretTrackFile`, ref at `0x322e94`) and for the text
(`0x3236a0`).

**Change.** Set `StationDist_S` to the PS2 values. Subway stops move by up to
3.5 m to where PS2 stops, and the text windows line up with them.

## 5. Rest of `PlayerInCar`

Follow-up to section 2. The PS2 function (`0x16a050`) returns false in three
more cases that reLCS lacks.

**Rhino.** The vehicle model is 0xa2 (162, `MI_RHINO`; the value is the same
in reLCS's enum). reLCS already lists the Rhino in `UsesPoliceRadio`, so the
radio can be used there, but PS2 never treats the player as in the vehicle.

**Ped flags.** The `CPed` bit-field in `stories/src/peds/Ped.h` starts at
`0x194` on PS2 (its own comment, and `bCanAttackPlayerWithCops` at `0x1a1`
bit 0 confirms it). Counting bits:

- `+0x198 & 0x1000000` is byte `0x19b` bit 0, which is `bKnockedUpIntoAir`;
- `+0x1a0 & 8` is byte `0x1a0` bit 3, which is `bKnockedOffBike`.

Both belong to the player ped (`FindPlayerPed`, `0x107368`). While Toni is
thrown into the air or off a bike, the radio state is "on foot".

**Change.** `PlayerInCar` also returns `FALSE` when the vehicle is
`MI_RHINO`, or when the player has `bKnockedUpIntoAir` or `bKnockedOffBike`
set.

## 6. Station name text in police and taxi vehicles

**Symptom.** In a police car (or Rhino, Barracks, police helicopter, any
vehicle with a siren, or the taxi after the Debbie Harry mission) the text
"RADIO OFF" shows at the top of the screen after Toni gets in. These vehicles
play a fixed radio and the player cannot change it.

**reLCS.** `cMusicManager::DisplayRadioStationName`
(`MusicManager.cpp:1360`) switches on the frontend track. Stations 0-9 get
`FEA_FM0`-`FEA_FM9`. `RADIO_OFF` and the `default` case both get `FEA_NON`
("RADIO OFF"). For these vehicles `GetCarTuning` returns
`STREAMED_SOUND_RADIO_POLICE` (24) or `STREAMED_SOUND_RADIO_TAXI` (25), so the
`default` case prints "RADIO OFF". The track value `NO_TRACK` does the same.

**PS2.** The only reference to the `FEA_NON` string is in the display code at
`0x16aafc`, which is reached from a 66-entry jump table (`0x3aca00`, indexed by
the frontend track, `0x16a668`):

| Track | PS2 does |
|---|---|
| 0-9 | station name |
| 10-22 (`RADIO_OFF` and ambient tracks) | `FEA_NON` |
| 23 and above (police 24, taxi 25, news, cutscene, `NO_TRACK`) | nothing |

Track 65 (`STREAMED_SOUND_MISSION_COMPLETED`) has its own entry, which
prints no name either.

**Change.** `DisplayRadioStationName` shows `FEA_NON` only for tracks 10-22.
For every other track outside 0-9 it draws nothing and clears the cached
string, so the text shows again when the track changes back. The key lookup
moves to a small static function so a test can run it.

Track 23 in reLCS is `STREAMED_SOUND_AMBSIL_AMBIENT`. PS2 prints nothing for
it. The change follows PS2.

## Testing

No hardware run is possible in this session. Tests are compiled harnesses in
`scripts/tests/` (`cpptest.py`, `stubs.h`, `scenarios.h`):

- **Station text:** extract the helper from `Train.cpp`. Check the El and
  subway tables:
  - "next" in the 300-unit window before the midpoint;
  - "current" in the 30-unit window before the stop;
  - nothing between the windows and after the stop;
  - station 0 after wrapping past the last node.
- **Radio:** extract `cMusicManager::PlayerInCar` and check that a train
  returns false and a car still returns true.
- **Radio, section 5:** also check that the Rhino, `bKnockedUpIntoAir` and
  `bKnockedOffBike` give false.
- **Station name:** extract the key lookup and check tracks 0-9, 10-22 and
  the police, taxi, 23 and `NO_TRACK` cases.
- **Invariant:** extract `RestorePlayerVehicleInvariant` and check that a
  train passenger keeps his state and animations, and a car passenger with no
  seat animation is still repaired.
- **Camera:** extract the stick block of `Process_FollowPed_Rotation` and
  check that the stick values are 0 in a train and unchanged on foot, while
  `stickActive` still follows the stick.

Then build with `scripts/build.sh relcs` and run the full Python suite and
`scripts/verify-layout.sh`.

## Rulings

- Ruling: treat PS2 as the reference for all four items — the card's last
  line says all four behave correctly on PS2, and the disassembly agrees for
  each — cost if wrong: one of the four changes reverts to old behaviour;
  each is a few lines and can be undone alone.
- Ruling: skip trains in `RestorePlayerVehicleInvariant` instead of teaching
  it a train pose — PS2 has no such repair and adds no train seat animation —
  cost if wrong: a cutscene that leaves Toni in a train in a bad state is no
  longer repaired; no such cutscene is known.
- Ruling: check `MI_TRAIN` in `PlayerInCar`, as PS2 does. The card only
  covers trains. The `MI_RHINO` check and the two ped flags were left for a
  follow-up, which section 5 now covers.
- Ruling: zero only the stick values used for yaw and pitch speed, keep
  `stickActive` and the force-behind button live — that is where PS2 applies
  the gate — cost if wrong: whiskers stay off while the stick is held in a
  stopped train, which PS2 also does.
- Ruling: draw the station text from `Render2dStuff` with a same-frame check
  instead of printing from `ProcessControl` — keeps all HUD text in one place
  and on the frames PS2 draws it — cost if wrong: one frame of delay at most;
  easy to move.
- Ruling: read `0x3d8db4 == 4` as "language is Spanish" — `LANGUAGE_SPANISH`
  is 4 in reLCS's enum, and `Hud.cpp` already shrinks text for Spanish — cost
  if wrong: the text is 20% narrower in one other language.
- Ruling: adopt PS2's `StationDist_S` — the track data is the same as PS2's,
  so only the table differs — cost if wrong: subway stops shift by up to
  3.5 m; one line to revert.
- Ruling: map the two PS2 ped flags to `bKnockedUpIntoAir` and
  `bKnockedOffBike` from the bit offsets in `Ped.h` — the header's `0x194`
  base is confirmed by `bCanAttackPlayerWithCops` at `0x1a1` — cost if wrong:
  the radio state changes in the wrong ped state; two lines to revert.
- Ruling: print no name for tracks 23 and above, including
  `STREAMED_SOUND_AMBSIL_AMBIENT` — that is what the PS2 jump table does —
  cost if wrong: no "RADIO OFF" text in the one area that uses that ambient
  track.
