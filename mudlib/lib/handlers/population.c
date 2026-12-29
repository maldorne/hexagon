/*
 * Population handler — keeps every area's fauna, and the people nothing else
 * places, topped up.
 *
 * One area per cron tick, at the DATA level: it never loads a location. For the
 * area whose turn it is, it compares each roster blueprint's cap against the
 * live count and, for any deficit, assigns new NPCs to random locations of the
 * area (area::assign_monster bumps a bucket, no object materialized). The NPC
 * becomes real when its location loads (area::populate_location). A death
 * frees a slot, so the next sweep refills it -- somewhere else.
 *
 * The people of the area that nothing else gives a place to -- no post, no
 * house: travellers, pilgrims -- are topped up the same way, but each one is
 * created as a person of the census (area::create_npc), with a name and a
 * savefile, standing in the declaring location furthest below its count.
 * Everybody else is staffed one by one by their settlement and never scattered
 * statistically.
 *
 * It keeps no register of its own: which areas exist is the areas handler's to
 * answer, read off the tree of the game this handler belongs to. Every game has
 * its own -- /games/<game>/handlers/population.c inherits this one and needs to
 * override nothing, since its own path says which world it sweeps.
 *
 * Called from the crontab, one line per game (update_population).
 */

#include <mud/config.h>
#include <areas/area.h>
#include <areas/vacancy.h>

inherit "/lib/core/object.c";

// how many NPCs to assign in a single sweep of one area, so a large deficit
// fills over several cron cycles instead of in one heavy tick
#define ASSIGN_PER_TICK 10

// Whose turn it is in the game's list of areas. Static: it is a position in a
// round, not something worth remembering across a reboot -- and it starts
// somewhere at random, so the same area is not always the first to be topped up
// after a restart.
static int next_area;

// The world this handler sweeps, which is the game its own file belongs to. The
// shared one belongs to none and sweeps nothing.
string query_game()
{
  return game_from_path(file_name(this_object()));
}

string * query_areas()
{
  return (string *)load_object(AREA_HANDLER)->query_area_paths(query_game());
}

void create()
{
  string * areas;

  areas = query_areas();
  next_area = sizeof(areas) ? random(sizeof(areas)) : 0;

  ::create();
}

void setup()
{
  string name;
  int cnum;

  // Anticloning: only the master instance loaded through handler() should
  // exist. The path is not compared, so a game's own subclass passes; any
  // actual clone (file_name suffixed with #N) is destroyed.
  if (sscanf(file_name(this_object()), "%s#%d", name, cnum) == 2)
  {
    write("This object cannot be cloned.\n");
    dest_me();
    return;
  }

  reset_get();
  set_name("population handler");
  set_short("Population handler");
  set_long("This is the NPC population handler!\n");
  add_alias("handler");
  add_plural("handlers");

  move("bing");
}

int move(mixed dest, varargs mixed messin, mixed messout)
{
  ::move(HANDLERS_HOME, messin, messout);
}

int populate_area(object area, int limit);

// One sweep: top up the next area of this game toward its caps. One area per
// call, taking them in turn.
int update_population()
{
  object area;
  string area_path;
  string * areas;

  areas = query_areas();
  if (!sizeof(areas))
    return 0;

  if (next_area >= sizeof(areas))
    next_area = 0;

  area_path = areas[next_area];
  next_area++;

  // query_area (not create_area) so a path whose area.o has gone resolves to
  // nil rather than being silently recreated as an empty area by the sweep.
  area = load_object(AREA_HANDLER)->query_area(area_path);
  if (!area)
    return 0;

  return populate_area(area, ASSIGN_PER_TICK) >= 0;
}

/**
 * The count an area tops a source up to: what its rooms declared, unless the
 * roster limits the type to fewer (the rooms are then only where it may go).
 *
 * @param caps     the community's roster caps
 * @param source   the template id
 * @param declared the sum of the area's rooms' counts for it
 * @return the count to fill
 */
private int limited_cap(mapping caps, string source, int declared)
{
  int limit;

  if (!caps[source] || !caps[source]["limit"])
    return declared;

  limit = caps[source]["limit"];
  return declared > limit ? limit : declared;
}

/**
 * How many people of `source` of this area's census stand at each location.
 *
 * @param area   the area being topped up
 * @param source the template id
 * @return ([ location_file : count ])
 */
private mapping people_standing(object area, string source)
{
  mapping census, present;
  string * ids;
  string file;
  int i;

  census = area->query_npc_census();
  ids = map_indices(census);
  present = ([ ]);
  for (i = 0; i < sizeof(ids); i++)
  {
    if (census[ids[i]]["source"] != source)
      continue;
    file = census[ids[i]][CENSUS_LOCATION];
    if (file)
      present[file] = present[file] ? present[file] + 1 : 1;
  }

  return present;
}

/**
 * The declaring location furthest below the count it declared, so a refill
 * goes back where it is missing; ties are drawn at random.
 *
 * @param declared ([ location_file : count the room declared ])
 * @param present  ([ location_file : people standing there ])
 * @return the location file
 */
