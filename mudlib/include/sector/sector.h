
#ifndef SECTORS_H
#define SECTORS_H

#include <room/location.h>

// The handler that owns the on-disk sector index.
#define SECTORS_HANDLER "/lib/handlers/sectors"
#define WORLDMAP_HANDLER "/lib/handlers/worldmap"
// The per-sector storage object the handler clones, one per occupied bucket.
#define SECTOR_STORAGE_OBJECT "/lib/location/sector"
#define MAP_INDEX_OBJECT "/lib/location/map-index"

// A sector is a cube of SECTOR_SIZE locations a side. SECTOR_INDEX gives the
// sector of one coordinate axis, rounding down: 0..9 is sector 0 and -10..-1
// is sector -1. Integer division truncates toward zero, hence the negative
// branch.
#define SECTOR_SIZE 10
#define SECTOR_INDEX(n) ((n) >= 0 ? (n) / SECTOR_SIZE : \
                         -((-(n) + SECTOR_SIZE - 1) / SECTOR_SIZE))
// Fine (room-to-room) pathfinder: A* over the node/edge graph the sectors
// index. See /lib/handlers/pathfinding.
#define PATHFIND_HANDLER "/lib/handlers/pathfinding"

// A sector's "type" is the dominant terrain across its locations.
// Sector types share the exact taxonomy of the cartography-contributing
// location components in include/room/location.h — a location with a
// COMPONENT_CITY component counts toward SECTOR_TYPE_CITY, etc.
//
// The counts live in sector.c's `type_counts` mapping, populated by
// add_location() and decremented by remove_location(). Consumers read
// them via sector->query_sector_type() (dominant type) or
// sector->query_type_counts() (full distribution).

// The location components the world map cares about. A sector tallies how
// many of its locations carry each one (city, forest, ...); the dominant
// tally is the sector's map classification. These are the same component
// types a location can hold (see include/room/location.h). Road is not
// among them — roads are drawn from the road/path EXITS a sector has (see
// SECTOR_WAY_* below), not from a component tally.
#define SECTOR_TYPE_NONE        ""
#define SECTOR_TYPE_CITY        LOCATION_COMPONENT_CITY
#define SECTOR_TYPE_FOREST      LOCATION_COMPONENT_FOREST
#define SECTOR_TYPE_COAST       LOCATION_COMPONENT_COAST
#define SECTOR_TYPE_UNDERGROUND LOCATION_COMPONENT_UNDERGROUND
#define SECTOR_TYPE_FARM        LOCATION_COMPONENT_FARM
#define SECTOR_TYPE_MINE        LOCATION_COMPONENT_MINE
#define SECTOR_TYPE_PLAINS      LOCATION_COMPONENT_PLAINS
#define SECTOR_TYPE_TUNDRA      LOCATION_COMPONENT_TUNDRA
#define SECTOR_TYPE_SWAMP       LOCATION_COMPONENT_SWAMP
#define SECTOR_TYPE_DESERT      LOCATION_COMPONENT_DESERT
#define SECTOR_TYPE_HILLS       LOCATION_COMPONENT_HILLS
#define SECTOR_TYPE_MOUNTAIN    LOCATION_COMPONENT_MOUNTAIN
#define SECTOR_TYPE_TAIGA       LOCATION_COMPONENT_TAIGA
#define SECTOR_TYPE_RUINS       LOCATION_COMPONENT_RUINS

// A manual type a programmer can set on a sector (query_manual_type /
// set_manual_type), used when the sector has no locations of its own to
// derive a type from. SECTOR_TYPE_EMPTY is the placeholder left on a
// sector emptied by `room2loc clean`: the sector.o and its folder stay so
// the sector can later be painted a real type, but nothing is drawn for
// it on the world map.
#define SECTOR_TYPE_EMPTY       "empty"

// lake cells that make a sector open water on the world map: its neighbours
// are the lake's shore (see fill_lakes in the sectors handler)
#define LAKE_WATER_MIN 40

