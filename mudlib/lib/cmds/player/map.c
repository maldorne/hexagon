
// player `map` cmd: thin facade over CARTOGRAPHY_HANDLER.
//
// `map`            — default chunky ASCII (`[ ]`, `---`, `|`, `/`, `\`)
//                    coloured by area, inside the parchment frame, with legend.
// `map compact`    — single-character-per-location roguelike style. Three
//                    times denser, fits a much larger viewport.
// `map coords`     — coder-only debug view: `(x,y)` of each location.
//                    Useful for verifying coordinate inference.
//
// The grid contents come from the handler's `render_*` functions; this
// file only adds the parchment frame and legend (default style only)
// and gates the coder-only style.

#include <mud/cmd.h>
#include <translations/exits.h>
#include <cartography.h>
#include <language.h>

inherit CMD_BASE;

#define MAP_STYLE_DEFAULT  0
#define MAP_STYLE_COMPACT  1
#define MAP_STYLE_UNICODE  2
#define MAP_STYLE_COORDS   4

// Seconds after connecting (or reconnecting) before the map answers: what it
// draws is the neighbourhood the cleaner prewarms, and that walk runs a few
// locations per tick.
#define MAP_SETTLE_SECONDS 10

void setup()
{
  set_aliases(_LANG_CMD_MAP_ALIAS);
  set_usage(_LANG_CMD_MAP_SYNTAX);
  set_help(_LANG_CMD_MAP_HELP);
}

// The help text shown to the player. Coder-only options are hidden
// from regular players so they do not clutter the menu.
string query_help(varargs string str)
{
  string out;

  out = _LANG_CMD_MAP_HELP + "\n" + _LANG_CMD_MAP_VARIANTS_HELP;

  if (this_player() && this_player()->query_coder())
    out += _LANG_CMD_MAP_VARIANTS_HELP_CODER;

  return out;
}

// Walk the locations grid and return a mapping of which marker types
// appear so the legend can show only the relevant rows. The viewer's cell
// is drawn as the viewer marker, so its own type is not counted.
private mapping _scan_legend(mapping view)
{
  int ** locations;
  int width, height, vx, vy;
  mapping flags;
  int i, j;

  locations = view["locations"];
  width  = view["width"];
  height = view["height"];
  vx     = view["viewer_x"];
  vy     = view["viewer_y"];

  flags = ([ ]);

  for (i = 0; i < height; i++)
    for (j = 0; j < width; j++)
      if (i != vy || j != vx)
        flags[locations[i][j]] = 1;

  return flags;
}

/**
 * Lays the legend entries out in two columns, filling the first top to
 * bottom and then the second. The columns are as wide as the widest entry
 * (colour codes take no width); with one entry, or when two columns do not
 * fit in `avail` visible columns, it falls back to one column.
 *
 * @param entries the legend lines, colour codes allowed
 * @param avail the visible width the frame content has
 * @return the lines joined, each ending in a line break
 */
private string _legend_columns(string * entries, int avail)
{
  string out;
  int i, rows, pad, widest, size;

  size = sizeof(entries);
  widest = 0;
  for (i = 0; i < size; i++)
    if (strlen(fix_string(entries[i]), 1) > widest)
      widest = strlen(fix_string(entries[i]), 1);

  rows = (size + 1) / 2;

  // one column when the second would not fit
  if (size < 2 || widest + 2 + widest > avail)
    rows = size;

  out = "";
  for (i = 0; i < rows; i++)
  {
    out += entries[i];
    if (i + rows < size)
    {
      for (pad = widest - strlen(fix_string(entries[i]), 1) + 2; pad > 0; pad--)
        out += " ";
      out += entries[i + rows];
    }
    out += "\n";
  }

  return out;
}

