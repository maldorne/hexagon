// World-map renderer. Draws a sector-scale bird's-eye map — one glyph
// per 10x10 sector — around a given world coordinate. Called from
// player and admin commands, and from anything that wants to
// show a snapshot of the surrounding territory: quest handers, travel
// commands, gazetteer entries, etc.
//
// Layers:
//   1. Compute the sector index for the target coord and clip a
//      viewport of `width x height` sectors centred on it.
//   2. For each sector in the viewport, take the glyph code its map's index
//      holds (/lib/location/map-index.c), written whenever the sector changes
//      (see sector_glyph here and save_me() of /lib/location/sector.c):
//      drawing a map loads no sector and works no glyph out.
//   3. A sector's glyph comes from its dominant type (query_sector_type) and
//      its border crossings: city sectors are a solid block (with an optional
//      wall overlay), or the bold green forest glyph when half or more of
//      their city locations are forest; road/path sectors are box-drawing
//      joins, one light line for both (see _arms_code).
//      A coast is a closed shoreline of at most two arms per sector that
//      wins over roads and rivers; a road reaching it, or a dock, adds a
//      third (see _shore_code). Where a river flows into a coast sector (a
//      river mouth) the shore line is drawn with the river's double line
//      meeting it (see _mouth_glyph).
//      Rivers (the swum exits of flowing water, see sector.c query_border_rivers)
//      are drawn the same way in blue, over roads, farmland, mines and open land but
//      under cities, forests, taiga, mountains and swamps; where a road crosses
//      a straight river it is a bridge (see bridge_code).
//   4. Where a city wall meets a road, the wall glyph swaps to a wall/road
//      hybrid so the road visibly enters the settlement.
//   5. Overwrite the viewer's own sector with '@'.
//
// Sector storage is looked up through the maps handler, which already
// caches loaded sector objects. To avoid repeated file_size probes for
// non-existent sectors within one render, we memoise the sector lookup
// inside this handler for the duration of a single render() call.

#include <mud/config.h>
#include <sector/sector.h>
#include <maps/glyphs.h>
#include <room/location.h>
#include <areas/area.h>

inherit "/lib/core/object.c";

// ---------------------------------------------------------------
//  Glyph table
// ---------------------------------------------------------------

#define GLYPH_EMPTY       " "
#define GLYPH_PLAYER      "@"

// Toggle for the decorative city-wall overlay (see _overlay_city_walls).
// Walls are a post-processing pass drawn AROUND contiguous city regions
// to highlight where a settlement is; they do not correspond one-to-one
// with the underlying sectors. Set to 0 to render cities as plain solid
// blocks with no surrounding wall.
#define WORLDMAP_CITY_WALLS 0

// Toggle for the river line: 1 draws rivers with double box lines, 0 with
// single ones. Either way they are blue.
#define WORLDMAP_RIVER_DOUBLE 1

// Colour of the river line.
#define COLOUR_RIVER  "%^BLUE%^"

// A river that never reaches a border of its sector (it starts and ends in it).
#define GLYPH_RIVER_SPOT (chr(194) + chr(176))     // U+00B0 degree sign

// A lake: the islet's white circle in the colour of the coast shores.
#define GLYPH_LAKE       GLYPH_SHORE_SPOT

// The swell drawn on some of the sea: how many sectors out from a coast the
// sea reaches, and one sector in how many of them shows a wave.
#define GLYPH_SEA_WAVE    ("%^CYAN%^~%^RESET%^")
#define SEA_WAVE_REACH    3
#define SEA_WAVE_ONE_IN   3

// per-render sector cache. Reset at the top of every render(); safe
// because DGD executes each mudlib call chain atomically — there is no
// interleaving of two renders on the same handler.
private mapping sector_cache;
// Same lifetime: the border summaries and the river flag of each sector, which
// cost a walk over the whole exit graph and are asked for several times.
private mapping border_cache;
// The sectors handler, looked up once per render (load_object is costly).
private object sectors;
// Same for the areas handler.
private object areas;
// The level of the map being drawn, from its world map index:
// ([ sy : ([ sx : ({ glyph code, city directory }) ]) ]).
private mapping index_level;

// Every glyph a sector can show, as it is drawn, indexed by its code (see
// MAP_GLYPH_* in include/maps/glyphs.h). Built once, so the chr() sequences
// of the glyph header are evaluated a single time.
private string * glyphs;

/**
 * The shoreline glyph for a set of arms (n*8 + s*4 + e*2 + w): the light line
 * of a way with its corners rounded, or a dot for a coast with no arm.
 */
private string _shore_glyph(int arms)
{
  string * table;

  switch (arms)
  {
    case 0:  return GLYPH_SHORE_SPOT;
    case 5:  return GLYPH_SHORE_ARC_SW;
    case 6:  return GLYPH_SHORE_ARC_SE;
    case 9:  return GLYPH_SHORE_ARC_NW;
    case 10: return GLYPH_SHORE_ARC_NE;
  }
  table = BOX_GLYPHS_INDEXED;
  return table[((arms >> 3) & 1) * 27 + ((arms >> 2) & 1) * 9 +
               ((arms >> 1) & 1) * 3 + (arms & 1)];
}

/**
 * The glyph of a river mouth: the single shoreline of `arms` with the double
 * line of a river arriving from `side` (0 n, 1 s, 2 e, 3 w). Only a straight
 * or one-armed shoreline met from a side it does not run along has one; any
 * other combination (a bend, a three-armed shore, a river along the shore)
 * has no mixed box glyph and gives "".
 */
private string _mouth_glyph(int arms, int side)
{
  switch (arms)
  {
    case 3:  return side == 0 ? GLYPH_MOUTH_N_EW : side == 1 ? GLYPH_MOUTH_S_EW : "";
    case 2:  return side == 0 ? GLYPH_MOUTH_N_E  : side == 1 ? GLYPH_MOUTH_S_E  : "";
    case 1:  return side == 0 ? GLYPH_MOUTH_N_W  : side == 1 ? GLYPH_MOUTH_S_W  : "";
    case 12: return side == 2 ? GLYPH_MOUTH_E_NS : side == 3 ? GLYPH_MOUTH_W_NS : "";
    case 8:  return side == 2 ? GLYPH_MOUTH_E_N  : side == 3 ? GLYPH_MOUTH_W_N  : "";
    case 4:  return side == 2 ? GLYPH_MOUTH_E_S  : side == 3 ? GLYPH_MOUTH_W_S  : "";
  }
  return "";
}

void create()
{
  string * way_table, * river_table, * colours;
  int i, n, s, e, w;

  ::create();
  sector_cache = ([ ]);
  border_cache = ([ ]);

  // the box tables are indexed n*27 + s*9 + e*3 + w (an arm weighs 0, 1 or
  // 2) and n*8 + s*4 + e*2 + w; the map draws every way with a light line
  way_table = BOX_GLYPHS_INDEXED;
  river_table = BOX_GLYPHS_DOUBLE;

  glyphs = MAP_GLYPHS + allocate(MAP_GLYPH_COUNT - sizeof(MAP_GLYPHS));

  // terrain kinds; ORANGE is the dark yellow of the ANSI palette, the closest
  // thing to brown (see /lib/handlers/terminal.c)
  glyphs[MAP_GLYPH_PLAINS_A] = GLYPH_MAP_PLAINS_A;
  glyphs[MAP_GLYPH_PLAINS_B] = GLYPH_MAP_PLAINS_B;
  glyphs[MAP_GLYPH_TUNDRA_A] = "%^BOLD%^" + GLYPH_MAP_PLAINS_A + "%^RESET%^";
  glyphs[MAP_GLYPH_TUNDRA_B] = "%^BOLD%^" + GLYPH_MAP_PLAINS_B + "%^RESET%^";
  glyphs[MAP_GLYPH_SWAMP]    = "%^GREEN%^" + GLYPH_MAP_SWAMP + "%^RESET%^";
  glyphs[MAP_GLYPH_MOUNTAIN] = "%^ORANGE%^" + GLYPH_MAP_MOUNTAIN + "%^RESET%^";
  glyphs[MAP_GLYPH_VOLCANO]  = COLOUR_MAP_VOLCANO + GLYPH_MAP_MOUNTAIN + "%^RESET%^";
  glyphs[MAP_GLYPH_HILLS]    = "%^ORANGE%^" + GLYPH_MAP_HILLS + "%^RESET%^";
  glyphs[MAP_GLYPH_TAIGA] = "%^GREEN%^" + GLYPH_MAP_TAIGA + "%^RESET%^";
  glyphs[MAP_GLYPH_RUINS]    = GLYPH_MAP_RUINS;
  glyphs[MAP_GLYPH_MINE]     = COLOUR_MAP_MINE + GLYPH_MAP_MINE + "%^RESET%^";
  glyphs[MAP_GLYPH_DESERT]   = COLOUR_MAP_DESERT + GLYPH_MAP_DESERT + "%^RESET%^";
  glyphs[MAP_GLYPH_LAKE]     = COLOUR_SHORE_COAST + GLYPH_LAKE + "%^RESET%^";
  // a coast or a beach whose stored code predates its shoreline arms
  glyphs[MAP_GLYPH_COAST]    = COLOUR_SHORE_COAST + GLYPH_BOX_1100 + "%^RESET%^";
  glyphs[MAP_GLYPH_BEACH]    = COLOUR_SHORE_BEACH + GLYPH_BOX_1100 + "%^RESET%^";

  // the shoreline of each kind of coast, one glyph per set of arms; a beach in
  // the colour of sand, a marsh in the colour of the swamp
  colours = ({ COLOUR_SHORE_COAST, COLOUR_SHORE_BEACH, COLOUR_SHORE_MARSH });
  for (i = 0; i < MAP_SHORE_KINDS; i++)
    for (n = 0; n < MAP_SHORE_ARMS; n++)
      glyphs[MAP_GLYPH_SHORE + i * MAP_SHORE_ARMS + n] =
        colours[i] + _shore_glyph(n) + "%^RESET%^";

  // the river mouths: the shoreline in its colour with the river's line in it
  for (i = 0; i < MAP_SHORE_KINDS; i++)
    for (n = 0; n < MAP_SHORE_ARMS; n++)
      for (s = 0; s < MAP_MOUTH_SIDES; s++)
        if (strlen(_mouth_glyph(n, s)))
          glyphs[MAP_GLYPH_MOUTH + (i * MAP_SHORE_ARMS + n) * MAP_MOUTH_SIDES + s] =
            colours[i] + _mouth_glyph(n, s) + "%^RESET%^";

  // a bridge is part of the road, so it is drawn in the road's plain colour
  glyphs[MAP_GLYPH_BRIDGE_V] =
    (WORLDMAP_RIVER_DOUBLE ? GLYPH_CROSS_DBL_V : GLYPH_BOX_1111);
  glyphs[MAP_GLYPH_BRIDGE_H] =
    (WORLDMAP_RIVER_DOUBLE ? GLYPH_CROSS_DBL_H : GLYPH_BOX_1111);

  for (i = 0; i < 16; i++)
  {
    n = (i >> 3) & 1;
    s = (i >> 2) & 1;
    e = (i >> 1) & 1;
    w = i & 1;
    glyphs[MAP_GLYPH_WAYS + i] = way_table[n * 27 + s * 9 + e * 3 + w];
    // a river with no arm starts and ends in its sector; one arm alone is the
    // full line of its axis (there is no half-line in the double set)
    glyphs[MAP_GLYPH_RIVERS + i] = COLOUR_RIVER +
      (!i ? GLYPH_RIVER_SPOT :
       (WORLDMAP_RIVER_DOUBLE ? river_table[i] :
        way_table[n * 27 + s * 9 + e * 3 + w])) + "%^RESET%^";
  }
}

