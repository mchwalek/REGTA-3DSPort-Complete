# Shoreside subway station: subway pieces hidden underground

Follows `2026-11-30-shoreside-subway-loading-design.md`, which stops the island
swap. This spec covers what that fix left: the station is still partly hidden.
Tree: `stories/` only.

## Symptom

With PR #87 (no island swap in subway stations) the Shoreside Vale station
still looks partly loaded on hardware. Collision is complete.

## Root cause

`CCullZones::Update` (`stories/src/core/ZoneCull.cpp`) hides every building
with `bIsSubway` (IDE flag 0x10) while the game camera is outside a
`CULL.IPL` zone with `ATTRZONE_SUBWAYVISIBLE` (0x80). It only changes
`bIsVisible`, so collision stays.

At Shoreside the flagged entities are `Sub_stationB` (the platform level),
`suby_tunl_start` and the tunnel pieces `sbwy_tunl_bit`/`sbwy_tunl_bend`.
`Sub_stationA` has no flag and always draws.

The 0x80 zones in `CULL.IPL` (GTA III data) do not cover the whole station.
The main box is x -766.9..-683.6, y -813.3..-737.5, z -7.48..22.5. The
entrance boxes stop at z 2.8. `Sub_stationA` reaches x -652.6, so its east
end (floors at z -6.1 to -7.9) and the stairs from the street entrance have
no 0x80 zone. A floor sample of the station collision found 104 of 663
`Sub_stationA` samples outside every 0x80 zone at camera height (+2.5 m).
With the camera there, the platform level and tunnels disappear.

PS2 runs the same toggle on the same entities. `GAME.DTZ` has building
records for `Sub_stationB`, `suby_tunl_start`, `sbwy_tunl_bit` and
`sbwy_tunl_bend` at the same positions with `bIsSubway` set. But PS2
`CCullZones::Update` (`SLES_541.35` `0x352590`) has an extra rule:

```
flags = FindAttributesForCoors(camPos, nil);
invisible = (flags & ATTRZONE_SUBWAYVISIBLE) == 0;
if(invisible != bCurrentSubwayIsInvisible){
    if(camPos.z < 5.0f)
        MarkSubwayAsInvisible(true);   // keep subway visible
    else
        MarkSubwayAsInvisible(!invisible);
    bCurrentSubwayIsInvisible = invisible;
}
```

`0x3529b0` is `MarkSubwayAsInvisible(visible)`: it writes `bIsVisible` for
buildings and treadables with `bIsSubway`, and for non-El trains.
`0x28d7b0` returns `TheCamera + 0xb60`, the game camera position. reLCS
lacks the `z < 5` branch.

A first hypothesis was ruled out: no Shoreside station entity gets
`m_level == LEVEL_UNDERGROUND`. A replay of `GetLevelFromPosition` over the
five loaded IPLs gives level 4 only to five entities in Staunton and
Portland, none of them big buildings.

## Fix

Port the PS2 branch into `CCullZones::Update`, case 2, with the PS2 address
in a comment. Keep the latch exactly as PS2 has it.

## Rulings

- Ruling: port the PS2 rule exactly, including its latch. Why: same entities
  and flags as PS2; the latch only differs from a level-triggered rule after
  the camera leaves the subway without passing a 0x80 zone. Cost if wrong:
  tunnel pieces may stay drawn under the street until the next zone change
  (draw cost only, they sit underground).
- Ruling: no `#ifdef _3DS`. Why: this is PS2 LCS behaviour, not a 3DS
  workaround, and `ZoneCull.cpp` here is stories-only. Cost if wrong: none
  for the shipped build, which always defines `_3DS`.
- Ruling: leave `CULL.IPL` unchanged. Why: PS2 uses the same zone data and
  fixes the gap in code. Cost if wrong: none.
- Ruling: keep PR #87's level-swap skip. Why: without it the island unloads
  in the station (first root cause). Both fixes are needed.

## Test

`scripts/tests/test_subway_visibility.py` extracts `CCullZones::Update`,
`FindAttributesForCoors`, `AddCullZone` and `Init` into a host-compiled
harness (`scripts/tests/cpp/subway_visibility.cpp`). The harness loads the
eight 0x80 zones around the station from `CULL.IPL` and moves the camera:

1. Platform floor inside the main zone box, then the east end of
   `Sub_stationA` at (-670, -780, -5), which no 0x80 zone covers: subway
   stays drawn. This fails without the fix.
2. Platform floor, then a street camera at (-500, -600, 10) outside every
   zone: subway hidden.
3. Street camera first, then the platform floor: subway drawn.

## Validation

- `python3 -m unittest discover -s scripts/tests -p 'test_*.py'`
- `scripts/build.sh relcs`
- Hardware: enter the Shoreside station from the street, walk the stairs,
  both platforms and the east end. `Sub_stationB` and the tunnel mouths
  stay drawn.
