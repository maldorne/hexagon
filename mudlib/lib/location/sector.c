#include <sector/sector.h>
#include <translations/exits.h>

inherit "/lib/core/object.c";

// mapping in the form ([ file_name : location_data ])
mapping locations;
// The graph NODES of this sector, keyed by coordinate "x_y_z". Each node is a
// small record about the location at that coordinate:
//   ([ "file": location_file, "maze": 0/1 ])
// It merges what used to be two parallel per-coordinate maps (a coord->file
// map and a coord->maze flag) into one, so a consumer resolves a coordinate in
// a single lookup. The graph
// EDGES live in `edges` below.
mapping nodes;
// The graph EDGES, keyed by coordinate: every traversable exit of the node at
// that coordinate, as ([ direction : "tx_ty_tz" ]) -> the neighbouring
// coordinate it leads to (one step in that direction, possibly in an adjacent
// sector). This is the full movement graph a pathfinder walks by direct lookup
// (edges[coord]); way_exits and boundary_exits below are pre-materialised
// SUBSETS of it, kept separately so the map renderer and the coarse sector
// graph read a small map without scanning every node.
mapping edges;
// mapping in the form ([ sector_type : count ]) — how many locations
// in this sector carry each cartography component. Populated by
// add_location() and decremented by remove_location(); consumers read
// via query_sector_type() (dominant type) or query_type_counts() (raw
// distribution). See include/maps/sector.h for the taxonomy.
mapping type_counts;
// mapping in the form ([ x_y_z : ([ direction : way_type ]) ]) — the
// path / road exits leaving each coordinate in this sector. way_type is
// one of SECTOR_WAY_TYPES; direction is a full exit name ("north", ...).
// Consumers read the raw per-coordinate graph via query_way_exits()
// (pathfinding), or the sector-border summary via query_border_ways()
// (world map rendering). See include/maps/sector.h.
mapping way_exits;
// mapping in the form ([ x_y_z : ([ direction : "tx_ty_tz" ]) ]) -- the swum
// exits leaving each coordinate that is a water cell with a current (a bridge
// cell counts), with the coordinate each leads to. Only flowing water is a
// river; still water is a zone and records none. Consumers read the exits that
// really join two water cells via query_river_exits(), or the sector-border
// summary via query_border_rivers() (world map rendering).
mapping river_exits;
// mapping in the form ([ x_y_z : ({ to_x_to_y_to_z, ... }) ]) — for each
// coordinate whose exits cross this sector's border, the neighbouring
// coordinates (in an adjacent sector) they lead to. These are the sector's
// A* "ports": the coarse pathfinder reads query_sector_neighbours() to walk
// the sector graph, the fine one reads a port's from/to pair to stitch the
// location path across the boundary. Unlike way_exits this includes every
// traversable direction, not just road/path; internal exits are not stored.
// Populated by add_location(), cleared on removal. See include/maps/sector.h.
mapping boundary_exits;
// a type a programmer set by hand; used only when the sector has no
// locations to derive a type from (underground ones do not count on the
// surface map, see query_sector_type). See query_sector_type / set_manual_type.
string manual_type;
// the subtype of the manual type (a coast's shore, a mountain's volcano; see
// SECTOR_KIND_*), used when the sector has no locations of that type to tell it
string manual_kind;
// legacy save variable: the shore kind of a hand-painted coast, folded into
// manual_kind on restore (see _migrate_kind)
string manual_coast_kind;
// the empty cells of this sector that a ring of lake shore locations encloses,
// counted as lake cells (see fill_lakes in the sectors handler)
int lake_fill;
string file_name;

void save_me();

// Is this location data both a city and a forest location.
private int _is_forest_city(mapping data)
{
  string * types;

  if (!data || !arrayp(data["types"]))
    return 0;
  types = data["types"];
  return member_array(SECTOR_TYPE_CITY, types) != -1 &&
         member_array(SECTOR_TYPE_FOREST, types) != -1;
}

void create() {
  locations = ([ ]);
  nodes = ([ ]);
  edges = ([ ]);
  type_counts = ([ ]);
  way_exits = ([ ]);
  river_exits = ([ ]);
  boundary_exits = ([ ]);
  manual_type = SECTOR_TYPE_NONE;
  ::create();
}

string query_manual_type()
{
  return manual_type ? manual_type : SECTOR_TYPE_NONE;
}

string query_manual_kind()
{
  return manual_kind ? manual_kind : SECTOR_KIND_NONE;
}

/**
 * Whether a kind is valid for a type: coast and mountain have kinds.
 *
 * @param type the sector type
 * @param kind the kind, SECTOR_KIND_NONE for none
 * @return 1 when the type accepts it
 */
