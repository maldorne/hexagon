
#ifndef LOCATION_H
#define LOCATION_H

#include <ecs/ecs.h>
#include <common/properties.h>
#include <room/room.h>

#define BASE_LOCATION_OBJ "/lib/location.c"
// why uncarve_location refuses a location with something in it and nowhere to
// move it, so a caller can say where that somewhere should come from
#define LOCATION_NOT_EMPTY "That location is not empty."
#define LOCATION_HANDLER "/lib/room/handlers/location_handler.c"

// Static properties of a room that are rules of the place (what may be done,
// cast, stolen or killed there, who may raise undead, whether the law applies,
// whether the cleaner may reclaim it). The room -> location conversion copies
// these onto the location, so they are saved with it and a timed property of
// the same name can be added to a location at run time.
#define LOCATION_PLACE_PROPS ({ NOCAST_PROP, NOSKILL_PROP, NOKILL_PROP, \
                                NOSTEAL_PROP, NOUNDEAD_PROP, LAWLESS_PROP, \
                                NO_CLEAN_UP_PROP })

// location component types

#define LOCATION_COMPONENT_SHOP        "shop"
#define LOCATION_COMPONENT_PUB         "pub"
// Sells mounts, which are then the buyer's. See /lib/location/components/mount-shop.c.
#define LOCATION_COMPONENT_MOUNT_SHOP  "mount-shop"
#define LOCATION_COMPONENT_OUTSIDE     "outside"
#define LOCATION_COMPONENT_MAZE        "maze"
// Leads astray whoever leaves without keeping their bearings. See
// /lib/location/components/crossing.c.
#define LOCATION_COMPONENT_CROSSING    "crossing"
// A rope tied to something opens an exit that is sealed without it. See
// /lib/location/components/rope.c.
#define LOCATION_COMPONENT_ROPE        "rope"
#define LOCATION_COMPONENT_PROPS       "props"
#define LOCATION_COMPONENT_SIGN        "sign"
#define LOCATION_COMPONENT_POST_OFFICE "post-office"
#define LOCATION_COMPONENT_BOARD       "board"
#define LOCATION_COMPONENT_QUEST_GIVER "quest-giver"
#define LOCATION_COMPONENT_VAULT       "vault"
// The coins of an association, kept in a book of the treasuries handler. See
// /lib/location/components/treasury.c.
#define LOCATION_COMPONENT_TREASURY    "treasury"
// Shelves of books to read, copy or add to. See
// /lib/location/components/library.c.
#define LOCATION_COMPONENT_LIBRARY     "library"
// The entrance of a guild's house, and its main hall. See
// /lib/location/components/guild-entrance.c and guild-room.c.
#define LOCATION_COMPONENT_GUILD_ENTRANCE "guild-entrance"
#define LOCATION_COMPONENT_GUILD_ROOM     "guild-room"
// Where a job is taught: one takes it up or gives it up there. See
// /lib/location/components/job-entrance.c.
#define LOCATION_COMPONENT_JOB_ENTRANCE   "job-entrance"
// The main hall of the house where a job is taught. See
// /lib/location/components/job-room.c.
#define LOCATION_COMPONENT_JOB_ROOM       "job-room"
// Something that happens to whoever enters carrying a given mark. See
// /lib/location/components/trigger.c.
#define LOCATION_COMPONENT_TRIGGER     "trigger"

