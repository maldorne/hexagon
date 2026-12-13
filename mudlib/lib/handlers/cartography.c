
/*
 * Cartography handler.
 *
 * Builds a presentation-agnostic map view around a viewer object.
 * Consumers (the player `map` command, future web/JSON renderers,
 * pathfinding, etc.) ask for the structured grid here and render it
 * however they like.
 */

#include <cartography.h>
#include <living/quests.h>
#include <translations/exits.h>
#include <room/location.h>
#include <room/room.h>

/**
 * Service type of a location from the components it carries, in priority
 * order, or CART_EMPTY when it has none. Non-locations answer nil to
 * has_component, so they fall through.
 * @param room the location to look at
 * @return a CART_*_ROOM service type or CART_EMPTY
 */
private int _service_type(object room)
{
  if (room->has_component(LOCATION_COMPONENT_GUILD_ROOM) ||
      room->has_component(LOCATION_COMPONENT_GUILD_ENTRANCE))
    return CART_GUILD_ROOM;
  if (room->has_component(LOCATION_COMPONENT_JOB_ROOM) ||
      room->has_component(LOCATION_COMPONENT_JOB_ENTRANCE))
    return CART_JOB_ROOM;
  if (room->has_component(LOCATION_COMPONENT_TEMPLE))
    return CART_TEMPLE_ROOM;
  if (room->has_component(LOCATION_COMPONENT_VAULT))
    return CART_CHEST_ROOM;
  if (room->has_component(LOCATION_COMPONENT_SHOP))
    return CART_SHOP_ROOM;
  if (room->has_component(LOCATION_COMPONENT_PUB))
    return CART_PUB_ROOM;
  if (room->has_component(LOCATION_COMPONENT_POST_OFFICE))
    return CART_POST_ROOM;
  if (room->has_component(LOCATION_COMPONENT_LIBRARY))
    return CART_LIBRARY_ROOM;
  if (room->has_component(LOCATION_COMPONENT_BLACKSMITH))
    return CART_SMITHY_ROOM;
  if (room->has_component(LOCATION_COMPONENT_MOUNT_SHOP))
    return CART_STABLES_ROOM;
  if (room->has_component(LOCATION_COMPONENT_JAIL) ||
      room->has_component(LOCATION_COMPONENT_FINES))
    return CART_JAIL_ROOM;
  return CART_EMPTY;
}

/**
 * Glyph drawn for a house or service room type.
 * @param type a CART_HOME_ROOM or CART_*_ROOM service type
 * @return the glyph string
 */
private string _service_glyph(int type)
{
  switch (type)
  {
    case CART_GUILD_ROOM:   return CART_GUILD_GLYPH;
    case CART_JOB_ROOM:     return CART_JOB_GLYPH;
    case CART_TEMPLE_ROOM:  return CART_TEMPLE_GLYPH;
    case CART_CHEST_ROOM:    return CART_CHEST_GLYPH;
    case CART_SHOP_ROOM:    return CART_SHOP_GLYPH;
    case CART_PUB_ROOM:     return CART_PUB_GLYPH;
    case CART_POST_ROOM:    return CART_POST_GLYPH;
    case CART_LIBRARY_ROOM: return CART_LIBRARY_GLYPH;
    case CART_SMITHY_ROOM:  return CART_SMITHY_GLYPH;
    case CART_STABLES_ROOM: return CART_STABLES_GLYPH;
    case CART_JAIL_ROOM:    return CART_JAIL_GLYPH;
  }
  return CART_HOME_GLYPH;
}

// Compute the highest-priority type for the location `room` from the viewer's
// perspective. In `deep` mode the function inspects the room's full
// inventory for per-room markers (quest, enemy, guard, ...). Walking the
// inventory here is a pure read and never spawns anything; any NPC
// population is a side effect of a room being LOADED for the first time
// (its create/reset), which happens in _resolve_destination when a cold
// room is pulled in — not here, and never for a room already resident.
// In lazy mode (`deep == 0`) the inventory pass is skipped on rooms with
// no live contents, so markers only show for rooms already populated;
// topology and door/up/down/coast still resolve.
// `quests` is the viewer's quest handler and `enemies` the viewer's foes,
// worked out once per view by the caller.
private int _classify_room(object room, object viewer, int deep,
                           object quests, object * enemies)
{
  object * inv;
  object giver;
  string * exits;
  int i;

  if (!room)
    return CART_EMPTY;

  // inventory-driven markers: skip in lazy mode for rooms whose
  // contents are not already populated. We approximate "populated" by
  // checking whether anything sits in the inventory at all — for an
  // unvisited room with no clones yet this returns ({ }), and we skip
  // the marker pass without forcing a load.
  inv = all_inventory(room);

  // the room itself can deal in quests too, through its own component or by
  // carrying /lib/quests/giver.c
  giver = quests->giver_of(room);
  if (giver && giver->check_player_can_complete(viewer))
    return CART_FINISH_QUEST_ROOM;
  if (giver && giver->check_player(viewer))
    return CART_QUEST_ROOM;