int valid_kind(string type, string kind)
{
  if (!kind || !strlen(kind))
    return 1;
  if (type == SECTOR_TYPE_COAST)
    return member_array(kind, SECTOR_COAST_KINDS) != -1;
  if (type == SECTOR_TYPE_MOUNTAIN)
    return member_array(kind, SECTOR_MOUNTAIN_KINDS) != -1;
  return 0;
}

/**
 * Sets the type the sector shows when it has no locations of its own, and
 * optionally its subtype. A kind the type does not accept is dropped.
 *
 * @param type the sector type, SECTOR_TYPE_NONE to clear it
 * @param kind optional: the subtype (SECTOR_KIND_*), valid for that type
 */
void set_manual_type(string type, varargs string kind)
{
  manual_type = type ? type : SECTOR_TYPE_NONE;
  manual_kind = valid_kind(manual_type, kind) && kind ? kind : SECTOR_KIND_NONE;
  manual_coast_kind = "";
  save_me();
}

// Old saves kept the shore kind of a hand-painted coast in manual_coast_kind.
private void _migrate_kind()
{
  if (manual_coast_kind && strlen(manual_coast_kind))
  {
    if (!manual_kind || !strlen(manual_kind))
      manual_kind = manual_coast_kind;
    manual_coast_kind = "";
  }
}

void restore_me() {
  restore_object(file_name);
  _migrate_kind();
}

void refresh_glyph();
mixed * query_map_place();

// Every change to the sector ends here. What changed can change its world map
// glyph and its eight neighbours': a way or a river is drawn when either side
// of a border records it, and a coast follows the sectors around it.
void save_me() {
  mixed * place;
  object neigh;
  int * dx, * dy;
  int i;

  save_object(file_name);
  refresh_glyph();

  place = query_map_place();
  if (!place)
    return;

  // a location or a type changed here: the docks list of the map is stale
  load_object(SECTORS_HANDLER)->forget_docks(place[0], place[1]);

  dx = ({ 0, 0, 1, -1, 1, 1, -1, -1 });
  dy = ({ 1, -1, 0, 0, 1, -1, 1, -1 });
  for (i = 0; i < 8; i++)
  {
    neigh = load_object(SECTORS_HANDLER)->query_sector_for_coord(place[0],
              place[1], (place[2] + dx[i]) * SECTOR_SIZE,
              (place[3] + dy[i]) * SECTOR_SIZE, place[4] * SECTOR_SIZE);
    if (neigh)
      neigh->refresh_glyph();
  }
}

// The game, map and sector index of this sector, ({ game, map, sx, sy, sz }),
// read off its file name; nil if it is not a map sector.
mixed * query_map_place()
{
  string game, map_name;
  int sx, sy, sz;

  if (!file_name || sscanf(file_name, "/save/games/%s/maps/%s/%d/%d/%d/sector.o",
                           game, map_name, sx, sy, sz) != 5)
    return nil;

  return ({ game, map_name, sx, sy, sz });
}

// The directory holding most of this sector's city locations, or "".
private string _main_city_directory()
{
  mapping counts;
  string * files, * pieces, dir, best;
  int i;

  counts = ([ ]);
  best = "";
  files = locations ? map_indices(locations) : ({ });
  for (i = 0; i < sizeof(files); i++)
  {
    if (!mappingp(locations[files[i]]) || !arrayp(locations[files[i]]["types"]) ||
        member_array(SECTOR_TYPE_CITY, locations[files[i]]["types"]) == -1)
      continue;

    pieces = explode(files[i], "/");
    dir = "/" + implode(pieces[0..sizeof(pieces) - 2], "/");
    counts[dir] = (counts[dir] ? counts[dir] : 0) + 1;
    if (best == "" || counts[dir] > counts[best])
      best = dir;
  }

  return best;
}

// Ask the world map for the code of this sector's glyph and write it, with
// the directory of its city locations, in the index of its map (see
// /lib/location/map-index.c).
void refresh_glyph()
{
  mixed * place;

  place = query_map_place();
  if (!place)
    return;

  load_object(SECTORS_HANDLER)->query_map_index(place[0], place[1])->set_cell(
    place[2], place[3], place[4],
    load_object(WORLDMAP_HANDLER)->sector_glyph(this_object()),
    _main_city_directory());
}

mapping query_nodes() { if (!nodes) nodes = ([ ]); return nodes; }
mapping query_edges() { if (!edges) edges = ([ ]); return edges; }
mapping query_locations() { return locations; }

// Coordinate -> location file, derived from the nodes. A compatibility view for
// the few (cold) consumers that only want the old coord->file map; the graph
// itself is queried through query_nodes().
mapping query_positions()
{
  mapping result;
  string * keys;
  int i;

  if (!nodes) nodes = ([ ]);
  result = ([ ]);
  keys = map_indices(nodes);
  for (i = 0; i < sizeof(keys); i++)
    result[keys[i]] = nodes[keys[i]]["file"];
  return result;
}

