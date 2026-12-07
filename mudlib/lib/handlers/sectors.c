
#include <sector/sector.h>
#include <room/location.h>
#include <room/room.h>
#include <room/water.h>

/*
 * On-disk map index. Each occupied 10x10x10 sector is a directory under
 * /save/games/<game>/maps/<map>/<sx>/<sy>/<sz>/ holding two things:
 *   - sector.o      the index: positions ("x_y_z" -> location file), the
 *                   terrain-type tallies and the per-coordinate road/path ways.
 *   - <x>_<y>_<z>.o one pointer file per occupied coordinate, naming the
 *                   location that sits there.
 *
 * Invariant: every positions entry has a matching pointer file for the same
 * location, and a location is indexed at exactly one coordinate. add_location
 * writes both sides; remove_location_from_map and sector::remove_position drop
 * both; the per-location indexed-coord marker (purged when coordinates change)
 * and `sectors purge` enforce the "exactly one" clause.
 */

mapping loaded_sectors;

// Sector directories found without a sector.o, so a map view probing the same
// empty coordinates over and over asks the file system only once. Dropped by
// create_sector for the path it creates; emptied when it grows too large.
private mapping missing_sectors;
private int missing_count;

// The world map index of each game and map, by "<game>/<map>" (see
// /lib/location/map-index.c).
private mapping map_indexes;

// prototypes
int remove_location_from_map(string location_file_name, string map_name,
                             int x, int y, int z);

void create() {
  loaded_sectors = ([ ]);
  missing_sectors = ([ ]);
  // ::create();
}

mapping query_loaded_sectors() {
  return loaded_sectors;
}

// The world map index of a game's map, loaded the first time it is asked for.
object query_map_index(string game, string map_name)
{
  string key;
  object index;

  if (!map_indexes)
    map_indexes = ([ ]);

  key = game + "/" + map_name;
  if (map_indexes[key])
    return map_indexes[key];

  index = clone_object(MAP_INDEX_OBJECT);
  index->restore_from_file_name("/save/games/" + game + "/maps/" + map_name +
                                "/glyphs.o");
  map_indexes[key] = index;
  return index;
}

// will create an sector storage in the destination directory
// (and create such directory if it doesn't exist)
object create_sector(string path)
{
  object sector;

  // A sector already in memory costs one lookup: every resolution of a
  // coordinate comes through here, and mkdir below walks the path one level at
  // a time asking the file system about each, which a map view drawing a whole
  // neighbourhood would pay over and over.
  if (loaded_sectors[path])
    return loaded_sectors[path];

  if (missing_sectors)
    missing_sectors[path] = nil;

  // mkdir efun (lib/core/efuns/file.c) creates every missing level along
  // the path, so a virgin sector deep in maps/<map>/<x>/<y>/<z>/ works.
  mkdir(path);

  sector = clone_object(SECTOR_STORAGE_OBJECT);

  // will try to load the .o if it exists
  if (!sector->restore_from_file_name(path + "sector.o"))
  {
    sector->set_file_name(path + "sector.o");
  }

  loaded_sectors[path] = sector;

  return sector;
}

// The sector object owning world coord (x, y, z) in game/map, or nil if that
// part of the map was never indexed. The fine pathfinder walks the node/edge
// graph across sector boundaries and needs to fetch an arbitrary coordinate's
// sector on demand. Unlike create_sector it does not materialise a virgin
// sector on disk: an already-loaded one is returned from cache, an existing
// one is loaded, and a never-written coordinate returns nil (so probing a
// dead-end edge leaves no empty directories behind).
object query_sector_for_coord(string game_slug, string map_name,
                              int x, int y, int z)
{
  int sector_x, sector_y, sector_z;
  string path;

  sector_x = SECTOR_INDEX(x);
  sector_y = SECTOR_INDEX(y);
  sector_z = SECTOR_INDEX(z);

  path = "/save/games/" + game_slug + "/maps/" + map_name + "/" +
         sector_x + "/" + sector_y + "/" + sector_z + "/";

  if (!loaded_sectors[path])
  {
    if (!missing_sectors || missing_count > 20000)
    {
      missing_sectors = ([ ]);
      missing_count = 0;
    }
    if (missing_sectors[path])
      return nil;
    if (file_size(path + "sector.o") < 0)
    {
      missing_sectors[path] = 1;
      missing_count++;
      return nil;
    }
  }

  return create_sector(path);
}

// Is this location already indexed at its own coordinate? A pure O(1) check --
// the location's coordinate, the sector that owns it (cached), one node lookup --
// with no scanning. Callers use it to skip a redundant add_location (each of
// which rewrites the sector .o) when nothing would change: the location is
// already the node at that coordinate. Returns 0 when the location has no
// coordinate, its sector was never written, or a different file holds the node
// (moved / never indexed / coordinate clash) -- all cases where add_location
// must run.
int is_location_indexed(object location)
{
  int x, y, z;
  object sector;
  mapping node;

  if (!location || location->query_coordinates() == nil)
    return 0;

  x = location->query_coordinates()[0];
  y = location->query_coordinates()[1];
  z = location->query_coordinates()[2];

  sector = query_sector_for_coord(
             game_from_path(location->query_file_name()),
             location->query_map_name(), x, y, z);
  if (!sector)
    return 0;

  node = sector->query_nodes()["" + x + "_" + y + "_" + z];
  return (node && node["file"] == location->query_file_name()) ? 1 : 0;
}

// Set (or clear, with SECTOR_TYPE_NONE) the manual type of the sector
// containing world coord (x, y, z) in the given game/map. Creates the
// sector.o if it does not exist yet, so a programmer can paint a type on
// a virgin part of the map. Returns the sector object.
// (sector_x, sector_y, sector_z) are sector indices, not world coordinates:
// the caller has already divided world coords into sectors (or is naming a
// sector directly). Creates the sector.o if it does not exist yet, so a
// virgin part of the map can be painted.
object set_sector_manual_type(string game, string map_name,
                              int sector_x, int sector_y, int sector_z,
                              string type, varargs string kind)
{
  string path;
  object sector;

  path = "/save/games/" + game + "/maps/" + map_name + "/" +
         sector_x + "/" + sector_y + "/" + sector_z + "/";

  sector = create_sector(path);
  if (sector)
    sector->set_manual_type(type, kind);

  return sector;
}

