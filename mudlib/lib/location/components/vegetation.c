// Vegetation: the base of the components of terrains where plants grow
// (forest, taiga, tundra, swamp), from a walled garden with a couple of
// ornamental oaks to the darkest heart of an equatorial jungle. A component
// inherits it and sets its own type, which is the one that votes in the
// sector tallies of the world map.
//
// How dense the vegetation is (garden < thicket < forest < jungle) grades the
// canopy and how easy it is to travel through. It belongs to the area (set
// with the vegetation command, resolved up the area's parent chain like the
// kind); a location may override it with its own `depth`.
//
// What grows there depends on the vegetation kind of the area and on the
// depth, with the data in the game's vegetation table
// (table("vegetation", location)):
//
//   trees and shrubs  planted when the location loads, as many as the depth
//                     says: they are fixtures (/lib/obj/fixtures/fixture.c). The paths
//                     planted are kept in this component's saved state and
//                     cloned again, the same ones, on every later load. A
//                     location rolls them once and keeps the outcome, nothing
//                     included. One that loses a tree or shrub (cut, taken)
//                     notes when, and VEGETATION_REGROW_TIME later rolls again
//                     as the first time, growing what that roll asks beyond
//                     what still stands (see replant)
//   herbs             a herbalist walking in may find one growing, at most one
//                     at a time and once every VEGETATION_HERB_WAIT seconds; the
//                     table rolls the herb and how often by depth. Transient
//
// The table answers query_plants(kind) -> object paths (weighted by repeating
// them), query_seeks_herbs(who) -> whether the walker can see herbs, and
// query_herb_to_grow(who, kind, depth, place) -> a herb ready to be placed, or
// nil; the place lets the table look at the location's other components.
// A location whose area names no kind takes the kind named like its own
// component type ("swamp", "tundra"...) when the table knows it; with none, or
// with no table, it grows nothing. Neither does one marked as growing no plants
// (set_grows_plants): it still counts on the map as its terrain, for a place
// where nothing can take root (a walkway in the branches, a bridge, a pier).

#include <room/location.h>

inherit component "/lib/location/component.c";

// the seconds between two herbs growing in the same place
#define VEGETATION_HERB_WAIT 60

// this location's own depth, "" to use the area's
private string depth;
// the trees and shrubs planted here, as path -> amount (saved)
private mapping plants;
// whether trees, shrubs and herbs grow here (saved)
private int grows_plants;
// whether the trees and shrubs of this location were rolled already (saved)
private int planted;
// time() when this location last lost a tree or shrub, 0 if none is missing
// (saved)
private int lost_time;
// the live trees and shrubs of `plants`
static object * grown;
// the herb standing here, and when the last one was rolled
static object herb;
static int herb_time;

void create()
{
  component::create();
  depth = "";
  plants = ([ ]);
  grown = ({ });
  grows_plants = 1;
}

void init() {}

// Takes away the trees and shrubs this component holds.
private void uproot()
{
  int i;

  for (i = 0; i < sizeof(grown); i++)
    if (grown[i])
      grown[i]->dest_me();
  grown = ({ });
}

/**
 * The trees and shrubs go with the location.
 */
void dest_me() { uproot(); }

void initialize(object loc)
{
  component::initialize(loc);
}

/**
 * The depth this location overrides the area's with, "" when it uses the
 * area's.
 */
string query_own_depth() { return depth; }

/**
 * Sets the depth of this location alone ("" to use the area's again). It
 * only counts for the next time trees are rolled.
 *
 * @param s  one of VEGETATION_DEPTHS, or ""
 */
void set_depth(string s) { depth = s ? s : ""; }

// The game's vegetation table, nil when it has none.
private object vegetation_table()
{
  return query_entity() ? table("vegetation", query_entity()) : nil;
}

/**
 * The vegetation kind that applies here: the one the area names (its own or
 * the nearest parent's), else the kind named like this component's type when
 * the game's table knows one. "" when there is none.
 */
