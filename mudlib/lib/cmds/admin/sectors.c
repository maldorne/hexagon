
#include <mud/cmd.h>
#include <sector/sector.h>

inherit CMD_BASE;

#define R   "%^BOLD%^RED%^"
#define Y   "%^BOLD%^YELLOW%^"
#define G   "%^BOLD%^GREEN%^"
#define RE  "%^RESET%^"

void setup()
{
  set_aliases(({ "sectors" }));
  set_usage("sectors\n" +
            "sectors settype <type> [<kind>] [<map>]\n" +
            "sectors settype <sx> <sy> <sz> <type> [<kind>] [<map>]\n" +
            "sectors verify <sx> <sy> <sz> [<map>]\n" +
            "sectors purge [<sx> <sy> <sz> [<sx2> <sy2> <sz2>]] [<map>]\n" +
            "sectors reindex [<map>]\n" +
            "sectors glyphs [<map>]\n" +
            "sectors lakes [<map>]\n" +
            "sectors docks [<map>]");
  set_help(
    "List the sectors loaded in the map system, set a sector's manual\n" +
    "type, audit a sector, purge stale index entries or index a whole map\n" +
    "again.\n" +
    "\n" +
    "  sectors                             list loaded sectors\n" +
    "  sectors settype <type> [<kind>]     set the type (and subtype) of the\n" +
    "                                      sector you are in\n" +
    "  sectors settype <sx> <sy> <sz> <t> [<kind>]\n" +
    "                                      set the sector at index (sx, sy, sz)\n" +
    "  sectors verify <sx> <sy> <sz>       report drift in one sector (read-only)\n" +
    "  sectors purge                       drop the ghost positions it finds\n" +
    "  sectors purge <sx> <sy> <sz> [<sx2> <sy2> <sz2>]\n" +
    "                                      the same, only in that sector or in\n" +
    "                                      the sectors between the two\n" +
    "  sectors reindex                     index every location of the map\n" +
    "                                      again, in the background\n" +
    "  sectors glyphs                      work out the world map glyph of\n" +
    "                                      every sector again, in the background\n" +
    "  sectors lakes                       fill again the water enclosed by\n" +
    "                                      each ring of lake shore (coast kind\n" +
    "                                      lake), in the background; a reindex\n" +
    "                                      does it at its end\n" +
    "  sectors docks                       list the sectors holding a dock and\n" +
    "                                      whether the map draws its pier arm;\n" +
    "                                      in red, those where it cannot be\n" +
    "                                      drawn (read-only, in the background;\n" +
    "                                      always scans, the player docks command\n" +
    "                                      keeps the last list)\n" +
    "\n" +
    "Coordinates are SECTOR indices (the ones shown by look / glance), not\n" +
    "location coordinates. The map defaults to the one you are standing in;\n" +
    "pass an explicit <map> as the last argument to target another one.\n" +
    "Type is one of: city, forest, coast, underground, empty, none, and the\n" +
    "terrains. A type may take a kind: coast (beach, marsh, bank) or mountain\n" +
    "(volcano), as in 'settype -32 -4 0 mountain volcano'; a kind alone\n" +
    "('settype beach') stands for its type with that kind. A manual\n" +
    "type only shows on the world map when the sector has no locations of its\n" +
    "own, or only underground ones at or above the surface (a cave inside\n" +
    "raised terrain: paint mountain or hills there; without a painted type\n" +
    "it takes mountain or hills from its neighbours). 'empty' and 'none'\n" +
    "draw nothing. The coords form creates the\n" +
    "sector.o if it does not exist yet, so a virgin part of the map can be\n" +
    "painted.\n");
}

// Every subtype a sector can be painted with; each is valid for one type only
// (checked by the sector). A kind may also be given in place of its type.
#define ALL_KINDS (SECTOR_COAST_KINDS + SECTOR_MOUNTAIN_KINDS)

private int _valid_type(string type)
{
  return member_array(type, SECTOR_MAP_COMPONENTS) != -1 ||
         member_array(type, ALL_KINDS) != -1 ||
         type == SECTOR_TYPE_EMPTY || type == SECTOR_TYPE_NONE ||
         type == "none";
}

private string _canon_type(string type)
{
  if (member_array(type, SECTOR_COAST_KINDS) != -1)
    return SECTOR_TYPE_COAST;
  if (member_array(type, SECTOR_MOUNTAIN_KINDS) != -1)
    return SECTOR_TYPE_MOUNTAIN;
  return type == "none" ? SECTOR_TYPE_NONE : type;
}