  if (deep || sizeof(inv))
  {
    for (i = 0; i < sizeof(inv); i++)
    {
      if ((member_array(inv[i], enemies) != -1) && !inv[i]->query_hidden())
        return CART_ENEMY_ROOM;
      // the quest handler says what answers for whatever is here -- a creature,
      // an item, or the component one of them carries
      giver = quests->giver_of(inv[i]);
      if (giver && giver->check_player_can_complete(viewer))
        return CART_FINISH_QUEST_ROOM;
      if (giver && giver->check_player(viewer))
        return CART_QUEST_ROOM;
      if (viewer->query_adventurer() &&
          (viewer->query_adventurer_group_name() ==
           inv[i]->query_adventurer_group_name()))
        return CART_ADVENTURER_ROOM;
      if (inv[i]->query_guard() &&
          (inv[i]->query_citizenship() == viewer->query_citizenship()))
        return CART_GUARD_ROOM;
    }
  }

  // a service (guild, shop, temple, ...) shows with its own glyph, and a
  // dwelling (a home component) as a house, whatever their exits.
  // Non-locations return nil here and fall through.
  i = _service_type(room);
  if (i != CART_EMPTY)
    return i;
  if (room->has_component(LOCATION_COMPONENT_HOME))
    return CART_HOME_ROOM;

  // structural markers: cheap, depend only on the room's own data.
  exits = room->query_direc();

  // a door is no longer marked on the room; it crosses the exit segment
  // instead (see the view builder's door-segment upgrade), so only up / down
  // remain as room-level structural markers here.
  for (i = 0; i < sizeof(exits); i++)
  {
    // a sealed or hidden way up or down does not show either
    if (room->query_sealed_exit(exits[i]) ||
        !ROOM_HAND->query_obvious_type(room->query_ex_type(exits[i])))
      continue;
    if (exits[i] == DIR_UP)
      return CART_UP_ROOM;
    if (exits[i] == DIR_DOWN)
      return CART_DOWN_ROOM;
  }

  if (room->query_bridge())
    return CART_BRIDGE_ROOM;
  if (room->query_water_environment())
    return CART_WATER_ROOM;
  if (room->query_coast())
    return CART_COAST_ROOM;

  return CART_ROOM;
}

// Resolve an exit destination string to a room/location object. In
// lazy mode (`deep == 0`) only objects already in memory are returned;
// in deep mode the destination is loaded on demand. Locations live as
// `.o` files so they always go through LOCATION_HANDLER.
private object _resolve_destination(string dest, int deep)
{
  object ob;

  if (!dest || !strlen(dest))
    return nil;

  if (dest[strlen(dest) - 2 ..] == ".o")
    return load_object(LOCATION_HANDLER)->load_location(dest);

  ob = find_object(dest);
  if (ob)
    return ob;

  if (deep)
    catch(ob = load_object(dest));

  return ob;
}

// Read a room's Z coordinate, or a sentinel (-99999) when the room
// has no coordinate at all (legacy room, fresh location, etc). Used
// to decide whether two rooms live on the same horizontal plane and
// can therefore share a 2D slice of the map.
#define CART_NO_Z (-99999)
private int _z_of(object room)
{
  int * coords;

  if (!room)
    return CART_NO_Z;

  coords = room->query_coordinates();
  if (!coords || sizeof(coords) < 3)
    return CART_NO_Z;

  return coords[2];
}

/**
 * Build the map view for `viewer`. Returns a mapping shaped:
 *
 *   ([
 *     "width":     int,                 viewport width in grid slots
 *     "height":    int,                 viewport height in grid slots
 *     "viewer_x":  int,                 viewer column inside the grid
 *     "viewer_y":  int,                 viewer row inside the grid
 *     "locations": int **,              grid[y][x] == one of CART_*
 *     "rooms":     object **,           grid[y][x] == room/location or nil
 *   ])
 *
 * Or nil if the viewer has no environment or the environment refuses
 * to render a map (dungeon rooms).
 *
 * The two grids are aligned: `rooms[y][x]` holds the object that produced
 * `locations[y][x]` where a location is drawn, and is `nil` where nothing is
 * or where the slot holds the link between two locations. Renderers that
 * only care about what each location is ignore `rooms`; renderers that need
 * coordinates (coord overlay, future pathfinding) read it.
 *
 * `options` (mapping, all optional):
 *   "deep":   1 to force loading every reachable room (slow on legacy
 *             room-based areas; safe on locations). Default 0.
 *   "width":  viewport width in grid slots. Default CART_DEFAULT_WIDTH.
 *   "height": viewport height in grid slots. Default CART_DEFAULT_HEIGHT.
 */