int is_maze_at(int x, int y, int z)
{
  mapping node;
  if (!nodes) return 0;
  node = nodes["" + x + "_" + y + "_" + z];
  return (node && node["maze"]) ? 1 : 0;
}

string query_file_name() { return file_name; }
void set_file_name(string name)
{
  file_name = name;
  save_me();
}

// restore the sector from a file
// returns 1 if the file exists and the location was restored, 0 otherwise
int restore_from_file_name(string name)
{
  if (file_size(name) >= 0)
  {
    restore_object(name);
    _migrate_kind();
    return 1;
  }

  return 0;
}

/**
 * Whether the file still owns a coordinate of this sector.
 *
 * @param file the location file
 * @return 1 if some node points at it, 0 otherwise
 */
private int _file_has_node(string file)
{
  string * pos_keys;
  int i;

  pos_keys = map_indices(nodes);
  for (i = 0; i < sizeof(pos_keys); i++)
    if (nodes[pos_keys[i]]["file"] == file)
      return 1;

  return 0;
}

/**
 * Drops a file's record from the sector and rolls back its type tally. The
 * caller has already removed its coordinates.
 *
 * @param file the location file
 */
private void _forget_file(string file)
{
  mapping previous;
  string * old_types;
  int i, prev_count;

  previous = locations[file];
  old_types = (previous && previous["types"]) ? previous["types"] : ({ });
  for (i = 0; i < sizeof(old_types); i++)
  {
    prev_count = undefinedp(type_counts[old_types[i]]) ?
                 0 : type_counts[old_types[i]];
    if (prev_count > 1)
      type_counts[old_types[i]] = prev_count - 1;
    else
      map_delete(type_counts, old_types[i]);
  }
  map_delete(locations, file);
}

void add_location(string location_file_name, int x, int y, int z, mapping location_data)
{
  string key, displaced;
  mapping previous;
  string * old_types, * new_types;
  int i;

  if (!nodes) nodes = ([ ]);
  if (!edges) edges = ([ ]);
  if (!type_counts) type_counts = ([ ]);
  if (!way_exits) way_exits = ([ ]);
  if (!river_exits) river_exits = ([ ]);
  if (!boundary_exits) boundary_exits = ([ ]);

  key = "" + x + "_" + y + "_" + z;
  previous = locations[location_file_name];
  locations[location_file_name] = map_copy(location_data);

  // a coordinate taken over from another file: that file goes too when this
  // was its last coordinate here, so no record outlives its place
  displaced = (nodes[key] && nodes[key]["file"] != location_file_name) ?
              nodes[key]["file"] : nil;

  // The node record for this coordinate: its file and whether it is a maze
  // (lifted from the location's component set so pathfinding can filter without
  // loading the location). Extend this record when more per-node data is needed.
  nodes[key] = ([ "file": location_file_name,
                  "maze": (location_data && location_data["maze"]) ? 1 : 0 ]);

  if (displaced && !_file_has_node(displaced))
    _forget_file(displaced);

  // the exits of this coordinate that only an action can take (sealed): still
  // edges of the graph, but a walker has to be told it may use them
  if (location_data && location_data["sealed"] && sizeof(location_data["sealed"]))
    nodes[key]["sealed"] = location_data["sealed"];

  // a water cell (bridge cells included), whatever its current: a river exit
  // only counts when the cell it leads to is one too
  if (location_data && location_data["water"])
    nodes[key]["water"] = 1;

  // a lake cell: water of the kind lake, drawn as a lake on the world map
  if (location_data && location_data["lake"])
    nodes[key]["lake"] = 1;

  // the shore of a lake: its rings enclose the water the map fills in
  if (location_data && location_data["lake_shore"])
    nodes[key]["lake_shore"] = 1;

  // a bridge cell: a road or path over water
  if (location_data && location_data["bridge"])
    nodes[key]["bridge"] = 1;

  // and the ones that are swum, the way into, out of or across water
  if (location_data && location_data["swim"] && sizeof(location_data["swim"]))
    nodes[key]["swim"] = location_data["swim"];

  // location_data may carry an "edges" mapping ([ direction : "tx_ty_tz" ]) --
  // every traversable exit of this coordinate and the neighbouring coordinate
  // it leads to (the full movement graph). Store it, or clear a stale entry.
  if (location_data && location_data["edges"] &&
      map_sizeof(location_data["edges"]))
    edges[key] = map_copy(location_data["edges"]);
  else
    map_delete(edges, key);

  // location_data may carry a "ways" mapping ([ direction : way_type ])
  // holding this coordinate's path / road exits, lifted from the
  // location's exit graph. Store it keyed by coord (or clear a stale
  // entry when the location no longer has any).
  if (location_data && location_data["ways"] &&
      map_sizeof(location_data["ways"]))
    way_exits[key] = map_copy(location_data["ways"]);
  else
    map_delete(way_exits, key);

  // the swum exits of a flowing-water cell ("rivers": direction -> the
  // neighbouring coordinate), kept apart from the ways so the map can draw
  // them as a river
  if (location_data && location_data["rivers"] &&
      map_sizeof(location_data["rivers"]))
    river_exits[key] = map_copy(location_data["rivers"]);
  else
    map_delete(river_exits, key);

  // location_data may carry a "boundary" array of neighbouring coordinates
  // this coord's exits cross into — the sector's A* ports. Store it keyed by
  // coord (or clear a stale entry when the location no longer crosses out).
  if (location_data && location_data["boundary"] &&
      sizeof(location_data["boundary"]))
    boundary_exits[key] = location_data["boundary"];
  else
    map_delete(boundary_exits, key);

  // Update per-type counters. A re-add for the same file is treated as
  // an update: decrement the previous contribution before adding the
  // new one so tallies stay accurate under recompiles / re-registration.
  // Missing keys in `type_counts` read as nil, so coerce with an
  // undefinedp guard on both the check and the arithmetic.
  old_types = (previous && previous["types"]) ? previous["types"] : ({ });
  for (i = 0; i < sizeof(old_types); i++)
  {
    int prev_count;
    prev_count = undefinedp(type_counts[old_types[i]]) ?
                 0 : type_counts[old_types[i]];
    if (prev_count > 1)
      type_counts[old_types[i]] = prev_count - 1;
    else
      map_delete(type_counts, old_types[i]);
  }

  new_types = (location_data && location_data["types"]) ?
              location_data["types"] : ({ });
  for (i = 0; i < sizeof(new_types); i++)
  {
    int prev_count;
    prev_count = undefinedp(type_counts[new_types[i]]) ?
                 0 : type_counts[new_types[i]];
    type_counts[new_types[i]] = prev_count + 1;
  }

  save_me();
}