// Cartesian delta of a one-step move in a canonical exit direction, matching
// the world coordinate convention, which is fixed for every game and map:
// +x is east, +y is north, +z is up, and a diagonal composes its two axes.
// A renderer may flip an axis on the way out (an ASCII map usually draws y
// growing downward on screen); the stored coordinates never change.
// Returns nil for non-directional exits (enter, out, ...), which have no place
// on the coordinate grid.
private int * _dir_delta(string dir)
{
  switch (dir)
  {
    case SECTOR_DIR_NORTH:     return ({  0,  1,  0 });
    case SECTOR_DIR_SOUTH:     return ({  0, -1,  0 });
    case SECTOR_DIR_EAST:      return ({  1,  0,  0 });
    case SECTOR_DIR_WEST:      return ({ -1,  0,  0 });
    case SECTOR_DIR_NORTHEAST: return ({  1,  1,  0 });
    case SECTOR_DIR_NORTHWEST: return ({ -1,  1,  0 });
    case SECTOR_DIR_SOUTHEAST: return ({  1, -1,  0 });
    case SECTOR_DIR_SOUTHWEST: return ({ -1, -1,  0 });
    case "up":                 return ({  0,  0,  1 });
    case "down":               return ({  0,  0, -1 });
  }
  return nil;
}

// Public wrapper over _dir_delta: the unit coordinate step for a canonical
// direction ("north" -> ({0,1,0})), or nil for a non-directional exit. Callers
// that need the neighbouring coordinate in a direction (carving a location
// next to another) use this instead of duplicating the table.
int * query_dir_delta(string canonical_dir)
{
  return _dir_delta(canonical_dir);
}

string add_location(object location)
{
  int x, y, z;
  int sector_x, sector_y, sector_z;
  object sector_storage;
  string path, file_name, content;

  if (!location)
    return nil;

  if (location->query_coordinates() == nil)
    return nil;

  x = location->query_coordinates()[0];
  y = location->query_coordinates()[1];
  z = location->query_coordinates()[2];

  // every sector could store 10x10x10 locations. SECTOR_INDEX rounds down, so
  // negative coordinates land in the sector a reader expects: integer division
  // truncates toward zero, so -1 / 10 is 0, and without the rounding the whole
  // strip from -9 to 9 would collapse into sector 0.
  sector_x = SECTOR_INDEX(x);
  sector_y = SECTOR_INDEX(y);
  sector_z = SECTOR_INDEX(z);

  // Ghost prevention: if this location is already indexed at a different
  // coordinate (its coords were re-guessed on a reload, or it was moved),
  // drop that stale entry before writing the new one. Without this a
  // reload that shifts coordinates leaves the old sector pointing at a
  // location that no longer sits there. See location.c::_map_indexed_coord.
  {
    int * prev;
    prev = location->query_map_indexed_coord();
    if (prev && sizeof(prev) == 3 &&
        (prev[0] != x || prev[1] != y || prev[2] != z))
      remove_location_from_map(location->query_file_name(),
                               location->query_map_name(),
                               prev[0], prev[1], prev[2]);
  }

  path = "/save/games/" + game_from_path(location->query_file_name()) +
         "/maps/" + location->query_map_name() + "/" + 
         sector_x + "/" + sector_y + "/" + sector_z + "/";
  file_name = "" + x + "_" + y + "_" + z + ".o";

  sector_storage = create_sector(path);

  // Lift a "maze" flag and the set of cartography-contributing
  // components from the location's component set so the sector can
  // index each coord for pathfinding and classify itself for the
  // world map renderer, without callers having to reload the location
  // afterwards. See include/maps/sector.h for the type taxonomy.
  {
    mapping location_data;
    string * contrib, * my_types;
    int i;

    location_data = ([ ]);
    if (location->has_component(LOCATION_COMPONENT_MAZE))
      location_data["maze"] = 1;

    contrib = SECTOR_MAP_COMPONENTS;
    my_types = ({ });
    for (i = 0; i < sizeof(contrib); i++)
      if (location->has_component(contrib[i]))
        my_types += ({ contrib[i] });
    if (sizeof(my_types))
      location_data["types"] = my_types;

    // a volcano among the mountains, so the map can draw the sector as one
    if (location->has_component(LOCATION_COMPONENT_MOUNTAIN))
    {
      object mountain;
      mountain = location->query_component_by_type(LOCATION_COMPONENT_MOUNTAIN);
      if (mountain && mountain->query_kind() == MOUNTAIN_KIND_VOLCANO)
        location_data["volcano"] = 1;
    }

    // the kind of shore, so the map can tell a beach or a marsh from the rest and mark
    // where a dock (a port or harbor) reaches out to sea
    if (location->has_component(LOCATION_COMPONENT_COAST))
    {
      object coast;
      coast = location->query_component_by_type(LOCATION_COMPONENT_COAST);
      if (coast && coast->query_kind() == "beach")
        location_data["beach"] = 1;
      // a swamp that meets the sea
      if (coast && coast->query_kind() == "marsh")
        location_data["marsh"] = 1;
      if (coast && (coast->query_kind() == "port" ||
                    coast->query_kind() == "harbor"))
        location_data["port"] = 1;
      // a river bank is no shoreline of the sea: the map draws the river
      if (coast && coast->query_kind() == "bank")
        location_data["bank"] = 1;
      // the shore of a lake: a ring of them encloses its water (fill_lakes)
      if (coast && coast->query_kind() == "lake")
        location_data["lake_shore"] = 1;
    }

    // Lift the location's path / road exits (direction -> way_type) so
    // the sector can answer border-crossing and pathfinding queries
    // without reloading the location. Only the cartographic exit types
    // (SECTOR_WAY_TYPES) are recorded; doors, stairs, etc are ignored.
    {
      mapping exit_map, ways;
      string * dirs, * way_types;

      exit_map = location->query_exit_map();
      ways = ([ ]);
      way_types = SECTOR_WAY_TYPES;

      if (mappingp(exit_map))
      {
        dirs = map_indices(exit_map);
        for (i = 0; i < sizeof(dirs); i++)
        {
          string type;
          // exit_map[dir] = ({ dest, type, material, ... })
          if (!arrayp(exit_map[dirs[i]]) || sizeof(exit_map[dirs[i]]) < 2)
            continue;
          type = exit_map[dirs[i]][1];
          // store the direction in canonical English so sector.o stays
          // language-agnostic like the rest of /save (see
          // room_handler::canonical_dir).
          if (member_array(type, way_types) != -1)
            ways[ROOM_HAND->canonical_dir(dirs[i])] = type;
        }
      }

      if (map_sizeof(ways))
        location_data["ways"] = ways;
    }

    // Lift the movement graph: every traversable exit (any direction, not just
    // road/path) as direction -> the neighbouring coordinate it leads to (one
    // step in that direction). This full edge set (location_data["edges"]) is
    // what the fine pathfinder walks by direct lookup. The subset of those
    // edges whose destination lands in a neighbouring sector is also recorded
    // as location_data["boundary"] -- the sector's A* "ports", read by the
    // coarse pathfinder (sector to sector) and to stitch a path across a border.
    {
      mapping exit_map, edge_map;
      string * dirs, * boundary, * sealed, * swim;
      mapping rivers;
      object water;

      exit_map = location->query_exit_map();
      edge_map = ([ ]);
      boundary = ({ });
      sealed = ({ });
      swim = ({ });
      rivers = ([ ]);

      // a water cell (a bridge cell is one too); its swum exits are the line
      // of a river when the water flows
      water = location->query_component_by_type(LOCATION_COMPONENT_WATER);
      if (!water)
      {
        water = location->query_component_by_type(LOCATION_COMPONENT_BRIDGE);
        if (water)
          location_data["bridge"] = 1;
      }
      if (water)
        location_data["water"] = 1;
      // a lake cell: still water that the map draws as a lake, even when a
      // river flows out of it
      if (water && water->query_water_kind() == WATER_KIND_LAKE)
        location_data["lake"] = 1;

      if (mappingp(exit_map))
      {
        dirs = map_indices(exit_map);
        for (i = 0; i < sizeof(dirs); i++)
        {
          int * d;
          int tx, ty, tz;
          string cdir, to;

          cdir = ROOM_HAND->canonical_dir(dirs[i]);
          d = _dir_delta(cdir);
          if (!d)
            continue;
          tx = x + d[0];
          ty = y + d[1];
          tz = z + d[2];
          to = "" + tx + "_" + ty + "_" + tz;

          edge_map[cdir] = to;

          // a sealed exit is part of the graph, but walking it takes an action
          if (sizeof(exit_map[dirs[i]]) > 3 && mappingp(exit_map[dirs[i]][3]) &&
              exit_map[dirs[i]][3]["sealed"])
            sealed += ({ cdir });

          // so is one that is swum: only a swimmer goes that way
          if (sizeof(exit_map[dirs[i]]) > 3 && mappingp(exit_map[dirs[i]][3]) &&
              exit_map[dirs[i]][3]["swim"])
            swim += ({ cdir });

          if (water && water->query_water_flows() &&
              sizeof(exit_map[dirs[i]]) > 3 && mappingp(exit_map[dirs[i]][3]) &&
              exit_map[dirs[i]][3]["swim"])
            rivers[cdir] = to;

          if (SECTOR_INDEX(tx) != sector_x ||
              SECTOR_INDEX(ty) != sector_y ||
              SECTOR_INDEX(tz) != sector_z)
            boundary += ({ to });
        }
      }

      if (map_sizeof(edge_map))
        location_data["edges"] = edge_map;
      if (sizeof(boundary))
        location_data["boundary"] = boundary;
      if (sizeof(sealed))
        location_data["sealed"] = sealed;
      if (sizeof(swim))
        location_data["swim"] = swim;
      if (map_sizeof(rivers))
        location_data["rivers"] = rivers;
    }

    sector_storage->add_location(location->query_file_name(),
                                 x, y, z, location_data);
  }

  // keep the per-coordinate pointer file in sync with the location's
  // own file_name. Three cases:
  //   - file missing      -> create it (first time this coord is used)
  //   - content matches   -> no-op
  //   - content differs   -> rewrite
  content = read_file(path + file_name);

  if (!content)
    write_file(path + file_name, location->query_file_name());
  else if (content != location->query_file_name())
  {
    // Two distinct locations claim the same (x, y, z). This is a
    // data bug on the room side — the sector can only remember one
    // pointer per coord, so the loser is dropped from coord lookup
    // (still loadable directly, but the map won't find it). Emit a
    // persistent trace so authors can find and fix the source.
    string msg;
    msg = "[" + ctime(time(), 4) + "] map=" + location->query_map_name() +
          " coord=(" + x + "," + y + "," + z + ") collision: " +
          content + " ↔ " + location->query_file_name() + "\n";
    log_file("sectors_collision", msg);
    stderr("⚠️  maps: " + msg);

    remove_file(path + file_name);
    write_file(path + file_name, location->query_file_name());
  }

  // remember where we just indexed it, so a later coordinate change can
  // find and purge this entry (see the ghost-prevention block above).
  location->set_map_indexed_coord(({ x, y, z }));

  return path + file_name;
}