// Memoised sect->query_border_ways() / query_border_rivers() / has_river() for
// the sector at (sx, sy, sz), keyed by `kind` and the coordinates.
private mixed _memo(string kind, object sect, int sx, int sy, int sz)
{
  string key;
  mixed value;

  key = kind + sx + "_" + sy + "_" + sz;
  if (!undefinedp(border_cache[key]))
    return border_cache[key];

  switch (kind)
  {
    case "w": value = sect->query_border_ways(); break;
    case "r": value = sect->query_border_rivers(); break;
    case "l": value = sect->count_lake_cells(); break;
    default:  value = sect->has_river(); break;
  }

  // a nil result is stored as an empty mapping (callers treat both alike)
  if (value == nil)
    value = ([ ]);
  border_cache[key] = value;
  return value;
}

// Load the sector at (sx, sy, sz), or nil if no sector.o exists.
// Memoised for the current render pass — the same neighbour sector is
// consulted by the four wall/road decisions around it.
private object cached_sector(string game, string map_name,
                             int sx, int sy, int sz)
{
  string key;
  object sect;

  key = sx + "_" + sy + "_" + sz;
  if (!undefinedp(sector_cache[key]))
    return sector_cache[key];
  if (sector_cache["none" + key])
    return nil;

  // nil when the sector.o does not exist: a coordinate nobody ever wrote is
  // drawn as empty space, not materialised on disk. A sector already in memory
  // is returned without asking the file system, the costly part of a render.
  sect = sectors->query_sector_for_coord(
           game, map_name, sx * SECTOR_SIZE, sy * SECTOR_SIZE, sz * SECTOR_SIZE);

  // storing nil in a mapping deletes the key, so a missing sector is
  // remembered under its own key
  if (sect)
    sector_cache[key] = sect;
  else
    sector_cache["none" + key] = 1;
  return sect;
}

private string neighbour_type(string game, string map_name,
                              int sx, int sy, int sz, int dx, int dy)
{
  object sect;
  sect = cached_sector(game, map_name, sx + dx, sy + dy, sz);
  if (!sect) return SECTOR_TYPE_NONE;
  return sect->query_sector_type();
}

// Weight of the way crossing border `b`: 1 if a path or a road crosses it
// (both are drawn with one light line), else 0.
private int _border_weight(mapping borders, string b)
{
  return (mappingp(borders) && arrayp(borders[b]) && sizeof(borders[b])) ? 1 : 0;
}

// Whether any border of this sector carries a way the map draws.
private int _has_drawn_way(mapping borders)
{
  return _border_weight(borders, SECTOR_BORDER_N) ||
         _border_weight(borders, SECTOR_BORDER_S) ||
         _border_weight(borders, SECTOR_BORDER_E) ||
         _border_weight(borders, SECTOR_BORDER_W);
}

// Weight of one arm, reconciled with the neighbour across that border. The
// arm is drawn if EITHER this sector or the neighbour records a way on the
// shared border, so asymmetric border data still joins up instead of leaving
// a broken line.
private int _arm_weight(mapping borders, string own_border,
                        string game, string map_name,
                        int nsx, int nsy, int nsz, string opp_border)
{
  int own, nb;
  object neigh;

  own = _border_weight(borders, own_border);
  neigh = cached_sector(game, map_name, nsx, nsy, nsz);
  nb = neigh ? _border_weight(_memo("w", neigh, nsx, nsy, nsz), opp_border) : 0;
  return (nb > own) ? nb : own;
}

// The arm weights of a road/path sector as ({ n, s, e, w }), each 0 (none) or
// 1 (a way), taken from this sector's border crossings and reconciled with
// its neighbours.
private int * way_arms(object sect, string game, string map_name,
                       int sx, int sy, int sz)
{
  mapping borders;

  borders = _memo("w", sect, sx, sy, sz);
  if (!mappingp(borders)) borders = ([ ]);

  return ({
    _arm_weight(borders, SECTOR_BORDER_N, game, map_name, sx, sy + 1, sz, SECTOR_BORDER_S),
    _arm_weight(borders, SECTOR_BORDER_S, game, map_name, sx, sy - 1, sz, SECTOR_BORDER_N),
    _arm_weight(borders, SECTOR_BORDER_E, game, map_name, sx + 1, sy, sz, SECTOR_BORDER_W),
    _arm_weight(borders, SECTOR_BORDER_W, game, map_name, sx - 1, sy, sz, SECTOR_BORDER_E)
  });
}

// The part of a way or river code that says which arms ({ n, s, e, w }) it
// draws. A way with a single arm is a half-line stub (a dead-end).
//
// Neighbour convention (from guess_coordinates): north = larger y, south =
// smaller y, east = larger x, west = smaller x.
private int _arms_code(int * arms)
{
  return (arms[0] ? 8 : 0) + (arms[1] ? 4 : 0) + (arms[2] ? 2 : 0) +
         (arms[3] ? 1 : 0);
}

// Whether the sector at (nsx, nsy, nsz) records a river on its `opp_border`.
private int _neighbour_river(string game, string map_name,
                             int nsx, int nsy, int nsz, string opp_border)
{
  object neigh;
  mapping nb;

  neigh = cached_sector(game, map_name, nsx, nsy, nsz);
  if (!neigh)
    return 0;
  nb = _memo("r", neigh, nsx, nsy, nsz);
  return mappingp(nb) && arrayp(nb[opp_border]) && sizeof(nb[opp_border]);
}

// The arms of a river sector as ({ n, s, e, w }), each 0 or 1. An arm is
// drawn if either this sector or the neighbour across it records the river on
// the shared border, so a river never breaks at a sector seam.
private int * river_arms(object sect, string game, string map_name,
                         int sx, int sy, int sz)
{
  mapping borders;
  int n, s, e, w;

  borders = _memo("r", sect, sx, sy, sz);
  if (!mappingp(borders)) borders = ([ ]);

  n = (arrayp(borders[SECTOR_BORDER_N]) && sizeof(borders[SECTOR_BORDER_N])) ||
      _neighbour_river(game, map_name, sx, sy + 1, sz, SECTOR_BORDER_S);
  s = (arrayp(borders[SECTOR_BORDER_S]) && sizeof(borders[SECTOR_BORDER_S])) ||
      _neighbour_river(game, map_name, sx, sy - 1, sz, SECTOR_BORDER_N);
  e = (arrayp(borders[SECTOR_BORDER_E]) && sizeof(borders[SECTOR_BORDER_E])) ||
      _neighbour_river(game, map_name, sx + 1, sy, sz, SECTOR_BORDER_W);
  w = (arrayp(borders[SECTOR_BORDER_W]) && sizeof(borders[SECTOR_BORDER_W])) ||
      _neighbour_river(game, map_name, sx - 1, sy, sz, SECTOR_BORDER_E);

  return ({ n, s, e, w });
}

// The code of a sector a road and a river both cross. `road` and `river` are
// the arms of each: a river running one way only (one or both of its arms,
// as where it rises or meets another) with the road reaching both of its
// banks is a bridge, whatever other arms the road has; otherwise the river is
// drawn, so it reads unbroken from source to mouth.
private int bridge_code(int * road, int * river)
{
  int river_h, river_v;

  river_h = (river[2] || river[3]) && !river[0] && !river[1];
  river_v = (river[0] || river[1]) && !river[2] && !river[3];

  if (river_v && road[2] && road[3])
    return MAP_GLYPH_BRIDGE_V;
  if (river_h && road[0] && road[1])
    return MAP_GLYPH_BRIDGE_H;

  return MAP_GLYPH_RIVERS + _arms_code(river);
}


/**
 * Which of the two plains glyphs a sector shows: a hash of its coordinates, so
 * the choice looks random but is the same on every redraw.
 */
private int _plains_code(int sx, int sy, int sz)
{
  int h;

  h = sx * 374761393 + sy * 668265263 + sz * 1274126177;
  h = h ^ (h >> 13);
  h = h * 1103515245 + 12345;
  h = h ^ (h >> 16);
  return (h & 1) ? MAP_GLYPH_PLAINS_B : MAP_GLYPH_PLAINS_A;
}

// A sector with more locations than this carrying the ruins component draws
// the ruins glyph over everything but a city.
#define RUINS_OVERRIDE_MIN 5
// lake cells that draw the lake over any terrain of the sector
#define LAKE_OVERRIDE_MIN 10

// prototype: _is_coast asks whether a neighbour is open sea
private int _is_sea(string game, string map_name, int sx, int sy, int sz);

// Whether the sector at (sx, sy, sz) holds LAKE_WATER_MIN lake cells or more
// and is not a city.
private int _is_open_lake(string game, string map_name, int sx, int sy, int sz)
{
  object sect;

  sect = cached_sector(game, map_name, sx, sy, sz);
  return sect && !sect->has_locations_of_type(SECTOR_TYPE_CITY) &&
         _memo("l", sect, sx, sy, sz) >= LAKE_WATER_MIN;
}

/**
 * Whether the sector at (sx, sy, sz) is the water of a big lake: it holds
 * LAKE_WATER_MIN lake cells or more and is not a city, or it holds some and
 * three of its sides are such water. A strip of shore one sector wide that
 * reaches into the lake is too thin to draw, so the shoreline goes round it.
 */
private int _is_lake_water(string game, string map_name, int sx, int sy, int sz)
{
  object sect;

  if (_is_open_lake(game, map_name, sx, sy, sz))
    return 1;

  sect = cached_sector(game, map_name, sx, sy, sz);
  if (!sect || sect->has_locations_of_type(SECTOR_TYPE_CITY) ||
      !_memo("l", sect, sx, sy, sz))
    return 0;

  return _is_open_lake(game, map_name, sx, sy + 1, sz) +
         _is_open_lake(game, map_name, sx, sy - 1, sz) +
         _is_open_lake(game, map_name, sx + 1, sy, sz) +
         _is_open_lake(game, map_name, sx - 1, sy, sz) >= 3;
}