void remove_location(string location_file_name)
{
  string * pos_keys;
  mapping previous;
  string * old_types;
  int i;

  if (!nodes) nodes = ([ ]);
  if (!edges) edges = ([ ]);
  if (!type_counts) type_counts = ([ ]);
  if (!way_exits) way_exits = ([ ]);
  if (!river_exits) river_exits = ([ ]);
  if (!boundary_exits) boundary_exits = ([ ]);

  // Roll back this file's contribution to the sector-type tally BEFORE
  // dropping its entry from `locations`, since that entry is where the
  // type list lives. Guard the arithmetic against missing keys reading
  // as nil.
  previous = locations[location_file_name];
  old_types = (previous && previous["types"]) ? previous["types"] : ({ });
  for (i = 0; i < sizeof(old_types); i++)
  {
    int prev_count;
    prev_count = undefinedp(type_counts[old_types[i]]) ?
                 0 : type_counts[old_types[i]];
    if (prev_count > 1)
      type_counts[old_types[i]] = prev_count - 1;
    else
      map_delete(type_counts, old_types[i]);
  }

  map_delete(locations, location_file_name);

  // also strip every coordinate this file occupied from the graph
  pos_keys = map_indices(nodes);
  for (i = 0; i < sizeof(pos_keys); i++)
  {
    if (nodes[pos_keys[i]]["file"] == location_file_name)
    {
      map_delete(nodes, pos_keys[i]);
      map_delete(edges, pos_keys[i]);
      map_delete(way_exits, pos_keys[i]);
      map_delete(river_exits, pos_keys[i]);
      map_delete(boundary_exits, pos_keys[i]);
    }
  }

  save_me();
}

// Remove a single coordinate entry (not every entry a file owns). Used by
// the drift purge to drop a stale "ghost" position while leaving the same
// file's legitimate entry — possibly in this very sector — untouched. Only
// rolls back the file's terrain-type contribution when this was its last
// remaining position here.
void remove_position(string coord_key)
{
  string file;

  if (!nodes) nodes = ([ ]);
  if (!edges) edges = ([ ]);
  if (!type_counts) type_counts = ([ ]);
  if (!way_exits) way_exits = ([ ]);
  if (!river_exits) river_exits = ([ ]);
  if (!boundary_exits) boundary_exits = ([ ]);

  if (undefinedp(nodes[coord_key]))
    return;

  file = nodes[coord_key]["file"];
  map_delete(nodes, coord_key);
  map_delete(edges, coord_key);
  map_delete(way_exits, coord_key);
  map_delete(river_exits, coord_key);
  map_delete(boundary_exits, coord_key);

  // last entry for this file in the sector: roll back its type tally too
  if (!_file_has_node(file))
    _forget_file(file);

  save_me();
}

/**
 * Drops every file record that no coordinate of the sector points at, and
 * every per-coordinate entry with no node, then counts the types again from
 * the records that remain.
 *
 * @return how many entries were dropped
 */