/**
 * Remove a location from the map index: drops its entry from the
 * sector.o, deletes the per-coordinate pointer file if it still points at
 * this location, and forgets the sector if it ends up empty.
 *
 * Called by the location-cleanup pipeline (see
 * LOCATION_HANDLER->clean_apply). The location object itself is no
 * longer needed at this point; the caller passes its coordinates and
 * map name explicitly so this can run even after the location has been
 * destructed.
 */
int remove_location_from_map(string location_file_name, string map_name,
                             int x, int y, int z)
{
  int sector_x, sector_y, sector_z;
  string sector_path, coord_file;
  object sector;

  sector_x = SECTOR_INDEX(x);
  sector_y = SECTOR_INDEX(y);
  sector_z = SECTOR_INDEX(z);

  sector_path = "/save/games/" + game_from_path(location_file_name) +
                "/maps/" + map_name + "/" +
                sector_x + "/" + sector_y + "/" + sector_z + "/";
  coord_file = sector_path + x + "_" + y + "_" + z + ".o";

  // remove the per-coordinate pointer file only when it points at this
  // location: another one may hold that coordinate now
  if (file_size(coord_file) >= 0 &&
      read_file(coord_file) == location_file_name)
    remove_file(coord_file);

  // ensure the sector is loaded and tell it to drop the entry
  sector = create_sector(sector_path);
  if (sector)
  {
    sector->remove_location(location_file_name);

    // a sector with no locations left is not deleted: it keeps its file
    // and folder so a programmer can still paint it a type. Mark it
    // "empty" (unless one is already set) so it renders as blank until
    // then. See sector.c::query_sector_type.
    if (!map_sizeof(sector->query_positions()) &&
        !strlen(sector->query_manual_type()))
      sector->set_manual_type(SECTOR_TYPE_EMPTY);
  }

  return 1;
}

