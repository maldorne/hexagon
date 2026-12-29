/*
 * functions related to locations that make no sense 
 * including in the location object.
 * 
 * neverbot 06/24
 */

#include <areas/area.h>
#include <sector/sector.h>
#include <room/location.h>
#include <room/room.h>
#include <basic/communicate.h>
#include <areas/poi.h>
#include <living/persisted.h>
#include <translations/exits.h>
#include <item/board.h>

// Resolve a target string into the list of files it represents for
// room-to-location conversion. Handles the three cases that are common
// to every conversion entry point:
//   * absolute directory  -> its contents
//   * absolute file       -> the file itself
//   * file relative to the caller's coder path
// Returns ({ }) if `target` matches none of these; the caller decides
// what to do with the remaining cases ("here", "*", glob patterns).
string * resolve_targets(string target)
{
  string coder_path;

  if (file_size(target) == -2)
    return get_files(target + "/*");

  if (file_size(target) > 0)
    return ({ target });

  coder_path = this_user()->query_role()->query_path();

  if (file_size(coder_path + "/" + target) > 0)
    return ({ coder_path + "/" + target });

  return ({ });
}

// what would be the file name for a location generated from object ob?
string get_location_file_name_from_room(object ob)
{
  string base_dir;
  string * pieces;

  base_dir = game_save_dir(ob);

  pieces = explode(base_name(ob), "/");

  // don't know where this object came from, 
  // but we are not going to save it
  // if (sizeof(pieces) < 2)
  //   return "";

  return base_dir + "locations/" + implode(pieces[2..], "/") + ".o";  
}

// The directory of the area that holds a location file, or nil when the path
// is too short to name one.
private string _area_path_from_location_file_name(string file_name)
{
  string * pieces;

  pieces = explode(file_name, "/");

  // /save/games/x/locations/...
  if (sizeof(pieces) < 3)
    return nil;

  return "/" + implode(pieces[0..sizeof(pieces)-2], "/") + "/";
}

object query_area_from_location_file_name(string file_name)
{
  string area_name;

  area_name = _area_path_from_location_file_name(file_name);
  if (!area_name)
    return nil;

  return load_object(AREA_HANDLER)->create_area(area_name);
}

object query_sector_from_location_file_name(string file_name)
{
  object location;

  // we need to clone the locations instead of build the path, because 
  // we don't have the location coordinates until it is loaded

  location = clone_object(BASE_LOCATION_OBJ);
  location->restore_from_file_name(file_name);

  return load_object(SECTORS_HANDLER)->query_sector_from_location(location);
}

// The location for this file only if it is already in memory. For callers that
// must not pull a location off disk as a side effect of asking about it -- the
// cleaner deciding what to keep resident, a report listing what is loaded.
object query_loaded_location(string file_name)
{
  object area;
  string area_name;

  if (!strlen(file_name))
    return nil;

  if (file_name[strlen(file_name) - 2 ..] != ".o")
    return nil;

  // only an area already in memory can hold a loaded location, so the area is
  // looked up, never created
  area_name = _area_path_from_location_file_name(file_name);
  if (!area_name)
    return nil;

  area = ((mapping)load_object(AREA_HANDLER)->query_loaded_areas())[area_name];

  return area ? (object)area->query_loaded_location(file_name) : nil;
}

/**
 * Whether a location file is in memory right now. A batch asks this before it
 * loads a location, so it can release afterwards only what it brought in.
 * @param file_name the location's save file (.o)
 */
int is_location_loaded(string file_name)
{
  return query_loaded_location(file_name) != nil;
}

/**
 * Give back a location a batch loaded only to look at it. A location that was
 * already in memory before the batch (`was_loaded`) is left alone; any other
 * goes through its own clean_up, which keeps it when a player or a unique
 * object is inside and otherwise destructs it and leaves the cleaner. Use it
 * after every bulk step that loads locations, or the cleaner's registry fills
 * with the whole map before its sweep can evict anything.
 * @param location the location the batch loaded (may be nil)
 * @param was_loaded the value of is_location_loaded before it was loaded
 */
void release_location(object location, int was_loaded)
{
  if (location && !was_loaded)
    location->clean_up();
}

object load_location(string file_name)
{
  object area, sector, location;

  if (!strlen(file_name))
    return nil;

  // if the filename does not end in .o, this is not a location
  if (file_name[strlen(file_name) - 2..strlen(file_name) - 1] != ".o")
    return nil;

  // a location in memory needs no disk access; only an actual load checks
  // that the file exists
  location = query_loaded_location(file_name);

  if (!location)
  {
    if (file_size(file_name) < 0)
      return nil;

    // load the location from the area system
    area = query_area_from_location_file_name(file_name);
    location = area->load_location(file_name);

    if (!location)
      return nil;
  }

  // Index the location into the sector system, but only when it is not already
  // there: sector::add_location rewrites the whole sector .o (save_object) on
  // every call, and a map view resolves the same neighbours over and over. The
  // check is O(1) -- the location's coordinate, the sector that owns it (cached),
  // and one node lookup -- so it costs nothing next to the write it avoids.
  if (!load_object(SECTORS_HANDLER)->is_location_indexed(location))
    load_object(SECTORS_HANDLER)->add_location(location);

  return location;
}

/**
 * Index one location file in its sector again without bringing it to life.
 * A location in memory is indexed as it is; any other is restored into a bare
 * clone that no area holds, indexed, and destructed again, so its people are
 * never placed. With do_save the location is also saved back.
 * @param file_name the location's save file (.o)
 * @param do_save   also rewrite the location's own save
 * @return 1 when it was indexed, 0 when it has no save or no coordinate
 */
int index_location(string file_name, varargs int do_save)
{
  object location;
  int loaded, indexed;

  if (!strlen(file_name) ||
      file_name[strlen(file_name) - 2..strlen(file_name) - 1] != ".o")
    return 0;

  location = query_loaded_location(file_name);
  loaded = location ? 1 : 0;

  if (!location)
  {
    if (file_size(file_name) < 0)
      return 0;

    location = clone_object(BASE_LOCATION_OBJ);
    if (!location->restore_from_file_name(file_name))
    {
      destruct(location);
      return 0;
    }
  }

  if (location->query_coordinates() != nil)
  {
    load_object(SECTORS_HANDLER)->add_location(location);
    indexed = 1;
  }

  if (do_save)
    location->save_me();

  if (!loaded)
    location->dest_me();

  return indexed;
}

// Resolve a token (a room `.c` or a location `.o` path) to the loaded
// location object. A room resolves through its converted `.o`; returns nil
// when the token names neither, or when the room has not been converted.
object resolve_to_location(string file)
{
  object room;

  if (!strlen(file))
    return nil;

  if (file[strlen(file) - 2..] == ".o")
    return load_location(file);

  if (file[strlen(file) - 2..] == ".c")
  {
    room = load_object(file);
    if (!room || !room->query_room())
      return nil;
    return load_location(get_location_file_name_from_room(room));
  }

  return nil;
}

// One location of the component batch, scheduled one per tick via call_out so
// no single tick does more than one add/remove (each saves the location and
// re-registers it into its sector). `verb` is "add" or "remove". The change is
// wrapped in catch() so a failing location is recorded rather than aborting
// the batch; the accumulated counts (and the files that failed) are reported
// to the initiator when the list is exhausted -- so nothing is changed
// silently and any error is surfaced. Public because the call_out dispatcher
// reaches it through call_other.
void _component_step(string * files, int idx, string verb, string type,
                     mapping init, int changed, int skipped, string * failed,
                     object initiator)
{
  if (idx < sizeof(files))
  {
    object loc;

    loc = resolve_to_location(files[idx]);
    if (!loc || !loc->query_location())
      skipped++;
    else if (verb == "add")
    {
      if (loc->has_component(type))
        skipped++;
      else if (catch(loc->add_component(type, init)))
        failed += ({ files[idx] });
      else
        changed++;
    }
    else
    {
      if (!loc->has_component(type))
        skipped++;
      else if (catch(loc->remove_component(type)))
        failed += ({ files[idx] });
      else
        changed++;
    }

    call_out("_component_step", 0, files, idx + 1, verb, type, init,
             changed, skipped, failed, initiator);
    return;
  }

  if (initiator)
  {
    string msg;
    msg = "Component '" + type + "' " + verb + " finished: " + changed +
          " changed, " + skipped + " skipped";
    if (sizeof(failed))
      msg += ", " + sizeof(failed) + " FAILED (" + implode(failed, ", ") + ")";
    tell_object(initiator, msg + ".\n");
  }
}

// Add `type` to every location named by `files` (room `.c` or location `.o`
// paths). Runs in the background (chunked across ticks) so a large selection
// never overruns the tick budget; a summary of changed/skipped/failed is sent
// to the caller when it finishes. Returns the number of files queued.
int batch_add_component(string * files, string type, varargs mapping init)
{
  if (!init)
    init = ([ ]);
  call_out("_component_step", 0, files, 0, "add", type, init,
           0, 0, ({ }), this_player());
  return sizeof(files);
}

// Remove `type` from every location named by `files`. Background/chunked like
// batch_add_component, with the same end-of-run summary. Returns the number
// of files queued.
int batch_remove_component(string * files, string type)
{
  call_out("_component_step", 0, files, 0, "remove", type, ([ ]),
           0, 0, ({ }), this_player());
  return sizeof(files);
}

// Where carving from `loc` towards `dir` lands: ([ "ldir", "rdir" (the
// localized way there and back, as exits store them), "x", "y", "z", "key",
// "sector", "dir_part" (the directory of loc's .o) ]), or an error string. The
// canonical direction gives the coordinate step; the localized word is what the
// exits store, since exits are kept in the mud's language.
private mixed _carve_target(object loc, string dir)
{
  string canon, loc_file;
  int * c, * d;
  mapping t;

  if (!loc || !loc->query_location())
    return "Stand in a location.";

  c = loc->query_coordinates();
  if (!c || sizeof(c) != 3)
    return "This location has no coordinates.";

  canon = ROOM_HAND->canonical_dir(dir);
  d = canon ? load_object(SECTORS_HANDLER)->query_dir_delta(canon) : nil;
  if (!d)
    return "'" + dir + "' is not a compass direction.";

  loc_file = loc->query_file_name();
  t = ([ ]);
  t["ldir"] = ROOM_HAND->localize_dir(canon);
  t["rdir"] = ROOM_HAND->query_opposite(t["ldir"]);
  t["x"] = c[0] + d[0];
  t["y"] = c[1] + d[1];
  t["z"] = c[2] + d[2];
  t["key"] = "" + t["x"] + "_" + t["y"] + "_" + t["z"];
  t["dir_part"] = loc_file[0 .. strsrch(loc_file, "/", -1)];
  t["sector"] = load_object(SECTORS_HANDLER)->query_sector_for_coord(
                  game_from_path(loc_file), loc->query_map_name(),
                  t["x"], t["y"], t["z"]);
  return t;
}

/**
 * Carves a new location next to `loc`, towards `dir`: one step on the map,
 * saved in the same directory under `name` (a plain file name, no extension),
 * joined to `loc` by plain open exits both ways and indexed in its sector.
 * `title` is its short, if any; `component` is attached to it (a plot), if
 * given. The new location is not a converted room and carries nothing else:
 * what it is comes from what is added to it afterwards.
 *
 * @return  the new location, or a string saying why it could not be carved
 */