mapping query_map_view(object viewer, varargs mapping options)
{
  object env, quests;
  object * enemies;
  int deep, width, height;
  int ** locations;
  object ** rooms;
  mixed * pending;
  mapping placed, placed_paths;
  mixed current;
  int viewer_x, viewer_y;
  int i, head, viewer_z;

  if (!viewer)
    return nil;

  env = environment(viewer);
  if (!env)
    return nil;

  if (env->query_dungeon_room())
    return nil;

  if (!options)
    options = ([ ]);

  deep   = (intp(options["deep"])   ? options["deep"]   : 0);
  width  = (intp(options["width"])  ? options["width"]  : CART_DEFAULT_WIDTH);
  height = (intp(options["height"]) ? options["height"] : CART_DEFAULT_HEIGHT);

  // initialise the grids with empty locations
  locations = allocate(height);
  rooms = allocate(height);
  for (i = 0; i < height; i++)
  {
    locations[i] = allocate_int(width);
    rooms[i] = allocate(width);
  }

  viewer_x = width / 2;
  viewer_y = height / 2;

  // viewer's z plane — only neighbours at the same z are drawn. CART_NO_Z
  // means "we cannot tell" (legacy room without coordinates), in which
  // case we do not filter and accept the previous behaviour of mixing
  // levels (best effort with no information).
  viewer_z = _z_of(env);

  // what the viewer's markers depend on, the same for every room in the view
  quests = handler(QUESTS_HANDLER, viewer);
  enemies = viewer->query_attacker_list() + viewer->query_call_outed();

  // BFS from the viewer's environment outward through exits
  // a room is placed once, when it is first met: rooms met again through
  // other exits are never queued twice, so a dense knot of exits (rooms that
  // all lead to each other) costs one visit per room
  pending = ({ ({ viewer_x, viewer_y, env }) });
  placed = ([ env : 1 ]);
  // exit destination -> the room placed for it, so a destination met again
  // is not resolved again
  placed_paths = ([ ]);
  head = 0;

  locations[viewer_y][viewer_x] = _classify_room(env, viewer, deep,
                                                 quests, enemies);
  rooms[viewer_y][viewer_x] = env;

  while (head < sizeof(pending))
  {
    string * dest_dir;

    current = pending[head++];
    dest_dir = current[2]->query_dest_dir();

    for (i = 0; i < sizeof(dest_dir); i += 2)
    {
      object new_room;
      int seg_x, seg_y;            // where the link to it is drawn
      int dest_x, dest_y;          // where the destination is drawn
      int seg_type;
      int has_segment, has_dest;
      int cx, cy;

      // a sealed exit is not there for anybody until it is revealed, and a
      // hidden one is not shown to anybody who has not found it
      if (current[2]->query_sealed_exit(dest_dir[i]) ||
          !ROOM_HAND->query_obvious_type(current[2]->query_ex_type(dest_dir[i])))
        continue;

      cx = current[0];
      cy = current[1];

      seg_x = seg_y = dest_x = dest_y = seg_type = 0;
      has_segment = has_dest = 0;

      switch (dest_dir[i])
      {
        case DIR_NORTH:
          seg_x = cx;     seg_y = cy - 1;
          dest_x = cx;    dest_y = cy - 2;
          seg_type = CART_VERTICAL_EXIT;
          has_segment = (seg_y >= 0);
          has_dest    = (dest_y >= 0);
          break;
        case DIR_SOUTH:
          seg_x = cx;     seg_y = cy + 1;
          dest_x = cx;    dest_y = cy + 2;
          seg_type = CART_VERTICAL_EXIT;
          has_segment = (seg_y < height);
          has_dest    = (dest_y < height);
          break;
        case DIR_EAST:
          seg_x = cx + 1; seg_y = cy;
          dest_x = cx + 2; dest_y = cy;
          seg_type = CART_HORIZONTAL_EXIT;
          has_segment = (seg_x < width);
          has_dest    = (dest_x < width);
          break;
        case DIR_WEST:
          seg_x = cx - 1; seg_y = cy;
          dest_x = cx - 2; dest_y = cy;
          seg_type = CART_HORIZONTAL_EXIT;
          has_segment = (seg_x >= 0);
          has_dest    = (dest_x >= 0);
          break;
        case DIR_NORTHWEST:
          seg_x = cx - 1; seg_y = cy - 1;
          dest_x = cx - 2; dest_y = cy - 2;
          seg_type = CART_BACKSLASH_EXIT;
          has_segment = (seg_x >= 0 && seg_y >= 0);
          has_dest    = (dest_x >= 0 && dest_y >= 0);
          break;
        case DIR_NORTHEAST:
          seg_x = cx + 1; seg_y = cy - 1;
          dest_x = cx + 2; dest_y = cy - 2;
          seg_type = CART_SLASH_EXIT;
          has_segment = (seg_x < width && seg_y >= 0);
          has_dest    = (dest_x < width && dest_y >= 0);
          break;
        case DIR_SOUTHWEST:
          seg_x = cx - 1; seg_y = cy + 1;
          dest_x = cx - 2; dest_y = cy + 2;
          seg_type = CART_SLASH_EXIT;
          has_segment = (seg_x >= 0 && seg_y < height);
          has_dest    = (dest_x >= 0 && dest_y < height);
          break;
        case DIR_SOUTHEAST:
          seg_x = cx + 1; seg_y = cy + 1;
          dest_x = cx + 2; dest_y = cy + 2;
          seg_type = CART_BACKSLASH_EXIT;
          has_segment = (seg_x < width && seg_y < height);
          has_dest    = (dest_x < width && dest_y < height);
          break;
        default:
          // up / down / non-cardinal — handled by the source room's
          // CART_UP_ROOM / CART_DOWN_ROOM marker, no segment to draw
          continue;
      }

      // nothing of this exit falls inside the viewport
      if (!has_segment && !has_dest)
        continue;

      // a door / gate on this exit crosses its segment glyph instead of
      // marking the room: upgrade the plain segment to its door variant
      if (member_array(current[2]->query_ex_type(dest_dir[i]),
                       ({ "door", "gate" })) != -1)
      {
        if (seg_type == CART_VERTICAL_EXIT)        seg_type = CART_VERTICAL_DOOR;
        else if (seg_type == CART_HORIZONTAL_EXIT) seg_type = CART_HORIZONTAL_DOOR;
        else if (seg_type == CART_SLASH_EXIT)      seg_type = CART_SLASH_DOOR;
        else if (seg_type == CART_BACKSLASH_EXIT)  seg_type = CART_BACKSLASH_DOOR;
      }

      // Resolve destination first; if it lives on a different z plane
      // we draw nothing (no segment, no destination). The source
      // room still carries its CART_UP_ROOM / CART_DOWN_ROOM marker
      // for any vertical exit, which is the level-transition hint.
      // A destination already placed was resolved and on this plane.
      new_room = placed_paths[dest_dir[i + 1]];
      if (!new_room)
      {
        new_room = _resolve_destination(dest_dir[i + 1], deep);
        if (!new_room)
          continue;

        if (viewer_z != CART_NO_Z)
        {
          int dest_z;
          dest_z = _z_of(new_room);
          if (dest_z != CART_NO_Z && dest_z != viewer_z)
            continue;
        }
      }

      // a room already placed is not placed again; the link to it is drawn
      // only when it sits where this exit points and no link is there yet
      if (placed[new_room])
      {
        placed_paths[dest_dir[i + 1]] = new_room;
        if (has_segment && has_dest && rooms[dest_y][dest_x] == new_room &&
            locations[seg_y][seg_x] == CART_EMPTY)
          locations[seg_y][seg_x] = seg_type;
        continue;
      }

      if (has_segment)
        locations[seg_y][seg_x] = seg_type;

      // Maze locations are deliberately opaque to cartography: we
      // draw the connecting segment and a '?' ghost where the
      // maze begins, but never enqueue the maze room itself. The
      // map intentionally hides the labyrinth's layout — knowing
      // it would defeat the point, since movement inside is
      // randomised by the maze component anyway. Legacy rooms do
      // not implement query_maze(), so the call returns nil there.
      if (new_room->query_maze())
      {
        if (has_dest)
        {
          locations[dest_y][dest_x] = CART_MAZE_ROOM;
          rooms[dest_y][dest_x] = new_room;
          placed[new_room] = 1;
          placed_paths[dest_dir[i + 1]] = new_room;
        }
        continue;
      }

      if (has_dest)
      {
        locations[dest_y][dest_x] = _classify_room(new_room, viewer, deep,
                                                   quests, enemies);
        rooms[dest_y][dest_x] = new_room;
        placed[new_room] = 1;
        placed_paths[dest_dir[i + 1]] = new_room;
        pending += ({ ({ dest_x, dest_y, new_room }) });
      }
    }

  }

  return ([
    "width":    width,
    "height":   height,
    "viewer_x": viewer_x,
    "viewer_y": viewer_y,
    // a bridge cell is water only for whoever swims below it
    "viewer_in_water": env->query_bridge() ? env->query_in_water(viewer) :
                       env->query_water_environment(),
    "locations":    locations,
    "rooms":    rooms,
  ]);
}