// Ask the location system for a location's real coordinates. Going through
// LOCATION_HANDLER is the sanctioned path — it restores the location with the
// right permissions; the sector layer must not read location files itself.
// A location this call had to load is released right away, so checking every
// location of a map does not fill the cleaner's registry.
// Returns ({ x, y, z }), ({ }) when the location's save is gone or it loads
// without coordinates, and nil when its save is there but loading it failed:
// that says nothing about the entry, so it must not be taken for stale.
// Memoised so a location referenced twice in a sector is resolved once.
private int * _location_coords(string file, mapping cache)
{
  object loc;
  int * coords;
  int was_loaded;

  if (!undefinedp(cache[file]))
    return cache[file];

  if (file_size(file) < 0)
    return cache[file] = ({ });

  was_loaded = load_object(LOCATION_HANDLER)->is_location_loaded(file);
  if (catch(loc = load_object(LOCATION_HANDLER)->load_location(file)) || !loc)
    return nil;
  coords = loc->query_coordinates();
  load_object(LOCATION_HANDLER)->release_location(loc, was_loaded);
  cache[file] = (coords && sizeof(coords) == 3) ? coords : ({ });

  return cache[file];
}

// The directory of every sector saved under a map (base is the map's save
// directory), each ending in "/". Walks the tree only; no sector is loaded.
private string * _sector_paths(string base)
{
  string * xs, * paths;
  int xi, yi, zi;

  paths = ({ });

  xs = get_files(base + "/*");
  for (xi = 0; xi < sizeof(xs); xi++)
  {
    string * ys;

    if (file_size(xs[xi]) != -2)
      continue;

    ys = get_files(xs[xi] + "/*");
    for (yi = 0; yi < sizeof(ys); yi++)
    {
      string * zs;

      if (file_size(ys[yi]) != -2)
        continue;

      zs = get_files(ys[yi] + "/*");
      for (zi = 0; zi < sizeof(zs); zi++)
        if (file_size(zs[zi] + "/sector.o") >= 0)
          paths += ({ zs[zi] + "/" });
    }
  }

  return paths;
}

// Per run of a purge: sector paths still to sweep, the coordinate cache of
// the sector being swept, stale entries removed so far, who asked, the
// position keys left in the sector being swept (nil when none has been
// started), and the locations kept because they failed to load.
static mapping purge_queue;

#define PURGE_BATCH 25

/**
 * Sweep every sector.o under a map and drop "ghost" position entries: a
 * coordinate that points at a location whose real coordinates sit elsewhere
 * (or at a location that no longer loads), and a coordinate that does not
 * belong to the sector holding it. These are left behind by reloads that
 * re-guessed coordinates before add_location's ghost-prevention existed, and
 * by an older sector index that rounded negative multiples of ten wrongly.
 * Then each sector drops the records and per-coordinate entries no coordinate
 * points at, and counts its types again.
 *
 * Only the stale coordinate is removed, so a location that legitimately keeps
 * another entry in the same sector is untouched (see sector.c::remove_position).
 * A sector emptied by the sweep and not manually painted is marked "empty".
 *
 * Loading every location at once runs out of ticks, so the sectors are
 * collected here and swept by purge_step, PURGE_BATCH positions per call_out.
 * `who` is told the number of stale entries removed when it ends. `from` and
 * `to` (sector indices, `to` defaulting to `from`) limit the sweep to the
 * sectors between them.
 * Returns the number of sectors queued.
 */
int purge_drift(string game, string map_name, varargs object who,
                int * from, int * to)
{
  string base;
  string * sector_paths;
  int sx, sy, sz, i;
  int * lo, * hi;

  base = "/save/games/" + game + "/maps/" + map_name;

  // a range of sector indices sweeps only the sectors saved inside it
  if (from && sizeof(from) == 3)
  {
    if (!to || sizeof(to) != 3)
      to = from;
    lo = allocate_int(3);
    hi = allocate_int(3);
    for (i = 0; i < 3; i++)
    {
      lo[i] = from[i] < to[i] ? from[i] : to[i];
      hi[i] = from[i] < to[i] ? to[i] : from[i];
    }
    sector_paths = ({ });
    for (sx = lo[0]; sx <= hi[0]; sx++)
      for (sy = lo[1]; sy <= hi[1]; sy++)
        for (sz = lo[2]; sz <= hi[2]; sz++)
          if (file_size(base + "/" + sx + "/" + sy + "/" + sz + "/sector.o") >= 0)
            sector_paths += ({ base + "/" + sx + "/" + sy + "/" + sz + "/" });
  }
  else
    sector_paths = _sector_paths(base);

  if (!purge_queue)
    purge_queue = ([ ]);
  purge_queue[base] = ({ sector_paths, ([ ]), 0, who, nil, 0 });
  call_out("purge_step", 0, base);

  return sizeof(sector_paths);
}

// One step of a purge run: check up to PURGE_BATCH positions of the sector at
// the head of the queue, then schedule the next step or report the total.
void purge_step(string base)
{
  string * sector_paths, * keys, * disk_files;
  string sector_path, map_name;
  mapping coord_cache, positions, live;
  object who, sector;
  int removed, failed, ki, fi, checked, sx, sy, sz;

  if (!purge_queue || undefinedp(purge_queue[base]))
    return;

  sector_paths = purge_queue[base][0];
  coord_cache = purge_queue[base][1];
  removed = purge_queue[base][2];
  who = purge_queue[base][3];
  keys = purge_queue[base][4];
  failed = purge_queue[base][5];

  if (sizeof(sector_paths))
  {
    sector_path = sector_paths[0];
    if (sscanf(sector_path, base + "/%d/%d/%d/", sx, sy, sz) != 3)
    {
      // not a sector directory of this map: skip it
      purge_queue[base] = ({ sector_paths[1..], coord_cache, removed, who, nil,
                             failed });
      call_out("purge_step", 0, base);
      return;
    }

    sector = create_sector(sector_path);
    positions = sector->query_positions();
    if (!keys)
      keys = map_indices(positions);

    for (checked = 0; checked < PURGE_BATCH && sizeof(keys); checked++)
    {
      string file, key;
      int kx, ky, kz;
      int * rc;

      key = keys[0];
      keys = keys[1..];
      file = positions[key];
      if (undefinedp(file) || sscanf(key, "%d_%d_%d", kx, ky, kz) != 3)
        continue;

      rc = _location_coords(file, coord_cache);

      // a location that failed to load is kept, and counted
      if (!rc)
      {
        failed++;
        continue;
      }

      if (sizeof(rc) != 3 || rc[0] != kx || rc[1] != ky || rc[2] != kz ||
          SECTOR_INDEX(kx) != sx || SECTOR_INDEX(ky) != sy ||
          SECTOR_INDEX(kz) != sz)
      {
        remove_file(sector_path + key + ".o");
        sector->remove_position(key);
        removed++;
      }
    }

    if (sizeof(keys))
    {
      purge_queue[base] = ({ sector_paths, coord_cache, removed, who, keys,
                             failed });
      call_out("purge_step", 0, base);
      return;
    }

    // orphan pointer files: <k>.o on disk with no index entry (never
    // added, or left behind by an older writer). Nothing reads them from
    // the aggregate index, but direct coordinate access would; drop them.
    live = sector->query_positions();
    disk_files = get_files(sector_path + "*_*_*.o");
    for (fi = 0; fi < sizeof(disk_files); fi++)
    {
      string file_base;

      file_base = disk_files[fi];
      if (strlen(file_base) < 2 || file_base[strlen(file_base) - 2 ..] != ".o")
        continue;
      file_base = file_base[strlen(sector_path) .. strlen(file_base) - 3];
      if (undefinedp(live[file_base]))
      {
        remove_file(disk_files[fi]);
        removed++;
      }
    }

    // records and per-coordinate entries left without a coordinate
    removed += (int)sector->prune_records();

    if (!map_sizeof(live) && !strlen(sector->query_manual_type()))
      sector->set_manual_type(SECTOR_TYPE_EMPTY);

    // the memo is kept for one sector only: over a whole map it would hold
    // every location and outgrow the driver's mapping limit
    purge_queue[base] = ({ sector_paths[1..], ([ ]), removed, who, nil, failed });
    call_out("purge_step", 0, base);
    return;
  }

  map_delete(purge_queue, base);
  sscanf(base, "%*s/maps/%s", map_name);
  if (who)
    tell_object(who, "Purged " + removed + " stale position" +
                (removed == 1 ? "" : "s") + " from map '" + map_name + "'" +
                (failed ? "; " + failed + " location" + (failed == 1 ? "" : "s") +
                 " failed to load and " + (failed == 1 ? "was" : "were") +
                 " kept" : "") + ".\n");
}