int prune_records()
{
  string * keys, * types;
  mapping owners, counts, * per_coord;
  int i, j, removed;

  if (!nodes) nodes = ([ ]);
  if (!edges) edges = ([ ]);
  if (!way_exits) way_exits = ([ ]);
  if (!river_exits) river_exits = ([ ]);
  if (!boundary_exits) boundary_exits = ([ ]);

  owners = ([ ]);
  keys = map_indices(nodes);
  for (i = 0; i < sizeof(keys); i++)
    owners[nodes[keys[i]]["file"]] = 1;

  removed = 0;
  keys = map_indices(locations);
  for (i = 0; i < sizeof(keys); i++)
    if (undefinedp(owners[keys[i]]))
    {
      map_delete(locations, keys[i]);
      removed++;
    }

  per_coord = ({ edges, way_exits, river_exits, boundary_exits });
  for (j = 0; j < sizeof(per_coord); j++)
  {
    keys = map_indices(per_coord[j]);
    for (i = 0; i < sizeof(keys); i++)
      if (undefinedp(nodes[keys[i]]))
      {
        map_delete(per_coord[j], keys[i]);
        removed++;
      }
  }

  counts = ([ ]);
  keys = map_indices(locations);
  for (i = 0; i < sizeof(keys); i++)
  {
    types = (locations[keys[i]] && locations[keys[i]]["types"]) ?
            locations[keys[i]]["types"] : ({ });
    for (j = 0; j < sizeof(types); j++)
      counts[types[j]] = (undefinedp(counts[types[j]]) ?
                          0 : counts[types[j]]) + 1;
  }

  // a tally that drifted counts as one entry fixed
  if (!type_counts)
    type_counts = ([ ]);
  keys = map_indices(counts + type_counts);
  for (i = 0; i < sizeof(keys); i++)
    if (counts[keys[i]] != type_counts[keys[i]])
    {
      removed++;
      break;
    }
  type_counts = counts;

  // saving works the glyph out again: only when something changed
  if (removed)
    save_me();
  return removed;
}

mapping query_type_counts()
{
  if (!type_counts) type_counts = ([ ]);
  return type_counts;
}

// How many locations in this sector carry the given cartography
// component (city, forest, ...). See include/maps/sector.h.
int count_locations_of_type(string type)
{
  if (!type_counts) type_counts = ([ ]);
  return undefinedp(type_counts[type]) ? 0 : type_counts[type];
}

// How many locations in this sector are both city and forest, counted from
// the location records themselves so it needs no tally of its own.
int query_forest_city_count()
{
  mixed * records;
  int i, n;

  if (!locations)
    return 0;

  records = map_values(locations);
  for (i = 0; i < sizeof(records); i++)
    if (_is_forest_city(records[i]))
      n++;

  return n;
}

// Is this sector a forest city: it has city locations and at least half of
// them also carry the forest component (plain forest locations do not count).
int is_forest_city()
{
  int cities;

  cities = count_locations_of_type(SECTOR_TYPE_CITY);
  return cities > 0 && query_forest_city_count() * 2 >= cities;
}

// Does at least one location in this sector carry the given component.
int has_locations_of_type(string type)
{
  return count_locations_of_type(type) > 0;
}

/**
 * Whether more than half of the coast locations of the sector carry a flag.
 *
 * @param flag the key recorded in the location data ("beach")
 * @return 1 when more than half of them do, 0 otherwise
 */
private int _coast_majority(string flag)
{
  string * files;
  int coast, beach, i;

  if (!locations)
    return 0;

  files = map_indices(locations);
  for (i = 0; i < sizeof(files); i++)
  {
    if (!mappingp(locations[files[i]]) || !arrayp(locations[files[i]]["types"]) ||
        member_array(SECTOR_TYPE_COAST, locations[files[i]]["types"]) == -1)
      continue;
    coast++;
    if (locations[files[i]][flag])
      beach++;
  }

  // a coast painted by hand has no locations to count
  if (!coast)
    return manual_type == SECTOR_TYPE_COAST && manual_kind == flag;

  return beach * 2 > coast;
}

/**
 * Whether most of the coast locations of the sector are beaches.
 *
 * @return 1 when more than half of them are, 0 otherwise
 */
int query_beach()
{
  return _coast_majority(SECTOR_KIND_BEACH);
}

/**
 * Whether most of the coast locations of the sector are marshes, where a swamp
 * meets the sea.
 *
 * @return 1 when more than half of them are, 0 otherwise
 */
int query_marsh()
{
  return _coast_majority(SECTOR_KIND_MARSH);
}

/**
 * Whether most of the mountain locations of the sector are volcano. The
 * sector type stays mountain; only the map draws it apart.
 *
 * @return 1 when more than half of them are, 0 otherwise
 */