/**
 * Whether the sector at (sx, sy, sz) is the rim of a big lake: it is not lake
 * water and one of its eight neighbours is. The shore wins over a city, as a
 * town's docks do on the sea coast.
 */
private int _is_lake_rim(string game, string map_name, int sx, int sy, int sz)
{
  object sect;
  string key;
  int dx, dy, rim;

  key = "m" + sx + "_" + sy + "_" + sz;
  if (!undefinedp(border_cache[key]))
    return border_cache[key];

  sect = cached_sector(game, map_name, sx, sy, sz);
  if (sect && !_is_lake_water(game, map_name, sx, sy, sz))
    for (dx = -1; dx <= 1 && !rim; dx++)
      for (dy = -1; dy <= 1 && !rim; dy++)
        if ((dx || dy) &&
            _is_lake_water(game, map_name, sx + dx, sy + dy, sz))
          rim = 1;

  border_cache[key] = rim;
  return rim;
}

/**
 * Whether the sector at (sx, sy, sz) is open water for the arms of a shoreline:
 * sea (see _is_sea) or the water of a big lake.
 */
private int _is_water(string game, string map_name, int sx, int sy, int sz)
{
  return _is_sea(game, map_name, sx, sy, sz) ||
         _is_lake_water(game, map_name, sx, sy, sz);
}

/**
 * Whether the sector at (sx, sy, sz) meets the sea on its own: coast is its
 * main terrain, or it holds some shore of the sea and one of its four sides
 * is open sea. A river bank is not part of the shoreline of the sea, nor is a
 * sector that is the water of a big lake (see _is_lake_water).
 */
private int _is_shore(string game, string map_name, int sx, int sy, int sz)
{
  object sect;

  sect = cached_sector(game, map_name, sx, sy, sz);
  if (!sect || sect->query_bank())
    return 0;

  // the water of a big lake is water, whatever shore crosses it
  if (_is_lake_water(game, map_name, sx, sy, sz))
    return 0;

  // its main terrain, or the type painted on a sector with no locations
  if (sect->query_sector_type() == SECTOR_TYPE_COAST)
    return 1;

  if (!sect->has_locations_of_type(SECTOR_TYPE_COAST))
    return 0;

  return _is_sea(game, map_name, sx, sy + 1, sz) ||
         _is_sea(game, map_name, sx, sy - 1, sz) ||
         _is_sea(game, map_name, sx + 1, sy, sz) ||
         _is_sea(game, map_name, sx - 1, sy, sz);
}

/**
 * Whether the sector at (sx, sy, sz) is drawn as coast, whatever else it
 * holds: it meets the sea on its own (see _is_shore), or it holds some shore
 * of the sea and turns the corner between two such sectors (one north or
 * south, one east or west) that do not already meet through the sector
 * diagonal to it, so the shoreline is not broken where a coastal sector has no
 * side open to the sea. A city keeps its own glyph there. The rim of a big lake
 * (see _is_lake_rim) is coast as well.
 */
private int _is_coast(string game, string map_name, int sx, int sy, int sz)
{
  object sect;
  int dx, dy;

  if (_is_shore(game, map_name, sx, sy, sz) ||
      _is_lake_rim(game, map_name, sx, sy, sz))
    return 1;

  sect = cached_sector(game, map_name, sx, sy, sz);
  if (!sect || sect->query_bank() ||
      _is_lake_water(game, map_name, sx, sy, sz) ||
      !sect->has_locations_of_type(SECTOR_TYPE_COAST) ||
      sect->has_locations_of_type(SECTOR_TYPE_CITY))
    return 0;

  for (dx = -1; dx <= 1; dx += 2)
    for (dy = -1; dy <= 1; dy += 2)
      if (_is_shore(game, map_name, sx + dx, sy, sz) &&
          _is_shore(game, map_name, sx, sy + dy, sz) &&
          !_is_shore(game, map_name, sx + dx, sy + dy, sz))
        return 1;

  return 0;
}

/**
 * Whether the sector at (sx, sy, sz) is sea: no sector there, or one holding
 * nothing the map classifies, crossed by no way and with no land location: a
 * road or a grove over open land has no type of its own, but is not sea.
 */
private int _is_sea(string game, string map_name, int sx, int sy, int sz)
{
  object sect;
  string type;
  mapping nodes;
  string * keys;
  int i;

  sect = cached_sector(game, map_name, sx, sy, sz);
  if (!sect)
    return 1;
  type = sect->query_sector_type();
  if ((type != SECTOR_TYPE_NONE && type != SECTOR_TYPE_EMPTY) ||
      _has_drawn_way(_memo("w", sect, sx, sy, sz)))
    return 0;

  nodes = sect->query_nodes();
  keys = map_indices(nodes);
  for (i = 0; i < sizeof(keys); i++)
    if (!mappingp(nodes[keys[i]]) || !nodes[keys[i]]["water"])
      return 0;

  return 1;
}

/**
 * The arms ({ n, s, e, w }) of a coast sector along the shoreline. The coast is
 * one continuous perimeter, so a sector has at most two: its two neighbours
 * along it. Of three or four coast neighbours the line goes straight, through
 * the pair on opposite sides (north and south when all four are coast), and the
 * rest are spurs of a thick coast. A sector touching another coast only by a
 * corner, with no coast on the two sectors between them, reaches it through the
 * one of those two in the northern sector's row: the southern sector draws an
 * arm north, the northern one an arm east or west, and _overlay_shore_steps
 * draws the corner between them. A step never gives a sector a third arm.
 *
 * Neighbour convention as in _arms_code: north is a larger y, east a larger x.
 * A coast sector with a single arm and sea on its other three sides, whose
 * neighbour on that side does not run its line into it, is an islet: it has no
 * arm at all (see _is_islet).
 */
private int * _side_arms(string game, string map_name, int sx, int sy, int sz)
{
  int n, s, e, w, count;

  n = _is_coast(game, map_name, sx, sy + 1, sz);
  s = _is_coast(game, map_name, sx, sy - 1, sz);
  e = _is_coast(game, map_name, sx + 1, sy, sz);
  w = _is_coast(game, map_name, sx - 1, sy, sz);

  count = n + s + e + w;
  if (count == 4)
    e = w = 0;
  else if (count == 3)
  {
    // the arm with no coast opposite it is the spur
    if (n && !s) n = 0;
    else if (s && !n) s = 0;
    else if (e && !w) e = 0;
    else if (w && !e) w = 0;
  }

  return ({ n, s, e, w });
}

/**
 * Whether a coast sector with the single side arm `side` (0 n, 1 s, 2 e, 3 w)
 * is an islet: sea on its other three sides, and the shoreline beside it does
 * not run on into it, only touches it.
 */
private int _is_islet(string game, string map_name, int sx, int sy, int sz,
                      int side)
{
  int * dx, * dy, * back;
  int i;

  dx = ({ 0, 0, 1, -1 });
  dy = ({ 1, -1, 0, 0 });

  for (i = 0; i < 4; i++)
    if (i != side && !_is_water(game, map_name, sx + dx[i], sy + dy[i], sz))
      return 0;

  // the arms of the neighbour on that side, pointing back here or not
  back = _side_arms(game, map_name, sx + dx[side], sy + dy[side], sz);
  return !back[side ^ 1];
}

/**
 * The arms ({ n, s, e, w }) a coast sector draws: its side arms (see
 * _side_arms), none for an islet, plus the step to a coast touching it only by
 * a corner.
 */
private int * _coast_arms(string game, string map_name, int sx, int sy, int sz)
{
  int * side;
  int n, s, e, w, dx, dy, count, i;

  side = _side_arms(game, map_name, sx, sy, sz);
  n = side[0];
  s = side[1];
  e = side[2];
  w = side[3];
  count = n + s + e + w;

  // an islet stands on its own, with no arm, though it touches a shoreline
  if (count == 1)
  {
    for (i = 0; i < 4 && !side[i]; i++)
      ;
    if (_is_islet(game, map_name, sx, sy, sz, i))
      return ({ 0, 0, 0, 0 });
  }

  for (dx = -1; dx <= 1; dx += 2)
    for (dy = -1; dy <= 1; dy += 2)
      if (count < 2 &&
          _is_coast(game, map_name, sx + dx, sy + dy, sz) &&
          !_is_coast(game, map_name, sx + dx, sy, sz) &&
          !_is_coast(game, map_name, sx, sy + dy, sz))
      {
        if (dy > 0)
          n = 1;
        else if (dx > 0)
          e = 1;
        else
          w = 1;
        count = n + s + e + w;
      }

  return ({ n, s, e, w });
}

/**
 * A dock at the end of a shoreline (one arm) carries the line straight on, so
 * it has a side facing the sea for its pier. Changes `arms` in place.
 *
 * @param arms the ({ n, s, e, w }) arms of the shoreline
 * @param sect the sector holding the dock
 * @return the number of arms after the line was carried on
 */
private int _carry_dock_line(int * arms, object sect)
{
  int i, count;

  count = arms[0] + arms[1] + arms[2] + arms[3];
  if (count == 1 && sect->query_port())
  {
    for (i = 0; i < 4; i++)
      if (arms[i])
        break;
    arms[i ^ 1] = 1;
    count = 2;
  }

  return count;
}

/**
 * The free sides of a shoreline sector that are open sea, given its two arms.
 *
 * @param arms the ({ n, s, e, w }) arms of the shoreline
 * @return ({ the last sea side (index into n, s, e, w) or -1, the number of
 *            sea sides })
 */
private int * _sea_sides(int * arms, string game, string map_name,
                         int sx, int sy, int sz)
{
  int * dx, * dy;
  int i, sea_side, sea_count;

  dx = ({ 0, 0, 1, -1 });
  dy = ({ 1, -1, 0, 0 });
  sea_side = -1;

  for (i = 0; i < 4; i++)
    if (!arms[i] && _is_water(game, map_name, sx + dx[i], sy + dy[i], sz))
    {
      sea_side = i;
      sea_count++;
    }

  return ({ sea_side, sea_count });
}

/**
 * The code of a coast sector: a line along the shoreline (see _coast_arms), in
 * the colour of its kind (beach or any other coast). A sector with both arms
 * of the shoreline gets a third where a road reaches it from inland, and a
 * third where it has a dock (a port or harbor) and exactly one of its two free
 * sides is sea: the arm points out to sea. With both, the glyph is a cross.
 * A dock at the end of the shoreline carries the line straight on first.
 * The road sector beside it keeps its own glyph.
 */