private string emptiest_location(mapping declared, mapping present)
{
  string * files, * best;
  int i, gap, best_gap;

  files = map_indices(declared);
  best = ({ });
  best_gap = 0;
  for (i = 0; i < sizeof(files); i++)
  {
    gap = declared[files[i]] - (present[files[i]] ? present[files[i]] : 0);
    if (!sizeof(best) || gap > best_gap)
    {
      best = ({ files[i] });
      best_gap = gap;
    }
    else if (gap == best_gap)
      best += ({ files[i] });
  }

  return best[random(sizeof(best))];
}

/**
 * How many monsters of a source each location's bucket holds now.
 *
 * @param area   the area being topped up
 * @param source the template id
 * @param files  the locations that declared it
 * @return ([ location_file : count in its bucket ])
 */
private mapping monsters_standing(object area, string source, string * files)
{
  mapping books, result;
  int i;

  books = (mapping)area->query_monster_census();
  result = ([ ]);
  for (i = 0; i < sizeof(files); i++)
    if (books && books[files[i]] && books[files[i]][source])
      result[files[i]] = books[files[i]][source];

  return result;
}

// Top one area up toward its caps: assigns what is missing to the buckets and
// the census, without loading anything. At most `limit` NPCs, or every one
// missing with a limit of 0. Returns how many were assigned, -1 for an area
// with nothing to count.
int populate_area(object area, int limit)
{
  string * sources, * locs;
  mapping caps;
  int i, assigned;

  if (!area)
    return -1;

  if (limit <= 0)
    limit = 1 << 30;

  caps = area->query_npc_caps();
  locs = map_indices(area->query_locations());
  if (!map_sizeof(caps) || !sizeof(locs))
    return -1;

  // the anonymous half of the population first; the people with a post or a
  // house come from their settlement, never from a statistical topup
  sources = area->query_monster_sources();
  assigned = 0;

  for (i = 0; i < sizeof(sources) && assigned < limit; i++)
  {
    mapping clones_here, present;
    string * files;
    string file;
    int cap, deficit, j;

    // where this source was declared when the rooms were converted, and how
    // many. The caps are shared across a community, so an area tops up only
    // what its own locations asked for -- otherwise a town would sprinkle the
    // road's travellers through its streets, and every area of the community
    // would try to fill the whole count. A source with no provenance here
    // (added by hand, or declared in a sibling area) is left to whoever has it.
    clones_here = area->query_original_clone_counts(sources[i]);
    files = map_indices(clones_here);
    if (!sizeof(files))
      continue;

    cap = 0;
    for (j = 0; j < sizeof(files); j++)
      cap += clones_here[files[j]];
    cap = limited_cap(caps, sources[i], cap);

    deficit = cap - area->query_area_monster_count(sources[i]);

    // a roster limit holds for the whole community, whichever area fills it
    if (caps[sources[i]] && caps[sources[i]]["limit"] &&
        deficit > caps[sources[i]]["limit"] -
                  area->query_monster_live_count(sources[i]))
      deficit = caps[sources[i]]["limit"] -
                area->query_monster_live_count(sources[i]);

    // each one goes to the declaring location furthest below its count, so
    // deaths in one room are not refilled in another
    if (deficit > 0)
      present = monsters_standing(area, sources[i], files);
    for (j = 0; j < deficit && assigned < limit; j++)
    {
      file = emptiest_location(clones_here, present);
      area->assign_monster(sources[i], file);
      present[file] = (present[file] ? present[file] : 0) + 1;
      assigned++;
    }
  }

  // then the people nothing else places, from the same provenance. Each counts
  // against the area whose share they were created for, wherever they have
  // wandered, so the people of a community moving between its areas never make
  // room for more.
  sources = area->query_unplaced_people_sources();

  for (i = 0; i < sizeof(sources) && assigned < limit; i++)
  {
    mapping clones_here, present;
    string * files;
    int cap, deficit, j;

    clones_here = area->query_original_clone_counts(sources[i]);
    files = map_indices(clones_here);
    if (!sizeof(files))
      continue;

    cap = 0;
    for (j = 0; j < sizeof(files); j++)
      cap += clones_here[files[j]];
    cap = limited_cap(caps, sources[i], cap);

    deficit = cap - area->query_npc_share_count(sources[i]);

    // a roster limit holds for the whole community, whichever area fills it
    if (caps[sources[i]] && caps[sources[i]]["limit"] &&
        deficit > caps[sources[i]]["limit"] -
                  area->query_npc_live_count(sources[i]))
      deficit = caps[sources[i]]["limit"] -
                area->query_npc_live_count(sources[i]);

    present = people_standing(area, sources[i]);

    for (j = 0; j < deficit && assigned < limit; j++)
    {
      string file;

      file = emptiest_location(clones_here, present);
      area->create_npc(sources[i],
                       ([ CENSUS_LOCATION : file,
                          CENSUS_SHARE : area->query_area_path() ]));
      present[file] = present[file] ? present[file] + 1 : 1;
      assigned++;
    }
  }

  return assigned;
}