/**
 * Pure graph reachability from `start`, following every exit up to
 * `max_depth` steps. Unlike query_map_view this is not projected onto a
 * 2D grid: it walks vertical (up / down) and diagonal exits too, does
 * not filter by z plane, and returns a flat, deduped array of the
 * reachable room / location objects (start included).
 *
 * `deep` (default 0) is passed straight to the same destination
 * resolution query_map_view uses: legacy `.c` rooms are only loaded on
 * demand when `deep` is set, while `.o` locations always resolve through
 * LOCATION_HANDLER. Callers that pass `deep = 1` own the tick budget —
 * a single synchronous sweep over a large radius can be expensive, which
 * is why the location cleaner warms cold neighbourhoods through its own
 * chunked worker rather than one deep call here.
 *
 * Maze locations are boundaries: the maze entry is included in the set
 * but its interior is never walked (its layout is randomised, so walking
 * it is meaningless — same rationale as the map's ghost).
 */
object * walk_reachable(object start, int max_depth, varargs int deep)
{
  mapping visited;
  mixed * queue;              // ({ ({ room, depth }), ... }), FIFO via head
  int head;

  if (!start || max_depth < 0)
    return ({ });

  visited = ([ start : 1 ]);
  queue = ({ ({ start, 0 }) });
  head = 0;