private int _shore_code(object sect, string game, string map_name,
                        int sx, int sy, int sz)
{
  int * arms, * ways, * dx, * dy, * sea, * river;
  int i, count, sea_side, road_side, code, side;

  arms = _coast_arms(game, map_name, sx, sy, sz);
  count = _carry_dock_line(arms, sect);

  if (count == 2)
  {
    dx = ({ 0, 0, 1, -1 });
    dy = ({ 1, -1, 0, 0 });
    road_side = -1;

    sea = _sea_sides(arms, game, map_name, sx, sy, sz);
    sea_side = sea[0];

    // a dock reaches out to sea only when the sea side is certain
    if (sea[1] != 1 || !sect->query_port())
      sea_side = -1;

    ways = way_arms(sect, game, map_name, sx, sy, sz);
    for (i = 0; i < 4 && road_side < 0; i++)
      if (!arms[i] && i != sea_side && ways[i] &&
          !_is_water(game, map_name, sx + dx[i], sy + dy[i], sz))
        road_side = i;

    if (sea_side >= 0)
      arms[sea_side] = 1;
    if (road_side >= 0)
      arms[road_side] = 1;
  }

  code = (sect->query_beach() ? MAP_SHORE_ARMS :
          sect->query_marsh() ? 2 * MAP_SHORE_ARMS : 0) + _arms_code(arms);

  // a river flowing into the shore by one side is a mouth: the shore line
  // with the river's double line meeting it, when such a glyph exists
  river = river_arms(sect, game, map_name, sx, sy, sz);
  if (river[0] + river[1] + river[2] + river[3] == 1)
  {
    side = river[0] ? 0 : river[1] ? 1 : river[2] ? 2 : 3;
    if (strlen(_mouth_glyph(_arms_code(arms), side)))
      return MAP_GLYPH_MOUTH + code * MAP_MOUTH_SIDES + side;
  }

  return MAP_GLYPH_SHORE + code;
}

/**
 * The terrain a sector shows when all its locations are underground at or
 * above the surface (a cave inside raised terrain): the type painted on it,
 * else mountain or hills, whichever its four orthogonal neighbours hold more
 * of (mountain on a tie or with neither).
 *
 * @param sect the sector, with only underground locations
 * @return the sector type to draw
 */
private string _seen_from_above(object sect, string game, string map_name,
                                int sx, int sy, int sz)
{
  object neigh;
  string type;
  int * dx, * dy;
  int i, mountains, hills;

  type = sect->query_sector_type(1);
  if (strlen(type) && type != SECTOR_TYPE_NONE && type != SECTOR_TYPE_EMPTY)
    return type;

  dx = ({ 0, 0, 1, -1 });
  dy = ({ 1, -1, 0, 0 });

  for (i = 0; i < 4; i++)
  {
    neigh = cached_sector(game, map_name, sx + dx[i], sy + dy[i], sz);
    if (!neigh)
      continue;

    type = neigh->query_sector_type(1);
    if (type == SECTOR_TYPE_MOUNTAIN)
      mountains++;
    else if (type == SECTOR_TYPE_HILLS)
      hills++;
  }

  return hills > mountains ? SECTOR_TYPE_HILLS : SECTOR_TYPE_MOUNTAIN;
}

// Display priority for a sector (highest first):
//   1. coast       — the shoreline is a closed perimeter, so a coast sector
//                    (see _is_coast) keeps its shore glyph whatever city,
//                    road, path or river it has: it never breaks where a road
//                    reaches it or a river meets the sea; a road reaching it,
//                    or a dock, adds a third arm (see _shore_code). A river
//                    bank is not a shoreline: it is drawn as the river or the
//                    land it is. The water of a big lake (LAKE_WATER_MIN lake cells
//                    or more, not a city) is blank, as the sea, and the sectors
//                    around it, its rim (see _is_lake_rim), are coast too
//   2. city        — any city presence wins; drawn as a solid block, the
//                    surrounding wall added later by _overlay_city_walls.
//                    A forest city (half or more of its city locations are
//                    also forest) shows the bold green forest glyph instead
//                    and is a city for the wall and the name
//   3. many ruins  — more than RUINS_OVERRIDE_MIN locations with the ruins
//                    component draw the ruins glyph whatever the majority,
//                    road, river or terrain; only a city or a coast outranks it
//      big lake    — LAKE_OVERRIDE_MIN lake cells or more draw the lake glyph
//                    over any road or terrain of the sector
//   4. road / path — if the sector has road/path exits, draw the way glyph;
//                    with a river through it as well it is a bridge when the
//                    road crosses it, and the river otherwise (bridge_code)
//   5. forest, taiga, mountain, hills, swamp — win over a river, so they keep
//                    their size. A mountain sector whose mountain locations are
//                    mostly volcano is drawn as a volcano: the same triangle in
//                    COLOUR_MAP_VOLCANO (its type stays mountain)
//      mine        — as farmland: a sector whose dominant component is mine
//                    shows the mine glyph through a road or path, and a river
//                    is drawn over it. Below ground (sector level under 0) a
//                    sector whose locations are mostly mine shows it instead
//                    of the underground glyph
//   6. river       — blue line, over farmland, mines and any other terrain. A
//                    sector whose water is a lake (a lake cell, flowing or
//                    not) draws the lake glyph, the blue circle, in its place
//                    even when a river flows out of it; it ranks as the river
//   7. ruins, plains, tundra, desert — below the river
//   8. majority    — otherwise the dominant remaining terrain type
// On the surface map (sector level 0 or above) the underground locations
// draw nothing of their own: they do not count in the majority, and a sector
// with only underground locations shows the terrain seen from above (see
// _seen_from_above) and no road or river. Levels below ground keep the
// underground glyph.
private int sector_code(string game, string map_name, int sx, int sy, int sz)
{
  object sect;
  string type;
  mapping borders;
  int * road_arms, * river_arms_here;
  int river, lake, hidden;

  sect = cached_sector(game, map_name, sx, sy, sz);
  if (!sect) return MAP_GLYPH_EMPTY;

  // a cave inside raised terrain shows what is seen from above
  hidden = sz >= 0 && sect->has_only_underground();

  // the shore of the sea comes first: the coastline is one closed line, drawn
  // wherever the land meets the sea, a town's docks included
  if (_is_coast(game, map_name, sx, sy, sz))
    return _shore_code(sect, game, map_name, sx, sy, sz);

  // the water of a big lake is drawn as the sea is: blank, with waves
  if (_is_lake_water(game, map_name, sx, sy, sz))
    return MAP_GLYPH_EMPTY;

  // a single city location paints the whole sector (present-wins), so two
  // neighbouring cities never merge through the terrain between them
  // unless half or more of its city locations are forest: then the woods glyph
  // in bold green (the sector is still a city for walls and labels)
  if (sect->has_locations_of_type(SECTOR_TYPE_CITY))
    return sect->is_forest_city() ? MAP_GLYPH_FOREST_CITY : MAP_GLYPH_CITY;

  // many ruins locations paint the sector as ruins whatever the majority
  if (sect->count_locations_of_type(SECTOR_TYPE_RUINS) > RUINS_OVERRIDE_MIN)
    return MAP_GLYPH_RUINS;

  // query_sector_type is the majority component, or the programmer-set
  // manual type for a sector with no locations of its own
  type = hidden ? _seen_from_above(sect, game, map_name, sx, sy, sz) :
                  sect->query_sector_type(sz >= 0);

  river = hidden ? 0 : _memo("h", sect, sx, sy, sz);
  lake = hidden ? 0 : _memo("l", sect, sx, sy, sz);
  if (river)
    river_arms_here = river_arms(sect, game, map_name, sx, sy, sz);

  // a big lake shows whatever the terrain around it, as many ruins do
  if (lake >= LAKE_OVERRIDE_MIN)
    return MAP_GLYPH_LAKE;

  // Farmland is a landcover that shows THROUGH a track: a field sector is
  // only ever reached by a path from the settlement, which would otherwise
  // stamp the sector with a border way and hide the fields under a road
  // glyph. So a sector whose dominant component is farm renders as cultivated
  // land even when a path clips its edge -- ranked above the way glyph but
  // still below city, which always wins.
  // A river is drawn over it: it is water, not a track.
  // A mine ranks the same, on the surface and on the levels below it.
  if (type == SECTOR_TYPE_FARM || type == SECTOR_TYPE_MINE)
  {
    if (lake)
      return MAP_GLYPH_LAKE;
    if (river)
      return MAP_GLYPH_RIVERS + _arms_code(river_arms_here);
    return type == SECTOR_TYPE_MINE ? MAP_GLYPH_MINE : MAP_GLYPH_FARM;
  }

  if (!hidden)
    borders = _memo("w", sect, sx, sy, sz);
  if (!hidden && _has_drawn_way(borders))
  {
    road_arms = way_arms(sect, game, map_name, sx, sy, sz);
    if (river && !lake)
      return bridge_code(road_arms, river_arms_here);
    return MAP_GLYPH_WAYS + _arms_code(road_arms);
  }

  // a forest wins over a river running through it: the woods read as their
  // true size; so do the other terrain with a shape of its own
  if (type == SECTOR_TYPE_FOREST)      return MAP_GLYPH_FOREST;
  if (type == SECTOR_TYPE_TAIGA)       return MAP_GLYPH_TAIGA;
  if (type == SECTOR_TYPE_MOUNTAIN)
    return sect->query_volcano() ? MAP_GLYPH_VOLCANO : MAP_GLYPH_MOUNTAIN;
  if (type == SECTOR_TYPE_HILLS)       return MAP_GLYPH_HILLS;
  if (type == SECTOR_TYPE_SWAMP)       return MAP_GLYPH_SWAMP;

  if (lake)
    return MAP_GLYPH_LAKE;
  if (river)
    return MAP_GLYPH_RIVERS + _arms_code(river_arms_here);

  if (type == SECTOR_TYPE_RUINS)       return MAP_GLYPH_RUINS;
  if (type == SECTOR_TYPE_PLAINS)      return _plains_code(sx, sy, sz);
  if (type == SECTOR_TYPE_DESERT)      return MAP_GLYPH_DESERT;
  if (type == SECTOR_TYPE_TUNDRA)
    return _plains_code(sx, sy, sz) == MAP_GLYPH_PLAINS_B ?
           MAP_GLYPH_TUNDRA_B : MAP_GLYPH_TUNDRA_A;

  if (type == SECTOR_TYPE_CITY)        return MAP_GLYPH_CITY;
  if (type == SECTOR_TYPE_UNDERGROUND) return MAP_GLYPH_UNDERGROUND;

  return MAP_GLYPH_EMPTY;
}

// Whether the sea sector at world sector (sx, sy) shows a wave: one in
// SEA_WAVE_ONE_IN, drawn from its coordinates, so it is the same on every map.
private int _sea_wave_at(int sx, int sy)
{
  int h;

  h = sx * 7919 + sy * 104729;
  h = (h ^ (h >> 5)) * 31 + sx - sy;
  return ((h % SEA_WAVE_ONE_IN) + SEA_WAVE_ONE_IN) % SEA_WAVE_ONE_IN == 0;
}