/**
 * Read-only audit of a single sector — the counterpart of purge_drift scoped
 * to one sector, for the `sectors verify` command. Flags stale "ghost"
 * positions (a coordinate whose location has moved elsewhere or no longer
 * loads), pointer files that disagree with the index, and orphan pointer
 * files on disk with no index entry. Changes nothing.
 *
 * Returns nil when the sector has no sector.o, otherwise:
 *   ([ "total"   : int,                                positions in the index
 *      "stale"   : ({ ({ coord_key, file, reason }), ... }),
 *      "orphans" : ({ coord_key, ... }) ])             pointer files, no entry
 * reason is one of "moved", "unloadable", "wrong_sector", "no_pointer",
 * "pointer_mismatch".
 */
mapping verify_sector(string game, string map_name, int sx, int sy, int sz)
{
  string sector_path;
  object sector;
  mapping positions, coord_cache;
  string * keys, * disk_files, * orphans;
  mixed * stale;
  int i;

  sector_path = "/save/games/" + game + "/maps/" + map_name + "/" +
                sx + "/" + sy + "/" + sz + "/";
  if (file_size(sector_path + "sector.o") < 0)
    return nil;

  sector = create_sector(sector_path);
  positions = sector->query_positions();
  keys = map_indices(positions);
  coord_cache = ([ ]);
  stale = ({ });

  for (i = 0; i < sizeof(keys); i++)
  {
    string file, key, reason;
    int kx, ky, kz;
    int * rc;

    key = keys[i];
    file = positions[key];
    reason = "";

    if (sscanf(key, "%d_%d_%d", kx, ky, kz) != 3)
      continue;

    rc = _location_coords(file, coord_cache);
    if (!rc)
      reason = "load_failed";
    else if (sizeof(rc) != 3)
      reason = "unloadable";
    else if (rc[0] != kx || rc[1] != ky || rc[2] != kz)
      reason = "moved";
    else if (SECTOR_INDEX(kx) != sx || SECTOR_INDEX(ky) != sy ||
             SECTOR_INDEX(kz) != sz)
      reason = "wrong_sector";
    else if (file_size(sector_path + key + ".o") < 0)
      reason = "no_pointer";
    else if (read_file(sector_path + key + ".o") != file)
      reason = "pointer_mismatch";

    if (strlen(reason))
      stale += ({ ({ key, file, reason }) });
  }

  // orphan pointer files: <k>.o on disk with no matching positions entry
  orphans = ({ });
  disk_files = get_files(sector_path + "*_*_*.o");
  for (i = 0; i < sizeof(disk_files); i++)
  {
    string base;
    base = disk_files[i];
    if (strlen(base) < 2 || base[strlen(base) - 2 ..] != ".o")
      continue;
    base = base[strlen(sector_path) .. strlen(base) - 3];
    if (undefinedp(positions[base]))
      orphans += ({ base });
  }

  return ([ "total": sizeof(keys), "stale": stale, "orphans": orphans ]);
}

// Per run of a reindex: the work left (sector paths while pruning, then the
// sectors whose locations are still to index), who asked, the locations
// indexed so far, and the locations found, by the sector that held them:
// ([ sector path : ({ location file }) ]), one entry per sector, since a
// mapping of every location of a map outgrows the driver's mapping limit.
static mapping reindex_queue;

// Ticks a reindex step leaves unspent before going on in a call_out of its own.
#define REINDEX_TICK_MARGIN 3000000

/**
 * Index every location of a map again, so each one lands in the sector its
 * coordinate belongs to and the border data of every sector is rebuilt.
 * First, without loading any location, every entry whose coordinate does not
 * belong to the sector holding it is dropped, with the records left without a
 * coordinate (reindex_prune_step); then the locations are indexed again
 * without placing their people (reindex_index_step), and a location whose
 * save is gone leaves the index instead. Both run as many as the ticks allow
 * per call_out. Manual types stay. `who` is told when it ends.
 * @return the number of sectors queued
 */
int reindex_map(string game, string map_name, varargs object who)
{
  string base;
  string * sector_paths;

  base = "/save/games/" + game + "/maps/" + map_name;
  sector_paths = _sector_paths(base);

  if (!reindex_queue)
    reindex_queue = ([ ]);
  reindex_queue[base] = ({ sector_paths, who, 0, ([ ]) });
  call_out("reindex_prune_step", 0, base);

  return sizeof(sector_paths);
}