  while (head < sizeof(queue))
  {
    object room;
    int depth;
    string * dest_dir;
    int i;

    room  = queue[head][0];
    depth = queue[head][1];
    head++;

    if (depth >= max_depth)
      continue;

    dest_dir = room->query_dest_dir();
    if (!dest_dir)
      continue;

    // query_dest_dir returns ({ dir, dest, dir, dest, ... }) pairs
    for (i = 0; i < sizeof(dest_dir); i += 2)
    {
      object dest;

      dest = _resolve_destination(dest_dir[i + 1], deep);
      if (!dest || visited[dest])
        continue;

      visited[dest] = 1;

      // maze boundary: keep the entry, do not enqueue its interior
      if (dest->query_maze())
        continue;

      queue += ({ ({ dest, depth + 1 }) });
    }
  }

  return map_indices(visited);
}

// ---------------------------------------------------------------------------
// Renderers
//
// Each renderer takes a map view (the mapping returned by
// query_map_view) and returns a multi-line string with the bare grid
// content — no parchment frame, no legend. The caller (the player
// `map` command, an admin debug verb, etc.) wraps that string in
// whatever decoration its UI demands.
// ---------------------------------------------------------------------------

/**
 * Plain renderer: the chunky `[ ]` boxes with `---`, `|`, `/`, `\`
 * exit segments, without colour. The `map` command uses
 * render_color_by_area instead.
 */
string render_ascii(mapping view)
{
  int width, height;
  int ** locations;
  int vx, vy;
  string out, line;
  int i, j, type;

  width  = view["width"];
  height = view["height"];
  locations = view["locations"];
  vx     = view["viewer_x"];
  vy     = view["viewer_y"];

  out = "";

  for (i = 0; i < height; i++)
  {
    line = "";
    for (j = 0; j < width; j++)
    {
      type = locations[i][j];

      if (i == vy && j == vx)
      {
        if (type == CART_COAST_ROOM || type == CART_WATER_ROOM ||
            view["viewer_in_water"])
          line += "%^BLUE%^[%^ORANGE%^*%^BLUE%^]%^RESET%^";
        else
          line += "[%^ORANGE%^*%^RESET%^]";
        continue;
      }

      switch (type)
      {
        case CART_ROOM:               line += "[ ]";                                 break;
        case CART_HOME_ROOM:
        case CART_SERVICE_FIRST..CART_SERVICE_LAST:
                                      line += "[" + _service_glyph(type) + "]";   break;
        case CART_COAST_ROOM:         line += "%^BLUE%^[ ]%^RESET%^";                break;
        case CART_WATER_ROOM:         line += "%^BLUE%^[~]%^RESET%^";                break;
        case CART_BRIDGE_ROOM:        line += "%^YELLOW%^[=]%^RESET%^";              break;
        case CART_UP_ROOM:            line += "[^]";                                 break;
        case CART_DOWN_ROOM:          line += "[v]";                                 break;
        case CART_FINISH_QUEST_ROOM:  line += "[%^BOLD%^YELLOW%^?%^RESET%^]";        break;
        case CART_QUEST_ROOM:         line += "[%^BOLD%^YELLOW%^!%^RESET%^]";        break;
        case CART_ADVENTURER_ROOM:    line += "[%^BOLD%^CYAN%^*%^RESET%^]";          break;
        case CART_GUARD_ROOM:         line += "[%^BOLD%^GREEN%^*%^RESET%^]";         break;
        case CART_ENEMY_ROOM:         line += "[%^BOLD%^RED%^*%^RESET%^]";           break;
        case CART_MAZE_ROOM:          line += "[%^BOLD%^MAGENTA%^?%^RESET%^]";       break;
        case CART_HORIZONTAL_EXIT:    line += "---";                                 break;
        case CART_VERTICAL_EXIT:      line += " | ";                                 break;
        case CART_SLASH_EXIT:         line += " / ";                                 break;
        case CART_BACKSLASH_EXIT:     line += " \\ ";                                break;
        case CART_HORIZONTAL_DOOR:    line += "-" + CART_DOOR_GLYPH_H + "-";          break;
        case CART_VERTICAL_DOOR:      line += " " + CART_DOOR_GLYPH_V + " ";          break;
        case CART_SLASH_DOOR:         line += " " + CART_DOOR_GLYPH_SLASH + " ";      break;
        case CART_BACKSLASH_DOOR:     line += " " + CART_DOOR_GLYPH_BSLASH + " ";     break;
        default:                      line += "   ";                                 break;
      }
    }
    out += line + "\n";
  }

  return out;
}

/**
 * Compact renderer: one character per location. Three times denser, fits
 * a much larger viewport in the same screen real estate. Roguelike
 * feel.
 *
 *   '@'  viewer
 *   '.'  no location here
 *   '#'  plain room
 *   '^'  up exit        'v'  down exit
 *   '~'  coast          '?'  finished quest waiting to turn in
 *   '!'  open quest     '*'  friendly group / guard       'X'  enemy
 *   '|'  vertical exit  '-'  horizontal exit  '/'  slash  '\\' backslash
 */