int query_volcano()
{
  string * files;
  int mountains, volcanoes, i;

  if (!locations)
    return 0;

  files = map_indices(locations);
  for (i = 0; i < sizeof(files); i++)
  {
    if (!mappingp(locations[files[i]]) || !arrayp(locations[files[i]]["types"]) ||
        member_array(SECTOR_TYPE_MOUNTAIN, locations[files[i]]["types"]) == -1)
      continue;
    mountains++;
    if (locations[files[i]][SECTOR_KIND_VOLCANO])
      volcanoes++;
  }

  // a mountain painted by hand has no locations to count
  if (!mountains)
    return manual_type == SECTOR_TYPE_MOUNTAIN &&
           manual_kind == SECTOR_KIND_VOLCANO;

  return volcanoes * 2 > mountains;
}

/**
 * Whether most of the coast locations of the sector are river banks.
 *
 * @return 1 when more than half of them are, 0 otherwise
 */
int query_bank()
{
  return _coast_majority(SECTOR_KIND_BANK);
}

/**
 * Whether any coast location of the sector is a dock (a port or harbor).
 *
 * @return 1 when one is, 0 otherwise
 */
int query_port()
{
  string * files;
  int i;

  if (!locations)
    return 0;

  files = map_indices(locations);
  for (i = 0; i < sizeof(files); i++)
    if (mappingp(locations[files[i]]) && locations[files[i]]["port"])
      return 1;

  return 0;
}

/**
 * Whether every location of the sector is underground (the sector has at least
 * one location). The surface map draws such a sector as the terrain seen from
 * above, see the world map handler.
 *
 * @return 1 when all its locations carry the underground component
 */
int has_only_underground()
{
  return locations && map_sizeof(locations) > 0 &&
         count_locations_of_type(SECTOR_TYPE_UNDERGROUND) >=
         map_sizeof(locations);
}

// The sector's dominant type: whichever cartography component is
// attached to the most locations here. Iterates SECTOR_MAP_COMPONENTS
// in priority order with a strict `>`, so ties go to the earlier entry
// (city > road > coast > forest > mine > underground). Returns SECTOR_TYPE_NONE
// if no cartography component has been tallied yet.
// With `above_ground` the underground locations do not count: the type the
// surface map sees, where a cave under raised terrain adds nothing. A sector
// with only underground locations then answers its manual type. Their mine
// galleries do not count either.
string query_sector_type(varargs int above_ground)
{
  string * order;
  string best;
  int best_count, i, c, only_underground;

  if (!type_counts) type_counts = ([ ]);

  order = SECTOR_MAP_COMPONENTS;
  best = SECTOR_TYPE_NONE;
  best_count = 0;
  only_underground = above_ground && has_only_underground();

  for (i = 0; i < sizeof(order); i++)
  {
    if (above_ground && order[i] == SECTOR_TYPE_UNDERGROUND)
      continue;
    if (only_underground && order[i] == SECTOR_TYPE_MINE)
      continue;

    c = undefinedp(type_counts[order[i]]) ? 0 : type_counts[order[i]];
    if (c > best_count)
    {
      best_count = c;
      best = order[i];
    }
  }

  // locations win; fall back to the programmer-set type for a sector that
  // has none of its own (e.g. one left "empty" by a clean)
  if (best == SECTOR_TYPE_NONE && manual_type && strlen(manual_type))
    return manual_type;

  return best;
}

// Raw per-coordinate path / road exit graph:
//   ([ "x_y_z" : ([ direction : way_type ]) ])
// Intended for a pathfinder that walks the graph inside a sector. The
// world map renderer wants the border summary below instead.
mapping query_way_exits()
{
  if (!way_exits) way_exits = ([ ]);
  return way_exits;
}

private void _record_border(mapping acc, string border, string type)
{
  if (!acc[border])
    acc[border] = ({ });
  if (member_array(type, acc[border]) == -1)
    acc[border] += ({ type });
}