// Drop from one sector the entries whose coordinate belongs to another
// sector and the records left without a coordinate, noting in `seen` the
// locations it held.
private void _reindex_prune_sector(string base, string sector_path,
                                   mapping seen)
{
  object sector;
  mapping positions, held;
  string * keys;
  int ki, sx, sy, sz;

  if (sscanf(sector_path, base + "/%d/%d/%d/", sx, sy, sz) != 3)
    return;

  sector = create_sector(sector_path);
  positions = sector->query_positions();
  keys = map_indices(positions);

  // every location the sector holds now, the entries pruned below included,
  // so a location whose only entry was in the wrong sector is indexed again
  held = ([ ]);
  for (ki = 0; ki < sizeof(keys); ki++)
    held[positions[keys[ki]]] = 1;
  seen[sector_path] = map_indices(held);

  for (ki = 0; ki < sizeof(keys); ki++)
  {
    int kx, ky, kz;

    if (sscanf(keys[ki], "%d_%d_%d", kx, ky, kz) != 3)
      continue;
    if (SECTOR_INDEX(kx) != sx || SECTOR_INDEX(ky) != sy ||
        SECTOR_INDEX(kz) != sz)
    {
      remove_file(sector_path + keys[ki] + ".o");
      sector->remove_position(keys[ki]);
    }
  }

  sector->prune_records();

  if (!map_sizeof(sector->query_positions()) &&
      !strlen(sector->query_manual_type()))
    sector->set_manual_type(SECTOR_TYPE_EMPTY);
}

// One step of the first phase of a reindex run: prune sectors while the ticks
// last, then go on in a call_out, or start indexing the locations found.
void reindex_prune_step(string base)
{
  string * sector_paths;
  mapping seen;
  object who;
  int left;

  if (!reindex_queue || undefinedp(reindex_queue[base]))
    return;

  sector_paths = reindex_queue[base][0];
  who = reindex_queue[base][1];
  seen = reindex_queue[base][3];

  while (sizeof(sector_paths))
  {
    left = eval_cost();
    if (left >= 0 && left < REINDEX_TICK_MARGIN)
    {
      reindex_queue[base] = ({ sector_paths, who, 0, seen });
      call_out("reindex_prune_step", 0, base);
      return;
    }

    _reindex_prune_sector(base, sector_paths[0], seen);
    sector_paths = sector_paths[1..];
  }

  if (who)
  {
    string * held;
    int i, count;

    held = map_indices(seen);
    for (i = 0; i < sizeof(held); i++)
      count += sizeof(seen[held[i]]);
    tell_object(who, "Reindex of " + base + ": sectors pruned, indexing " +
                count + " location" + (count == 1 ? "" : "s") + ".\n");
  }

  reindex_queue[base] = ({ map_indices(seen), who, 0, seen });
  call_out("reindex_index_step", 0, base);
}

// Per run of a lakes fill, by map directory: the sector paths still to scan,
// the lake shore cells found ("x_y_z" -> 1), the sectors that held enclosed
// cells before, and who asked.
static mapping lake_queue;

#define LAKE_BATCH 40

private void _queue_lakes(string base, object who)
{
  if (!lake_queue)
    lake_queue = ([ ]);
  lake_queue[base] = ({ _sector_paths(base), ([ ]), ({ }), who });
  call_out("fill_lakes_batch", 0, base);
}

/**
 * Work out again the water of every lake of a map that has no water locations
 * of its own: the empty cells enclosed by a ring of shore locations of the
 * coast kind "lake" count as lake cells of their sectors, so the world map
 * draws the lake as water and its rim as one shoreline. Runs in the
 * background, LAKE_BATCH sectors per call_out; a reindex runs it at its end.
 *
 * @param game     the game slug
 * @param map_name the map
 * @param who      told when it ends
 * @return the number of sectors to scan
 */
int fill_lakes(string game, string map_name, varargs object who)
{
  string base;

  base = "/save/games/" + game + "/maps/" + map_name;
  _queue_lakes(base, who);
  return sizeof(lake_queue[base][0]);
}

// The directory of the sector holding the cell (x, y, z) of a map.
private string _cell_sector_path(string base, int x, int y, int z)
{
  return base + "/" + SECTOR_INDEX(x) + "/" + SECTOR_INDEX(y) + "/" +
         SECTOR_INDEX(z) + "/";
}

// Count, by sector directory, the empty cells a ring of lake shore cells
// encloses: flood the box around the ring from its border, through the cells
// no location takes, and what the flood does not reach is inside.
private void _count_enclosed(string base, int * box, int z, mapping counts)
{
  mapping taken, outside, front, next;
  string * keys;
  object sector;
  int x, y, sx, sy, i, cx, cy;
  mapping nodes;

  // every cell of the box that a location takes, at the height of the ring
  taken = ([ ]);
  for (sx = SECTOR_INDEX(box[0]); sx <= SECTOR_INDEX(box[1]); sx++)
    for (sy = SECTOR_INDEX(box[2]); sy <= SECTOR_INDEX(box[3]); sy++)
    {
      string path;

      path = base + "/" + sx + "/" + sy + "/" + SECTOR_INDEX(z) + "/";
      if (file_size(path + "sector.o") < 0)
        continue;
      sector = create_sector(path);
      nodes = sector->query_nodes();
      keys = map_indices(nodes);
      for (i = 0; i < sizeof(keys); i++)
        if (sscanf(keys[i], "%d_%d_%d", cx, cy, x) == 3 && x == z)
          taken["" + cx + "_" + cy] = 1;
    }

  // the flood starts on the border of the box and goes on a front at a time:
  // each front is a mapping, so growing it never copies what is there
  outside = ([ ]);
  front = ([ ]);
  for (x = box[0]; x <= box[1]; x++)
  {
    front["" + x + "_" + box[2]] = ({ x, box[2] });
    front["" + x + "_" + box[3]] = ({ x, box[3] });
  }
  for (y = box[2]; y <= box[3]; y++)
  {
    front["" + box[0] + "_" + y] = ({ box[0], y });
    front["" + box[1] + "_" + y] = ({ box[1], y });
  }

  while (map_sizeof(front))
  {
    mixed * cells;

    next = ([ ]);
    cells = map_values(front);
    for (i = 0; i < sizeof(cells); i++)
    {
      string key;

      cx = cells[i][0];
      cy = cells[i][1];
      if (cx < box[0] || cx > box[1] || cy < box[2] || cy > box[3])
        continue;
      key = "" + cx + "_" + cy;
      if (outside[key] || taken[key])
        continue;
      outside[key] = 1;
      next["" + (cx + 1) + "_" + cy] = ({ cx + 1, cy });
      next["" + (cx - 1) + "_" + cy] = ({ cx - 1, cy });
      next["" + cx + "_" + (cy + 1)] = ({ cx, cy + 1 });
      next["" + cx + "_" + (cy - 1)] = ({ cx, cy - 1 });
    }
    front = next;
  }

  for (x = box[0]; x <= box[1]; x++)
    for (y = box[2]; y <= box[3]; y++)
    {
      string path;

      if (outside["" + x + "_" + y] || taken["" + x + "_" + y])
        continue;
      path = _cell_sector_path(base, x, y, z);
      if (undefinedp(counts[path]))
        counts[path] = 1;
      else
        counts[path] += 1;
    }
}