// Whether the cell at (r, c) touches land: something drawn in one of the eight
// cells around it that is not part of a coast.
private int _touches_land(string ** grid, int ** shore, int w, int h,
                          int r, int c)
{
  int dr, dc, rr, cc;

  for (dr = -1; dr <= 1; dr++)
    for (dc = -1; dc <= 1; dc++)
    {
      rr = r + dr;
      cc = c + dc;
      if ((dr || dc) && rr >= 0 && rr < h && cc >= 0 && cc < w &&
          grid[rr][cc] != GLYPH_EMPTY && !shore[rr][cc])
        return 1;
    }

  return 0;
}

// The cells of the map that are sea, as a mask. Land is anything drawn but a
// coast. The sea side of a coast is the side where the band two cells ahead,
// five wide, holds no land while there is land within two cells the other way;
// blank cells up to SEA_WAVE_REACH out on that side, reached through blank
// cells, are sea, unless they touch
// land, where a bend of the coastline would otherwise let the sea in. Blank
// land far from any coast never is.
private int ** _sea_cells(string ** grid, int ** shore, int w, int h)
{
  int ** sea;
  int * drs, * dcs, * bits, * reach, * next;
  int r, c, d, i, k, rr, cc, open, land, ahead, aside, step;

  // north, south, east, west, and the arm bit of each in a shore code
  drs = ({ -1, 1, 0, 0 });
  dcs = ({ 0, 0, 1, -1 });
  bits = ({ 8, 4, 2, 1 });

  sea = allocate(h);
  for (r = 0; r < h; r++)
    sea[r] = allocate_int(w);

  for (r = 0; r < h; r++)
    for (c = 0; c < w; c++)
    {
      if (!shore[r][c])
        continue;

      for (d = 0; d < 4; d++)
      {
        // the coastline goes on that way: the sea lies to its sides
        if (((shore[r][c] - 1) % MAP_SHORE_ARMS) & bits[d])
          continue;

        open = 1;
        land = 0;
        for (i = 1; i <= 2; i++)
        {
          // two cells ahead, and two to each side of them, hold no land
          for (k = -2; k <= 2; k++)
          {
            rr = r + drs[d] * i + dcs[d] * k;
            cc = c + dcs[d] * i + drs[d] * k;
            if (rr >= 0 && rr < h && cc >= 0 && cc < w &&
                grid[rr][cc] != GLYPH_EMPTY && !shore[rr][cc])
              open = 0;
          }
          rr = r - drs[d] * i;
          cc = c - dcs[d] * i;
          if (rr >= 0 && rr < h && cc >= 0 && cc < w &&
              grid[rr][cc] != GLYPH_EMPTY && !shore[rr][cc])
            land = 1;
        }
        if (!open || !land)
          continue;

        // only the cells ahead on the sea side, no further aside than ahead,
        // so the sea never wraps round a bend of the coast; each row is
        // reached from the one before through blank cells that share a side,
        // so the sea never crosses a coastline
        reach = allocate_int(2 * SEA_WAVE_REACH + 1);
        reach[SEA_WAVE_REACH] = 1;
        for (ahead = 1; ahead <= SEA_WAVE_REACH; ahead++)
        {
          next = allocate_int(2 * SEA_WAVE_REACH + 1);
          for (step = 1; step >= -1; step -= 2)
            for (i = 0; i <= ahead; i++)
            {
              aside = step * i;
              k = aside + SEA_WAVE_REACH;
              rr = r + drs[d] * ahead + dcs[d] * aside;
              cc = c + dcs[d] * ahead + drs[d] * aside;
              if (rr < 0 || rr >= h || cc < 0 || cc >= w ||
                  grid[rr][cc] != GLYPH_EMPTY ||
                  (!reach[k] && !(i && next[k - step])))
                continue;
              next[k] = 1;
              if (!_touches_land(grid, shore, w, h, rr, cc))
                sea[rr][cc] = 1;
            }
          reach = next;
        }
      }
    }

  return sea;
}

// Draw a wave on some of the sea cells (see _sea_wave_at) still blank, `left`
// columns in from the grid's edge, never right beside a name. `blank` marks the
// map's cells blank before the names went in: a cell drawn since then, or any
// drawn in the columns beside the map, is a letter of a name.
private void _overlay_sea_waves(string ** grid, int ** sea, int ** blank,
                                int w, int h, int left, int col0, int row_top)
{
  int r, c, gc, k, gw, by_name;

  gw = sizeof(grid) ? sizeof(grid[0]) : 0;
  for (r = 0; r < h; r++)
    for (c = 0; c < w; c++)
    {
      gc = c + left;
      if (!sea[r][c] || grid[r][gc] != GLYPH_EMPTY ||
          !_sea_wave_at(col0 + c, row_top - r))
        continue;

      by_name = 0;
      for (k = -1; k <= 1; k += 2)
        if (gc + k >= 0 && gc + k < gw && grid[r][gc + k] != GLYPH_EMPTY &&
            grid[r][gc + k] != GLYPH_SEA_WAVE &&
            (c + k < 0 || c + k >= w || blank[r][c + k]))
          by_name = 1;

      if (!by_name)
        grid[r][gc] = GLYPH_SEA_WAVE;
    }
}

// Write a wall glyph into the grid, clamped to bounds. Only blank sectors
// are painted: the player marker and any real terrain glyph (another
// sector's fill — forest, road, a different city) show through, so the
// wall never hides map content, it only fills the empty margin around a
// settlement.
private void _put(string ** grid, int w, int h, int r, int c, string g)
{
  if (r < 0 || r >= h || c < 0 || c >= w)
    return;
  if (grid[r][c] != GLYPH_EMPTY)
    return;
  grid[r][c] = g;
}

// Line glyph for a wall sector, from the mask of which orthogonal
// neighbours are also wall sectors (N=1, S=2, E=4, W=8). This connects the
// ring of wall sectors into a continuous outline.
private string _wall_glyph(int mask)
{
  switch (mask)
  {
    case 1: case 2: case 3:  return GLYPH_BOX_1100;    // vertical
    case 4: case 8: case 12: return GLYPH_BOX_0011;    // horizontal
    case 5:  return GLYPH_BOX_1010;    // N+E
    case 6:  return GLYPH_BOX_0110;    // S+E
    case 9:  return GLYPH_BOX_1001;    // N+W
    case 10: return GLYPH_BOX_0101;    // S+W
    case 7:  return GLYPH_BOX_1110;   // N+S+E
    case 11: return GLYPH_BOX_1101;   // N+S+W
    case 13: return GLYPH_BOX_1011;   // N+E+W
    case 14: return GLYPH_BOX_0111;   // S+E+W
    case 15: return GLYPH_BOX_1111;  // N+S+E+W
  }
  return GLYPH_BOX_0011;                // isolated stub - arbitrary
}

// Post-processing pass: draw a wall that hugs the exact outline of every
// city region. A wall sector is any non-city sector touching a city sector
// (8-connectivity, so corners are included); its glyph connects to the
// neighbouring wall sectors, so the ring follows the silhouette — dipping
// in and out around protrusions instead of squaring off a bounding box.
// City sectors keep their solid fill, so there are no empty sectors inside
// the wall.
private void _overlay_city_walls(string ** grid, int ** is_city,
                                 int w, int h)
{
  int ** is_wall;
  int r, c;

  // pass 1: a wall sector is a non-city sector adjacent (8-dir) to any city
  is_wall = allocate(h);
  for (r = 0; r < h; r++)
  {
    is_wall[r] = allocate_int(w);
    for (c = 0; c < w; c++)
    {
      int dr, dc, touch;

      if (is_city[r][c])
        continue;

      touch = 0;
      for (dr = -1; dr <= 1 && !touch; dr++)
        for (dc = -1; dc <= 1 && !touch; dc++)
        {
          int nr, nc;
          if (!dr && !dc) continue;
          nr = r + dr;
          nc = c + dc;
          if (nr >= 0 && nr < h && nc >= 0 && nc < w && is_city[nr][nc])
            touch = 1;
        }
      is_wall[r][c] = touch;
    }
  }

  // pass 2: connect the ring — each wall sector's glyph follows its
  // orthogonal wall neighbours
  for (r = 0; r < h; r++)
    for (c = 0; c < w; c++)
    {
      int mask;

      if (!is_wall[r][c])
        continue;

      mask = 0;
      if (r - 1 >= 0 && is_wall[r - 1][c]) mask |= 1;   // N (up)
      if (r + 1 < h  && is_wall[r + 1][c]) mask |= 2;   // S (down)
      if (c + 1 < w  && is_wall[r][c + 1]) mask |= 4;   // E
      if (c - 1 >= 0 && is_wall[r][c - 1]) mask |= 8;   // W

      _put(grid, w, h, r, c, _wall_glyph(mask));
    }
}

/**
 * Post-processing pass: the corner of each step of a shoreline. Two coast
 * sectors touching only by a corner meet in the blank sector north of the
 * southern one (see _coast_arms), which gets an arc joining them in the
 * southern one's colour. Both sectors must draw their arm of the step, and a
 * sector with something drawn on it is left alone.
 *
 * @param shore per cell, 0 off the coast, else 1 + its shore code
 *              (code - MAP_GLYPH_SHORE: kind * MAP_SHORE_ARMS + arms)
 */
private void _overlay_shore_steps(string ** grid, int ** shore, int w, int h)
{
  mapping arms, kinds;
  string key;
  string * keys;
  int r, c, k, nr, nc, south, north;

  arms = ([ ]);
  kinds = ([ ]);
  for (r = 1; r < h; r++)
    for (c = 0; c < w; c++)
    {
      if (!shore[r][c] || shore[r - 1][c])
        continue;
      south = (shore[r][c] - 1) % MAP_SHORE_ARMS;
      for (k = -1; k <= 1; k += 2)
      {
        nc = c + k;
        if (nc < 0 || nc >= w || !shore[r - 1][nc] || shore[r][nc])
          continue;
        // the southern sector draws an arm north, the northern one an arm
        // toward the southern one's column
        north = (shore[r - 1][nc] - 1) % MAP_SHORE_ARMS;
        if (!(south & 8) || !(north & (k > 0 ? 1 : 2)))
          continue;
        // south arm (to this sector) and east or west (to the northern one)
        key = (r - 1) + "_" + c;
        arms[key] = (undefinedp(arms[key]) ? 0 : arms[key]) | 4 | (k > 0 ? 2 : 1);
        kinds[key] = (shore[r][c] - 1) / MAP_SHORE_ARMS;
      }
    }

  keys = map_indices(arms);
  for (k = 0; k < sizeof(keys); k++)
  {
    sscanf(keys[k], "%d_%d", nr, nc);
    _put(grid, w, h, nr, nc,
         glyphs[MAP_GLYPH_SHORE + kinds[keys[k]] * MAP_SHORE_ARMS + arms[keys[k]]]);
  }
}