// Cartography-contributing components. A location that carries any of
// these tells the sector storage what kind of terrain it occupies, so
// the sector can classify itself (query_sector_type) and the world map
// renderer can pick a glyph. See include/maps/sector.h.
#define LOCATION_COMPONENT_CITY        "city"
#define LOCATION_COMPONENT_ROAD        "road"
#define LOCATION_COMPONENT_FOREST      "forest"
// The base vegetation component, on its own: plants grow in the location but it
// does not vote on the world map (it is not in SECTOR_MAP_COMPONENTS), for
// terrains that already have their own glyph, such as caves. See
// /lib/location/components/vegetation.md.
#define LOCATION_COMPONENT_VEGETATION  "vegetation"
// The depths of the vegetation, from the sparsest to the densest.
#define VEGETATION_DEPTHS              ({ "garden", "thicket", "forest", "jungle" })
// seconds after a location loses a tree or shrub until its vegetation is
// rolled again, as the first time
#define VEGETATION_REGROW_TIME         (7 * 24 * 60 * 60)
#define LOCATION_COMPONENT_COAST       "coast"
// A place where one swims instead of walking. See
// /lib/location/components/water.c.
#define LOCATION_COMPONENT_WATER       "water"
// A cell that is a bridge and water at once. See /lib/location/components/bridge.c.
#define LOCATION_COMPONENT_BRIDGE      "bridge"
#define LOCATION_COMPONENT_UNDERGROUND "underground"
#define LOCATION_COMPONENT_FARM        "farm"
// A mining working: a quarry, an open pit, a mine camp or mouth on the surface,
// the galleries and shafts below it. See /lib/location/components/mine.c.
#define LOCATION_COMPONENT_MINE        "mine"
// Terrain kinds that only name the ground, for the world map. See
// /lib/location/components/plains.c, tundra.c, swamp.c, hills.c, mountain.c,
// taiga.c and ruins.c.
#define LOCATION_COMPONENT_PLAINS      "plains"
#define LOCATION_COMPONENT_TUNDRA      "tundra"
#define LOCATION_COMPONENT_SWAMP       "swamp"
// Sand and dunes, with sand that makes walking hard and can be switched on. See
// /lib/location/components/desert.c.
#define LOCATION_COMPONENT_DESERT      "desert"
// Quicksand: the exits are open, but every try to leave may fail, and it
// drowns whoever stays. See /lib/location/components/quicksand.c.
#define LOCATION_COMPONENT_QUICKSAND   "quicksand"
#define LOCATION_COMPONENT_HILLS       "hills"
#define LOCATION_COMPONENT_MOUNTAIN    "mountain"
// The kind a mountain location may declare (none: plain mountain). A sector
// whose mountain locations are mostly volcano is drawn as a volcano on the
// world map. See /lib/location/components/mountain.c.
#define MOUNTAIN_KIND_VOLCANO          "volcano"
#define LOCATION_COMPONENT_TAIGA       "taiga"
#define LOCATION_COMPONENT_RUINS       "ruins"
// A buildable empty lot, and a dwelling raised on one. See
// /lib/location/components/plot.c and home.c.
#define LOCATION_COMPONENT_PLOT        "plot"
#define LOCATION_COMPONENT_HOME        "home"
#define LOCATION_COMPONENT_TEMPLE      "temple"
// A smithy: a forge where metal is worked and the repair skill is used. See
// /lib/location/components/blacksmith.c.
#define LOCATION_COMPONENT_BLACKSMITH  "blacksmith"
// A laboratory: an alembic, a burner and a mortar, where potions are prepared.
// See /lib/location/components/laboratory.c.
#define LOCATION_COMPONENT_LABORATORY  "laboratory"
// A cell: whoever serves a sentence cannot leave it before the time is up, and
// may try a bribe. The office where fines are paid and bail posted. See
// /lib/location/components/jail.c and fines.c.
#define LOCATION_COMPONENT_JAIL        "jail"
#define LOCATION_COMPONENT_FINES       "fines"
// A pool of acid that burns whoever stands in it. See
// /lib/location/components/acid.c.
#define LOCATION_COMPONENT_ACID        "acid"
// A burning location: burns whoever is in it, permanent or timed. See
// /lib/location/components/fire.c.
#define LOCATION_COMPONENT_FIRE        "fire"
// A hidden trap that springs on whoever enters; the kinds are objects under
// /lib/location/traps/. See /lib/location/components/trap.c.
#define LOCATION_COMPONENT_TRAP        "trap"

// The places that burn (acid, fire) burn a living at most once every
// LOCATION_BURN_PULSE seconds per damage type, wherever it walks: the time of
// its last burn is a static property named LOCATION_BURN_PROP + the type.
#define LOCATION_BURN_PROP             "last burn "
#define LOCATION_BURN_PULSE            5

#endif // LOCATION_H