string render_compact(mapping view)
{
  int width, height;
  int ** locations;
  int vx, vy;
  string out, line;
  int i, j, type;

  width  = view["width"];
  height = view["height"];
  locations = view["locations"];
  vx     = view["viewer_x"];
  vy     = view["viewer_y"];

  out = "";

  for (i = 0; i < height; i++)
  {
    line = "";
    for (j = 0; j < width; j++)
    {
      type = locations[i][j];

      if (i == vy && j == vx)
      {
        line += "%^ORANGE%^@%^RESET%^";
        continue;
      }

      // plain rooms are "#" here, so a jail takes its own glyph
      if (type == CART_JAIL_ROOM)
      {
        line += CART_JAIL_COMPACT_GLYPH;
        continue;
      }

      switch (type)
      {
        case CART_ROOM:               line += "#";                                   break;
        case CART_HOME_ROOM:
        case CART_SERVICE_FIRST..CART_SERVICE_LAST:
                                      line += _service_glyph(type);                  break;
        case CART_COAST_ROOM:         line += "%^BLUE%^~%^RESET%^";                  break;
        case CART_WATER_ROOM:         line += "%^BOLD%^BLUE%^~%^RESET%^";            break;
        case CART_BRIDGE_ROOM:        line += "%^YELLOW%^=%^RESET%^";                break;
        case CART_UP_ROOM:            line += "^";                                   break;
        case CART_DOWN_ROOM:          line += "v";                                   break;
        case CART_FINISH_QUEST_ROOM:  line += "%^BOLD%^YELLOW%^?%^RESET%^";          break;
        case CART_QUEST_ROOM:         line += "%^BOLD%^YELLOW%^!%^RESET%^";          break;
        case CART_ADVENTURER_ROOM:    line += "%^BOLD%^CYAN%^*%^RESET%^";            break;
        case CART_GUARD_ROOM:         line += "%^BOLD%^GREEN%^*%^RESET%^";           break;
        case CART_ENEMY_ROOM:         line += "%^BOLD%^RED%^X%^RESET%^";             break;
        case CART_MAZE_ROOM:          line += "%^BOLD%^MAGENTA%^?%^RESET%^";         break;
        case CART_HORIZONTAL_EXIT:    line += "-";                                   break;
        case CART_VERTICAL_EXIT:      line += "|";                                   break;
        case CART_SLASH_EXIT:         line += "/";                                   break;
        case CART_BACKSLASH_EXIT:     line += "\\";                                  break;
        case CART_HORIZONTAL_DOOR:    line += CART_DOOR_GLYPH_H;                      break;
        case CART_VERTICAL_DOOR:      line += CART_DOOR_GLYPH_V;                      break;
        case CART_SLASH_DOOR:         line += CART_DOOR_GLYPH_SLASH;                  break;
        case CART_BACKSLASH_DOOR:     line += CART_DOOR_GLYPH_BSLASH;                 break;
        default:                      line += ".";                                   break;
      }
    }
    out += line + "\n";
  }

  return out;
}

/**
 * Coordinate overlay renderer: shows the world `(x,y)` of each
 * location instead of an opaque glyph. Intended for coders
 * and admins debugging conversions, sector indexes, or inferred
 * coordinates — not for player consumption. Slots without a backing
 * room (empty space, exit segments) are blank.
 *
 * Each location is rendered as a fixed-width "(x,y)" tag. The viewer's
 * location shows "(*x,y)" with the leading asterisk so it stays findable
 * in the grid.
 */
string render_coords(mapping view)
{
  int width, height;
  int ** locations;
  object ** rooms;
  int vx, vy;
  string out, line;
  int i, j;

  width  = view["width"];
  height = view["height"];
  locations = view["locations"];
  rooms  = view["rooms"];
  vx     = view["viewer_x"];
  vy     = view["viewer_y"];

  out = "";

  for (i = 0; i < height; i++)
  {
    line = "";
    for (j = 0; j < width; j++)
    {
      object room;
      int * coords;
      string tag;
      int is_viewer;

      room = rooms[i][j];
      is_viewer = (i == vy && j == vx);

      if (!room)
      {
        // the links between locations get a small marker too so the topology is
        // still readable without needing the room glyphs
        switch (locations[i][j])
        {
          case CART_HORIZONTAL_EXIT:  line += "  ----  "; break;
          case CART_VERTICAL_EXIT:    line += "    |   "; break;
          case CART_SLASH_EXIT:       line += "    /   "; break;
          case CART_BACKSLASH_EXIT:   line += "    \\   "; break;
          case CART_HORIZONTAL_DOOR:  line += "  --" + CART_DOOR_GLYPH_H + "-  "; break;
          case CART_VERTICAL_DOOR:    line += "    " + CART_DOOR_GLYPH_V + "   "; break;
          case CART_SLASH_DOOR:       line += "    " + CART_DOOR_GLYPH_SLASH + "   "; break;
          case CART_BACKSLASH_DOOR:   line += "    " + CART_DOOR_GLYPH_BSLASH + "   "; break;
          default:                    line += "        "; break;
        }
        continue;
      }

      coords = room->query_coordinates();
      if (!coords || sizeof(coords) < 2)
        tag = (is_viewer ? "(*?,?)" : "(?, ?) ");
      else
        tag = (is_viewer
               ? sprintf("(*%d,%d)", coords[0], coords[1])
               : sprintf("(%d,%d) ", coords[0], coords[1]));

      // pad/truncate to a fixed 8-char column so columns stay aligned
      line += sprintf("%-8s", tag);
    }
    out += line + "\n";
  }

  return out;
}

