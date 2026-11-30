---
name: relcs-3ds-underground-zones
description: Why reLCS on 3DS has no underground level. What PS2 does when the player enters a subway station. How station pieces are hidden or shown. Use it when a subway station loses geometry after a load screen. Use it when you edit CStreaming::LoadBigBuildingsWhenNeeded or CCullZones::Update. Use it when you port PS2 level-swap or culling logic.
---

# Underground zones, level swap and subway visibility (reLCS stories)

Case: "Shoreside Vale subway station loading problem" (Trello card 84).
Going into the station showed a load screen, and afterwards most of the
station was not drawn. Collision stayed, so the player walked on invisible
floors.
Specs: `docs/superpowers/specs/2026-11-30-shoreside-subway-loading-design.md`
and `2026-11-30-shoreside-subway-visibility-design.md`. For the PS2 side, use
the `ps2-lcs-decompilation` skill.

All changes are in `stories/`. The code is shared with III and miami, but only
the stories tree was checked against PS2.

## Two separate causes

Both fixes are needed. Neither one hides the effect of the other.

### 1. The island swap runs with level 4

- The subway boxes in `GTA3.ZON` have level 4 (`LEVEL_UNDERGROUND`). When the
  player is in a part of a box that no island zone also covers,
  `CStreaming::LoadBigBuildingsWhenNeeded` runs the swap with
  `currLevel = LEVEL_UNDERGROUND`.
- The swap removes the objects of every level 1-3 building. Level 4 has six
  instances in the SD data, so the island is not drawn afterwards.
- PS2 does the same swap, then loads the stations from `UNDERG.LVZ` (`0x1fdce0`
  switches the world stream to the level's LVZ file). The SD data of the port
  has no `UNDERG` file. Its stations are ordinary IPL instances with level 3
  (`Sub_stationA`, `Sub_stationB`, `suby_tunl_start`, the `sbwy_tunl_*`
  pieces, the stair entrances), which matches their PS2 `GAME.DTZ` records.
- The fix: on `_3DS`, the function returns early when
  `CTheZones::m_CurrLevel == LEVEL_UNDERGROUND`. Nothing unloads and no load
  screen shows. Leaving the station into another island's zone still runs the
  normal swap.
- `LevelPos` (`ColStore.cpp`) has four entries (levels 0-3). With
  `currLevel` at 4, `CColStore::LoadCollision` read one entry past the end.
  The early return also removes that read. PS2 has the same table.
- Side effect: `IS_COLLISION_IN_MEMORY 4` (opcode `0x03CB`) is now never
  true. `main.scm` uses it in five places. Four choose the failure text of
  the paramedic, vigilante, firefighter and trash missions, which now show
  the "out of range" text in a tunnel.
- Do not add a separate "world level" to keep the island loaded. It would
  touch the renderer, `ColStore`, `CBuilding::ReplaceWithNewModel` and the
  safety teleports of `CPhysical`, for no visible gain.

### 2. Subway pieces are hidden by `CCullZones::Update`

- `CCullZones::Update` (`stories/src/core/ZoneCull.cpp`) hides every
  building with `bIsSubway` (IDE flag `0x10`) while the camera is outside a
  `CULL.IPL` zone with `ATTRZONE_SUBWAYVISIBLE` (`0x80`). It only changes
  `bIsVisible`, so collision stays.
- At Shoreside, the flagged pieces are `Sub_stationB`, `suby_tunl_start`,
  `sbwy_tunl_bit` and `sbwy_tunl_bend`. `Sub_stationA` has no flag. The `0x80`
  zones do not cover the east end of `Sub_stationA` or the stairs from the
  street entrance.
- PS2 (`0x352590`) has the same zones and the same flags. Its zone-change
  branch keeps the subway visible when the camera is below z 5. The code is:
  when the visibility state changes, if `camPos.z < 5` call
  `MarkSubwayAsInvisible(true)`, otherwise `MarkSubwayAsInvisible(!invisible)`.
  reLCS lacked the `z < 5` branch. Keep the latch as PS2 has it.
- Do not edit `CULL.IPL`. PS2 uses the same zone data and fixes the gap in
  code.

## Checks before you remove or hide an underground piece

- No Shoreside station entity gets `m_level == LEVEL_UNDERGROUND` from
  `GetLevelFromPosition`. A first hypothesis that blamed the entity levels was
  wrong.
- Other stations trigger the swap too: most of the Portland boxes (`Box01`,
  `Box38`) and `Box05` in Staunton. The Shoreside box does so only at its east
  end, below z 1.5.

## Test

`test_underground_level_swap.py` and `test_subway_visibility.py`. The device
check is manual: walk into the Shoreside, Staunton and Portland stations. No
load screen must appear and the station must stay drawn. See
`git log --grep="subway"`.