// The subtype (kind) a manual type may carry, valid per type: the kinds a
// location's coast or mountain component can declare that the world map draws
// apart. A sector with no locations of its own answers the manual kind.
#define SECTOR_KIND_NONE        ""
#define SECTOR_KIND_BEACH       "beach"
#define SECTOR_KIND_MARSH       "marsh"
#define SECTOR_KIND_BANK        "bank"
#define SECTOR_KIND_VOLCANO     MOUNTAIN_KIND_VOLCANO
#define SECTOR_COAST_KINDS      ({ SECTOR_KIND_BEACH, SECTOR_KIND_MARSH, SECTOR_KIND_BANK })
#define SECTOR_MOUNTAIN_KINDS   ({ SECTOR_KIND_VOLCANO })

// Iterated in this order by query_sector_type() with strict `>`, so on
// equal counts the earlier entry wins. This is the majority-component
// tie-break only; the map renderer applies a separate display priority
// (city, then road/path exits, then the majority component).
#define SECTOR_MAP_COMPONENTS ({ \
    SECTOR_TYPE_CITY, SECTOR_TYPE_COAST, \
    SECTOR_TYPE_FOREST, SECTOR_TYPE_FARM, \
    SECTOR_TYPE_MINE, SECTOR_TYPE_UNDERGROUND, \
    SECTOR_TYPE_MOUNTAIN, SECTOR_TYPE_HILLS, SECTOR_TYPE_SWAMP, SECTOR_TYPE_DESERT, SECTOR_TYPE_TAIGA, \
    SECTOR_TYPE_RUINS, SECTOR_TYPE_TUNDRA, SECTOR_TYPE_PLAINS \
  })

// Cartographic exit types — the subset of the room exit_types (see
// lib/room/handlers/room_handler.c) that the world map draws as linear
// connections between sectors: a path is a single line, a road a double
// one. The sector records, per coordinate, which of its exits are of
// these types (sector.c `way_exits`), plus its gates as the way they
// stand on (handlers/sectors.c add_location), so the renderer can draw borders
// and a pathfinder can walk the graph. ROAD is listed first so a border
// carrying both collapses to the heavier road glyph.
#define SECTOR_WAY_PATH  "path"
#define SECTOR_WAY_ROAD  "road"
#define SECTOR_WAY_TYPES ({ SECTOR_WAY_ROAD, SECTOR_WAY_PATH })

// The type under which query_border_rivers() records a river crossing a
// border. Rivers are not exit types: they are the swum exits of flowing
// water cells (sector.c `river_exits`).
#define SECTOR_WAY_RIVER "river"

// Cardinal border keys returned by query_border_ways(). Screen y grows
// downward, the world coordinates do not: +y is north.
#define SECTOR_BORDER_N  "n"
#define SECTOR_BORDER_S  "s"
#define SECTOR_BORDER_E  "e"
#define SECTOR_BORDER_W  "w"

// Canonical (English) direction words stored in way_exits. They match
// room_handler::canonical_dir output, so query_border_ways compares
// against these rather than the language-dependent DIR_* macros.
#define SECTOR_DIR_NORTH "north"
#define SECTOR_DIR_SOUTH "south"
#define SECTOR_DIR_EAST  "east"
#define SECTOR_DIR_WEST  "west"

// Diagonals. A diagonal way crosses up to two sector borders (its x and y
// components), so query_border_ways records the crossing on each axis that
// actually changes sector. Winding roads use these, so ignoring them leaves
// gaps in the world map wherever a diagonal segment straddles a sector edge.
#define SECTOR_DIR_NORTHEAST "northeast"
#define SECTOR_DIR_NORTHWEST "northwest"
#define SECTOR_DIR_SOUTHEAST "southeast"
#define SECTOR_DIR_SOUTHWEST "southwest"

#endif // SECTORS_H