mixed carve_location(object loc, string dir, string name, string title,
                     string component)
{
  mixed t;
  object made;
  string file;
  int i;

  t = _carve_target(loc, dir);
  if (stringp(t))
    return t;

  // a plain file name: no path, no extension, nothing a directory listing
  // would not take
  if (!name || !strlen(name))
    return "The new location needs a name.";
  for (i = 0; i < strlen(name); i++)
    if (!((name[i] >= 'a' && name[i] <= 'z') ||
          (name[i] >= 'A' && name[i] <= 'Z') ||
          (name[i] >= '0' && name[i] <= '9') ||
          name[i] == '_' || name[i] == '-'))
      return "'" + name + "' is not a plain name (letters, digits, dash and " +
             "underscore).";

  file = t["dir_part"] + name + ".o";

  if (t["sector"] && t["sector"]->query_nodes()[t["key"]])
    return "(" + t["key"] + ") is already occupied by a location.";
  if (file_size(file) >= 0)
    return "A file already exists at " + file + ".";

  made = clone_object(BASE_LOCATION_OBJ);
  if (!made)
    return "Could not clone a location.";

  made->set_file_name(file);
  made->set_map_name(loc->query_map_name());
  made->set_coordinates(t["x"], t["y"], t["z"]);
  if (title && strlen(title))
    made->set_specific_short(title);
  if (component)
    made->add_component(component, ([ ]));

  // reciprocal open exits: a plain way through, not a road on the map
  loc->add_exit(t["ldir"], file, "open");
  made->add_exit(t["rdir"], loc->query_file_name(), "open");
  made->save_me();
  loc->save_me();

  // index the new location and re-index this one so both exit graphs update
  load_object(SECTORS_HANDLER)->add_location(made);
  load_object(SECTORS_HANDLER)->add_location(loc);

  // whoever stands here learns the new way at once, not on their next visit
  loc->renew_exits();
  return made;
}

/**
 * Deletes the location next to `loc` towards `dir`, which must be bare: it
 * carries no component but `allowed` (the plot component for a plot, nil for
 * none at all), it is not a converted room, and nothing is in it -- unless
 * `occupants_to` is given, where whatever is in it is moved first. The exit to
 * it is severed, it leaves the sector index and its file is deleted.
 *
 * @return  ({ the file it deleted }), or a string saying why it would not
 */
mixed uncarve_location(object loc, string dir, string allowed,
                       object occupants_to)
{
  mixed t;
  object made;
  object * comps, * occ;
  string file;
  int i;

  t = _carve_target(loc, dir);
  if (stringp(t))
    return t;

  if (!t["sector"] || !t["sector"]->query_nodes()[t["key"]])
    return "There is no location to the " + t["ldir"] + ".";

  file = t["sector"]->query_nodes()[t["key"]]["file"];
  made = load_location(file);
  if (!made)
    return "Could not load the location to the " + t["ldir"] + ".";

  comps = made->query_components();
  for (i = 0; i < sizeof(comps); i++)
    if (comps[i]->query_type() != allowed)
      return "That location carries other components (" +
             comps[i]->query_type() + "); take them off first.";
  if (allowed && !made->has_component(allowed))
    return "That location is not a bare " + allowed + ".";
  if (strlen(made->query_original_room_file_name()))
    return "That location was converted from a room; refusing to delete it.";

  // whatever wandered in goes somewhere before the place stops existing
  occ = all_inventory(made);
  if (sizeof(occ) && !occupants_to)
    return LOCATION_NOT_EMPTY;
  for (i = 0; i < sizeof(occ); i++)
    catch(occ[i]->move(occupants_to));

  // sever the exit, re-index this location, unindex the other, destroy the
  // object and delete its file
  loc->remove_exit(t["ldir"]);
  loc->save_me();
  loc->renew_exits();
  load_object(SECTORS_HANDLER)->add_location(loc);
  load_object(SECTORS_HANDLER)->remove_location_from_map(file,
    loc->query_map_name(), t["x"], t["y"], t["z"]);
  destruct(made);
  remove_file(file);
  return ({ file });
}

// Ticks kept in hand by the coordinate walk before it goes on in a call_out.
#define GUESS_TICK_MARGIN 3000000

void continue_guess_coordinates(mapping state);
private int _guess_out_of_ticks(mapping state);

/**
 * Print the line of the coordinate report for one location: its file and
 * coordinates, "no coords" when the inference could not place it. A location
 * the recompute moved is marked with its previous coordinates.
 *
 * @param state the walk, holding "old_coords" (file name -> previous
 *              coordinates, or nil) and the running "moved" count
 * @param file the location file to report
 */
private void _print_coordinate_line(mapping state, string file)
{
  object location;
  int * coords, * before;
  int was_loaded;

  was_loaded = is_location_loaded(file);
  location = load_object(LOCATION_HANDLER)->load_location(file);
  if (!location)
    return;
  coords = location->query_coordinates();
  release_location(location, was_loaded);
  before = state["old_coords"] ? state["old_coords"][file] : nil;
  write("  " + get_path_file_name(file) + " -> " +
        (coords ? "(" + coords[0] + "," + coords[1] + "," + coords[2] + ")" :
                  "no coords"));
  if (before && (!coords || coords[0] != before[0] ||
                 coords[1] != before[1] || coords[2] != before[2]))
  {
    write(" (was " + before[0] + "," + before[1] + "," + before[2] + ")");
    state["moved"]++;
  }
  write("\n");
}

/**
 * Group the set over its grid links and list the files whose group touches a
 * coordinated location outside the set, so inference places them again from
 * that anchor. Groups with no outside anchor keep their coordinates: they were
 * seeded by hand. Works on the data gathered by the scan pass, never on
 * objects.
 *
 * @param files the file names of the set
 * @param links file name -> files linked to it (counted in both directions)
 * @param anchored file name -> 1 when it has an exit to a coordinated
 *                 location outside the set
 * @return the files whose coordinates must be cleared
 */
private string * _anchored_files(string * files, mapping links,
                                  mapping anchored)
{
  string * stack, * to_clear;
  mapping group;
  int i, j, g;

  to_clear = ({ });
  group = ([ ]);

  // walk each group; clear it when any member is anchored
  for (i = 0; i < sizeof(files); i++)
  {
    string * members;
    int anchor;

    if (group[files[i]])
      continue;

    g = i + 1;
    members = ({ });
    anchor = 0;
    stack = ({ files[i] });
    group[files[i]] = g;

    while (sizeof(stack))
    {
      string current;

      current = stack[0];
      stack = stack[1..];
      members += ({ current });
      if (anchored[current])
        anchor = 1;

      for (j = 0; j < sizeof(links[current]); j++)
      {
        if (group[links[current][j]])
          continue;
        group[links[current][j]] = g;
        stack += ({ links[current][j] });
      }
    }

    if (anchor)
      to_clear += members;
  }

  return to_clear;
}

/**
 * Scan one location of the recompute pass: make its exits point at
 * locations, remember its coordinates, record its grid links to other members
 * of the set (counted in both directions, exits may be one-way) and whether it
 * touches a coordinated location outside the set.
 *
 * @param state the walk, holding "old_coords", "links" and "anchored"
 * @param file the location file to scan
 */
private void _scan_for_recompute(mapping state, string file)
{
  object location;
  string * exits, * grid;
  int j;

  location = load_object(LOCATION_HANDLER)->load_location(file);
  if (!location)
    return;

  grid = ({ DIR_NORTH, DIR_SOUTH, DIR_EAST, DIR_WEST, DIR_NORTHWEST,
            DIR_NORTHEAST, DIR_SOUTHWEST, DIR_SOUTHEAST, DIR_UP, DIR_DOWN });

  // exits must point at locations before the grid links can be followed
  location->update_exits_to_locations();

  if (location->query_coordinates())
    state["old_coords"][file] = location->query_coordinates();

  exits = location->query_dest_dir();
  for (j = 0; j < sizeof(exits); j += 2)
  {
    object dest;

    if (member_array(exits[j], grid) == -1)
      continue;

    if (state["in_set"][exits[j + 1]])
    {
      // links count in both directions, exits may be one-way
      state["links"][file] += ({ exits[j + 1] });
      state["links"][exits[j + 1]] += ({ file });
      continue;
    }

    dest = load_object(LOCATION_HANDLER)->load_location(exits[j + 1]);
    if (dest && dest->query_coordinates())
      state["anchored"][file] = 1;
  }
}

/**
 * Place the locations of a set from the exit graph. Without `verbose` only the
 * final coordinates of each location are printed; with it, every connection
 * and every exit checked along the way is too. With `recompute`, the
 * locations linked to a coordinated location outside the set are placed again
 * from it instead of keeping their coordinates.
 *
 * The set is given as file names, never objects: the walk spans several
 * executions and an idle location may be unloaded in between, so each step
 * loads the location it works on.
 *
 * @param location_files the location files to place
 * @param verbose print every connection and exit checked
 * @param recompute place again the locations anchored outside the set
 */
int do_guess_coordinates(string * location_files, varargs int verbose,
                         int recompute)
{
  mapping state;
  int i;

  if (!sizeof(location_files))
    return 1;

  state = ([
    "verbose":    verbose,
    "recompute":  recompute,
    "old_coords": ([ ]),
    "moved":      0,
    "phase":      0,
    "i":          0,
    "pending":    ({ }),
    "head":       0,
    "queued":     ([ ]),
    "done":       ([ ]),
    "in_set":     ([ ]),
    "file_names": ([ ]),
    "connected":  ([ ]),
    "links":      ([ ]),
    "anchored":   ([ ]),
    "to_clear":   ({ }),
  ]);

  state["files"] = location_files;
  for (i = 0; i < sizeof(location_files); i++)
  {
    state["in_set"][location_files[i]] = 1;
    state["links"][location_files[i]] = ({ });
  }

  // the recompute passes (scan, clear) run before the walk proper
  if (recompute)
    state["phase"] = -2;
  else
    state["old_coords"] = nil;

  continue_guess_coordinates(state);
  return 1;
}

// Queue a location for the walk, once. Files, not objects: the walk can span
// several executions, and an idle location may be unloaded in between.
private void _guess_enqueue(mapping state, object loc)
{
  string file;

  file = loc->query_file_name();
  if (state["queued"][file])
    return;
  state["queued"][file] = 1;
  state["pending"] += ({ file });
}

/**
 * One stretch of do_guess_coordinates, resumed from a call_out when the ticks
 * run low: a large area is placed over several executions instead of running
 * out of ticks halfway. Membership is kept in mappings, so the walk grows with
 * the number of locations and not with its square.
 *
 * @param state the walk so far, as do_guess_coordinates set it up
 */