// Group the lake shore cells into rings (cells touching on a side or a
// corner, at one height), count what each ring encloses and store it in the
// sectors, clearing the sectors that held enclosed cells before.
private void _fill_enclosed(string base, mapping shore, string * filled,
                            object who)
{
  mapping seen, counts, touched, front, next;
  string * keys, * paths;
  int i, x, y, z, dx, dy, sx, sy, sz;
  int * box;

  seen = ([ ]);
  counts = ([ ]);
  keys = map_indices(shore);

  for (i = 0; i < sizeof(keys); i++)
  {
    if (seen[keys[i]] || sscanf(keys[i], "%d_%d_%d", x, y, z) != 3)
      continue;

    // the ring this cell belongs to, a front at a time, and the box around it
    box = ({ x, x, y, y });
    seen[keys[i]] = 1;
    front = ([ keys[i]: ({ x, y }) ]);
    while (map_sizeof(front))
    {
      mixed * cells;
      int c;

      next = ([ ]);
      cells = map_values(front);
      for (c = 0; c < sizeof(cells); c++)
      {
        x = cells[c][0];
        y = cells[c][1];
        if (x < box[0]) box[0] = x;
        if (x > box[1]) box[1] = x;
        if (y < box[2]) box[2] = y;
        if (y > box[3]) box[3] = y;

        for (dx = -1; dx <= 1; dx++)
          for (dy = -1; dy <= 1; dy++)
          {
            string key;

            key = "" + (x + dx) + "_" + (y + dy) + "_" + z;
            if (shore[key] && !seen[key])
            {
              seen[key] = 1;
              next[key] = ({ x + dx, y + dy });
            }
          }
      }
      front = next;
    }

    box = ({ box[0] - 1, box[1] + 1, box[2] - 1, box[3] + 1 });
    _count_enclosed(base, box, z, counts);
  }

  // the sectors around a lake work their glyph out again once all are set
  touched = ([ ]);
  for (i = 0; i < sizeof(filled); i++)
    if (undefinedp(counts[filled[i]]))
    {
      create_sector(filled[i])->set_lake_fill(0);
      touched[filled[i]] = 1;
    }

  paths = map_indices(counts);
  for (i = 0; i < sizeof(paths); i++)
  {
    create_sector(paths[i])->set_lake_fill(counts[paths[i]]);
    touched[paths[i]] = 1;
  }

  // the shoreline of open water runs through the sectors around it, so every
  // one of them is saved, with no locations if it has none
  for (i = 0; i < sizeof(paths); i++)
  {
    if (counts[paths[i]] < LAKE_WATER_MIN ||
        sscanf(paths[i], base + "/%d/%d/%d/", sx, sy, sz) != 3)
      continue;
    for (dx = -1; dx <= 1; dx++)
      for (dy = -1; dy <= 1; dy++)
      {
        string path;

        path = base + "/" + (sx + dx) + "/" + (sy + dy) + "/" + sz + "/";
        if (file_size(path + "sector.o") < 0)
        {
          create_sector(path)->save_me();
          touched[path] = 1;
        }
      }
  }

  paths = map_indices(touched);
  for (i = 0; i < sizeof(paths); i++)
  {
    if (sscanf(paths[i], base + "/%d/%d/%d/", sx, sy, sz) != 3)
      continue;
    for (dx = -2; dx <= 2; dx++)
      for (dy = -2; dy <= 2; dy++)
      {
        string path;

        path = base + "/" + (sx + dx) + "/" + (sy + dy) + "/" + sz + "/";
        if (file_size(path + "sector.o") >= 0)
          create_sector(path)->refresh_glyph();
      }
  }

  if (who)
    tell_object(who, "Lakes of " + base + " filled: " + map_sizeof(counts) +
                " sector" + (map_sizeof(counts) == 1 ? "" : "s") + " with water " +
                "enclosed by a lake shore.\n");
}

// One batch of a lakes fill: scan sectors for lake shore cells, then fill.
void fill_lakes_batch(string base)
{
  string * paths, * filled, * keys;
  mapping shore, nodes;
  object who, sector;
  int i, k;

  if (!lake_queue || undefinedp(lake_queue[base]))
    return;

  paths = lake_queue[base][0];
  shore = lake_queue[base][1];
  filled = lake_queue[base][2];
  who = lake_queue[base][3];

  for (i = 0; i < LAKE_BATCH && sizeof(paths); i++)
  {
    sector = create_sector(paths[0]);
    if (sector->query_lake_fill())
      filled += ({ paths[0] });
    nodes = sector->query_nodes();
    keys = map_indices(nodes);
    for (k = 0; k < sizeof(keys); k++)
      if (mappingp(nodes[keys[k]]) && nodes[keys[k]]["lake_shore"])
        shore[keys[k]] = 1;
    paths = paths[1..];
  }

  if (sizeof(paths))
  {
    lake_queue[base] = ({ paths, shore, filled, who });
    call_out("fill_lakes_batch", 0, base);
    return;
  }

  map_delete(lake_queue, base);
  _fill_enclosed(base, shore, filled, who);
}

// Sectors whose glyph a glyphs run still has to work out, and who asked.
static mapping glyph_queue;

#define GLYPH_BATCH 20

/**
 * Ask every sector of a map for its world map glyph again, in batches of
 * GLYPH_BATCH, one call_out each. A sector works its glyph out whenever it
 * changes; this is for sectors saved before that, or for a change in how the
 * map is drawn. `who` is told when it ends. Returns the number of sectors.
 */
int refresh_glyphs(string game, string map_name, varargs object who)
{
  string base, * paths;

  base = "/save/games/" + game + "/maps/" + map_name;
  paths = _sector_paths(base);

  if (!glyph_queue)
    glyph_queue = ([ ]);
  glyph_queue[base] = ({ paths, who });
  call_out("refresh_glyphs_batch", 0, base);

  return sizeof(paths);
}

// One batch of a glyphs run.
void refresh_glyphs_batch(string base)
{
  string * paths;
  object who;
  int i;

  if (!glyph_queue || undefinedp(glyph_queue[base]))
    return;

  paths = glyph_queue[base][0];
  who = glyph_queue[base][1];

  for (i = 0; i < GLYPH_BATCH && sizeof(paths); i++)
  {
    create_sector(paths[0])->refresh_glyph();
    paths = paths[1..];
  }

  if (sizeof(paths))
  {
    glyph_queue[base] = ({ paths, who });
    call_out("refresh_glyphs_batch", 0, base);
    return;
  }

  map_delete(glyph_queue, base);
  if (who)
    tell_object(who, "Glyphs of " + base + " worked out again.\n");
}