// Build the inner content of the parchment frame: the rendered grid,
// a blank line, and the per-marker legend rows laid out in two columns
// like the worldmap legend. The frames handler wraps this in the actual
// scroll borders. `avail` is the visible width the frame content has.
private string _build_inner(string grid, mapping flags, int avail)
{
  string out;
  string * lines, * entries;
  int i;

  out = "";

  lines = explode(grid, "\n");
  for (i = 0; i < sizeof(lines); i++)
  {
    if (i == sizeof(lines) - 1 && lines[i] == "")
      continue;
    out += lines[i] + "\n";
  }

  out += "\n";
  out += _LANG_CMD_MAP_LEGEND + ":\n";

  entries = ({ "  %^ORANGE%^*%^RESET%^ : " + _LANG_CMD_MAP_YOUR_POS });

  if (flags[CART_ENEMY_ROOM])
    entries += ({ "  %^BOLD%^RED%^*%^RESET%^ : " + _LANG_CMD_MAP_ENEMIES });
  if (flags[CART_ADVENTURER_ROOM])
    entries += ({ "  %^BOLD%^CYAN%^*%^RESET%^ : " + _LANG_CMD_MAP_FRIENDS });
  if (flags[CART_GUARD_ROOM])
    entries += ({ "  %^BOLD%^GREEN%^*%^RESET%^ : " + _LANG_CMD_MAP_GUARDS });
  // A door is drawn on the exit segment (a crossed bar), not on the room:
  // show the legend row whenever any door-segment variant is on the grid.
  if (flags[CART_HORIZONTAL_DOOR] || flags[CART_VERTICAL_DOOR] ||
      flags[CART_SLASH_DOOR] || flags[CART_BACKSLASH_DOOR])
    entries += ({ "  " + CART_DOOR_GLYPH_H + " : " + _LANG_CMD_MAP_DOORS });
  if (flags[CART_GUILD_ROOM])
    entries += ({ "  " + CART_GUILD_GLYPH + " : " + _LANG_CMD_MAP_GUILD });
  if (flags[CART_JOB_ROOM])
    entries += ({ "  " + CART_JOB_GLYPH + " : " + _LANG_CMD_MAP_JOB });
  if (flags[CART_TEMPLE_ROOM])
    entries += ({ "  " + CART_TEMPLE_GLYPH + " : " + _LANG_CMD_MAP_TEMPLE });
  if (flags[CART_CHEST_ROOM])
    entries += ({ "  " + CART_CHEST_GLYPH + " : " + _LANG_CMD_MAP_CHEST });
  if (flags[CART_SHOP_ROOM])
    entries += ({ "  " + CART_SHOP_GLYPH + " : " + _LANG_CMD_MAP_SHOP });
  if (flags[CART_PUB_ROOM])
    entries += ({ "  " + CART_PUB_GLYPH + " : " + _LANG_CMD_MAP_PUB });
  if (flags[CART_POST_ROOM])
    entries += ({ "  " + CART_POST_GLYPH + " : " + _LANG_CMD_MAP_POST });
  if (flags[CART_LIBRARY_ROOM])
    entries += ({ "  " + CART_LIBRARY_GLYPH + " : " + _LANG_CMD_MAP_LIBRARY });
  if (flags[CART_SMITHY_ROOM])
    entries += ({ "  " + CART_SMITHY_GLYPH + " : " + _LANG_CMD_MAP_SMITHY });
  if (flags[CART_STABLES_ROOM])
    entries += ({ "  " + CART_STABLES_GLYPH + " : " + _LANG_CMD_MAP_STABLES });
  if (flags[CART_JAIL_ROOM])
    entries += ({ "  " + CART_JAIL_GLYPH + " : " + _LANG_CMD_MAP_JAIL });
  if (flags[CART_HOME_ROOM])
    entries += ({ "  " + CART_HOME_GLYPH + " : " + _LANG_CMD_MAP_HOMES });
  if (flags[CART_UP_ROOM])
    entries += ({ "  ^ : " + _LANG_CMD_MAP_UP_STAIRS });
  if (flags[CART_DOWN_ROOM])
    entries += ({ "  v : " + _LANG_CMD_MAP_DOWN_STAIRS });
  if (flags[CART_QUEST_ROOM])
    entries += ({ "  %^BOLD%^YELLOW%^!%^RESET%^ : " + _LANG_CMD_MAP_NEW_QUESTS });
  if (flags[CART_FINISH_QUEST_ROOM])
    entries += ({ "  %^BOLD%^YELLOW%^?%^RESET%^ : " + _LANG_CMD_MAP_FINISHED_QUESTS });
  if (flags[CART_COAST_ROOM])
    entries += ({ "  %^BLUE%^[ ]%^RESET%^ : " + _LANG_CMD_MAP_COAST });
  if (flags[CART_WATER_ROOM])
    entries += ({ "  %^BLUE%^[~]%^RESET%^ : " + _LANG_CMD_MAP_WATER });
  if (flags[CART_BRIDGE_ROOM])
    entries += ({ "  %^YELLOW%^[=]%^RESET%^ : " + _LANG_CMD_MAP_BRIDGE });

  return out + _legend_columns(entries, avail);
}