// The map to operate on: an explicit name when the caller gave one, else the
// map of the location the player is standing in (falling back to "default"
// when they are not in a location).
private string _resolve_map(object me, string explicit)
{
  object env;

  if (explicit && strlen(explicit))
    return explicit;

  env = environment(me);
  return (env && env->query_location()) ? env->query_map_name() : "default";
}

// ===== verify: read-only drift audit of one sector =====
private int do_verify(object me, string * tokens)
{
  string game, map_name;
  int x, y, z;
  mapping report;
  mixed * stale;
  string * orphans;
  int i;

  if (sizeof(tokens) != 4 && sizeof(tokens) != 5)
  {
    notify_fail("Usage: sectors verify <sx> <sy> <sz> [<map>]\n");
    return 0;
  }

  if (sscanf(tokens[1], "%d", x) != 1 ||
      sscanf(tokens[2], "%d", y) != 1 ||
      sscanf(tokens[3], "%d", z) != 1)
  {
    notify_fail("Coordinates must be integers.\n");
    return 0;
  }

  game = game_name(me);
  if (!strlen(game))
  {
    notify_fail("Cannot infer game from your current environment. " +
                "Stand inside a game first.\n");
    return 0;
  }
  map_name = _resolve_map(me, sizeof(tokens) == 5 ? tokens[4] : nil);

  report = load_object(SECTORS_HANDLER)->verify_sector(game, map_name, x, y, z);
  if (!report)
  {
    write("No sector.o at (" + x + "," + y + "," + z + ") in map '" +
          map_name + "'.\n");
    return 1;
  }

  stale = report["stale"];
  orphans = report["orphans"];

  write("Sector (" + x + "," + y + "," + z + ") in " + game + "/" + map_name +
        ": " + report["total"] + " indexed position" +
        (report["total"] == 1 ? "" : "s") + ".\n");

  if (!sizeof(stale) && !sizeof(orphans))
  {
    write(" " + G + "Clean" + RE + ": no drift.\n");
    return 1;
  }

  for (i = 0; i < sizeof(stale); i++)
    write(" " + R + "!" + RE + " " + stale[i][0] + " -> " + stale[i][1] +
          "  (" + stale[i][2] + ")\n");

  for (i = 0; i < sizeof(orphans); i++)
    write(" " + Y + "?" + RE + " orphan pointer file " + orphans[i] +
          ".o (no index entry)\n");

  write(" " + sizeof(stale) + " stale, " + sizeof(orphans) +
        " orphan. Run 'sectors purge" +
        (sizeof(tokens) == 5 ? " " + map_name : "") + "' to clean.\n");
  return 1;
}

/**
 * Called back by the sectors handler (list_docks) with the sectors holding a
 * dock: tells whoever asked the report of the world map handler.
 */
void show_docks(object who, string game, string map_name, mixed * docks)
{
  if (who)
    tell_object(who, load_object(WORLDMAP_HANDLER)->dock_report(game,
                  map_name, docks));
}