void continue_guess_coordinates(mapping state)
{
  string * exits;
  object current;
  object area;
  string ret;
  int i, j, verbose;

  verbose = state["verbose"];

  // -2: scan the set for the recompute: old coordinates, grid links and
  // anchors outside the set
  while (state["phase"] == -2)
  {
    if (state["i"] >= sizeof(state["files"]))
    {
      state["to_clear"] = _anchored_files(state["files"], state["links"],
                                          state["anchored"]);
      state["phase"] = -1;
      state["i"] = 0;
      break;
    }
    if (_guess_out_of_ticks(state))
      return;

    _scan_for_recompute(state, state["files"][state["i"]++]);
  }

  // -1: forget the coordinates of the anchored groups
  while (state["phase"] == -1)
  {
    if (state["i"] >= sizeof(state["to_clear"]))
    {
      state["phase"] = 0;
      state["i"] = 0;
      break;
    }
    if (_guess_out_of_ticks(state))
      return;

    current = load_object(LOCATION_HANDLER)->
      load_location(state["to_clear"][state["i"]++]);
    if (current)
      current->clear_coordinates();
  }

  // 0: find locations in the list with coordinates as starting points,
  // and update every exit to the locations instead of the rooms
  while (state["phase"] == 0)
  {
    if (state["i"] >= sizeof(state["files"]))
    {
      state["phase"] = 1;
      state["i"] = 0;
      state["report"] = "\nCheck connections to different areas ...\n";
      break;
    }
    if (_guess_out_of_ticks(state))
      return;

    current = load_object(LOCATION_HANDLER)->
      load_location(state["files"][state["i"]++]);
    if (!current)
      continue;

    // if some exit destination is to a .c file whose location
    // already exists, we change the destination to the .o file
    current->update_exits_to_locations();
    state["file_names"][current->query_file_name()] = 1;

    if (current->query_coordinates())
      _guess_enqueue(state, current);
    // a location added to an area already on the map takes its place from a
    // neighbour that has one, whatever area that neighbour belongs to
    else if (current->guess_coordinates())
      _guess_enqueue(state, current);
  }

  // 1: after updating every exit, check locations connected to different areas
  while (state["phase"] == 1)
  {
    if (state["i"] >= sizeof(state["files"]))
    {
      state["phase"] = 2;
      break;
    }
    if (_guess_out_of_ticks(state))
      return;

    current = load_object(LOCATION_HANDLER)->
      load_location(state["files"][state["i"]++]);
    if (!current)
      continue;

    if (!state["area"])
      state["area"] = load_object(LOCATION_HANDLER)->
        query_area_from_location_file_name(current->query_file_name());
    area = state["area"];

    state["report"] += "  Checking " +
      get_path_file_name(current->query_file_name()) + "\n";

    exits = current->query_dest_dir();

    for (j = 0; j < sizeof(exits); j += 2)
    {
      object destination;
      string here;

      // a destination already known to be in the set is never another area
      if (state["file_names"][exits[j+1]])
        continue;

      destination = load_object(LOCATION_HANDLER)->load_location(exits[j+1]);

      // maybe this is not a location, but a room
      if (!destination)
        continue;

      // if any of our locations has an exit connecting with somewhere
      // outside our area
      if (current->query_area_name() == destination->query_area_name())
        continue;

      here = current->query_file_name();
      if (state["connected"][here])
        state["connected"][here] += ({ exits[j], exits[j+1] });
      else
        state["connected"][here] = ({ exits[j], exits[j+1] });

      if (area)
        area->add_connection(here, exits[j], exits[j+1]);

      // if we can guess the coordinates from outside the area,
      // add this location as one of the initial ones
      if (current->guess_coordinates())
        _guess_enqueue(state, current);
    }
  }

  if (state["phase"] == 2)
  {
    mapping connected;
    string * aux;

    // log the connections
    connected = state["connected"];
    aux = keys(connected);
    ret = state["report"];

    for (i = 0; i < sizeof(aux); i++)
    {
      ret += "  " + get_path_file_name(aux[i]) + ":\n";
      for (j = 0; j < sizeof(connected[aux[i]]); j += 2)
        ret += "    " + connected[aux[i]][j] + " -> " +
               get_path_file_name(connected[aux[i]][j+1]) + "\n";
    }

    if (verbose)
      write(ret);

    if (!sizeof(state["pending"]))
    {
      write("\n  No locations with coordinates found.\n");
      state["phase"] = 5;
      state["i"] = 0;
    }
    else
    {
      ret = "\nTry guessing missing coordinates ...\n";
      ret += "Initially we have " + sizeof(state["pending"]) +
             " locations to check coordinates:\n";

      for (i = 0; i < sizeof(state["pending"]); i++)
        ret += "   - " + state["pending"][i] + "\n";

      if (verbose)
        write(ret);

      state["phase"] = 3;
    }
  }

  // 3: walk the graph from the anchored locations, placing each neighbour
  while (state["phase"] == 3)
  {
    if (state["head"] >= sizeof(state["pending"]))
    {
      state["phase"] = 4;
      break;
    }
    if (_guess_out_of_ticks(state))
      return;

    current = load_object(LOCATION_HANDLER)->
      load_location(state["pending"][state["head"]++]);

    // already checked location
    if (!current || state["done"][current->query_file_name()])
      continue;

    ret = "\n  Yet to check " +
          (sizeof(state["pending"]) - state["head"] + 1) + ", already done " +
          map_sizeof(state["done"]) + "\n";
    ret += "  Checking " + get_path_file_name(current->query_file_name()) + "\n";

    exits = current->query_dest_dir();

    for (i = 0; i < sizeof(exits); i += 2)
    {
      object dest;

      // if it is not a valid exit for guessing coordinates
      if (member_array(exits[i], ({ DIR_NORTH, DIR_SOUTH, DIR_EAST, DIR_WEST,
                                  DIR_NORTHWEST, DIR_NORTHEAST, DIR_SOUTHWEST, DIR_SOUTHEAST,
                                  DIR_UP, DIR_DOWN })) == -1)
        continue;

      ret += "   - exit " + exits[i] + " to " + get_path_file_name(exits[i+1]);

      dest = current->query_dest_object(exits[i]);

      if (dest)
      {
        if (!dest->query_location())
        {
          ret += " (not a location)\n";
          continue;
        }

        if (dest->guess_coordinates())
          ret += " (%^GREEN%^found%^RESET%^)";

        // enqueue the destination for guessing coordinates, only with locations from
        // our original list, in other case we will remap the full game
        if (!state["in_set"][dest->query_file_name()])
        {
          ret += " (outside area)\n";
          continue;
        }

        if (!state["done"][dest->query_file_name()])
          _guess_enqueue(state, dest);
      }

      ret += "\n";
    }

    // location done
    state["done"][current->query_file_name()] = 1;
    if (verbose)
      write(ret);
  }

  // the quiet report: one line per location with the coordinates it ended with
  if (state["phase"] == 4)
  {
    if (!verbose || state["recompute"])
    {
      state["phase"] = 5;
      state["i"] = 0;
    }
    else
      return;
  }

  while (state["phase"] == 5)
  {
    if (state["i"] >= sizeof(state["files"]))
    {
      if (state["old_coords"])
        write("  " + state["moved"] + " location" +
              (state["moved"] == 1 ? "" : "s") + " moved.\n");
      return;
    }
    if (_guess_out_of_ticks(state))
      return;

    _print_coordinate_line(state, state["files"][state["i"]++]);
  }
}

// Whether the walk should stop here and go on in a call_out of its own: a
// margin of ticks is kept so the step in hand always finishes.
private int _guess_out_of_ticks(mapping state)
{
  int left;

  left = eval_cost();
  if (left < 0 || left > GUESS_TICK_MARGIN)
    return 0;

  call_out("continue_guess_coordinates", 0, state);
  return 1;
}

// Aggregate the legacy room's add_clone calls into a path -> count
// mapping. The source storage (room.c::room_clones) encodes each
// add_clone(path, count, [flag]) as `count` placeholders followed by an
// optional flag int and the path string at the end. After reset() the
// placeholders are replaced by cloned objects; this walk handles both
// pre- and post-reset shapes by scanning the array backwards.
static mapping _extract_original_add_clones(object room)
{
  mixed * raw;
  mapping ret;
  int i, count;
  string current_path;

  ret = ([ ]);

  if (!function_exists("query_room_clones", room)) return ret;
  raw = room->query_room_clones();
  if (!raw || !sizeof(raw)) return ret;

  current_path = nil;
  count = 0;

  for (i = sizeof(raw) - 1; i >= 0; i--)
  {
    if (stringp(raw[i]))
    {
      // commit the previous batch (if any)
      if (current_path && count > 0)
        ret[current_path] = (ret[current_path] ? ret[current_path] : 0) + count;
      current_path = raw[i];
      count = 0;
    }
    else if (intp(raw[i]) && raw[i] != 0)
    {
      // flag int — ignore for the count purpose
    }
    else
    {
      // nil (pre-reset placeholder) or cloned object (post-reset)
      count++;
    }
  }
  if (current_path && count > 0)
    ret[current_path] = (ret[current_path] ? ret[current_path] : 0) + count;

  return ret;
}

// Read the legacy room's add_item declarations back as an ordered
// list of ({ id_or_id_array, desc }) pairs. The source room funnels
// every add_item call into a singleton holder cloned from
// /lib/room/items/item.c, accumulating parallel arrays for shorts
// and longs (see lib/room/items/item.c::setup_item).
static mixed * _extract_original_items(object room)
{
  mapping room_items;
  object holder;
  string * shorts;
  string * longs;
  mixed * ret;
  int i;

  ret = ({ });

  if (!function_exists("query_items", room)) return ret;
  room_items = room->query_items();
  if (!room_items) return ret;

  holder = room_items["The object"];
  if (!holder) return ret;

  shorts = holder->query_shrt();
  longs = holder->query_lng();
  if (!shorts || !longs) return ret;

  // item.c::create() seeds shrt and lng with a leading empty
  // placeholder; skip pairs where both fields are empty.
  for (i = 0; i < sizeof(shorts) && i < sizeof(longs); i++)
  {
    if ((!shorts[i] || !strlen(shorts[i])) &&
        (!longs[i]  || !strlen(longs[i])))
      continue;
    ret += ({ ({ shorts[i], longs[i] }) });
  }

  return ret;
}

// Detect a sign posted in the legacy room and read its definition back
// as a sign-component autoload mapping, or nil when the room has none.
// A sign is a room-fixed item carrying a read message (created by the
// room's setup() through add_sign, /lib/room/sign.c). It is recognised
// by having a non-empty query_read_mess() -- living beings and ordinary
// contents do not. Only the first one is captured: a location holds a
// single sign component.
static mapping _extract_original_sign(object room)
{
  object * inv;
  int i;

  inv = all_inventory(room);
  if (!inv) return nil;

  for (i = 0; i < sizeof(inv); i++)
  {
    mixed * rm;

    if (!function_exists("query_read_mess", inv[i])) continue;
    rm = inv[i]->query_read_mess();
    if (!rm || !sizeof(rm)) continue;

    // rm[0] is ({ text, lang, size, frame_style }) -- see read_desc.c
    // and set_read_mess. The description comes from the stored long
    // (query_long), not the read hook.
    return ([
      "sign_long":  inv[i]->query_long(),
      "sign_text":  rm[0][READ_STR],
      "sign_name":  inv[i]->query_name(),
      "sign_short": inv[i]->query_short(),
      "sign_frame": rm[0][READ_FRAME],
      "sign_lang":  rm[0][READ_LANG],
    ]);
  }

  return nil;
}

// Whether a board name is <board> or <game>-<board>.
private int _board_named(string name, string board)
{
  return name == board ||
         (strlen(name) > strlen(board) + 1 &&
          name[strlen(name) - strlen(board) - 1 ..] == "-" + board);
}