static int cmd(string str, object me, string verb)
{
  mapping view;
  object cart;
  int style, cols, avail;

  // The view is only cheap because the neighbourhood around the player is
  // already resident, and that is true of a player the cleaner can see and
  // has had time to warm. The two cases where it is not:
  //
  //   - a fully invisible coder: they are left out of the retain set, so
  //     their surroundings are not kept loaded for them;
  //   - the first seconds of a session: the prewarm walk is chunked across
  //     ticks and is still running.
  if (me->user() && me->user()->query_invis() == 2)
  {
    notify_fail(_LANG_CMD_MAP_INVISIBLE);
    return 0;
  }

  if (time() - me->query_ontime() < MAP_SETTLE_SECONDS)
  {
    notify_fail(_LANG_CMD_MAP_JUST_ARRIVED);
    return 0;
  }

  // pick a style from the trailing argument
  style = MAP_STYLE_DEFAULT;
  if (str && strlen(str))
  {
    if (member_array(str, _LANG_CMD_MAP_OPT_COMPACT) != -1)
      style = MAP_STYLE_COMPACT;
    else if (member_array(str, _LANG_CMD_MAP_OPT_UNICODE) != -1)
      style = MAP_STYLE_UNICODE;
    else if (member_array(str, _LANG_CMD_MAP_OPT_COORDS) != -1)
    {
      if (!me->query_coder())
      {
        notify_fail(_LANG_CMD_MAP_UNKNOWN_VARIANT + query_help());
        return 0;
      }
      style = MAP_STYLE_COORDS;
    }
    else
    {
      notify_fail(_LANG_CMD_MAP_UNKNOWN_VARIANT + query_help());
      return 0;
    }
  }

  // Players always get the full picture (eager BFS, full inventory scan
  // for quest / enemy / guard / etc. markers). If the load cascade ever
  // becomes a problem on a particular area we will revisit; for now the
  // user-facing verb is intentionally a single-shape command without
  // tuning knobs. Code paths that need the cheaper lazy scan call the
  // handler directly with `([ "deep": 0 ])`.
  cart = load_object(CARTOGRAPHY_HANDLER);
  view = cart->query_map_view(me, ([ "deep": 1 ]));

  if (!view)
  {
    if (!environment(me))
      notify_fail(_LANG_CMD_MAP_NO_ENV);
    else if (environment(me)->query_dungeon_room())
      notify_fail(_LANG_CMD_MAP_INVALID);
    else
      notify_fail(_LANG_CMD_MAP_INVALID);
    return 0;
  }

  switch (style)
  {
    case MAP_STYLE_COMPACT:
      // compact stays bare — the parchment frame wouldn't fit a much
      // denser grid usefully and the look is meant to be terse anyway
      write("\n" + cart->render_compact(view) + "\n");
      break;
    case MAP_STYLE_UNICODE:
      write("\n" + cart->render_unicode(view) + "\n");
      break;
    case MAP_STYLE_COORDS:
      // each (x,y) tag is 8 chars wide — wraps past the parchment width
      write("\n" + cart->render_coords(view) + "\n");
      break;
    default:
      // the legend columns must fit what the terminal leaves to the frame
      cols = me->user() ? (int)me->user()->query_cols() : 0;
      avail = (cols > 0 ? cols : 80) -
              handler("frames")->query_frame_overhead("scroll");
      write("\n" +
            handler("frames")->frame(
              _build_inner(cart->render_color_by_area(view),
                           _scan_legend(view), avail),
              "", 0, 0, "scroll") +
            "\n");
      break;
  }

  return 1;
}