string query_vegetation_kind()
{
  object place, area, table_ob;
  mixed kind;

  place = query_entity();
  area = place ? (object)place->query_area() : nil;
  kind = area ? area->query_vegetation_kind() : nil;

  if (stringp(kind) && strlen(kind))
    return kind;

  table_ob = vegetation_table();
  if (table_ob && member_array(query_type(), (string *)table_ob->query_kinds()) >= 0)
    return query_type();

  return "";
}

/**
 * The depth that applies here: this location's own, else the area's, else
 * "forest".
 */
string query_depth()
{
  object place, area;
  mixed value;

  if (strlen(depth))
    return depth;

  place = query_entity();
  area = place ? (object)place->query_area() : nil;
  value = area ? area->query_vegetation_depth() : nil;

  return stringp(value) && strlen(value) ? value : "forest";
}

/**
 * Whether trees, shrubs and herbs grow in this location.
 */
int query_grows_plants() { return grows_plants; }

/**
 * Marks whether trees, shrubs and herbs grow here. A location that grows none
 * loses the trees standing in it and keeps counting as its terrain.
 *
 * @param flag  0 for a location where nothing grows, 1 otherwise
 */
void set_grows_plants(int flag)
{
  grows_plants = flag ? 1 : 0;
  if (!grows_plants)
  {
    uproot();
    plants = ([ ]);
  }
  if (query_entity())
    query_entity()->components_changed();
}

// The chance, in a hundred, that trees stand in a place, and the fewest and
// most that do: ({ chance, least, most }).
private int * plant_counts()
{
  switch (query_depth())
  {
    case "garden":  return ({ 20, 1, 1 });
    case "thicket": return ({ 40, 1, 1 });
    case "jungle":  return ({ 90, 2, 3 });
    default:        return ({ 60, 1, 2 });
  }
}

// Clones one tree or shrub into the location and keeps it. Whether it exists.
private int put_plant(string path)
{
  object plant_ob;

  plant_ob = nil;
  catch(plant_ob = clone_object(path));
  if (!plant_ob)
    return 0;

  plant_ob->move(query_entity());
  grown += ({ plant_ob });
  return 1;
}

// Whether something that is a tree or a shrub stands in the location.
private int has_plants_standing()
{
  object * here;
  int i;

  here = all_inventory(query_entity());
  for (i = 0; i < sizeof(here); i++)
    if (here[i] && here[i]->query_plant())
      return 1;

  return 0;
}

// Rolls trees and shrubs from the table, by kind and depth, and notes the new
// ones: as many as the roll asks, less the ones already standing.
private void roll_plants(int standing)
{
  object table_ob;
  string * paths, path;
  int * counts;
  int i, amount;

  if (!grows_plants)
    return;

  table_ob = vegetation_table();
  if (!table_ob)
    return;

  paths = (string *)table_ob->query_plants(query_vegetation_kind());
  if (!sizeof(paths))
    return;

  counts = plant_counts();
  if (random(100) >= counts[0])
    return;

  amount = counts[1] + random(counts[2] - counts[1] + 1) - standing;
  for (i = 0; i < amount; i++)
  {
    path = paths[random(sizeof(paths))];
    if (put_plant(path))
      plants[path] = (plants[path] ? plants[path] : 0) + 1;
  }
}

// The saved amounts brought up to what really stands here: a tree that is gone
// (cut, destroyed, moved away) is forgotten, and the time of the loss noted.
private void reconcile_plants()
{
  object place;
  int i, before, after;
  mixed * amounts;

  place = query_entity();
  amounts = map_values(plants);
  for (i = 0; i < sizeof(amounts); i++)
    before += amounts[i];
  plants = ([ ]);
  grown -= ({ nil });

  for (i = 0; i < sizeof(grown); i++)
    if (environment(grown[i]) == place)
    {
      string path;

      path = base_name(grown[i]) + ".c";
      plants[path] = (plants[path] ? plants[path] : 0) + 1;
      after++;
    }

  if (after < before)
    lost_time = time();
}