// The border crossings of a per-coordinate exit map ([ "x_y_z" : ([ direction :
// type ]) ]), as ([ border : ({ type, ... }) ]). With `corners` set, a diagonal
// that changes sector on both axes is recorded on both borders instead of
// being dropped. The conventions are described at query_border_ways.
private mapping _borders_of(mapping source, int corners)
{
  mapping result;
  string * coord_keys;
  int i;

  result = ([ ]);

  coord_keys = map_indices(source);
  for (i = 0; i < sizeof(coord_keys); i++)
  {
    int x, y, z;
    mapping ways;
    string * dirs;
    int j;

    if (sscanf(coord_keys[i], "%d_%d_%d", x, y, z) != 3)
      continue;

    ways = source[coord_keys[i]];
    dirs = map_indices(ways);

    for (j = 0; j < sizeof(dirs); j++)
    {
      string type;
      type = ways[dirs[j]];

      // way_exits keys are canonical English (see maps.c lift), so
      // compare against the canonical constants, not the DIR_* macros.
      switch (dirs[j])
      {
        case SECTOR_DIR_NORTH:
          if (SECTOR_INDEX(y + 1) != SECTOR_INDEX(y))
            _record_border(result, SECTOR_BORDER_N, type);
          break;
        case SECTOR_DIR_SOUTH:
          if (SECTOR_INDEX(y - 1) != SECTOR_INDEX(y))
            _record_border(result, SECTOR_BORDER_S, type);
          break;
        case SECTOR_DIR_EAST:
          if (SECTOR_INDEX(x + 1) != SECTOR_INDEX(x))
            _record_border(result, SECTOR_BORDER_E, type);
          break;
        case SECTOR_DIR_WEST:
          if (SECTOR_INDEX(x - 1) != SECTOR_INDEX(x))
            _record_border(result, SECTOR_BORDER_W, type);
          break;

        // Diagonals only record a border crossing when EXACTLY ONE axis
        // changes sector -- i.e. the diagonal moves orthogonally at sector
        // scale (a winding road that drifts across one boundary). When both
        // axes cross, the exit reaches a diagonally-adjacent sector, which
        // orthogonal box-drawing cannot connect; recording an E/S (etc.) arm
        // there would point a line at the wrong neighbour and draw a road
        // that does not exist, so we record nothing. north = +y, south = -y,
        // east = +x, west = -x (matches guess_coordinates).
        case SECTOR_DIR_NORTHEAST:
        {
          int xc, yc;
          xc = (SECTOR_INDEX(x + 1) != SECTOR_INDEX(x));
          yc = (SECTOR_INDEX(y + 1) != SECTOR_INDEX(y));
          if (xc && (!yc || corners)) _record_border(result, SECTOR_BORDER_E, type);
          if (yc && (!xc || corners)) _record_border(result, SECTOR_BORDER_N, type);
          break;
        }
        case SECTOR_DIR_NORTHWEST:
        {
          int xc, yc;
          xc = (SECTOR_INDEX(x - 1) != SECTOR_INDEX(x));
          yc = (SECTOR_INDEX(y + 1) != SECTOR_INDEX(y));
          if (xc && (!yc || corners)) _record_border(result, SECTOR_BORDER_W, type);
          if (yc && (!xc || corners)) _record_border(result, SECTOR_BORDER_N, type);
          break;
        }
        case SECTOR_DIR_SOUTHEAST:
        {
          int xc, yc;
          xc = (SECTOR_INDEX(x + 1) != SECTOR_INDEX(x));
          yc = (SECTOR_INDEX(y - 1) != SECTOR_INDEX(y));
          if (xc && (!yc || corners)) _record_border(result, SECTOR_BORDER_E, type);
          if (yc && (!xc || corners)) _record_border(result, SECTOR_BORDER_S, type);
          break;
        }
        case SECTOR_DIR_SOUTHWEST:
        {
          int xc, yc;
          xc = (SECTOR_INDEX(x - 1) != SECTOR_INDEX(x));
          yc = (SECTOR_INDEX(y - 1) != SECTOR_INDEX(y));
          if (xc && (!yc || corners)) _record_border(result, SECTOR_BORDER_W, type);
          if (yc && (!xc || corners)) _record_border(result, SECTOR_BORDER_S, type);
          break;
        }
      }
    }
  }

  return result;
}

// Which cardinal borders of this sector are crossed by a path or road,
// and of which type(s). Returns
//   ([ "n": ({ "road" }), "e": ({ "path", "road" }), ... ])
// including only borders that actually carry a crossing. A way crosses a
// border when its destination coordinate (source + one step in the exit
// direction) falls in the neighbouring sector along that axis. Diagonal
// and vertical exits are kept in way_exits but ignored here — the border
// glyphs are cardinal. When a border carries both types the renderer is
// free to pick the heavier road (SECTOR_WAY_TYPES lists road first).
mapping query_border_ways()
{
  if (!way_exits) way_exits = ([ ]);
  return _borders_of(way_exits, 0);
}

// Raw river exit graph: ([ "x_y_z" : ([ direction : "tx_ty_tz" ]) ]), only the
// exits that join this cell to another water cell. One whose destination is in
// this sector is kept when that coordinate is a water cell here; one that
// leaves the sector is kept (the far side is the neighbour's to confirm).
mapping query_river_exits()
{
  mapping result, exits;
  string * coord_keys, * dirs;
  int i, j;

  if (!river_exits) river_exits = ([ ]);
  if (!nodes) nodes = ([ ]);
  result = ([ ]);

  coord_keys = map_indices(river_exits);
  for (i = 0; i < sizeof(coord_keys); i++)
  {
    int x, y, z, tx, ty, tz;

    if (sscanf(coord_keys[i], "%d_%d_%d", x, y, z) != 3)
      continue;

    exits = ([ ]);
    dirs = map_indices(river_exits[coord_keys[i]]);
    for (j = 0; j < sizeof(dirs); j++)
    {
      string to;

      to = river_exits[coord_keys[i]][dirs[j]];
      if (sscanf(to, "%d_%d_%d", tx, ty, tz) != 3)
        continue;
      if (SECTOR_INDEX(tx) == SECTOR_INDEX(x) &&
          SECTOR_INDEX(ty) == SECTOR_INDEX(y) &&
          SECTOR_INDEX(tz) == SECTOR_INDEX(z) &&
          (!nodes[to] || !nodes[to]["water"]))
        continue;
      exits[dirs[j]] = to;
    }
    if (map_sizeof(exits))
      result[coord_keys[i]] = exits;
  }

  return result;
}