// The code of the glyph a sector shows on the world map (MAP_GLYPH_* in
// include/maps/glyphs.h), worked out from its own records and its four
// neighbours' border crossings. A sector asks for it whenever it changes and
// keeps it (see save_me() of /lib/location/sector.c), so drawing a map only
// reads the stored codes.
int sector_glyph(object sect)
{
  mixed * place;

  place = sect ? sect->query_map_place() : nil;
  if (!place)
    return MAP_GLYPH_EMPTY;

  sector_cache = ([ ]);
  border_cache = ([ ]);
  sectors = load_object(SECTORS_HANDLER);
  areas = load_object(AREA_HANDLER);
  // the sector asking may be one the handler has not cached yet
  sector_cache[place[2] + "_" + place[3] + "_" + place[4]] = sect;

  return sector_code(place[0], place[1], place[2], place[3], place[4]);
}

/**
 * Whether the dock sector `sect` draws its pier arm on the world map, and on
 * which side. The arm is drawn only on a coast sector with two shoreline arms
 * (a dock ending a shoreline carries the line on) and exactly one free side
 * that is open sea.
 *
 * @param sect the sector holding a dock (see query_port() of the sector)
 * @return ({ side the arm points to ("north", "south", "east", "west"), "" })
 *         when it is drawn, ({ "", why it cannot be drawn }) when it is not
 */
string * query_dock_state(object sect, string game, string map_name,
                          int sx, int sy, int sz)
{
  int * arms, * sea;
  int count;

  sector_cache = ([ ]);
  border_cache = ([ ]);
  sectors = load_object(SECTORS_HANDLER);
  areas = load_object(AREA_HANDLER);
  sector_cache[sx + "_" + sy + "_" + sz] = sect;

  if (!_is_coast(game, map_name, sx, sy, sz))
    return ({ "", "not a coast sector (or a river bank)" });

  arms = _coast_arms(game, map_name, sx, sy, sz);
  count = _carry_dock_line(arms, sect);
  if (count != 2)
    return ({ "", "the shoreline has " + count + " arms here, a pier needs two" });

  sea = _sea_sides(arms, game, map_name, sx, sy, sz);
  if (sea[1] != 1)
    return ({ "", sea[1] + " free sides are open sea, the pier needs exactly one (shoreline arms: " +
              (arms[0] ? "n" : "") + (arms[1] ? "s" : "") + (arms[2] ? "e" : "") +
              (arms[3] ? "w" : "") + ")" });

  return ({ ({ "north", "south", "east", "west" })[sea[0]], "" });
}

// The part of a location file's path that names its port: the directory above
// its "rooms/" folder, else the directory it sits in.
private string _port_key(string file)
{
  int pos;

  pos = strlen(file) - 1;
  while (pos >= 0 && file[pos] != '/')
    pos--;
  file = file[.. pos - 1];

  pos = strlen(file) - 6;
  if (pos > 0 && file[pos..] == "/rooms")
    file = file[.. pos - 1];

  return file;
}

// The name a player knows an area by: its map name or exploration name, else
// its root area's, "" when none has one.
private string _known_area_name(object area)
{
  object root;
  string name;

  root = area->query_root_area();
  name = area->query_map_name();
  if ((!name || !strlen(name)) && root)
    name = root->query_map_name();
  if (!name || !strlen(name))
    name = area->query_exploration_name();
  if ((!name || !strlen(name)) && root)
    name = root->query_exploration_name();
  return name ? name : "";
}

/**
 * The docks of the map as a player may read them: one per port (a port
 * with docks in several sectors counts once), named by the short of its first
 * dock location and placed by the name of the area it belongs to. Nothing
 * internal (no files, no coordinates).
 *
 * @param docks ({ ({ sector, sx, sy, sz }), ... }) the sectors with a dock
 * @return ({ ({ dock name, area name }), ... }) sorted by dock name
 */
string ** dock_list(mixed * docks)
{
  string ** list, * files, * parts, * entry, * seen, dir, name, place, port;
  mapping locs;
  object location, area;
  int i, j, k, was_loaded, repeated;

  list = ({ });
  seen = ({ });
  for (i = 0; i < sizeof(docks); i++)
  {
    locs = docks[i][0]->query_locations();
    files = map_indices(locs);
    name = place = "";
    repeated = 0;
    for (j = 0; j < sizeof(files); j++)
    {
      if (!mappingp(locs[files[j]]) || !locs[files[j]]["port"])
        continue;

      // a port whose docks fall in several sectors is listed once
      port = _port_key(files[j]);
      if (member_array(port, seen) != -1)
      {
        repeated = 1;
        break;
      }
      seen += ({ port });

      was_loaded = load_object(LOCATION_HANDLER)->is_location_loaded(files[j]);
      location = load_object(LOCATION_HANDLER)->load_location(files[j]);
      if (location)
        name = location->short();
      load_object(LOCATION_HANDLER)->release_location(location, was_loaded);

      // the nearest area up the tree that has a name to show
      parts = explode(files[j], "/");
      for (k = sizeof(parts) - 1; k > 1 && !strlen(place); k--)
      {
        dir = implode(parts[.. k - 1], "/") + "/";
        // the area handler keys its areas by absolute path
        if (dir[0] != '/')
          dir = "/" + dir;
        area = load_object(AREA_HANDLER)->query_area(dir);
        if (area)
          place = _known_area_name(area);
      }
      break;
    }
    if (repeated)
      continue;
    list += ({ ({ name, place }) });
  }

  // insertion sort by name
  for (i = 1; i < sizeof(list); i++)
    for (j = i; j > 0 && list[j][0] < list[j - 1][0]; j--)
    {
      entry = list[j];
      list[j] = list[j - 1];
      list[j - 1] = entry;
    }

  return list;
}

// A location file as a builder knows it: below areas/, with no extension.
private string _short_file(string file)
{
  string rest;

  if (sscanf(file, "%*s/areas/%s", rest) != 2)
    rest = file;
  return strlen(rest) > 2 ? rest[.. strlen(rest) - 3] : rest;
}

// A port key (see _port_key) as a builder knows it: below areas/.
private string _short_port(string key)
{
  return _short_file(key + ".o");
}

/**
 * The report of `sectors docks`: one line per sector holding a dock, with the
 * side its pier arm is drawn on, or in red why it cannot be drawn, and the dock
 * files in it. A port (see _port_key) with docks in more than one sector is
 * flagged in red too, since a ship may land only where the map shows a pier.
 *
 * @param docks ({ ({ sector, sx, sy, sz }), ... }) the sectors with a dock
 * @return the text to show
 */
string dock_report(string game, string map_name, mixed * docks)
{
  string text, red, reset, * state, * files, * ports, port, place;
  mapping by_port, locs;
  int i, j, bad;

  red = "%^BOLD%^RED%^";
  reset = "%^RESET%^";
  by_port = ([ ]);
  text = "Docks of " + game + "/" + map_name + ": " + sizeof(docks) +
         " sector" + (sizeof(docks) == 1 ? "" : "s") + ".\n";

  for (i = 0; i < sizeof(docks); i++)
  {
    locs = docks[i][0]->query_locations();
    files = ({ });
    ports = map_indices(locs);
    for (j = 0; j < sizeof(ports); j++)
      if (mappingp(locs[ports[j]]) && locs[ports[j]]["port"])
      {
        files += ({ ports[j] });
        port = _port_key(ports[j]);
        if (!by_port[port])
          by_port[port] = ({ });
        by_port[port] |= ({ docks[i][1] + "," + docks[i][2] + "," + docks[i][3] });
      }
    docks[i] += ({ files });
  }

  for (i = 0; i < sizeof(docks); i++)
  {
    state = query_dock_state(docks[i][0], game, map_name, docks[i][1],
                             docks[i][2], docks[i][3]);
    place = docks[i][1] + "," + docks[i][2] + "," + docks[i][3];

    text += " (" + place + ") ";
    if (strlen(state[1]))
    {
      text += red + "NO ARM: " + state[1] + reset;
      bad++;
    }
    else
      text += "arm " + state[0];

    // a port with docks in other sectors too: only one may be a landing
    ports = ({ });
    for (j = 0; j < sizeof(docks[i][4]); j++)
      ports |= ({ _port_key(docks[i][4][j]) });
    for (j = 0; j < sizeof(ports); j++)
      if (sizeof(by_port[ports[j]] - ({ place })))
      {
        text += "  " + red + "SEVERAL SECTORS: " + _short_port(ports[j]) +
                " (" + implode(by_port[ports[j]] - ({ place }), " ") + ")" +
                reset;
        bad++;
      }

    for (j = 0; j < sizeof(docks[i][4]); j++)
      docks[i][4][j] = _short_file(docks[i][4][j]);
    text += "\n    " + implode(docks[i][4], " ") + "\n";
  }

  return text + bad + " problem" + (bad == 1 ? "" : "s") + " found.\n";
}

// The name of the area a directory of city locations belongs to, asked once
// per directory in a render: its label, else its exploration name, which may
// name only a part of it (a castle), else the map it is drawn on; each its own
// or, for a part of a town that has none, its root area's. "" when it has none.
private string _area_name(string dir)
{
  string * own, * root, * up;
  string name;
  int steps;

  if (!undefinedp(border_cache["a" + dir]))
    return border_cache["a" + dir];

  // the names come from the areas handler's index, so no area is loaded; an
  // area not in it yet is restored once, which adds it
  own = areas->query_area_names(dir);
  if (!own && areas->query_area(dir))
    own = areas->query_area_names(dir);

  name = nil;
  if (own)
  {
    // the root area: up the parent links, as query_root_area walks them
    root = own;
    for (steps = 0; strlen(root[2]) && steps < AREA_MAX_ANCESTRY; steps++)
    {
      up = areas->query_area_names(root[2]);
      if (!up && areas->query_area(root[2]))
        up = areas->query_area_names(root[2]);
      if (!up)
        break;
      root = up;
    }

    name = own[3];
    if (!strlen(name))
      name = root[3];
    if (!strlen(name))
      name = own[1];
    if (!strlen(name))
      name = root[1];
    if (!strlen(name))
      name = own[0];
    if (!strlen(name))
      name = root[0];
  }

  border_cache["a" + dir] = name ? name : "";
  return border_cache["a" + dir];
}

// What a city sector is named after: the area of the directory holding most
// of its city locations, from the map's index, or "".
private string _cell_city_name(int sx, int sy)
{
  mixed * cell;

  if (!index_level[sy] || !(cell = index_level[sy][sx]) || !strlen(cell[1]))
    return "";
  return _area_name(cell[1]);
}

