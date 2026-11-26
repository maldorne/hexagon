// Mine component. Attach to any location that is part of a mining working: a
// quarry, an open pit, a mine camp or a mine mouth on the surface; the
// galleries and shafts below ground. Contributes to the sector-level "mine"
// tally so the world map draws the sector with the pick and hammer glyph.
//
// A gallery below ground carries this component and `underground` both.
//
// Classifier `kind` names the part of the working. No implicit ordering --
// pick whichever fits:
//   quarry | pit | camp | mouth | gallery | shaft
//
// Where the rock is worked (a quarry, a pit, a gallery, a shaft) a player
// walking in may find a lump of ore lying there, at most one at a time and
// once every MINE_ORE_WAIT seconds, with MINE_ORE_CHANCE in a hundred each
// time. Which ores depends on the kind of the working, with the data in the
// game's mining table (table("mining", location)):
//
//   query_ores(kind, place) -> object paths of the ores, each repeated as many
//                              times as its weight; the place lets the table
//                              look at the location (its area, say)
//
// A game without the table grows no ores. The lump is transient, not saved.

#include <room/location.h>

inherit component "/lib/location/component.c";

// the seconds between two lumps of ore in the same place
#define MINE_ORE_WAIT   300
// the chance, in a hundred, that a lump lies in the place each time it is rolled
#define MINE_ORE_CHANCE 35

// quarry | pit | camp | mouth | gallery | shaft
private string kind;
// the lump of ore lying here, and when the last one was rolled
static object ore;
static int ore_time;

void create()
{
  component::create();
  set_type(LOCATION_COMPONENT_MINE);
  kind = "gallery";
}

void init() {}

/**
 * The lump of ore lying here goes with the location.
 */
void dest_me()
{
  if (ore)
    ore->dest_me();
  ore = nil;
}

void initialize(object loc)
{
  component::initialize(loc);
}

string query_kind() { return kind; }
void set_kind(string s) { kind = s; }

/**
 * Whether the rock is worked in this part of the working, which is where ores
 * lie: a quarry, a pit, a gallery or a shaft; not a camp nor a mouth.
 */
int query_digs_ore()
{
  return kind == "quarry" || kind == "pit" || kind == "gallery" || kind == "shaft";
}

// The game's mining table, nil when it has none.
private object mining_table()
{
  return query_entity() ? table("mining", query_entity()) : nil;
}

/**
 * The ores that can lie in this part of the working, as object paths each
 * repeated as many times as its weight; empty when the game has no mining
 * table or this part holds none.
 */
string * query_ores()
{
  object table_ob;

  if (!query_digs_ore())
    return ({ });

  table_ob = mining_table();
  return table_ob ? (string *)table_ob->query_ores(kind, query_entity()) : ({ });
}

// A player walking in may find a lump of ore: not while one lies here already,
// and not twice within MINE_ORE_WAIT seconds.
private void grow_ore()
{
  string * paths;
  string path;

  if (ore && environment(ore) == query_entity())
    return;
  if (time() - ore_time < MINE_ORE_WAIT)
    return;
  ore_time = time();

  if (random(100) >= MINE_ORE_CHANCE)
    return;

  paths = query_ores();
  if (!sizeof(paths))
    return;

  path = paths[random(sizeof(paths))];
  ore = nil;
  catch(ore = clone_object(path));
  if (ore)
    ore->move(query_entity());
}

/**
 * A player walking in may find a lump of ore lying there.
 */
void event_enter(object ob, varargs string msg, object from, mixed avoid)
{
  if (ob && living(ob) && ob->query_player())
    grow_ore();
}

mapping query_auto_load_attributes()
{
  return component::query_auto_load_attributes() +
         ([ "kind": kind, ]);
}

void init_auto_load_attributes(mapping args)
{
  component::init_auto_load_attributes(args);
  if (!undefinedp(args["kind"]))
    kind = args["kind"];
}

mixed * stats()
{
  return component::stats() +
         ({ ({ "Kind", kind, }), ({ "Ore", ore ? base_name(ore) : "", }), });
}