// The pub component puts up the information board of its game on every load,
// so a pub's own information board is not carried as a board component.
// "playerinfo" is the older name of that same read-only board.
private int _is_pub_information_board(object room, object board)
{
  string name;

  if (!room->query_pub())
    return 0;

  name = board->query_board_name();
  return _board_named(name, INFORMATION_BOARD) || _board_named(name, "playerinfo");
}

// The name of the notice board standing in the room, if there is one, leaving
// out a pub's information board.
static string _extract_original_board(object room)
{
  object * inv;
  int i;

  inv = all_inventory(room);

  for (i = 0; inv && i < sizeof(inv); i++)
    if (inv[i]->query_board() && !_is_pub_information_board(room, inv[i]))
      return inv[i]->query_board_name();

  return nil;
}

// The fixed objects among a room's add_clone counts, as blueprint (no .c) ->
// how many. Only what says it is a fixture counts; anything else the room
// cloned is loose and stays behind.
private mapping _fixtures_from_clones(mapping clones)
{
  mapping fixtures;
  string * paths;
  int i;

  fixtures = ([ ]);
  paths = map_indices(clones);

  for (i = 0; i < sizeof(paths); i++)
  {
    object bp;

    bp = nil;
    catch(bp = load_object(paths[i]));
    if (bp && bp->query_fixture())
      fixtures[base_name(bp)] = clones[paths[i]];
  }

  return fixtures;
}

// What a reconversion carries over from the location that was live before it:
// whoever is standing there and whatever lies on the floor, and nothing the
// location builds itself (its components, doors, signs and fixtures). The old
// location is then destructed, so a file never has two live locations.
private void _replace_live_location(object old, object location)
{
  object * contents;
  int i;

  if (!old || !location || old == location)
    return;

  contents = all_inventory(old);
  for (i = 0; i < sizeof(contents); i++)
  {
    if (!contents[i] || contents[i]->is_component() ||
        contents[i]->query_fixture())
      continue;
    // a living, or something that can be picked up (get() is the flag that
    // forbids it)
    if (living(contents[i]) ||
        (function_exists("get", contents[i]) && !contents[i]->get()))
    {
      contents[i]->move(location);
      // an NPC's components hold on to the place it stood in (a guard is
      // registered on the old one's exit), so they are told about the new one
      if (function_exists("components_placed", contents[i]))
        contents[i]->components_placed();
    }
  }

  old->dest_me();
}

/**
 * Copies the room's place-rule properties (LOCATION_PLACE_PROPS) onto the
 * location. A listed property the room no longer sets is removed from the
 * location; any other property of the location is left alone.
 *
 * @param room the source room
 * @param location the location being built
 * @return a line for the conversion report, "" when nothing was copied
 */
private string _copy_place_properties(object room, object location)
{
  string * names, * copied;
  mixed value;
  int i;

  names = LOCATION_PLACE_PROPS;
  copied = ({ });

  for (i = 0; i < sizeof(names); i++)
  {
    // static properties only: a timed one on the room is not a rule of the place
    value = room->query_old_property(names[i]);
    if (!value)
      value = room->query_static_property(names[i]);

    if (value)
    {
      location->add_property(names[i], value);
      copied += ({ names[i] });
    }
    else
      location->remove_property(names[i]);
  }

  if (!sizeof(copied))
    return "";

  return "   Place properties: " + implode(copied, ", ") + ".\n";
}

object convert_room_to_location(object room)
{
  object location, area, old;
  string file_name, * exits, ret, board_name;
  string * inferred, * added, * suggested, * venture_kinds, * blueprints, * missing;
  string game;
  mapping exit_map, clones, npc_clones, fixtures;
  int i, c, k;

  if (!room)
    return nil;

  if (!room->query_room())
    return nil;

  if (room->query_location())
    return nil;

  // what file name would a location based on this room?
  file_name = load_object(LOCATION_HANDLER)->get_location_file_name_from_room(room);

  // the location may be live already, with people in it: a reload must not
  // leave it running beside the new one
  old = query_loaded_location(file_name);

  // new location object
  location = clone_object(BASE_LOCATION_OBJ);

  // will try to load the .o if it exists
  if (!location->restore_from_file_name(file_name))
  {
    location->set_file_name(file_name);
  }

  clones = _extract_original_add_clones(room);

  location->set_original_room_file_name(base_name(room) + ".c");
  location->set_original_short(room->query_short());
  location->set_original_long(room->query_long());
  // the room's own light (set_light), not query_light(): an outdoor room
  // scales that by the hour, and the location does so itself
  location->set_base_light(room->query_my_light());
  location->set_original_add_clones(clones);
  location->set_original_items(_extract_original_items(room));
  // what the room smells, sounds, tastes and feels like
  location->set_location_senses(room->query_senses());
  location->stamp_last_imported_at();

  // rules of the place the room sets (nocast, noskill...)
  ret = _copy_place_properties(room, location);

  if (sizeof(room->query_room_zones()))
    location->set_room_zones(room->query_room_zones());

  exit_map = room->query_exit_map();

  // write("Exits:\n" + to_string(exit_map) + "\n");

  location->set_exits_from_exit_map(exit_map);

  // a rope tied before a reload keeps its exit open: the exits were just
  // set again
  if (location->has_component(LOCATION_COMPONENT_ROPE))
    location->query_component_by_type(LOCATION_COMPONENT_ROPE)->placed();

  // add components to the location object. Keys use the mixin-namespaced
  // names defined in /lib/ventures/*.c::query_auto_load_attributes(). The
  // location's save_me will refresh the mapping from the live components
  // on every subsequent save (pull-on-save model).
  if (room->query_shop())
  {
    location->add_component(LOCATION_COMPONENT_SHOP, ([
      "shop_permanent_goods" : room->query_permanent_goods(),
      "shop_buys" : room->query_shop_buys(),
      "shop_refuses" : room->query_shop_refuses(),
      "attendable_only_sell" : room->query_only_sell(),
        ]));
    ret += "   Adding component shop.\n";
  }

  if (room->query_pub())
  {
    location->add_component(LOCATION_COMPONENT_PUB, ([
      "pub_menu_items" : room->query_menu_items(),
      "pub_menu_aliases" : room->query_menu_aliases(),
        ]));
    ret += "   Adding component pub.\n";
  }

  // seeded again on every reload, so a changed id or sign title reaches the location
  if (room->query_treasury())
  {
    location->add_component(LOCATION_COMPONENT_TREASURY, ([
      "treasury_id"    : room->query_treasury_id(),
      "treasury_title" : room->query_treasury_title(),
        ]));
    ret += "   Adding component treasury.\n";
  }

  // A notice board standing in the room becomes a board component, which
  // puts the same board back on every load.
  board_name = _extract_original_board(room);
  if (strlen(board_name))
  {
    location->add_component(LOCATION_COMPONENT_BOARD, ([ "board_name" : board_name ]));
    ret += "   Adding component board.\n";
  }

  if (room->query_post_office() &&
      !location->has_component(LOCATION_COMPONENT_POST_OFFICE))
  {
    location->add_component(LOCATION_COMPONENT_POST_OFFICE, ([ ]));
    ret += "   Adding component post office.\n";
  }

  // A vault room becomes a vault component, which puts its own sign up from
  // the vault help document on every load.
  if (room->query_vault_room() &&
      !location->has_component(LOCATION_COMPONENT_VAULT))
  {
    location->add_component(LOCATION_COMPONENT_VAULT, ([ ]));
    ret += "   Adding component vault.\n";
  }

  // A fines office room becomes a fines component, which puts its own sign up
  // from the fines help document on every load; the law the room names, if
  // any, is kept (otherwise the area's rules).
  if (room->query_fines_office() &&
      !location->has_component(LOCATION_COMPONENT_FINES))
  {
    mapping fines_attrs;

    fines_attrs = ([ ]);
    if (stringp(room->query_fines_law()))
      fines_attrs["fines_law"] = room->query_fines_law();

    location->add_component(LOCATION_COMPONENT_FINES, fines_attrs);
    ret += "   Adding component fines.\n";
  }

  // A jail cell room becomes a jail component: the same refusal of exits to
  // a prisoner and the same bribe command.
  if (room->query_jail_cell() &&
      !location->has_component(LOCATION_COMPONENT_JAIL))
  {
    location->add_component(LOCATION_COMPONENT_JAIL, ([ ]));
    ret += "   Adding component jail.\n";
  }

  // A room that answers query_acid_pool() with 1 becomes an acid component,
  // which burns whoever is in it.
  if (function_exists("query_acid_pool", room) && room->query_acid_pool() &&
      !location->has_component(LOCATION_COMPONENT_ACID))
  {
    location->add_component(LOCATION_COMPONENT_ACID, ([ ]));
    ret += "   Adding component acid.\n";
  }

  // A room that answers query_fire() with 1 becomes a permanent fire
  // component that cannot be doused: it burns whoever is in it.
  if (function_exists("query_fire", room) && room->query_fire() &&
      !location->has_component(LOCATION_COMPONENT_FIRE))
  {
    location->add_component(LOCATION_COMPONENT_FIRE, ([ ]));
    ret += "   Adding component fire.\n";
  }

  // A room that answers query_volcano() with 1 is a mountain of the volcano
  // kind: the mountain component is attached, or its kind set when it is
  // already there.
  if (function_exists("query_volcano", room) && room->query_volcano())
  {
    object mountain;

    if (!location->has_component(LOCATION_COMPONENT_MOUNTAIN))
    {
      location->add_component(LOCATION_COMPONENT_MOUNTAIN,
                              ([ "mountain_kind" : MOUNTAIN_KIND_VOLCANO ]));
      ret += "   Adding component mountain (volcano).\n";
    }
    else
    {
      mountain = location->query_component_by_type(LOCATION_COMPONENT_MOUNTAIN);
      if (mountain && mountain->query_kind() != MOUNTAIN_KIND_VOLCANO)
      {
        mountain->set_kind(MOUNTAIN_KIND_VOLCANO);
        ret += "   Setting mountain kind volcano.\n";
      }
    }
  }

  // A temple room becomes a temple component, given to the deity the room
  // names; it puts its own sign up from the temples help document on every
  // load.
  if (room->query_temple() &&
      !location->has_component(LOCATION_COMPONENT_TEMPLE))
  {
    location->add_component(LOCATION_COMPONENT_TEMPLE, ([
      "deity" : room->query_temple_deity(),
        ]));
    ret += "   Adding component temple.\n";
  }

  // A library room becomes a library component, with the books it declares.
  // On a reconversion the books the room declares now are added to the ones
  // the library already holds, so those deposited in it are kept.
  if (room->query_library() &&
      !location->has_component(LOCATION_COMPONENT_LIBRARY))
  {
    location->add_component(LOCATION_COMPONENT_LIBRARY, ([
      "library_books" : room->query_library_books(),
        ]));
    ret += "   Adding component library.\n";
  }
  else if (room->query_library())
  {
    string * declared;
    object library;

    declared = room->query_library_books();
    library = location->query_component_by_type(LOCATION_COMPONENT_LIBRARY);
    for (i = 0; library && i < sizeof(declared); i++)
      if (library->add_library_book(declared[i]))
        ret += "   Adding library book " + declared[i] + ".\n";
  }