// Which cardinal borders of this sector are crossed by a river, as
//   ([ "n": ({ "river" }), ... ])
// A diagonal exit that changes sector on both axes is recorded on both
// borders (a river crossing a corner still has to be drawn, unlike a road).
mapping query_border_rivers()
{
  mapping exits, typed;
  string * coord_keys, * dirs;
  int i, j;

  exits = query_river_exits();
  typed = ([ ]);
  coord_keys = map_indices(exits);
  for (i = 0; i < sizeof(coord_keys); i++)
  {
    typed[coord_keys[i]] = ([ ]);
    dirs = map_indices(exits[coord_keys[i]]);
    for (j = 0; j < sizeof(dirs); j++)
      typed[coord_keys[i]][dirs[j]] = SECTOR_WAY_RIVER;
  }

  return _borders_of(typed, 1);
}

// Whether this sector holds a bridge cell.
int has_bridge()
{
  string * keys;
  int i;

  if (!nodes) nodes = ([ ]);
  keys = map_indices(nodes);
  for (i = 0; i < sizeof(keys); i++)
    if (nodes[keys[i]]["bridge"])
      return 1;
  return 0;
}

/**
 * How many lake cells this sector holds: its nodes that are water of the kind
 * lake (flowing or not), and the empty cells a ring of lake shore encloses.
 *
 * @return the number of lake cells of the sector
 */
int count_lake_cells()
{
  string * keys;
  int i, n;

  if (!nodes) nodes = ([ ]);
  keys = map_indices(nodes);
  for (i = 0; i < sizeof(keys); i++)
    if (nodes[keys[i]]["lake"])
      n++;
  return n + lake_fill;
}

/**
 * How many empty cells of this sector a ring of lake shore locations encloses.
 */
int query_lake_fill() { return lake_fill; }

/**
 * Set how many empty cells of this sector a ring of lake shore locations
 * encloses, and save the sector.
 *
 * @param n the number of enclosed cells
 */
void set_lake_fill(int n)
{
  if (lake_fill == n)
    return;
  lake_fill = n;
  save_me();
}

/**
 * Whether this sector holds a lake cell (water of the kind lake), flowing or
 * not.
 *
 * @return 1 if any node of the sector is a lake cell
 */
int has_lake()
{
  return count_lake_cells() > 0;
}

// Whether this sector holds any river cell at all.
int has_river()
{
  return map_sizeof(query_river_exits()) > 0;
}

mapping query_boundary_exits()
{
  if (!boundary_exits) boundary_exits = ([ ]);
  return boundary_exits;
}

// The neighbouring sectors this one connects to, as "sx_sy_sz" keys, derived
// from the boundary ports. The coarse layer of a hierarchical A* walks this
// graph before descending into the locations of the few sectors a route
// actually passes through.
string * query_sector_neighbours()
{
  string * coord_keys, * result;
  int i, j;

  if (!boundary_exits) boundary_exits = ([ ]);
  result = ({ });
  coord_keys = map_indices(boundary_exits);

  for (i = 0; i < sizeof(coord_keys); i++)
  {
    string * tos;
    tos = boundary_exits[coord_keys[i]];
    if (!arrayp(tos)) continue;

    for (j = 0; j < sizeof(tos); j++)
    {
      int tx, ty, tz;
      string nkey;

      if (sscanf(tos[j], "%d_%d_%d", tx, ty, tz) != 3)
        continue;
      nkey = SECTOR_INDEX(tx) + "_" + SECTOR_INDEX(ty) + "_" +
             SECTOR_INDEX(tz);
      if (member_array(nkey, result) == -1)
        result += ({ nkey });
    }
  }

  return result;
}

// Rough per-sector movement cost for the coarse A* layer, keyed off the
// dominant terrain: paved city cheapest, open ground next, forest and
// underground harder, coastline hardest. A sector with no derived type
// falls back to the open-ground cost.
int query_traversal_cost()
{
  string type;

  type = query_sector_type();
  if (type == SECTOR_TYPE_CITY)        return 1;
  if (type == SECTOR_TYPE_FOREST)      return 3;
  if (type == SECTOR_TYPE_UNDERGROUND) return 3;
  if (type == SECTOR_TYPE_COAST)       return 4;
  return 2;
}