static int cmd(string str, object me, string verb)
{
  string * tokens;
  mapping sectors;
  string * keys;
  int i, j;

  tokens = explode(str ? str : "", " ") - ({ "" });

  // ===== verify =====
  if (sizeof(tokens) && tokens[0] == "verify")
    return do_verify(me, tokens);

  // ===== settype =====
  if (sizeof(tokens) && tokens[0] == "settype")
  {
    string game, map_name, type, kind;
    string * rest;
    int x, y, z;
    object env, sector;

    game = game_name(me);
    if (!strlen(game))
    {
      notify_fail("Cannot infer game from your current environment. " +
                  "Stand inside a game first.\n");
      return 0;
    }

    // settype <type> [<kind>] [<map>]  -> the sector we stand in. Convert the
    // location's world coordinates into the sector index the map system keys on.
    // settype <sx> <sy> <sz> <type> [<kind>] [<map>]  -> sector indices.
    // After the type, a word that is a known kind is the kind; any other is
    // the map.
    if (sizeof(tokens) >= 2 && sscanf(tokens[1], "%d", x) == 1)
    {
      if (sizeof(tokens) < 5 || sscanf(tokens[2], "%d", y) != 1 ||
          sscanf(tokens[3], "%d", z) != 1)
      {
        notify_fail("Usage: sectors settype [<sx> <sy> <sz>] <type> " +
                    "[<kind>] [<map>]\n");
        return 0;
      }
      type = tokens[4];
      rest = tokens[5..];
      map_name = nil;
    }
    else if (sizeof(tokens) >= 2)
    {
      int * coords;
      env = environment(me);
      if (!env || !env->query_location() || !env->query_coordinates())
      {
        notify_fail("You are not standing in a location with coordinates. " +
                    "Use 'sectors settype <sx> <sy> <sz> <type>'.\n");
        return 0;
      }
      coords = env->query_coordinates();
      x = SECTOR_INDEX(coords[0]);
      y = SECTOR_INDEX(coords[1]);
      z = SECTOR_INDEX(coords[2]);
      map_name = env->query_map_name();
      type = tokens[1];
      rest = tokens[2..];
    }
    else
    {
      notify_fail("Usage: sectors settype [<sx> <sy> <sz>] <type> " +
                  "[<kind>] [<map>]\n");
      return 0;
    }

    kind = SECTOR_KIND_NONE;
    if (sizeof(rest) && member_array(rest[0], ALL_KINDS) != -1)
    {
      kind = rest[0];
      rest = rest[1..];
    }
    if (sizeof(rest) > 1)
    {
      notify_fail("Usage: sectors settype [<sx> <sy> <sz>] <type> " +
                  "[<kind>] [<map>]\n");
      return 0;
    }
    if (sizeof(rest))
      map_name = rest[0];
    map_name = _resolve_map(me, map_name);

    if (!_valid_type(type))
    {
      notify_fail("Unknown type '" + type + "'. One of: city, forest, " +
                  "coast, beach, marsh, bank, volcano, underground, farm, mine, plains, tundra, swamp, desert, hills, mountain, " +
                  "taiga, ruins, empty, none.\n");
      return 0;
    }

    // beach, marsh, bank and volcano also work as a type: shorthand for
    // the type they belong to plus that kind
    if (!strlen(kind) && member_array(type, ALL_KINDS) != -1)
      kind = type;
    type = _canon_type(type);

    if (strlen(kind) && !load_object(SECTOR_STORAGE_OBJECT)->valid_kind(type, kind))
    {
      notify_fail("A " + (strlen(type) ? type : "none") + " sector cannot be '" +
                  kind + "'.\n");
      return 0;
    }

    sector = load_object(SECTORS_HANDLER)->set_sector_manual_type(
               game, map_name, x, y, z, type, kind);

    if (!sector)
    {
      notify_fail("Could not resolve a sector for that coordinate.\n");
      return 0;
    }

    write("Set manual type of sector (" + x + "," + y + "," + z +
          ") in map '" + map_name + "' to '" +
          (strlen(type) ? type : "none") +
          (strlen(kind) ? " (" + kind + ")" : "") + "'.\n");
    return 1;
  }

  // ===== purge (ghost / drift cleanup) =====
  if (sizeof(tokens) && tokens[0] == "purge")
  {
    string game, map_name;
    int count, i, n;
    int * coords;

    game = game_name(me);
    if (!strlen(game))
    {
      notify_fail("Cannot infer game from your current environment. " +
                  "Stand inside a game first.\n");
      return 0;
    }

    // leading integers are sector indices: one sector, or two corners
    coords = ({ });
    for (i = 1; i < sizeof(tokens) && sizeof(coords) < 6; i++)
    {
      if (sscanf(tokens[i], "%d", n) != 1)
        break;
      coords += ({ n });
    }
    if (sizeof(coords) && sizeof(coords) != 3 && sizeof(coords) != 6)
    {
      notify_fail("Usage: sectors purge [<sx> <sy> <sz> [<sx2> <sy2> <sz2>]] " +
                  "[<map>]\n");
      return 0;
    }

    map_name = _resolve_map(me, i < sizeof(tokens) ? tokens[i] : nil);

    if (sizeof(coords))
      count = load_object(SECTORS_HANDLER)->purge_drift(game, map_name, me,
                coords[0 .. 2], sizeof(coords) == 6 ? coords[3 .. 5] : nil);
    else
      count = load_object(SECTORS_HANDLER)->purge_drift(game, map_name, me);
    write("Checking " + count + " sector" + (count == 1 ? "" : "s") +
          " of map '" + map_name + "' for stale positions, in the " +
          "background.\n");
    return 1;
  }

  // ===== reindex (every location of the map, added again) =====
  if (sizeof(tokens) && tokens[0] == "reindex")
  {
    string game, map_name;
    int count;

    game = game_name(me);
    if (!strlen(game))
    {
      notify_fail("Cannot infer game from your current environment. " +
                  "Stand inside a game first.\n");
      return 0;
    }

    map_name = _resolve_map(me, sizeof(tokens) >= 2 ? tokens[1] : nil);

    count = load_object(SECTORS_HANDLER)->reindex_map(game, map_name, me);
    write("Reindexing map '" + map_name + "' (" + count + " sector" +
          (count == 1 ? "" : "s") + ") in the background.\n");
    return 1;
  }

  // ===== glyphs (every sector's world map glyph, worked out again) =====
  if (sizeof(tokens) && tokens[0] == "glyphs")
  {
    string game, map_name;
    int count;

    game = game_name(me);
    if (!strlen(game))
    {
      notify_fail("Cannot infer game from your current environment. " +
                  "Stand inside a game first.\n");
      return 0;
    }

    map_name = _resolve_map(me, sizeof(tokens) >= 2 ? tokens[1] : nil);

    count = load_object(SECTORS_HANDLER)->refresh_glyphs(game, map_name, me);
    write("Working out the glyph of " + count + " sector" +
          (count == 1 ? "" : "s") + " of map '" + map_name +
          "', in the background.\n");
    return 1;
  }

  // ===== lakes (the water enclosed by each ring of lake shore) =====
  if (sizeof(tokens) && tokens[0] == "lakes")
  {
    string game, map_name;
    int count;

    game = game_name(me);
    if (!strlen(game))
    {
      notify_fail("Cannot infer game from your current environment. " +
                  "Stand inside a game first.\n");
      return 0;
    }

    map_name = _resolve_map(me, sizeof(tokens) >= 2 ? tokens[1] : nil);

    count = load_object(SECTORS_HANDLER)->fill_lakes(game, map_name, me);
    write("Looking for lake shores in " + count + " sector" +
          (count == 1 ? "" : "s") + " of map '" + map_name +
          "', in the background.\n");
    return 1;
  }

  // ===== docks (sectors with a dock, read-only report) =====
  if (sizeof(tokens) && tokens[0] == "docks")
  {
    string game, map_name;
    int count;

    game = game_name(me);
    if (!strlen(game))
    {
      notify_fail("Cannot infer game from your current environment. " +
                  "Stand inside a game first.\n");
      return 0;
    }

    map_name = _resolve_map(me, sizeof(tokens) >= 2 ? tokens[1] : nil);

    count = load_object(SECTORS_HANDLER)->list_docks(game, map_name, me,
                                                   this_object(), "show_docks", 1);
    write("Looking for docks in " + count + " sector" +
          (count == 1 ? "" : "s") + " of map '" + map_name +
          "', in the background.\n");
    return 1;
  }

  // ===== list =====
  sectors = load_object(SECTORS_HANDLER)->query_loaded_sectors();

  if (!sectors || !map_sizeof(sectors))
  {
    write("No sectors loaded.\n");
    return 1;
  }

  write("Sectors loaded:\n");
  keys = keys(sectors);

  for (i = 0; i < sizeof(keys); i++)
  {
    mapping nodes;
    string * coords;
    string manual;

    manual = sectors[keys[i]]->query_manual_type();
    if (strlen(sectors[keys[i]]->query_manual_kind()))
      manual += " " + sectors[keys[i]]->query_manual_kind();

    // What a sector knows is the coordinates it indexes, not what happens to
    // be in memory: the whole point of the index is answering without loading
    // anything, so the listing reports the persisted nodes.
    nodes = sectors[keys[i]]->query_nodes();
    coords = nodes ? map_indices(nodes) : ({ });

    write(" - %^GREEN%^" + keys[i] + "%^RESET%^" +
          "  (" + sizeof(coords) + " coord" +
          (sizeof(coords) == 1 ? "" : "s") + ")" +
          (strlen(manual) ? "  (manual: " + manual + ")" : "") + "\n");

    for (j = 0; j < sizeof(coords); j++)
      write("   - %^BOLD%^" + coords[j] + "%^RESET%^ -> " +
            nodes[coords[j]]["file"] +
            (nodes[coords[j]]["maze"] ? "  %^YELLOW%^(maze)%^RESET%^" : "") +
            "\n");
  }

  return 1;
}