// A label's characters, one per map cell: a UTF-8 sequence stays whole.
private string * _cells_of(string text)
{
  string * out;
  int i, start;

  out = ({ });
  for (i = 0; i < strlen(text); i = start)
  {
    start = i + 1;
    while (start < strlen(text) && text[start] >= 128 && text[start] < 192)
      start++;
    out += ({ text[i..start - 1] });
  }
  return out;
}

// The cities whose labels are being placed, and the one being labelled now:
// set while the labels go in, so the fit test can keep each label nearer its
// own city than any other.
private static mixed * label_cities;
private static int label_own;
// set while a label is tried beside its city on one of its rows (see
// _overlay_city_names), and which cities are already named
private static int label_beside;
private static int * label_done;

// The labels the last render placed: ({ text, row, col }), col counted in the
// grid the render returned (blank columns included).
private static mixed * placed_labels;

// How far a label of `n` cells on row `r` from column `c` is from a city's
// box (`city` as _overlay_city_names builds it): the fewest steps, corners
// counting as one, from any of its letters to the box.
private int _box_distance(mixed * city, int r, int c, int n)
{
  int dr, dc;

  if (r < city[1])
    dr = city[1] - r;
  else if (r > city[2])
    dr = r - city[2];

  if (c + n - 1 < city[3])
    dc = city[3] - (c + n - 1);
  else if (c > city[4])
    dc = c - city[4];

  return dr > dc ? dr : dc;
}

// Whether a label of `n` cells on row `r` from column `c` lines up with a
// city's box: on one of its rows, or over or under some of its columns.
private int _label_aligned(mixed * city, int r, int c, int n)
{
  return (r >= city[1] && r <= city[2]) ||
         (c <= city[4] && c + n - 1 >= city[3]);
}

// Whether a label of `n` cells fits on row `r` from column `c`: every cell it
// would take is blank, and so is the one at each end, unless that end is the
// edge of the map, so it neither covers nor touches anything already drawn;
// and it is nearer the city it names than any other one on the map, or as near
// but not lined up with the other, or lined up with a smaller one: a capital
// keeps its place beside a hamlet, which looks for another.
// In the relaxed pass beside a city (label_beside) only a city no smaller that
// is still unnamed and as near makes it give way.
private int _label_fits(string ** grid, int w, int h, int r, int c, int n)
{
  int i, k, own, other;

  if (r < 0 || r >= h || c < 0 || c + n > w)
    return 0;
  for (i = c - 1; i <= c + n; i++)
  {
    if (i < 0 || i >= w)
      continue;
    if (grid[r][i] != GLYPH_EMPTY)
      return 0;
  }

  own = _box_distance(label_cities[label_own], r, c, n);
  for (k = 0; k < sizeof(label_cities); k++)
  {
    if (k == label_own)
      continue;
    // beside its city a label only gives way to a city no smaller that is
    // still unnamed and as near
    if (label_beside)
    {
      if (label_done[k] ||
          sizeof(label_cities[k][0]) < sizeof(label_cities[label_own][0]))
        continue;
      if (_box_distance(label_cities[k], r, c, n) <= own)
        return 0;
      continue;
    }
    other = _box_distance(label_cities[k], r, c, n);
    if (other < own)
      return 0;
    if (other == own && _label_aligned(label_cities[k], r, c, n) &&
        sizeof(label_cities[k][0]) >= sizeof(label_cities[label_own][0]))
      return 0;
  }

  return 1;
}

// A place for a label of `n` cells on the row above the city (`above`), else
// the row below: centred on it if it fits, else slid a cell at a time to
// either side, as long as it still overlaps the city's columns. Nil if neither
// row has room.
private int * _spot_above_or_below(string ** grid, int w, int h, int above,
                                   int below, int cmin, int cmax, int n)
{
  int * rows;
  int centre, shift, r, start;

  rows = ({ above, below });
  centre = (cmin + cmax) / 2 - n / 2;

  for (r = 0; r < sizeof(rows); r++)
    for (shift = 0; shift <= n; shift++)
    {
      start = centre - shift;
      if (start + n - 1 >= cmin && start <= cmax &&
          _label_fits(grid, w, h, rows[r], start, n))
        return ({ rows[r], start });
      start = centre + shift;
      if (shift && start + n - 1 >= cmin && start <= cmax &&
          _label_fits(grid, w, h, rows[r], start, n))
        return ({ rows[r], start });
    }

  return nil;
}

// Last resort for a label of `n` cells: the spot nearest the city's centre
// with some letter at most three cells from its box. Only the rows and columns
// that close to the city are tried. When the nearest spot is below the city,
// the nearest one above wins instead if it is no more rows away from the box.
private int * _spot_near(string ** grid, int w, int h, mixed * city, int n)
{
  int * best, * best_up;
  int r, c, dist, best_dist, best_up_dist, crow, ccol;

  crow = (city[1] + city[2]) / 2;
  ccol = (city[3] + city[4]) / 2;

  for (r = city[1] - 3; r <= city[2] + 3; r++)
    for (c = city[3] - 2 - n; c <= city[4] + 3; c++)
    {
      if (!_label_fits(grid, w, h, r, c, n))
        continue;

      // distance from the label's middle to the city's
      dist = abs(r - crow) * 2 + abs(c + n / 2 - ccol);
      if (!best || dist < best_dist)
      {
        best = ({ r, c });
        best_dist = dist;
      }
      if (r < city[1] && (!best_up || dist < best_up_dist))
      {
        best_up = ({ r, c });
        best_up_dist = dist;
      }
    }

  if (best && best[0] > city[2] && best_up &&
      city[1] - best_up[0] <= best[0] - city[2])
    return best_up;
  return best;
}

// Name each city on the map next to it, where there is room: beside it on one
// of its rows, right or left with one or two blank cells between, else above or
// below it (see
// _spot_above_or_below), else anywhere close enough (see _spot_near). A label
// is only drawn over blank cells; a city with no room for its name goes
// unnamed.
private void _overlay_city_names(string ** grid, int ** is_city, int w, int h,
                                 string game, string map_name,
                                 int col0, int row_top, int sz)
{
  int ** seen;
  string ** cell_names;
  mixed * cities;
  int * order;
  int r, c, k, j;

  // the name each city cell is after, read once
  seen = allocate(h);
  cell_names = allocate(h);
  for (r = 0; r < h; r++)
  {
    seen[r] = allocate_int(w);
    cell_names[r] = allocate(w);
    for (c = 0; c < w; c++)
      if (is_city[r][c])
        cell_names[r][c] = _cell_city_name(col0 + c, row_top - r);
  }

  // every city first, so a label can be kept nearer its own than any other:
  // each is ({ members, rmin, rmax, cmin, cmax, name })
  cities = ({ });
  for (r = 0; r < h; r++)
    for (c = 0; c < w; c++)
    {
      mixed * stack, * members;
      mapping votes;
      string name, * names, own;
      int rmin, rmax, cmin, cmax, best, i;

      if (!is_city[r][c] || seen[r][c])
        continue;

      // the city: every city cell joined to this one, corners included, but
      // two towns side by side stay apart: a cell named after another place
      // than the city's does not join it
      own = cell_names[r][c];
      votes = ([ ]);
      rmin = rmax = r;
      cmin = cmax = c;
      stack = ({ ({ r, c }) });
      members = ({ });
      seen[r][c] = 1;
      while (sizeof(stack))
      {
        int cr, cc, dr, dc;

        cr = stack[0][0];
        cc = stack[0][1];
        members += ({ stack[0] });
        stack = stack[1..];
        if (cr < rmin) rmin = cr;
        if (cr > rmax) rmax = cr;
        if (cc < cmin) cmin = cc;
        if (cc > cmax) cmax = cc;
        if (strlen(cell_names[cr][cc]))
          votes[cell_names[cr][cc]] = (votes[cell_names[cr][cc]] ?
                                       votes[cell_names[cr][cc]] : 0) + 1;

        for (dr = -1; dr <= 1; dr++)
          for (dc = -1; dc <= 1; dc++)
            if (cr + dr >= 0 && cr + dr < h && cc + dc >= 0 && cc + dc < w &&
                is_city[cr + dr][cc + dc] && !seen[cr + dr][cc + dc] &&
                (own == "" || cell_names[cr + dr][cc + dc] == "" ||
                 cell_names[cr + dr][cc + dc] == own))
            {
              if (own == "")
                own = cell_names[cr + dr][cc + dc];
              seen[cr + dr][cc + dc] = 1;
              stack += ({ ({ cr + dr, cc + dc }) });
            }
      }

      names = map_indices(votes);
      name = sizeof(names) ? names[0] : nil;
      best = name ? votes[name] : 0;
      for (i = 1; i < sizeof(names); i++)
        if (votes[names[i]] > best)
        {
          name = names[i];
          best = votes[name];
        }

      cities += ({ ({ members, rmin, rmax, cmin, cmax, name }) });
    }


  // the fit test keeps each label nearer its city than any other
  label_cities = cities;
  label_done = allocate_int(sizeof(cities));

  // the bigger cities choose their spot first, so a hamlet next to a capital
  // does not take the capital's place
  order = allocate_int(sizeof(cities));
  for (k = 0; k < sizeof(cities); k++)
    order[k] = k;
  for (k = 1; k < sizeof(order); k++)
    for (j = k; j > 0 && sizeof(cities[order[j]][0]) >
                         sizeof(cities[order[j - 1]][0]); j--)
    {
      int tmp;

      tmp = order[j];
      order[j] = order[j - 1];
      order[j - 1] = tmp;
    }

  for (j = 0; j < sizeof(order); j++)
  {
    string * cells;
    int rmin, rmax, cmin, cmax, mid, n, i, pass;
    int * spot;

    k = order[j];

    if (!cities[k][5])
      continue;

    rmin = cities[k][1];
    rmax = cities[k][2];
    cmin = cities[k][3];
    cmax = cities[k][4];
    cells = _cells_of(cities[k][5]);
    n = sizeof(cells);
    mid = (rmin + rmax) / 2;
    label_own = k;

    // beside the city on one of its rows, the middle one first, right then
    // left, with one or two blank cells between: first where no other city is
    // as near, then giving way only to an unnamed one no smaller
    spot = nil;
    for (pass = 0; pass < 2 && !spot; pass++)
    {
      label_beside = pass;
      for (i = 0; i <= rmax - rmin && !spot; i++)
      {
        int row, gap;

        row = mid + (i % 2 ? -(i + 1) / 2 : i / 2);
        if (row < rmin || row > rmax)
          row = mid + (i % 2 ? (i + 1) / 2 : -i / 2);
        for (gap = 1; gap <= 2 && !spot; gap++)
        {
          if (_label_fits(grid, w, h, row, cmax + 1 + gap, n))
            spot = ({ row, cmax + 1 + gap });
          else if (_label_fits(grid, w, h, row, cmin - gap - n, n))
            spot = ({ row, cmin - gap - n });
        }
      }
    }
    label_beside = 0;
    if (!spot)
      spot = _spot_above_or_below(grid, w, h, rmin - 1, rmax + 1,
                                  cmin, cmax, n);
    if (!spot)
      spot = _spot_near(grid, w, h, cities[k], n);


    if (!spot)
      continue;
    for (i = 0; i < n; i++)
      grid[spot[0]][spot[1] + i] = cells[i];
    placed_labels += ({ ({ cities[k][5], spot[0], spot[1] }) });
    label_done[k] = 1;
  }

  label_cities = nil;
  label_done = nil;
}

