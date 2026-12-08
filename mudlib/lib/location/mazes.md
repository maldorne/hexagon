# Mazes — storage and API reference

How the maze flag propagates from the source room down to the sector
index, and which accessors to use for pathfinding / cartography.

## 1. Room source

Builders declare a labyrinth room by adding `MAZE_PROP` to its
properties. Nothing else on the room side.

```c
inherit "/lib/room.c";

void setup()
{
  set_short(...);
  set_long(...);
  add_property(MAZE_PROP, 1);
  add_exit(DIR_WEST,      ROOMS + "other.c", "forest");
  add_exit(DIR_NORTHWEST, ROOMS + "sibling.c", "forest");
}
```

`MAZE_PROP` lives in `include/room/room.h`. Exits stay
geographically coherent: the maze feel comes from the component, which
scrambles the direction a mover types (section 2).

## 2. Conversion to a location

`room2loc` runs `LOCATION_HANDLER::convert_room_to_location`, which
detects `room->query_property(MAZE_PROP)` and attaches the
`LOCATION_COMPONENT_MAZE` component to the new location. The component
carries no data; it hooks `do_exit_command` and, unless the mover passes
an orientation check (`random(100) < ability`), swaps the typed direction
for a random one among the location's exits. A mover without the skill
learns it the first time the swap lands on the direction typed.

```c
#define LOCATION_COMPONENT_MAZE "maze"   // include/room/location.h
```

Location-side accessor:

```c
nomask int query_maze() { return !undefinedp(component_info[LOCATION_COMPONENT_MAZE]); }
```

Coordinates are inferred the normal way through `guess_coordinates`
walking the exit graph — the maze is NOT excluded from coord
inference. l42, l43, l44, 41 all get real `(x, y, z)` slots.

## 3. Sector index

`SECTORS_HANDLER::add_location` (`lib/handlers/sectors.c`) lifts the maze
flag off the location and forwards it in the `location_data` mapping passed to
the sector:

```c
mapping location_data = ([ ]);
if (location->query_component_by_type(LOCATION_COMPONENT_MAZE))
  location_data["maze"] = 1;
sector_storage->add_location(file_name, x, y, z, location_data);
```

The sector keeps one node per coordinate, with the location there and its
flags:

```c
mapping nodes;   // "x_y_z" -> ([ "file": file_name, "maze": 0/1, ... ])
```

The sector's `sector.o` is the only file of its directory. Loaded once and
cached by the handler, it resolves a coordinate with a single lookup.

Accessors:

```c
sector->query_nodes();
sector->query_positions();     // "x_y_z" -> file_name, derived from the nodes
sector->is_maze_at(x, y, z);   // returns 1 if the coord is a maze
```

`remove_location` drops every node of the file.

### Manual type and kind

A sector with no locations of its own can be painted by hand with
`sectors settype [<sx> <sy> <sz>] <type> [<kind>] [<map>]`
(`sector->set_manual_type(type, kind)`). The kind is the subtype, valid per
type (`SECTOR_*_KINDS` in `include/sector/sector.h`): coast takes beach, marsh
or bank; mountain takes volcano. A kind alone (`settype beach`) stands for its
type with that kind. `query_beach`, `query_marsh`, `query_bank` and
`query_volcano` count the sector's locations and answer the manual kind when
it has none of that type. The kind is saved as `manual_kind`; old saves with
`manual_coast_kind` are folded into it on restore.

### Big lakes on the world map

A sector with `LAKE_WATER_MIN` (40) lake cells or more that is not a city is the
water of a big lake (`_is_lake_water` in `lib/handlers/worldmap.c`). It is drawn
blank, as the open sea, and the sectors around it, its eight neighbours that are
not lake water, are its rim (`_is_lake_rim`): they are drawn as coast (same
shore glyphs and kind colours as the sea), whatever else they hold, a city
included, as a town's docks on the sea coast, with
arms closing the outline, and a road or dock reaching the ring adds its arm as
on the sea coast. For the arms of a shoreline the lake counts as water
(`_is_water`); `_is_sea` and everything else about the sea are untouched. A
sector with fewer lake cells keeps the lake glyph (`LAKE_OVERRIDE_MIN`). After
changing the rule or a lake, run `sectors glyphs <map>` to refresh the stored
glyphs.

## 4. Area accessor

The area exposes a derived query — no separate storage, filters
`loaded_locations` at call time:

```c
area->query_maze_locations();  // object * of loaded maze locations
```

## 5. Collision warning

When `SECTORS_HANDLER::add_location` finds the node of the coordinate
already held by a different `file_name`, it logs to
`log_file("sectors_collision", ...)` and emits a stderr warning; the new
location takes the coordinate. A data bug on the room side is the usual
cause.

## 6. `guess_coordinates` guard

`location.c::guess_coordinates` early-returns when the location
already has coordinates. Re-imports do NOT clobber builder-set or
previously-inferred coords.

## 7. Consumer contract for pathfinding

An A* / BFS over the sector graph should treat maze coords as opaque
by default:

```c
// pseudo
walkable(key) = nodes[key] && !nodes[key]["maze"];
```

Callers that DO want to route through mazes (e.g. an NPC bound to a
specific maze) opt in explicitly by removing the maze filter.

## 8. Files

- `include/room/room.h` — `MAZE_PROP`.
- `include/room/location.h` — `LOCATION_COMPONENT_MAZE`.
- `lib/location/components/maze.c` — marker component.
- `lib/location.c::guess_coordinates` — inference with clobber guard.
- `lib/location.c::query_maze` — location-side flag accessor.
- `lib/location/area.c::query_maze_locations` — area-side derived accessor.
- `lib/handlers/sectors.c::add_location` — lifts flag, forwards to sector, collision warning.
- `lib/location/sector.c` — `nodes` mapping, `is_maze_at`, accessors.

## 6. Crossings

A crossing is a single location where whoever does not keep their bearings
leaves by a random exit instead of the one typed. It is not a maze: no maze
flag, no sector index entry.

A room declares it with two functions: `query_crossing()` returning 1 and,
optionally, `query_crossing_races()` returning the race ids that always find
their way. `room2loc` then attaches `LOCATION_COMPONENT_CROSSING`
(`/lib/location/components/crossing.c`) with those races, which hooks
`do_exit_command` like the maze component. The mover keeps the typed exit when,
in order:

1. its race id is in the free races;
2. its orientation skill is above `sure_orientation` (40);
3. it passes a perception roll, `random(query_per()) > roll` (6), which also
   raises the orientation by one point.

Otherwise it is told it is disoriented and takes one of the visible (not
sealed) exits at random. A mover without the orientation skill learns it at
the first crossing. The three tunables (`free_races`, `sure_orientation`,
`roll`) are saved with the component.