  // The entrance of a guild's house and its main hall become their components,
  // with the guild they name.
  if (room->query_guild_entrance() &&
      !location->has_component(LOCATION_COMPONENT_GUILD_ENTRANCE))
  {
    location->add_component(LOCATION_COMPONENT_GUILD_ENTRANCE, ([
      "entrance_guild" : room->query_entrance_guild(),
        ]));
    ret += "   Adding component guild entrance.\n";
  }
  if (room->query_guild_room() &&
      !location->has_component(LOCATION_COMPONENT_GUILD_ROOM))
  {
    location->add_component(LOCATION_COMPONENT_GUILD_ROOM, ([
      "room_guild" : room->query_room_guild(),
      "guild_treasury" : room->query_guild_treasury(),
        ]));
    ret += "   Adding component guild room.\n";
  }
  // a reload keeps the hall's state, but takes the treasury the room names now
  else if (room->query_guild_room() && strlen(room->query_guild_treasury()))
    location->query_component_by_type(LOCATION_COMPONENT_GUILD_ROOM)->
      set_guild_treasury(room->query_guild_treasury());

  // The place where a job is taught and the main hall of its house become
  // their components, with the job.
  if (room->query_job_entrance() &&
      !location->has_component(LOCATION_COMPONENT_JOB_ENTRANCE))
  {
    location->add_component(LOCATION_COMPONENT_JOB_ENTRANCE, ([
      "entrance_job" : room->query_entrance_job(),
      "entrance_citizenships" : room->query_entrance_citizenships(),
      "entrance_races" : room->query_entrance_races(),
        ]));
    ret += "   Adding component job entrance.\n";
  }
  // An entrance already converted takes the job, citizenships and races the
  // room declares now, so a reconversion picks up their changes.
  else if (room->query_job_entrance())
  {
    object entrance;

    entrance = location->query_component_by_type(LOCATION_COMPONENT_JOB_ENTRANCE);
    if (entrance)
    {
      entrance->set_entrance_job(room->query_entrance_job());
      entrance->set_entrance_citizenships(room->query_entrance_citizenships());
      entrance->set_entrance_races(room->query_entrance_races());
      ret += "   Refreshing component job entrance.\n";
    }
  }
  if (room->query_job_room() &&
      !location->has_component(LOCATION_COMPONENT_JOB_ROOM))
  {
    location->add_component(LOCATION_COMPONENT_JOB_ROOM, ([
      "room_job" : room->query_room_job(),
        ]));
    ret += "   Adding component job room.\n";
  }

  // A room built on /lib/outside.c is open-air: attach the outside component
  // so the location gets weather / day-night / darkness behaviour (the
  // component drives those through the weather handler). Interiors built on
  // plain /lib/room.c answer nil to query_outside and get nothing. The else
  // branch strips a stale outside component if a room was flipped back to an
  // interior base, so a reconversion always matches the room's current base.
  if (room->query_outside())
  {
    if (!location->has_component(LOCATION_COMPONENT_OUTSIDE))
    {
      location->add_component(LOCATION_COMPONENT_OUTSIDE, ([ ]));
      ret += "   Adding component outside.\n";
    }
  }
  else if (location->has_component(LOCATION_COMPONENT_OUTSIDE))
  {
    location->remove_component(LOCATION_COMPONENT_OUTSIDE);
    ret += "   Removing outside component (room is not open-air).\n";
  }

  // A room built on /lib/underground.c is below the surface: attach the
  // underground component with the kind the room declares, and strip a stale
  // one from a room that no longer is, as with outside above.
  if (room->query_underground())
  {
    if (!location->has_component(LOCATION_COMPONENT_UNDERGROUND))
    {
      location->add_component(LOCATION_COMPONENT_UNDERGROUND,
                              ([ "kind": room->query_underground_kind() ]));
      ret += "   Adding component underground.\n";
    }
  }
  else if (location->has_component(LOCATION_COMPONENT_UNDERGROUND))
  {
    location->remove_component(LOCATION_COMPONENT_UNDERGROUND);
    ret += "   Removing underground component (room is not below the surface).\n";
  }

  // A room built on /lib/water.c is swum, not walked: the water component
  // takes its settings, and a reconversion always matches the room's current
  // ones. A room built on /lib/coast.c becomes a coast component of its kind;
  // a coast a builder attached by hand to a plain room is left alone.
  if (room->query_water_environment() && !room->query_bridge())
  {
    if (location->has_component(LOCATION_COMPONENT_WATER))
      location->remove_component(LOCATION_COMPONENT_WATER);
    location->add_component(LOCATION_COMPONENT_WATER,
                            room->query_water_settings());
    ret += "   Adding component water.\n";
  }
  else if (location->has_component(LOCATION_COMPONENT_WATER))
  {
    location->remove_component(LOCATION_COMPONENT_WATER);
    ret += "   Removing water component (room is not water).\n";
  }

  // A bridge cell is water too, but its one component carries both the water
  // settings and the bridge's.
  if (room->query_bridge())
  {
    if (location->has_component(LOCATION_COMPONENT_BRIDGE))
      location->remove_component(LOCATION_COMPONENT_BRIDGE);
    location->add_component(LOCATION_COMPONENT_BRIDGE,
                            room->query_bridge_settings());
    ret += "   Adding component bridge.\n";
  }
  else if (location->has_component(LOCATION_COMPONENT_BRIDGE))
  {
    location->remove_component(LOCATION_COMPONENT_BRIDGE);
    ret += "   Removing bridge component (room is not a bridge).\n";
  }

  if (room->query_coast())
  {
    if (location->has_component(LOCATION_COMPONENT_COAST))
      location->remove_component(LOCATION_COMPONENT_COAST);
    location->add_component(LOCATION_COMPONENT_COAST,
                            ([ "kind": room->query_coast_kind() ]));
    ret += "   Adding component coast.\n";
  }

  // Entry triggers the room declares (add_entry_trigger) become a trigger
  // component; the room's list is the source, so a reload replaces it.
  if (sizeof(room->query_entry_triggers()))
  {
    if (location->has_component(LOCATION_COMPONENT_TRIGGER))
      location->remove_component(LOCATION_COMPONENT_TRIGGER);
    location->add_component(LOCATION_COMPONENT_TRIGGER,
                            ([ "trigger_list": room->query_entry_triggers() ]));
    ret += "   Adding component trigger.\n";
  }
  else if (location->has_component(LOCATION_COMPONENT_TRIGGER))
  {
    location->remove_component(LOCATION_COMPONENT_TRIGGER);
    ret += "   Removing trigger component (the room declares none).\n";
  }

  if (room->query_property(MAZE_PROP))
  {
    location->add_component(LOCATION_COMPONENT_MAZE, ([ ]));
    ret += "   Adding component maze.\n";
  }

  // A room that answers query_crossing() leads astray whoever leaves it
  // without keeping their bearings; query_crossing_races() lists the races
  // that always find their way
  if (function_exists("query_crossing", room) && room->query_crossing())
  {
    string * free_races;

    free_races = function_exists("query_crossing_races", room) ?
                 room->query_crossing_races() : ({ });
    if (location->has_component(LOCATION_COMPONENT_CROSSING))
      location->remove_component(LOCATION_COMPONENT_CROSSING);
    location->add_component(LOCATION_COMPONENT_CROSSING,
                            ([ "free_races": free_races ]));
    ret += "   Adding component crossing.\n";
  }

  // A sign posted in the room (add_sign) becomes a sign component on the
  // location, which re-materialises the read-able item on every load.
  // Ventures (pub, shop), post offices, treasuries, vaults, fines offices, temples,
  // libraries and the entrances and halls of guilds create and manage their own sign (the
  // menu, the price board, the mail instructions, the treasury verbs, the vault help, the
  // fines help, the temples help, the guild's or job's information)
  // through their component, and that item also carries a read message -- so
  // skip auto-detection here for them, or the sign would be duplicated (its
  // own copy plus a captured sign-component copy).
  if (!room->query_pub() && !room->query_shop() && !room->query_post_office() &&
      !room->query_treasury() &&
      !room->query_vault_room() && !room->query_library() &&
      !room->query_fines_office() && !room->query_temple() &&
      !room->query_guild_entrance() && !room->query_guild_room() &&
      !room->query_job_entrance() && !room->query_job_room())
  {
    mapping sign;

    sign = _extract_original_sign(room);
    if (sign)
    {
      location->add_component(LOCATION_COMPONENT_SIGN, sign);
      ret += "   Adding component sign.\n";
    }
  }
  else
  {
    // Drop any sign component a prior conversion mistakenly captured from the
    // place's own sign, and the sign it put up, so it stops duplicating.
    if (location->has_component(LOCATION_COMPONENT_SIGN))
    {
      location->query_component_by_type(LOCATION_COMPONENT_SIGN)->take_down();
      location->remove_component(LOCATION_COMPONENT_SIGN);
      ret += "   Removing stray sign component (the place manages its own).\n";
    }
  }

  // Props from the room's add_items named like a catalogue prop: the room
  // declares the thing, so it becomes a prop. Each type is given once per
  // location: one removed by hand stays removed on a later conversion, and
  // one already there (added by hand) is never duplicated.
  inferred = handler("props")->infer_types_from_items(
               location->query_original_items());
  added = ({ });
  for (k = 0; k < sizeof(inferred); k++)
  {
    object comp;

    if (member_array(inferred[k], location->query_inferred_props()) != -1)
      continue;
    location->add_inferred_prop(inferred[k]);

    if (!location->has_component(LOCATION_COMPONENT_PROPS))
      location->add_component(LOCATION_COMPONENT_PROPS,
                              ([ "props_instances": ({ }) ]));
    comp = location->query_component_by_type(LOCATION_COMPONENT_PROPS);
    if (comp && !sizeof(comp->query_instances_by_type(inferred[k])))
    {
      comp->add_prop_instance(inferred[k], inferred[k] + "_1", ([ ]));
      added += ({ inferred[k] });
    }
  }
  if (sizeof(added))
    ret += "   Inferred props: " + implode(added, ", ") + ".\n";

  // What the description mentions is only suggested: prose names things in
  // passing, and a prop hides the room's long
  suggested = handler("props")->infer_types_from_text(
                location->query_original_long()) - inferred;
  if (location->has_component(LOCATION_COMPONENT_PROPS))
    for (k = 0; k < sizeof(suggested); k++)
      if (sizeof(location->query_component_by_type(LOCATION_COMPONENT_PROPS)
                   ->query_instances_by_type(suggested[k])))
        suggested[k] = nil;
  suggested -= ({ nil });
  if (sizeof(suggested))
    ret += "   Possible props (from the description): " +
           implode(suggested, ", ") + ".\n";

  // A venture component (pub, shop) makes this location a point of interest
  // of the matching kind, so the vacancy system and the world map can find
  // it. Only ventures are inferred here; the other POI kinds (town entrance,
  // square, crossroads, shrine) are declared by hand with the admin commands (pois).
  // A location holds at most one POI, so stop at the first venture found.
  area = location->query_area();
  venture_kinds = POI_VENTURE_KINDS;
  for (i = 0; area && i < sizeof(venture_kinds); i++)
    if (location->has_component(venture_kinds[i]))
    {
      area->add_poi(location->query_file_name(), venture_kinds[i],
                    room->query_short());
      ret += "   Adding POI " + venture_kinds[i] + ".\n";
      break;
    }