/**
 * Clones again the trees and shrubs saved for this location. A location never
 * rolled (or saved before the outcome was kept) rolls now, and one that lost
 * plants VEGETATION_REGROW_TIME ago rolls again; either saves the location.
 */
void restore_plants()
{
  string * paths;
  int i, j;

  if (!query_entity())
    return;

  paths = map_indices(plants);
  for (i = 0; i < sizeof(paths); i++)
    for (j = 0; j < plants[paths[i]]; j++)
      put_plant(paths[i]);

  if (!planted)
  {
    // what stands from before the outcome was kept goes; trees and shrubs
    // placed there by other means stay, and nothing is rolled over them
    uproot();
    plants = ([ ]);
    if (!has_plants_standing())
      roll_plants(0);
    planted = 1;
    lost_time = 0;
    query_entity()->components_changed();
    return;
  }

  if (lost_time && time() - lost_time >= VEGETATION_REGROW_TIME)
  {
    roll_plants(sizeof(grown));
    lost_time = 0;
    query_entity()->components_changed();
  }
}

/**
 * The trees and shrubs saved for this location, as path -> amount.
 */
mapping query_plants() { return ([ ]) + plants; }

/**
 * Takes away all the trees and shrubs, saved and standing, and rolls new ones
 * by the kind and depth of now.
 */
void replant()
{
  uproot();
  plants = ([ ]);
  roll_plants(0);
  planted = 1;
  lost_time = 0;
  query_entity()->components_changed();
}

/**
 * Takes away one tree or shrub for good (it is cut down, say): it is destroyed
 * and forgotten, and the location is saved.
 *
 * @param plant_ob  a tree or shrub standing here
 */
void remove_plant(object plant_ob)
{
  if (!plant_ob || member_array(plant_ob, grown) < 0)
    return;

  grown -= ({ plant_ob });
  plant_ob->dest_me();
  query_entity()->components_changed();
}

// A herbalist walking in may find a herb growing: not while one stands here
// already, and not twice within VEGETATION_HERB_WAIT seconds.
private void grow_herb(object who)
{
  object table_ob;

  if (!grows_plants)
    return;

  table_ob = vegetation_table();
  if (!table_ob || !table_ob->query_seeks_herbs(who))
    return;

  if (herb && environment(herb) == query_entity())
    return;
  if (time() - herb_time < VEGETATION_HERB_WAIT)
    return;
  herb_time = time();

  herb = (object)table_ob->query_herb_to_grow(who, query_vegetation_kind(), query_depth(),
                                              query_entity());
  if (herb)
    herb->move(query_entity());
}

/**
 * The trees and shrubs stand again as soon as the location has all its
 * components.
 */
void components_ready()
{
  restore_plants();
}

/**
 * A player walking in may find a herb.
 */
void event_enter(object ob, varargs string msg, object from, mixed avoid)
{
  if (ob && living(ob) && ob->query_player())
    grow_herb(ob);
}

mapping query_auto_load_attributes()
{
  reconcile_plants();

  return component::query_auto_load_attributes() +
         ([ "own_depth": depth, "plants": plants,
            "grows_plants": grows_plants, "planted": planted,
            "lost_time": lost_time, ]);
}

void init_auto_load_attributes(mapping args)
{
  component::init_auto_load_attributes(args);
  if (stringp(args["own_depth"]))
    depth = args["own_depth"];
  if (mappingp(args["plants"]))
    plants = ([ ]) + args["plants"];
  if (!undefinedp(args["grows_plants"]))
    grows_plants = args["grows_plants"] ? 1 : 0;
  if (intp(args["planted"]))
    planted = args["planted"] ? 1 : 0;
  if (intp(args["lost_time"]))
    lost_time = args["lost_time"];
}

mixed * stats()
{
  return component::stats() +
         ({ ({ "Depth", query_depth(), }), ({ "Kind", query_vegetation_kind(), }),
            ({ "Plants", plants, }), ({ "Grows plants", grows_plants, }),
            ({ "Planted", planted, }), ({ "Lost time", lost_time, }), });
}