/**
 * The city names the last render placed, valid right after it.
 *
 * @return ({ ({ text, row, col }) ... }), col counted in the rendered grid,
 *         blank columns beside the map included
 */
mixed * query_placed_labels()
{
  return placed_labels ? placed_labels[..] : ({ });
}

// Render a `width x height` sector viewport centred on the given world
// coord. The viewer's sector is overlaid with '@' regardless of what
// terrain occupies it.
// Draw a map of anywhere. Give it a world coordinate to centre on, the game
// and map to read, and a viewport size; no player is needed. `marker`
// (default 0) stamps a '@' on the centre sector when set, for a "you are here"
// focus point.
// `labels` names the cities; `label_room` is how many blank columns the caller
// has beside the map, where a name may also go: half go to each side.
string render(int center_x, int center_y, int center_z,
              string game, string map_name, int width, int height,
              varargs int marker, int labels, int label_room)
{
  int sx0, sy0, sz0;
  int col0, row_top;
  int row_i, col, left, code;
  string ** grid;
  int ** is_city, ** shore, ** sea, ** blank;
  string result;

  placed_labels = ({ });
  sector_cache = ([ ]);
  border_cache = ([ ]);
  sectors = load_object(SECTORS_HANDLER);
  areas = load_object(AREA_HANDLER);

  sx0 = SECTOR_INDEX(center_x);
  sy0 = SECTOR_INDEX(center_y);
  sz0 = SECTOR_INDEX(center_z);

  // top-left of the viewport, expressed in sector indices. `row_top`
  // is the highest y in the viewport because on screen y grows downward.
  col0    = sx0 - width / 2;
  row_top = sy0 + height / 2;

  // base fill: one glyph per sector, read off the map's index (no sector is
  // loaded), plus a parallel city mask the wall overlay reads. The mask is
  // captured here, before the player marker is stamped in, so a marker sitting
  // on a city sector never breaks the wall.
  index_level = sectors->query_map_index(game, map_name)->query_level(sz0);
  grid = allocate(height);
  is_city = allocate(height);
  shore = allocate(height);
  for (row_i = 0; row_i < height; row_i++)
  {
    mapping row;

    grid[row_i] = allocate(width);
    is_city[row_i] = allocate_int(width);
    shore[row_i] = allocate_int(width);
    row = index_level[row_top - row_i];
    for (col = 0; col < width; col++)
    {
      code = (row && row[col0 + col]) ? row[col0 + col][0] : MAP_GLYPH_EMPTY;
      grid[row_i][col] = glyphs[code];
      // city mask for the wall overlay and the labels, read off the code (a
      // forest city is a city too) — still before the player marker
      // overwrites it below.
      is_city[row_i][col] = code == MAP_GLYPH_CITY || code == MAP_GLYPH_FOREST_CITY;
      // 1 + the shore code for a coast, for the steps of the shoreline
      if (code >= MAP_GLYPH_SHORE &&
          code < MAP_GLYPH_SHORE + MAP_SHORE_KINDS * MAP_SHORE_ARMS)
        shore[row_i][col] = 1 + (code - MAP_GLYPH_SHORE);
      // a river mouth is a shore cell too
      else if (code >= MAP_GLYPH_MOUTH)
        shore[row_i][col] = 1 + (code - MAP_GLYPH_MOUTH) / MAP_MOUTH_SIDES;
    }
  }

  _overlay_shore_steps(grid, shore, width, height);
  // the sea is read now, before anything else takes a blank cell, and its
  // waves go in last, so a name always finds room before a wave does
  sea = _sea_cells(grid, shore, width, height);

  // centre marker (before the overlay, which never overwrites it)
  if (marker)
  {
    int prow, pcol;
    prow = row_top - sy0;
    pcol = sx0 - col0;
    if (prow >= 0 && prow < height && pcol >= 0 && pcol < width)
      grid[prow][pcol] = GLYPH_PLAYER;
  }

  if (WORLDMAP_CITY_WALLS)
    _overlay_city_walls(grid, is_city, width, height);

  // what is still blank before the names, to keep the waves off them
  blank = allocate(height);
  for (row_i = 0; row_i < height; row_i++)
  {
    blank[row_i] = allocate_int(width);
    for (col = 0; col < width; col++)
      blank[row_i][col] = grid[row_i][col] == GLYPH_EMPTY;
  }

  // names last, so they only take cells nothing else has drawn on, in the map
  // or in the blank columns the caller has beside it
  // half the blank columns go to the left of the map and half to the right,
  // so the map sits centred and a city at either edge has room for its name
  if (labels)
  {
    if (label_room > 0)
    {
      left = label_room / 2;
      for (row_i = 0; row_i < height; row_i++)
      {
        grid[row_i] = allocate(left) + grid[row_i] +
                      allocate(label_room - left);
        is_city[row_i] = allocate_int(left) + is_city[row_i] +
                         allocate_int(label_room - left);
        for (col = 0; col < width + label_room; col++)
          if (col < left || col >= left + width)
            grid[row_i][col] = GLYPH_EMPTY;
      }
    }
    _overlay_city_names(grid, is_city, width + (label_room > 0 ? label_room : 0),
                        height, game, map_name, col0 - left, row_top, sz0);
  }

  _overlay_sea_waves(grid, sea, blank, width, height,
                     (labels && label_room > 0) ? left : 0, col0, row_top);

  result = "";
  for (row_i = 0; row_i < height; row_i++)
    result += implode(grid[row_i], "") + "\n";

  return result;
}

// Every glyph a coast of one kind can be drawn with, colour included, for the
// legend to look for in a rendered map.
private string * _shore_glyphs(string colour)
{
  string * found;
  int i;

  found = ({ });
  for (i = 0; i < MAP_SHORE_ARMS; i++)
    found += ({ colour + _shore_glyph(i) });
  return found;
}

// What a legend needs, by kind of sector: the glyph to look for in a rendered
// map and the same glyph as it is drawn there (with its colour). Ways are left
// out: a line reads as a road without being told.
mapping query_legend_glyphs()
{
  return ([
    "player":      ({ GLYPH_PLAYER, GLYPH_PLAYER }),
    "city":        ({ glyphs[MAP_GLYPH_CITY], glyphs[MAP_GLYPH_CITY] }),
    "forest":      ({ "%^GREEN%^" + GLYPH_MAP_FOREST, glyphs[MAP_GLYPH_FOREST] }),
    "forest-city": ({ glyphs[MAP_GLYPH_FOREST_CITY], glyphs[MAP_GLYPH_FOREST_CITY] }),
    "farm":        ({ GLYPH_MAP_FARM, glyphs[MAP_GLYPH_FARM] }),
    "mine":        ({ COLOUR_MAP_MINE + GLYPH_MAP_MINE, glyphs[MAP_GLYPH_MINE] }),
    "plains":      ({ ({ GLYPH_MAP_PLAINS_A, GLYPH_MAP_PLAINS_B }), glyphs[MAP_GLYPH_PLAINS_A] }),
    "tundra":      ({ ({ "%^BOLD%^" + GLYPH_MAP_PLAINS_A, "%^BOLD%^" + GLYPH_MAP_PLAINS_B }), glyphs[MAP_GLYPH_TUNDRA_A] }),
    "swamp":       ({ "%^GREEN%^" + GLYPH_MAP_SWAMP, glyphs[MAP_GLYPH_SWAMP] }),
    "desert":      ({ COLOUR_MAP_DESERT + GLYPH_MAP_DESERT, glyphs[MAP_GLYPH_DESERT] }),
    "mountain":    ({ "%^ORANGE%^" + GLYPH_MAP_MOUNTAIN, glyphs[MAP_GLYPH_MOUNTAIN] }),
    "volcano":     ({ COLOUR_MAP_VOLCANO + GLYPH_MAP_MOUNTAIN, glyphs[MAP_GLYPH_VOLCANO] }),
    "hills":       ({ "%^ORANGE%^" + GLYPH_MAP_HILLS, glyphs[MAP_GLYPH_HILLS] }),
    "taiga":       ({ "%^GREEN%^" + GLYPH_MAP_TAIGA, glyphs[MAP_GLYPH_TAIGA] }),
    "ruins":       ({ GLYPH_MAP_RUINS, glyphs[MAP_GLYPH_RUINS] }),
    "river":       ({ COLOUR_RIVER, glyphs[MAP_GLYPH_RIVERS + 12] }),
    "lake":        ({ COLOUR_SHORE_COAST + GLYPH_LAKE,glyphs[MAP_GLYPH_LAKE] }),
    "coast":       ({ _shore_glyphs(COLOUR_SHORE_COAST), glyphs[MAP_GLYPH_SHORE + 12] }),
    "beach":       ({ _shore_glyphs(COLOUR_SHORE_BEACH), glyphs[MAP_GLYPH_SHORE + MAP_SHORE_ARMS + 12] }),
    "marsh":       ({ _shore_glyphs(COLOUR_SHORE_MARSH), glyphs[MAP_GLYPH_SHORE + 2 * MAP_SHORE_ARMS + 12] }),
    "underground": ({ glyphs[MAP_GLYPH_UNDERGROUND], glyphs[MAP_GLYPH_UNDERGROUND] }),
  ]);
}

// Convenience: pull the world coord + map + game out of the viewer's
// environment and hand off to render(). `marker` (default 0) stamps the '@'
// on the viewer's own sector when set. Returns nil if the viewer is standing in
// something that has no world coord (legacy room, void, a container inside a
// container without location metadata).
string render_around(object viewer, int width, int height, varargs int marker,
                     int labels, int label_room)
{
  object env;
  int * coords;
  string map_name, file, game;

  if (!viewer) return nil;
  env = environment(viewer);
  if (!env) return nil;

  coords = env->query_coordinates();
  if (!coords || sizeof(coords) < 3) return nil;

  map_name = env->query_map_name();
  file = env->query_file_name();
  if (!map_name || !file) return nil;

  game = game_from_path(file);
  if (!game) return nil;

  return render(coords[0], coords[1], coords[2], game, map_name, width,
                height, marker, labels, label_room);
}