  // The room's fixed objects (a tree to climb, a stone to move) become the
  // location's own: it clones them again on every load.
  fixtures = _fixtures_from_clones(clones);
  location->set_fixtures(fixtures);
  location->restore_fixtures();

  if (map_sizeof(fixtures))
    ret += "   Fixtures: " + implode(map_indices(fixtures), ", ") + ".\n";

  write(ret);

  location->save_me();

  // Seed the area's NPC population from the room's add_clone data. We have the
  // room and the new location here, so read the room's blueprints directly (a
  // location's _original_add_clones is only a backup snapshot). add_clone is
  // also used for items (trees, props): keep only the living blueprints, since
  // items are not part of the NPC census. What is recorded is this location's
  // contribution, keyed by template id -- the area sums it into a per-type cap.
  game = game_from_path(location->query_file_name());

  // The templates themselves are written by hand: what the people of a place
  // read like is not something a conversion can work out. A type with none is
  // named here so whoever is converting knows what is left to write; until it
  // is written, that type spawns nobody.
  npc_clones = ([ ]);
  missing = ({ });
  blueprints = map_indices(clones);
  for (c = 0; c < sizeof(blueprints); c++)
  {
    object bp;
    string id;

    bp = nil;
    catch(bp = load_object(blueprints[c]));
    if (bp && bp->query_monster())
    {
      id = BESTIARY_HANDLER->template_id(game, blueprints[c]);
      npc_clones[id] = clones[blueprints[c]];
      if (!BESTIARY_HANDLER->has_template(game, id) &&
          member_array(id, missing) < 0)
        missing += ({ id });
    }
  }

  if (sizeof(missing))
    write("   No template yet: " + implode(missing, ", ") + ".\n");

  area = location->query_area();
  if (area)
    area->set_location_original_sources(location->query_file_name(), npc_clones);

  _replace_live_location(old, location);

  return location;
}

// How many rooms a single convert tick processes. Each room's blueprint
// load runs its reset(), which can clone NPCs — heavy enough that doing
// the whole directory in one execution blows the driver's per-call tick
// budget ("Out of ticks") and silently drops the rooms after the point of
// exhaustion. Converting a handful per tick keeps every step well inside
// the budget; call_out gives each tick a fresh one.
#define CONVERT_CHUNK 4

// Source `.c` path of the room a location `.o` was converted from, or nil for
// a path that is not a location save file.
string query_room_source(string ofile)
{
  string game, rest;

  if (!ofile || !strlen(ofile))
    return nil;
  if (sscanf(ofile, "/save/games/%s/locations/areas/%s.o", game, rest) == 2)
    return "/games/" + game + "/areas/" + rest + ".c";
  // an exit that still points at a source .c (destination not yet converted)
  if (ofile[strlen(ofile) - 2 ..] == ".c")
    return ofile;
  return nil;
}

/**
 * Note the source `.c` of every room that `location` points at: candidates for
 * the neighbour border-room pass. Called while the location is alive, one
 * location at a time, so the batch never keeps location objects between ticks
 * (the location cleaner may unload an idle one meanwhile).
 *
 * @param location a location just converted
 * @param candidates mapping filled with source path -> 1
 */
private void _note_neighbour_sources(object location, mapping candidates)
{
  string * dd;
  int j;

  dd = location->query_dest_dir();
  if (!arrayp(dd))
    return;

  // query_dest_dir returns ({ dir, dest, dir, dest, ... })
  for (j = 1; j < sizeof(dd); j += 2)
  {
    string src;

    src = query_room_source(dd[j]);
    if (src)
      candidates[src] = 1;
  }
}

// Border rooms of OTHER areas that the just-converted locations point at: the
// source `.c` of every exit destination whose source is not itself in the
// converted batch. Reconverting these rebuilds the return exits that a
// preceding `clean` trimmed from the neighbours, so a clean + reconvert no
// longer leaves the neighbours one-way. `candidates` comes from
// _note_neighbour_sources.
private string * _neighbour_sources(mapping candidates, string * converted)
{
  mapping in_batch;
  string * out, * sources;
  int i;

  in_batch = ([ ]);
  for (i = 0; i < sizeof(converted); i++)
    in_batch[converted[i]] = 1;

  out = ({ });
  sources = keys(candidates);
  for (i = 0; i < sizeof(sources); i++)
  {
    if (in_batch[sources[i]])                  // internal to this batch
      continue;
    if (file_size(sources[i]) < 0)             // source must still exist
      continue;
    out += ({ sources[i] });
  }

  return out;
}

// An area saves only every few location changes during a batch, so the batch
// writes whatever its areas still hold when it ends.
private void _save_dirty_areas()
{
  object * areas;
  int i;

  areas = map_values((mapping)load_object(AREA_HANDLER)->query_loaded_areas()) -
          ({ nil });
  for (i = 0; i < sizeof(areas); i++)
    catch(areas[i]->save_if_dirty());
}

// One tick of a batch conversion: convert up to CONVERT_CHUNK files, then
// schedule the next tick. Public because the call_out dispatcher reaches
// it through call_other. `location_files` accumulates the file of every
// converted location across ticks so the final coordinate-inference pass sees
// the whole set; files and not objects, since an idle location may be
// unloaded between ticks. `neighbour_seen` accumulates, for the same reason,
// the source rooms the converted locations lead to.
// `restore` (1 for a user-initiated convert, 0 for the neighbour pass) drives
// the auto-restore of neighbouring areas' border rooms once the batch ends.
void convert_step(string * files, int idx, int reload, object initiator,
                  string * location_files, int restore, varargs int verbose,
                  mapping neighbour_seen)
{
  int end, i;

  if (!neighbour_seen)
    neighbour_seen = ([ ]);

  if (idx >= sizeof(files))
  {
    _save_dirty_areas();

    if (initiator)
      tell_object(initiator, "Conversion finished: " + sizeof(location_files) +
                  " location" + (sizeof(location_files) == 1 ? "" : "s") +
                  " converted.\n");
    // coordinate inference over the whole set, on its own tick for a fresh
    // budget (it walks the connectivity graph and honours existing anchors).
    // A reload places the set again from its outside anchors; the neighbour
    // pass (restore == 0) never does, those locations are not being reworked.
    if (sizeof(location_files))
      call_out("do_guess_coordinates", 0, location_files, verbose,
               reload && restore);

    // auto-restore: reconvert the neighbouring areas' border rooms so the
    // return exits a preceding clean trimmed come back. `restore == 0` on the
    // neighbour pass itself, so it never recurses back into this area.
    if (restore && sizeof(location_files))
    {
      string * neighbours;
      neighbours = _neighbour_sources(neighbour_seen, files);
      if (sizeof(neighbours))
      {
        if (initiator && verbose)
          tell_object(initiator, "Restoring " + sizeof(neighbours) +
                      " neighbour border room" +
                      (sizeof(neighbours) == 1 ? "" : "s") + " ...\n");
        call_out("convert_step", 0, neighbours, 0, 1, initiator, ({ }), 0,
                 verbose);
      }
    }
    return;
  }

  end = idx + CONVERT_CHUNK;
  if (end > sizeof(files))
    end = sizeof(files);

  for (i = idx; i < end; i++)
  {
    object room, location;
    mixed err;

    // reload: destruct existing blueprint so load_object recompiles from
    // disk. Caller (room2loc reload) has accepted the risk of nuking any
    // player still standing in the room.
    if (reload)
    {
      room = find_object(files[i]);
      if (room)
        destruct_object(room);
    }

    // a single bad room (compile / reset error) must not abort the batch;
    // catch it, report it, and carry on with the rest of the directory.
    err = catch(room = load_object(files[i]));
    if (err || !room)
    {
      if (initiator)
        tell_object(initiator, "  load error " + files[i] +
                    (err ? ": " + err : "") + "\n");
      continue;
    }

    location = nil;
    err = catch(location = convert_room_to_location(room));
    if (err)
    {
      if (initiator)
        tell_object(initiator, "  convert error " + files[i] + ": " + err +
                    "\n");
      continue;
    }
    if (!location)
      continue;

    location_files += ({ location->query_file_name() });
    _note_neighbour_sources(location, neighbour_seen);

    // the quiet report prints each location once, with its final coordinates,
    // when the inference pass ends
    if (initiator && verbose)
      tell_object(initiator, "  " + base_name(room) + " -> " +
                  (location->query_coordinates() ?
                     "(" + location->query_coordinates()[0] + "," +
                     location->query_coordinates()[1] + "," +
                     location->query_coordinates()[2] + ")" : "no coords") +
                  "\n");
  }

  call_out("convert_step", 0, files, end, reload, initiator, location_files,
           restore, verbose, neighbour_seen);
}

// Convert a batch of room files to locations, chunked across ticks so a
// whole directory converts reliably without hitting the driver's tick
// budget. Progress and errors are reported to the initiating player as the
// background run proceeds; a coordinate-inference pass runs once the whole
// batch is done. The report is short by default (what changed, warnings and
// errors, one line per location); `verbose` prints the full step-by-step one.
int batch_convert(string * files, varargs int reload, int verbose)
{
  object initiator;

  if (!sizeof(files))
  {
    write("No files to convert.\n");
    return 1;
  }

  initiator = this_player();
  if (verbose)
    write("Converting " + sizeof(files) + " file" +
          (sizeof(files) == 1 ? "" : "s") + " to locations" +
          (reload ? " (reload mode)" : "") + " in the background ...\n");

  call_out("convert_step", 0, files, 0, reload, initiator, ({ }), 1, verbose);
  return 1;
}


/**
 * Resolve a clean scope into its save-tree directory and the matching
 * source-tree prefix. The save-tree directory mirrors the source tree
 * one-for-one (see `get_location_file_name_from_room`), so wherever a
 * location's `.c` used to live in `/games/<game>/areas/<rest>/`, its
 * `.o` is at `/save/games/<game>/locations/areas/<rest>/`.
 *
 * Accepts either form on input. Returns ({ save_dir, source_prefix })
 * or ({ "", "" }) if the input does not look like an area path.
 */
string * resolve_clean_scope(string scope)
{
  string game, rest;

  if (!scope || !strlen(scope))
    return ({ "", "" });

  if (scope[strlen(scope) - 1] == '/')
    scope = scope[0..strlen(scope) - 2];

  if (sscanf(scope, "/save/games/%s/locations/areas/%s", game, rest) == 2)
    return ({ scope,
              "/games/" + game + "/areas/" + rest });

  if (sscanf(scope, "/games/%s/areas/%s", game, rest) == 2)
    return ({ "/save/games/" + game + "/locations/areas/" + rest,
              scope });

  return ({ "", "" });
}

/**
 * List the location `.o` files in `<save_dir>` that are real orphans:
 * conversion-derived locations whose source `.c` no longer exists.
 *
 * A location is in scope when `_original_room_file_name` starts with
 * `source_prefix + "/"` (it was converted from a `.c` inside the scope
 * directory) AND that source no longer exists on disk. Programmatically
 * created locations (clones saved at runtime, no source `.c`) are left
 * alone — their `_original_room_file_name` is empty.
 *
 * The walk is scoped to the single directory mirroring the source — we
 * never look elsewhere.
 */