// Per run of a docks scan, by map directory: sector paths still to look at,
// the sectors with a dock found so far, the game and map, who is waiting for
// the result ({ who, target, callback } each) and whether a sector changed
// while the scan ran (its result is then not kept).
static mapping dock_queue;

// The last docks list of each map, by map directory, as the scan built it.
// A sector saving anything (location data or manual type) drops its map's
// entry (forget_docks), and so does any fresh scan.
static mapping dock_cache;

#define DOCK_BATCH 40

/**
 * Whether the docks of a map are known from an earlier scan, so that
 * list_docks answers at once without scanning.
 *
 * @param game      the game slug
 * @param map_name  the map
 * @return 1 when a list is kept, 0 when the next list_docks scans
 */
int query_docks_cached(string game, string map_name)
{
  return dock_cache && !undefinedp(dock_cache["/save/games/" + game + "/maps/" +
                                              map_name]);
}

/**
 * Drops the docks list kept for a map: called by a sector when it saves
 * (a location added or removed, a manual type changed). A scan under way
 * will not be kept either.
 *
 * @param game      the game slug
 * @param map_name  the map
 */
void forget_docks(string game, string map_name)
{
  string base;

  base = "/save/games/" + game + "/maps/" + map_name;
  if (dock_cache)
    map_delete(dock_cache, base);
  if (dock_queue && !undefinedp(dock_queue[base]))
    dock_queue[base][5] = 1;
}

// Tells everybody waiting for a docks list: callback in target with
// (who, game, map_name, docks).
private void _deliver_docks(mixed * waiters, string game, string map_name,
                            mixed * docks)
{
  int i;

  for (i = 0; i < sizeof(waiters); i++)
    if (waiters[i][1])
      call_other(waiters[i][1], waiters[i][2], waiters[i][0], game, map_name,
                 docks);
}

/**
 * List the sectors of a map that hold a dock (see query_port() of
 * /lib/location/sector.c) and call `callback` in `target` with
 * (who, game, map_name, docks), `docks` being
 * ({ ({ sector, sx, sy, sz }), ... }); the world map handler turns it into
 * text (dock_report, dock_list). The last list of the map is kept and given
 * at once, before this function returns (query_docks_cached says whether it
 * will be); otherwise every sector is looked at in batches of DOCK_BATCH, one
 * call_out each, and the result is kept. Asking while a scan runs joins it.
 * Read-only: nothing is saved.
 *
 * @param game      the game slug
 * @param map_name  the map
 * @param who       who asked, handed back to the callback
 * @param target    the object to call back
 * @param callback  the function of target
 * @param fresh     1 to scan again whatever is kept
 * @return the number of sectors to look at, 0 when served from what is kept
 */
int list_docks(string game, string map_name, object who, object target,
               string callback, varargs int fresh)
{
  string base, * paths;
  mixed * run;

  base = "/save/games/" + game + "/maps/" + map_name;

  if (!dock_queue)
    dock_queue = ([ ]);
  if (!dock_cache)
    dock_cache = ([ ]);

  // a scan under way: wait for its result
  if (!undefinedp(dock_queue[base]))
  {
    run = dock_queue[base];
    run[4] += ({ ({ who, target, callback }) });
    if (fresh)
      run[5] = 1;
    return sizeof(run[0]);
  }

  if (!fresh && !undefinedp(dock_cache[base]))
  {
    _deliver_docks(({ ({ who, target, callback }) }), game, map_name,
                   dock_cache[base]);
    return 0;
  }

  map_delete(dock_cache, base);
  paths = _sector_paths(base);
  dock_queue[base] = ({ paths, ({ }), game, map_name,
                        ({ ({ who, target, callback }) }), 0 });
  call_out("list_docks_batch", 0, base);

  return sizeof(paths);
}

// One batch of a docks listing.
void list_docks_batch(string base)
{
  mixed * run;
  object sector;
  mixed * place;
  int i;

  if (!dock_queue || undefinedp(dock_queue[base]))
    return;

  run = dock_queue[base];
  for (i = 0; i < DOCK_BATCH && sizeof(run[0]); i++)
  {
    sector = create_sector(run[0][0]);
    place = sector->query_map_place();
    if (place && sector->query_port())
      run[1] += ({ ({ sector, place[2], place[3], place[4] }) });
    run[0] = run[0][1..];
  }

  if (sizeof(run[0]))
  {
    call_out("list_docks_batch", 0, base);
    return;
  }

  map_delete(dock_queue, base);
  if (!run[5])
    dock_cache[base] = run[1];
  _deliver_docks(run[4], run[2], run[3], run[1]);
}

// One step of the second phase of a reindex run: index locations while the
// ticks last, then go on in a call_out or tell whoever asked that it is done.
void reindex_index_step(string base)
{
  string * held, * files, * keys;
  string sector_path;
  mapping seen, positions;
  object who, sector;
  int ki, done, left;

  if (!reindex_queue || undefinedp(reindex_queue[base]))
    return;

  held = reindex_queue[base][0];
  who = reindex_queue[base][1];
  done = reindex_queue[base][2];
  seen = reindex_queue[base][3];

  while (sizeof(held))
  {
    sector_path = held[0];
    files = seen[sector_path];
    if (!files || !sizeof(files))
    {
      map_delete(seen, sector_path);
      held = held[1..];
      continue;
    }

    left = eval_cost();
    if (left >= 0 && left < REINDEX_TICK_MARGIN)
    {
      reindex_queue[base] = ({ held, who, done, seen });
      call_out("reindex_index_step", 0, base);
      return;
    }

    // a location whose save is gone leaves the index, pointer files too
    if (file_size(files[0]) < 0)
    {
      sector = create_sector(sector_path);
      positions = sector->query_positions();
      keys = map_indices(positions);
      for (ki = 0; ki < sizeof(keys); ki++)
        if (positions[keys[ki]] == files[0])
          remove_file(sector_path + keys[ki] + ".o");
      sector->remove_location(files[0]);
    }
    else
      done += load_object(LOCATION_HANDLER)->index_location(files[0]);

    seen[sector_path] = files[1..];
  }

  map_delete(reindex_queue, base);
  if (who)
    tell_object(who, "Reindex of " + base + " finished: " + done +
                " location" + (done == 1 ? "" : "s") + " indexed.\n");

  // the rings of lake shore may have changed with the locations
  _queue_lakes(base, who);
}