/**
 * Box-drawing Unicode renderer: similar density to render_compact but
 * with proper line glyphs (─ │ ╱ ╲), crossed for doors, and a filled square
 * for every room, coloured by what it holds (the viewer, the coast, quests,
 * guards, enemies); ▲/▼ for stairs and □ for a quest waiting to be handed
 * in. Requires a UTF-8 capable client; falls back gracefully on 8-bit
 * terminals (the bytes are still printable, just not pretty).
 */
string render_unicode(mapping view)
{
  int width, height;
  int ** locations;
  int vx, vy;
  string out, line;
  int i, j, type;

  width  = view["width"];
  height = view["height"];
  locations = view["locations"];
  vx     = view["viewer_x"];
  vy     = view["viewer_y"];

  out = "";

  for (i = 0; i < height; i++)
  {
    line = "";
    for (j = 0; j < width; j++)
    {
      type = locations[i][j];

      if (i == vy && j == vx)
      {
        // ■ U+25A0 black square, in the viewer's colour
        line += "%^ORANGE%^" + chr(226) + chr(150) + chr(160) + "%^RESET%^";
        continue;
      }

      switch (type)
      {
        case CART_ROOM:
          // ■ U+25A0 black square
          line += chr(226) + chr(150) + chr(160);                                     break;
        case CART_HOME_ROOM:
        case CART_SERVICE_FIRST..CART_SERVICE_LAST:
          // house or service glyph, one column wide
          line += _service_glyph(type);                                               break;
        case CART_COAST_ROOM:
          // ■ U+25A0 black square, in the colour of the sea
          line += "%^BLUE%^" + chr(226) + chr(150) + chr(160) + "%^RESET%^";          break;
        case CART_WATER_ROOM:
          // ≈ U+2248 almost equal to, waves
          line += "%^BLUE%^" + chr(226) + chr(137) + chr(136) + "%^RESET%^";          break;
        case CART_BRIDGE_ROOM:
          // ≡ U+2261 identical to, planks
          line += "%^YELLOW%^" + chr(226) + chr(137) + chr(161) + "%^RESET%^";        break;
        case CART_UP_ROOM:
          // ▲ U+25B2 black up-pointing triangle
          line += chr(226) + chr(150) + chr(178);                                     break;
        case CART_DOWN_ROOM:
          // ▼ U+25BC black down-pointing triangle
          line += chr(226) + chr(150) + chr(188);                                     break;
        case CART_FINISH_QUEST_ROOM:
          // □ U+25A1 white square: the quest waits to be handed in
          line += "%^BOLD%^YELLOW%^" + chr(226) + chr(150) + chr(161) + "%^RESET%^"; break;
        case CART_QUEST_ROOM:
          // ■ U+25A0 black square, in the colour of what is there
          line += "%^BOLD%^YELLOW%^" + chr(226) + chr(150) + chr(160) + "%^RESET%^"; break;
        case CART_ADVENTURER_ROOM:
          line += "%^BOLD%^CYAN%^"   + chr(226) + chr(150) + chr(160) + "%^RESET%^"; break;
        case CART_GUARD_ROOM:
          line += "%^BOLD%^GREEN%^"  + chr(226) + chr(150) + chr(160) + "%^RESET%^"; break;
        case CART_ENEMY_ROOM:
          line += "%^BOLD%^RED%^"    + chr(226) + chr(150) + chr(160) + "%^RESET%^"; break;
        case CART_MAZE_ROOM:
          // ? — plain question mark, intentionally not a unicode glyph
          line += "%^BOLD%^MAGENTA%^?%^RESET%^";                                      break;
        case CART_HORIZONTAL_EXIT:
          // ─ U+2500 box drawings light horizontal
          line += chr(226) + chr(148) + chr(128);                                     break;
        case CART_VERTICAL_EXIT:
          // │ U+2502 box drawings light vertical
          line += chr(226) + chr(148) + chr(130);                                     break;
        case CART_SLASH_EXIT:
          // ╱ U+2571 box drawings light diagonal upper right to lower left
          line += chr(226) + chr(149) + chr(177);                                     break;
        case CART_BACKSLASH_EXIT:
          // ╲ U+2572 box drawings light diagonal upper left to lower right
          line += chr(226) + chr(149) + chr(178);                                     break;
        case CART_HORIZONTAL_DOOR:    line += CART_DOOR_GLYPH_H;                       break;
        case CART_VERTICAL_DOOR:      line += CART_DOOR_GLYPH_V;                       break;
        case CART_SLASH_DOOR:         line += CART_DOOR_GLYPH_SLASH;                   break;
        case CART_BACKSLASH_DOOR:     line += CART_DOOR_GLYPH_BSLASH;                  break;
        default:
          line += " ";                                                                break;
      }
    }
    out += line + "\n";
  }

  return out;
}

