# Subway stations lose their geometry after the island load screen

Trello card 84, "Shoreside Vale subway station loading problem": going down
into the Shoreside Vale subway shows a load screen, and afterwards most of the
station is not drawn. Collision is still there, so the player walks on
invisible floors.

This affects reLCS (`stories/`) only.

## Cause

`CStreaming::LoadBigBuildingsWhenNeeded` (`stories/src/core/Streaming.cpp`)
runs the island swap whenever the map-zone level under the player
(`CTheZones::m_CurrLevel`) differs from `CGame::currLevel`. The subway boxes
in `GTA3.ZON` have level 4, `LEVEL_UNDERGROUND`. When the player steps into
a part of a station box that no island zone also covers, the swap runs with
`currLevel = LEVEL_UNDERGROUND`:

1. `RemoveUnusedBigBuildings` and `RemoveUnusedBuildings` delete the RW
   objects of every level 1-3 building, treadable, object and dummy, and
   unload their models.
2. `RequestBigBuildings(LEVEL_UNDERGROUND)` requests the big buildings of
   level 4. There are none worth mentioning: the SD data has six level-4
   instances in total.
3. From then on the renderer scans only `GetBigBuildingList(currLevel)` and
   the generic list, so the island's big buildings and LODs
   (`LOD_subway`, `LOD_grnd13`, the `LODdpart*` blocks) are never drawn.
   Detailed buildings that are paired with a LOD draw only out to about
   45 m on 3DS, because they rely on that LOD to cover the rest of their range.
   Everything else has to stream back from the SD card one model at a time.

PS2 does the same swap, but its level 4 has its own world. PS2
`LoadBigBuildingsWhenNeeded` (`SLES_541.35` `0x18b760`) ends with `0x1fdce0`,
which switches the world stream to the level's LVZ file, and for level 4
that is `UNDERG.LVZ`. The PS2 station geometry comes from that file. reLCS
has no LVZ world and no `UNDERG` data at all. Its stations are ordinary IPL
instances: `Sub_stationA`, `Sub_stationB`, `suby_tunl_start`, the
`sbwy_tunl_*` pieces and the stair entrances all get level 3 at load, which
matches their records in PS2 `GAME.DTZ`. So the swap throws away the station
and has nothing to put in its place.

There is a second bug on the same path. `LevelPos` (`ColStore.cpp`) has four
entries (levels 0-3). With `currLevel` at 4, `PosLevel` returns 4 and
`CColStore::LoadCollision` reads `LevelPos(4)`, one past the end of the
array. In the current `relcs.elf` that reads `CColStore::ms_pColPool`, a
pointer reinterpreted as a float. PS2 reads past its own table
(`0x1138c8`) in the same way, so this is inherited, not a port mistake.

The trigger is not specific to Shoreside. Sampling each level-4 box on a
grid shows that, from any island level, the box resolves to level 4 in:

| Box | Where | Share of the box that switches to level 4 |
|---|---|---|
| Box01 | Portland station | 88% |
| Box38 | Portland station | 92% |
| Box05 | Staunton station | 71% |
| Box22 | tunnel | 11% |
| Box24 | tunnel | 3% |
| Box07 | Shoreside station | 1% (east end, below z 1.5) |

## Fix

On 3DS, `LoadBigBuildingsWhenNeeded` returns early when the zone level is
`LEVEL_UNDERGROUND`. `CGame::currLevel` keeps the island the player came
from, nothing is unloaded, no load screen is shown, and the island's big
buildings and LODs keep drawing. Leaving the station into an island zone of
the same level does nothing. Leaving it into a different island's zone (for
example at the other end of a tunnel) runs the normal swap straight to that
island.

`LEVEL_UNDERGROUND` was the only value that pushed `currLevel` past
`LevelPos`'s table on this path, so the out-of-bounds read goes away with it.

## Rulings

- Ruling: skip the swap for `LEVEL_UNDERGROUND` instead of keeping the
  island loaded under a separate "world level" — the swap exists to replace
  one island's world with another's, and reLCS has no underground world to
  swap in; a world level would touch the renderer, `ColStore`,
  `CBuilding::ReplaceWithNewModel` and `CPhysical`'s safety teleports for no
  visible gain — cost if wrong: one early return to revert.
- Ruling: drop PS2's load screen when entering a station — PS2 shows it
  because it really loads `UNDERG.LVZ`; on 3DS the screen would hide a
  load of nothing — cost if wrong: a cosmetic difference from PS2.
- Ruling: accept that `IS_COLLISION_IN_MEMORY 4` (opcode `0x03CB`) is now
  never true — `main.scm` uses it in five places. Four pick the failure
  text of the paramedic, vigilante, firefighter and trash missions ("The
  ambulance radio doesn't work in the subway!" versus "... is out of range"),
  so those missions now show the "out of range" text in a tunnel. The fifth
  (`H_PACKS`) credits hidden package `$608` at (244.2, -135.2, -1.7), in
  Staunton's Box05, but that package is also in the island-2 list
  (`$562(40..69)` includes `$608`, and both paths set the same flag `$_57`
  = `$_11(46)`), so it is still credited — cost if wrong: one message text;
  undoable.
- Ruling: guard with `#ifdef _3DS` — `scripts/build.sh` builds `stories`
  only with `-D_3DS`, and only the SD data set was checked; a desktop
  reLCS build with the same IPL data has the same bug — cost if wrong: a
  desktop build keeps the bug.
- Ruling: leave `LevelPos` itself and other writers of `currLevel`
  (`CReplay` playback, save load) alone — saves are made in safehouses, and
  only the end of a replay that was started in a station can still set
  level 4; PS2 has the same table — cost if wrong: the out-of-bounds read
  stays possible on that path.

## Test

`scripts/tests/test_underground_level_swap.py` extracts
`CStreaming::LoadBigBuildingsWhenNeeded` into a host-compiled harness with
fake streaming, collision and splash calls, and checks that:

- a zone level of `LEVEL_UNDERGROUND` leaves `currLevel` unchanged and
  calls none of the remove, request or splash functions;
- a change to another island still runs the full swap (regression guard);
- `LEVEL_GENERIC` and an unchanged level still do nothing.

The device check is a manual one: walk into the Shoreside, Staunton and
Portland stations and confirm that no load screen appears and the station
stays drawn.