/**
 * Whether the saved location `file` belongs in a clean of the scope: its
 * source `.c` lies under `source_prefix` and, unless `all`, no longer exists.
 * The source name is read from the save file itself: loading a location
 * populates it, which is far too heavy for a scan of a whole folder.
 *
 * @param file the location `.o` to examine
 * @param source_prefix the source directory of the scope
 * @param all every in-scope location, not only the orphans
 * @return 1 when the location is to be removed
 */
private int _is_scope_orphan(string file, string source_prefix, int all)
{
  string text, orig;
  object loc;
  int was_loaded;

  orig = nil;
  text = read_file(file, 0, 8192);
  if (text)
    sscanf(text, "%*s_original_room_file_name \"%s\"", orig);
  if (!orig)
  {
    // not within the head of the save: ask the location
    was_loaded = is_location_loaded(file);
    loc = load_location(file);
    if (!loc)
      return 0;
    orig = loc->query_original_room_file_name();
    release_location(loc, was_loaded);
  }

  // programmatic locations (no source .c): never touch
  if (!orig || !strlen(orig))
    return 0;

  // only consider locations whose source belongs to this scope
  if (!starts_with(orig, source_prefix + "/"))
    return 0;

  // `all`: every in-scope location; otherwise only real orphans whose
  // source .c no longer exists on disk
  return all || file_size(orig) < 0;
}

// List the locations in scope to be removed. By default only orphans --
// locations whose source .c is gone. With `all`, every location whose
// source belongs to the scope, so the scope can be wiped and rebuilt
// from a fresh room2loc conversion.
private string * _list_scope_orphans(string save_dir, string source_prefix,
                                     varargs int all)
{
  string * files;
  string * orphans;
  int i;

  files = get_files(save_dir + "/*.o");
  files -= ({ save_dir + "/area.o" });

  orphans = ({ });

  for (i = 0; i < sizeof(files); i++)
    if (_is_scope_orphan(files[i], source_prefix, all))
      orphans += ({ files[i] });

  return orphans;
}

private mapping _find_inbound_exits(mapping orphan_set);

/**
 * Preview the impact of cleaning `scope`. `scope` is a source-tree
 * path (e.g. `/games/<game>/areas/<area>/rooms`) or the matching
 * save-tree path. Only the corresponding save directory is consulted
 * for orphan discovery; each `.o` there is checked against the source
 * prefix via `_original_room_file_name`.
 *
 * Inbound-exit discovery is bounded to the destinations the orphans
 * themselves point at (see `_find_inbound_exits`), so this never
 * walks the rest of the world even when there are many locations.
 *
 * Returns ({ string * orphans, mapping adjacent_trim }).
 *   orphans       — `.o` paths inside the scope that match.
 *   adjacent_trim — destinations-with-exits-back into the orphan set.
 */
mixed * clean_preview(string scope, varargs int all)
{
  string * resolved;
  string save_dir, source_prefix;
  string * orphans;
  mapping orphan_set;
  mapping adjacent_trim;
  int i;

  resolved = resolve_clean_scope(scope);
  save_dir = resolved[0];
  source_prefix = resolved[1];

  if (!strlen(save_dir))
    return ({ ({ }), ([ ]) });

  orphans = _list_scope_orphans(save_dir, source_prefix, all);

  adjacent_trim = ([ ]);

  if (sizeof(orphans))
  {
    orphan_set = ([ ]);
    for (i = 0; i < sizeof(orphans); i++)
      orphan_set[orphans[i]] = 1;

    adjacent_trim = _find_inbound_exits(orphan_set);
  }

  return ({ orphans, adjacent_trim });
}

/**
 * Discover the locations whose exits would point at a deleted orphan
 * once the cleanup runs. The orphans themselves know their outgoing
 * exits; the unique destinations of those exits are exactly the
 * locations we need to inspect, plus loading each destination once
 * gives us its own exit list to look for the inbound back-pointer.
 *
 * This is bounded by `sum(outgoing_exits_per_orphan)` destinations to
 * load — never the whole world. The two assumptions are: (1) the save
 * tree mirrors the source tree (so an orphan's destinations live where
 * its exit string says they live); (2) the world's exit graph is at
 * least mostly reciprocal (if A->B exists, B->A usually does too — the
 * standard MUD convention). Non-reciprocal exits FROM an external
 * location to an orphan that the orphan does not know about are not
 * trimmed; that is the explicit cost of not scanning the world.
 *
 * Returns a mapping ([ adjacent_path : ({ "dir1", "dir2", ... }) ])
 * of exits to drop on each affected location.
 */
private mapping _find_inbound_exits(mapping orphan_set)
{
  string * orphans;
  mapping affected;
  mapping result;
  string * affected_keys;
  int i;

  orphans = map_indices(orphan_set);
  affected = ([ ]);

  // step 1: collect unique non-orphan destinations of orphan exits
  for (i = 0; i < sizeof(orphans); i++)
  {
    object orphan;
    mixed * exits;
    int e, was_loaded;

    was_loaded = is_location_loaded(orphans[i]);
    orphan = load_location(orphans[i]);
    if (!orphan)
      continue;

    exits = orphan->query_dest_dir();
    release_location(orphan, was_loaded);

    for (e = 0; e < sizeof(exits); e += 2)
    {
      if (orphan_set[exits[e + 1]])
        continue;
      affected[exits[e + 1]] = 1;
    }
  }

  // step 2: load each affected destination and look for exits back
  // into the orphan set
  result = ([ ]);
  affected_keys = map_indices(affected);

  for (i = 0; i < sizeof(affected_keys); i++)
  {
    object loc;
    mixed * exits;
    string * to_drop;
    int e, was_loaded;

    was_loaded = is_location_loaded(affected_keys[i]);
    loc = load_location(affected_keys[i]);
    if (!loc)
      continue;

    exits = loc->query_dest_dir();
    release_location(loc, was_loaded);
    to_drop = ({ });

    for (e = 0; e < sizeof(exits); e += 2)
    {
      if (orphan_set[exits[e + 1]])
        to_drop += ({ exits[e] });
    }

    if (sizeof(to_drop))
      result[affected_keys[i]] = to_drop;
  }

  return result;
}

// How many locations a single scan/trim tick loads. These ticks load a
// location and read its exits (lighter than a full conversion, heavier than
// nothing), so keep the chunk modest.
#define CLEAN_SCAN_CHUNK 8

// How many save files a listing tick examines; reading a file head is cheap.
#define CLEAN_LIST_CHUNK 100

/**
 * Execute the cleanup for `scope`. Fully chunked across ticks — a whole
 * area's worth of orphans blows the driver's tick budget in one execution
 * (both the inbound-exit scan and the removal). Four background phases,
 * each threading its accumulators through the call_out args (the folder is
 * first listed in chunks by `_clean_list_orphans`, which reads the source name
 * of each save file without loading it):
 *  1. `_clean_scan_orphans` — collect the orphans' external exit destinations.
 *  2. `_clean_scan_affected` — of those, the ones with an exit back into the
 *     orphan set (the exits to trim).
 *  3. `_clean_trim` — trim those inbound exits, counting adjacents/exits.
 *  4. `clean_step` — remove the orphans and prune emptied areas.
 * A summary is reported to the initiator when phase 4 finishes.
 *
 * Returns ({ 0, 0, 0 }) immediately (the counts are only known at the end and
 * arrive in the messages).
 */
mixed * clean_apply(string scope, varargs int all, int preview)
{
  string * resolved;
  string save_dir, source_prefix;
  string * files;

  resolved = resolve_clean_scope(scope);
  save_dir = resolved[0];
  source_prefix = resolved[1];

  if (!strlen(save_dir))
    return ({ 0, 0, 0 });

  files = get_files(save_dir + "/*.o");
  files -= ({ save_dir + "/area.o" });

  call_out("_clean_list_orphans", 0, save_dir, source_prefix, all, files, 0,
           ({ }), this_player(), preview);

  return ({ 0, 0, 0 });
}

// Listing tick: examine a slice of the folder's save files, then schedule the
// next; at the end start the removal phases. `preview` runs the same scans and
// only reports what the removal would do. Public: reached via the call_out
// dispatcher.
void _clean_list_orphans(string save_dir, string source_prefix, int all,
                         string * files, int idx, string * orphans,
                         object initiator, varargs int preview)
{
  mapping orphan_set;
  int end, i;

  if (idx < sizeof(files))
  {
    end = idx + CLEAN_LIST_CHUNK;
    if (end > sizeof(files))
      end = sizeof(files);

    for (i = idx; i < end; i++)
      if (_is_scope_orphan(files[i], source_prefix, all))
        orphans += ({ files[i] });

    call_out("_clean_list_orphans", 0, save_dir, source_prefix, all, files,
             end, orphans, initiator, preview);
    return;
  }

  if (!sizeof(orphans))
  {
    if (initiator)
      tell_object(initiator, "Nothing to clean under " + save_dir + ".\n");
    return;
  }

  orphan_set = ([ ]);
  for (i = 0; i < sizeof(orphans); i++)
    orphan_set[orphans[i]] = 1;

  if (initiator)
    tell_object(initiator, (preview ? "Checking " : "Cleaning ") +
                sizeof(orphans) + " location" +
                (sizeof(orphans) == 1 ? "" : "s") + " in the background ...\n");

  call_out("_clean_scan_orphans", 0, orphans, orphan_set, 0, ([ ]), initiator,
           preview);
}

// Phase 1 tick: load a slice of orphans and collect the non-orphan
// destinations of their exits (the only locations that might hold an exit
// back into the orphan set). Public: reached via the call_out dispatcher.
void _clean_scan_orphans(string * orphans, mapping orphan_set, int idx,
                         mapping affected, object initiator,
                         varargs int preview)
{
  int end, i;

  if (idx >= sizeof(orphans))
  {
    call_out("_clean_scan_affected", 0, orphans, orphan_set,
             map_indices(affected), 0, ([ ]), initiator, preview);
    return;
  }

  end = idx + CLEAN_SCAN_CHUNK;
  if (end > sizeof(orphans))
    end = sizeof(orphans);

  for (i = idx; i < end; i++)
  {
    object orphan;
    mixed * exits;
    int e, was_loaded;

    was_loaded = is_location_loaded(orphans[i]);
    orphan = load_location(orphans[i]);
    if (!orphan)
      continue;

    exits = orphan->query_dest_dir();
    release_location(orphan, was_loaded);
    for (e = 0; e < sizeof(exits); e += 2)
    {
      if (orphan_set[exits[e + 1]])
        continue;
      affected[exits[e + 1]] = 1;
    }
  }

  call_out("_clean_scan_orphans", 0, orphans, orphan_set, end, affected,
           initiator, preview);
}

// Phase 2 tick: load a slice of the affected destinations and record the
// exits that point back into the orphan set (to be trimmed).
void _clean_scan_affected(string * orphans, mapping orphan_set,
                          string * affected_keys, int idx, mapping trim,
                          object initiator, varargs int preview)
{
  int end, i, exits;
  string * trim_keys;