/**
 * Color-by-area renderer, the `map` command's default: the chunky `[ ]`
 * glyphs of render_ascii, with each location tinted with a palette
 * colour assigned to its `query_area_name()`. Lets the player see at a glance the boundary
 * between areas without losing any of the marker information.
 *
 * The palette is fixed (8 colours); if more areas appear in the same
 * view the palette wraps around. Areas are sorted by first appearance
 * in the grid so the colour mapping is stable from one view to the
 * next as long as the player is in the same neighbourhood.
 */
string render_color_by_area(mapping view)
{
  int width, height;
  int ** locations;
  object ** rooms;
  int vx, vy;
  string out, line;
  string * palette;
  mapping area_to_color;
  int i, j, type, palette_idx;
  string viewer_marker;

  width  = view["width"];
  height = view["height"];
  locations = view["locations"];
  rooms  = view["rooms"];
  vx     = view["viewer_x"];
  vy     = view["viewer_y"];

  // 8 distinct colours; non-bold + bold cycle. Avoid orange (used for
  // the viewer) and red (used for enemies) so meaning stays clear.
  palette = ({
    "%^CYAN%^",
    "%^GREEN%^",
    "%^YELLOW%^",
    "%^MAGENTA%^",
    "%^BLUE%^",
    "%^BOLD%^CYAN%^",
    "%^BOLD%^GREEN%^",
    "%^BOLD%^MAGENTA%^",
  });

  area_to_color = ([ ]);
  palette_idx   = 0;

  out = "";

  for (i = 0; i < height; i++)
  {
    line = "";
    for (j = 0; j < width; j++)
    {
      object room;
      string area_name, tint;

      type = locations[i][j];
      room = rooms[i][j];

      // pick a tint for the location based on its area
      tint = "";
      if (room)
      {
        area_name = room->query_area_name();
        if (area_name)
        {
          if (!area_to_color[area_name])
          {
            area_to_color[area_name] = palette[palette_idx % sizeof(palette)];
            palette_idx++;
          }
          tint = area_to_color[area_name];
        }
      }

      if (i == vy && j == vx)
      {
        // the viewer keeps its orange asterisk on top of the area tint, or of
        // the blue of a shore or of the water
        if (type == CART_COAST_ROOM || type == CART_WATER_ROOM ||
            view["viewer_in_water"])
          tint = "%^BLUE%^";
        if (strlen(tint))
          line += tint + "[%^RESET%^%^ORANGE%^*%^RESET%^" + tint + "]%^RESET%^";
        else
          line += "[%^ORANGE%^*%^RESET%^]";
        continue;
      }

      switch (type)
      {
        case CART_ROOM:
          line += (strlen(tint) ? tint + "[ ]%^RESET%^" : "[ ]");
          break;
        case CART_HOME_ROOM:
        case CART_SERVICE_FIRST..CART_SERVICE_LAST:
          line += (strlen(tint)
                   ? tint + "[" + _service_glyph(type) + "]%^RESET%^"
                   : "[" + _service_glyph(type) + "]");
          break;
        case CART_COAST_ROOM:
          line += "%^BLUE%^[ ]%^RESET%^";
          break;
        case CART_WATER_ROOM:
          line += "%^BLUE%^[~]%^RESET%^";
          break;
        case CART_BRIDGE_ROOM:
          line += "%^YELLOW%^[=]%^RESET%^";
          break;
        case CART_UP_ROOM:
          line += (strlen(tint) ? tint + "[^]%^RESET%^" : "[^]");
          break;
        case CART_DOWN_ROOM:
          line += (strlen(tint) ? tint + "[v]%^RESET%^" : "[v]");
          break;
        case CART_FINISH_QUEST_ROOM:
          line += "[%^BOLD%^YELLOW%^?%^RESET%^]";
          break;
        case CART_QUEST_ROOM:
          line += "[%^BOLD%^YELLOW%^!%^RESET%^]";
          break;
        case CART_ADVENTURER_ROOM:
          line += "[%^BOLD%^CYAN%^*%^RESET%^]";
          break;
        case CART_GUARD_ROOM:
          line += "[%^BOLD%^GREEN%^*%^RESET%^]";
          break;
        case CART_ENEMY_ROOM:
          line += "[%^BOLD%^RED%^*%^RESET%^]";
          break;
        case CART_MAZE_ROOM:
          line += "[%^BOLD%^MAGENTA%^?%^RESET%^]";
          break;
        case CART_HORIZONTAL_EXIT:
          line += "---";
          break;
        case CART_VERTICAL_EXIT:
          line += " | ";
          break;
        case CART_SLASH_EXIT:
          line += " / ";
          break;
        case CART_BACKSLASH_EXIT:
          line += " \\ ";
          break;
        case CART_HORIZONTAL_DOOR:
          line += "-" + CART_DOOR_GLYPH_H + "-";
          break;
        case CART_VERTICAL_DOOR:
          line += " " + CART_DOOR_GLYPH_V + " ";
          break;
        case CART_SLASH_DOOR:
          line += " " + CART_DOOR_GLYPH_SLASH + " ";
          break;
        case CART_BACKSLASH_DOOR:
          line += " " + CART_DOOR_GLYPH_BSLASH + " ";
          break;
        default:
          line += "   ";
          break;
      }
    }
    out += line + "\n";
  }

  return out;
}