  if (idx >= sizeof(affected_keys))
  {
    // a preview stops here and reports what the removal would take
    if (preview)
    {
      trim_keys = map_indices(trim);
      for (i = 0; i < sizeof(trim_keys); i++)
        exits += sizeof(trim[trim_keys[i]]);
      if (initiator)
        tell_object(initiator, "Clean preview: " + sizeof(orphans) +
                    " location" + (sizeof(orphans) == 1 ? "" : "s") +
                    " to delete, " + sizeof(trim_keys) + " adjacent location" +
                    (sizeof(trim_keys) == 1 ? "" : "s") + " with exits to " +
                    "trim (" + exits + " exit" + (exits == 1 ? "" : "s") +
                    "). Run it again with 'apply' to execute.\n");
      return;
    }

    call_out("_clean_trim", 0, orphans, map_indices(trim), trim, 0, 0, 0,
             initiator);
    return;
  }

  end = idx + CLEAN_SCAN_CHUNK;
  if (end > sizeof(affected_keys))
    end = sizeof(affected_keys);

  for (i = idx; i < end; i++)
  {
    object loc;
    mixed * exits;
    string * to_drop;
    int e, was_loaded;

    was_loaded = is_location_loaded(affected_keys[i]);
    loc = load_location(affected_keys[i]);
    if (!loc)
      continue;

    exits = loc->query_dest_dir();
    release_location(loc, was_loaded);
    to_drop = ({ });
    for (e = 0; e < sizeof(exits); e += 2)
      if (orphan_set[exits[e + 1]])
        to_drop += ({ exits[e] });

    if (sizeof(to_drop))
      trim[affected_keys[i]] = to_drop;
  }

  call_out("_clean_scan_affected", 0, orphans, orphan_set, affected_keys, end,
           trim, initiator, preview);
}

// Phase 3 tick: trim inbound exits on a slice of the affected locations,
// accumulating the adjacent-location and exit counts to carry into the
// removal phase and the final summary.
void _clean_trim(string * orphans, string * trim_keys, mapping trim, int idx,
                 int adjacent_count, int exit_count, object initiator)
{
  int end, i, j;

  if (idx >= sizeof(trim_keys))
  {
    call_out("clean_step", 0, orphans, 0, ({ }), adjacent_count, exit_count,
             initiator);
    return;
  }

  end = idx + CLEAN_SCAN_CHUNK;
  if (end > sizeof(trim_keys))
    end = sizeof(trim_keys);

  for (i = idx; i < end; i++)
  {
    object loc, area;
    string * dirs;
    int was_loaded;

    was_loaded = is_location_loaded(trim_keys[i]);
    loc = load_location(trim_keys[i]);
    if (!loc)
      continue;

    dirs = trim[trim_keys[i]];
    area = loc->query_area();
    for (j = 0; j < sizeof(dirs); j++)
    {
      loc->remove_exit(dirs[j]);
      // the neighbour's area forgets the exit out of it that is gone
      if (area)
        area->remove_connection(trim_keys[i], dirs[j]);
    }
    loc->save_me();
    release_location(loc, was_loaded);

    adjacent_count++;
    exit_count += sizeof(dirs);
  }

  call_out("_clean_trim", 0, orphans, trim_keys, trim, end, adjacent_count,
           exit_count, initiator);
}

// How many orphans a single clean tick removes. Each removal is heavier
// than a conversion (sector + area unhook + destruct + file delete), so the
// chunk is smaller than CONVERT_CHUNK.
#define CLEAN_CHUNK 8

// One tick of orphan removal for clean_apply: remove up to CLEAN_CHUNK
// orphans, then schedule the next tick. When the list is exhausted, drop any
// area left empty. Public because the call_out dispatcher reaches it through
// call_other. `touched_areas` accumulates the areas an orphan belonged to so
// the final tick can prune the emptied ones.
void clean_step(string * orphans, int idx, object * touched_areas,
                int adjacent_count, int exit_count, object initiator)
{
  int end, i;

  if (idx >= sizeof(orphans))
  {
    int npc_pruned;

    // An area that loses all its locations takes its census with it, so its
    // NPCs would become orphan save folders: prune them before dropping the
    // area object, scoped to that area rather than a game-wide scan. An area
    // that merely lost a stale location keeps its people -- pruning there would
    // silently reset a whole population because one obsolete room was cleaned.
    // Only an area that owns its census prunes, and only its own share of it: a
    // delegated area's census is its community's, and those people live on.
    npc_pruned = 0;
    for (i = 0; i < sizeof(touched_areas); i++)
      if (touched_areas[i] && !map_sizeof(touched_areas[i]->query_locations()))
      {
        npc_pruned +=
          load_object(AREA_HANDLER)->prune_area_npc_saves(touched_areas[i]);
        load_object(AREA_HANDLER)->remove_area_if_empty(touched_areas[i]);
      }

    if (initiator)
      tell_object(initiator, "Clean finished: removed " + sizeof(orphans) +
                  " location" + (sizeof(orphans) == 1 ? "" : "s") +
                  ", trimmed " + exit_count + " exit" +
                  (exit_count == 1 ? "" : "s") + " on " + adjacent_count +
                  " adjacent location" + (adjacent_count == 1 ? "" : "s") +
                  ", pruned " + npc_pruned + " NPC save" +
                  (npc_pruned == 1 ? "" : "s") + ".\n");
    return;
  }

  end = idx + CLEAN_CHUNK;
  if (end > sizeof(orphans))
    end = sizeof(orphans);

  for (i = idx; i < end; i++)
  {
    object loc, area;

    loc = load_location(orphans[i]);
    if (loc)
    {
      if (loc->query_coordinates())
      {
        int * coords;
        coords = loc->query_coordinates();
        load_object(SECTORS_HANDLER)->remove_location_from_map(
            orphans[i], loc->query_map_name(),
            coords[0], coords[1], coords[2]);
      }

      area = query_area_from_location_file_name(orphans[i]);
      if (area)
      {
        area->remove_location(orphans[i]);
        if (member_array(area, touched_areas) == -1)
          touched_areas += ({ area });
      }

      destruct(loc);
    }

    if (file_size(orphans[i]) >= 0)
      remove_file(orphans[i]);
  }

  call_out("clean_step", 0, orphans, end, touched_areas, adjacent_count,
           exit_count, initiator);
}

// ============================================================
//  Map reindexing
//
//  Indexing a location writes it into its sector with the current lift
//  logic (terrain component tallies + path/road way exits; see
//  sectors.c::add_location). Reindexing therefore means indexing every
//  persisted location once so stale sector.o files rebuild against the
//  code as it stands now. Each one is indexed through index_location, which
//  never places its people: loading a whole game's population at once
//  fills the driver's call_out table.
//
//  An area is reindexed in chunks: as many locations as the ticks allow,
//  then the rest in a call_out with a fresh rlimits budget (the standard
//  DGD idiom for a job too large for one execution). A whole game runs its
//  areas one after another, each starting when the previous one ends.
// ============================================================

#define REINDEX_TICK_MARGIN 3000000

// Load files[idx..] of one area, stopping while a margin of ticks is left
// and going on in a call_out of its own. When the area ends, the initiator
// is told, and a game-wide run (`areas` and `next` set) goes on with the
// next area. Public because the call_out dispatcher reaches it through
// call_other.
void reindex_area_step(string game, string area, string * files, int idx,
                       int count, object initiator, int do_save,
                       string * areas, int next)
{
  int left;

  while (idx < sizeof(files))
  {
    left = eval_cost();
    if (left >= 0 && left < REINDEX_TICK_MARGIN)
    {
      call_out("reindex_area_step", 0, game, area, files, idx, count,
               initiator, do_save, areas, next);
      return;
    }

    count += index_location(files[idx], do_save);
    idx++;
  }

  if (initiator)
    tell_object(initiator, "  reindexed area '" + area + "': " + count +
                " location" + (count == 1 ? "" : "s") +
                (do_save ? " (saved)" : "") + "\n");

  if (areas)
    call_out("reindex_game_step", 0, game, areas, next, initiator, do_save);
}

// The location files of an area, by its path under the game's areas
// directory, given bare ("<area>") or as query_area_name() reports it
// ("<area>/rooms"). nil if the area directory does not exist.
private string * _reindex_files(string game, string area)
{
  string area_path;
  object area_ob;

  while (strlen(area) && area[strlen(area) - 1] == '/')
    area = area[0 .. strlen(area) - 2];
  if (strlen(area) >= 6 && area[strlen(area) - 6 ..] == "/rooms")
    area = area[0 .. strlen(area) - 7];

  area_path = "/save/games/" + game + "/locations/areas/" + area + "/rooms/";

  if (file_size(area_path) != -2)
    return nil;

  // the area object is the authority on which files belong to it — the
  // same source `exits area` uses. load_location gates on it anyway.
  area_ob = load_object(AREA_HANDLER)->create_area(area_path);
  return map_indices(area_ob->query_locations());
}

// Reindex a single area in the background, from the next tick. Returns the
// number of locations it will index, or -1 if the area directory does not
// exist; the initiator is told when it ends.
//
// With do_save set, each location is also saved back. Indexing alone
// rebuilds the sector indexes; saving additionally
// rewrites the location's own .o — used to migrate persisted data to the
// current on-disk format (e.g. canonical English exit direction keys).
int reindex_area(string game, string area, varargs int do_save,
                 object initiator)
{
  string * files;

  files = _reindex_files(game, area);
  if (!files)
    return -1;

  call_out("reindex_area_step", 0, game, area, files, 0, 0, initiator,
           do_save, nil, 0);
  return sizeof(files);
}

// One step of a game-wide reindex: start areas[idx], which goes on with
// the next one when it ends. Public because the call_out dispatcher
// reaches it through call_other.
void reindex_game_step(string game, string * areas, int idx, object initiator,
                       int do_save)
{
  string * files;

  if (idx >= sizeof(areas))
  {
    if (initiator)
      tell_object(initiator, "Map reindex of '" + game + "' complete: " +
                  sizeof(areas) + " areas.\n");
    return;
  }

  files = _reindex_files(game, areas[idx]);
  if (!files)
  {
    if (initiator)
      tell_object(initiator, "  reindexed area '" + areas[idx] +
                  "': not found\n");
    call_out("reindex_game_step", 0, game, areas, idx + 1, initiator,
             do_save);
    return;
  }

  reindex_area_step(game, areas[idx], files, 0, 0, initiator, do_save,
                    areas, idx + 1);
}

// Kick off a game-wide reindex, one area after another, every area the areas
// handler knows of (nested ones included). Returns the number of areas
// scheduled, or -1 if the game has no areas directory. With do_save set every
// location is also re-saved (data migration).
int reindex_game(string game, object initiator, varargs int do_save)
{
  string areas_root;
  string * paths, * areas;
  int i;

  areas_root = "/save/games/" + game + "/locations/areas/";

  if (file_size(areas_root) != -2)
    return -1;

  // area paths come as save directories; reindex_area_step takes them
  // relative to the areas directory
  paths = (string *)load_object(AREA_HANDLER)->query_area_paths(game);
  areas = ({ });
  for (i = 0; i < sizeof(paths); i++)
    if (strlen(paths[i]) > strlen(areas_root) &&
        paths[i][0 .. strlen(areas_root) - 1] == areas_root)
      areas += ({ paths[i][strlen(areas_root) ..] });

  if (sizeof(areas))
    call_out("reindex_game_step", 0, game, areas, 0, initiator, do_save);

  return sizeof(areas);
}
