/*
 * ranking command: the highest levels reached in the groups you belong to
 * (your class, your guild, your jobs), from the ranking handler
 * (/lib/handlers/ranking.c): every player of each level and one NPC, or every
 * NPC with 'ranking npcs'. 'ranking all' shows every group of your game
 * (coders: of every game); both arguments go together. Coders may take a name
 * off them. Before
 * showing, the handler drops the entries of characters that no longer exist
 * (at most once every few minutes); coders can force it with 'ranking prune'.
 *
 * From the CcMud ranking command, neverbot 06/2010.
 */

#include <mud/cmd.h>
#include <living/living.h>
#include <language.h>

inherit CMD_BASE;

void setup()
{
  set_aliases(_LANG_CMD_RANKING_ALIAS);
  set_usage(_LANG_CMD_RANKING_SYNTAX);
  set_help(_LANG_CMD_RANKING_HELP);
}

// The levels of a group, lowest first.
private int * _levels_ascending(mapping levels)
{
  int * keys;
  int i, j, swap;

  keys = map_indices(levels);
  for (i = 1; i < sizeof(keys); i++)
    for (j = i; j > 0 && keys[j - 1] > keys[j]; j--)
    {
      swap = keys[j];
      keys[j] = keys[j - 1];
      keys[j - 1] = swap;
    }

  return keys;
}

// What a group is, as a title prefix: a class, a guild or a job.
private string _group_kind(string group)
{
  if (strsrch(group, "/obj/classes/") != -1)
    return _LANG_RANKING_KIND_CLASS + ": ";
  if (strsrch(group, "/obj/guilds/") != -1)
    return _LANG_RANKING_KIND_GUILD + ": ";
  if (strsrch(group, "/obj/jobs/") != -1)
    return _LANG_RANKING_KIND_JOB + ": ";
  return "";
}

// Names in alphabetical order of their text, whatever colours they carry.
private string * _sort_names(object handler, string * names)
{
  mapping by_plain;
  string * plain, * ret;
  int i;

  by_plain = ([ ]);
  for (i = 0; i < sizeof(names); i++)
    by_plain[lower_case(handler->query_plain_name(names[i])) + "\n" + i] = names[i];

  plain = sort_array(map_indices(by_plain));
  ret = ({ });
  for (i = 0; i < sizeof(plain); i++)
    ret += ({ by_plain[plain[i]] });

  return ret;
}

// The names of one level: every player, then the NPCs (only the first unless
// all are asked for), each part in alphabetical order.
private string * _level_names(object handler, mapping entries, int all_npcs)
{
  string * keys, * players, * npcs, * names;
  int i;

  players = ({ });
  npcs = ({ });
  keys = map_indices(entries);
  for (i = 0; i < sizeof(keys); i++)
  {
    if (strsrch(keys[i], "player:") == 0)
      players += ({ entries[keys[i]] });
    else
      npcs += ({ entries[keys[i]] });
  }

  npcs = _sort_names(handler, npcs);
  if (!all_npcs && sizeof(npcs) > 1)
    npcs = npcs[0 .. 0];

  names = _sort_names(handler, players) + npcs;

  // a coloured name closes its colours, so they never run into the next one
  for (i = 0; i < sizeof(names); i++)
    if (handler->query_plain_name(names[i]) != names[i])
      names[i] += "%^RESET%^";

  return names;
}

// The column sprintf pads every line to its width: the spaces at the end of
// each line go.
private string _strip_line_ends(string text)
{
  string * lines;
  int i, end;

  lines = explode(text, "\n");
  for (i = 0; i < sizeof(lines); i++)
  {
    end = strlen(lines[i]);
    while (end > 0 && lines[i][end - 1] == ' ')
      end--;
    lines[i] = lines[i][0 .. end - 1];
  }

  return implode(lines, "\n");
}

// One group's ranking, highest level first. The names of a level go on one
// line, split by dots because an NPC's short may carry commas, and wrap under
// the first one, past the colon.
private string _group_text(object handler, string group, int all_npcs, int width)
{
  mapping levels;
  object group_ob;
  int * keys;
  string ret, label;
  int i;

  levels = handler->query_group_entries(group);
  if (!levels || !map_sizeof(levels))
    return "";

  group_ob = nil;
  catch(group_ob = load_object(group));
  ret = "  " + _group_kind(group) +
        (group_ob ? capitalize((string)group_ob->query_short()) : group) + "\n";

  keys = _levels_ascending(levels);
  for (i = sizeof(keys) - 1; i >= 0; i--)
  {
    label = sprintf("    " + _LANG_RANKING_LEVEL + " %2d: ", keys[i]);
    // the label goes in the format itself: column mode indents the lines
    // after the first by the format's text, not by a %s argument
    ret += _strip_line_ends(sprintf(label + "%-=*s", width - strlen(label) - 1,
             implode(_level_names(handler, levels[keys[i]], all_npcs),
                     " · "))) + "\n";
  }

  return ret + "\n";
}

// The name a game shows, from its master object; its directory when it has
// none.
private string _game_title(string game)
{
  object master;
  mixed name;

  master = nil;
  catch(master = load_object("/games/" + game + "/master.c"));
  name = master ? master->query_game_name() : nil;

  return (stringp(name) && strlen(name)) ? name : game;
}

// A line across the screen with the game's name in the middle.
private string _game_header(string game, int width)
{
  return sprintf("%p%|*s\n", '-', width,
                 fix_string("] %^BOLD%^GREEN%^" + _game_title(game) +
                            "%^RESET%^ ["));
}

static int cmd(string str, object me, string verb)
{
  object handler;
  string * groups;
  string ret, name, prefix, game, last_game, text;
  string * words;
  int i, all, all_npcs, width;

  handler = load_object(RANKING_OB);
  if (!handler)
  {
    notify_fail(_LANG_RANKING_BROKEN);
    return 0;
  }

  if (str && me->query_coder() && sscanf(str, _LANG_RANKING_REMOVE + " %s", name) == 1)
  {
    write(handler->remove_name(capitalize(name)) ? _LANG_RANKING_REMOVED :
                                                   _LANG_RANKING_NOT_FOUND);
    return 1;
  }

  if (str == _LANG_RANKING_PRUNE && me->query_coder())
  {
    write(sprintf(_LANG_RANKING_PRUNED, handler->prune(1)));
    return 1;
  }

  // entries of characters that no longer exist go first
  handler->prune();

  // the arguments go in any order: all groups, every NPC
  words = str ? explode(str, " ") - ({ "" }) : ({ });
  all = sizeof(words & _LANG_RANKING_ALL) > 0;
  all_npcs = sizeof(words & _LANG_RANKING_NPCS) > 0;
  if (sizeof(words - _LANG_RANKING_ALL - _LANG_RANKING_NPCS))
  {
    notify_fail(_LANG_RANKING_USAGE);
    return 0;
  }

  width = this_user() ? this_user()->query_cols() : 80;
  prefix = "/games/" + game_name(me) + "/";
  if (all)
  {
    // coders see every game, the rest their own
    groups = sort_array(handler->query_groups());
    if (!me->query_coder())
      for (i = sizeof(groups) - 1; i >= 0; i--)
        if (strsrch(groups[i], prefix) != 0)
          groups -= ({ groups[i] });
  }
  else
  {
    // never the groups of another game
    groups = ({ me->query_class_ob(), me->query_guild_ob() }) +
             me->query_job_obs() - ({ nil, "" });
    for (i = sizeof(groups) - 1; i >= 0; i--)
      if (strsrch(groups[i], "/games/") == 0 && strsrch(groups[i], prefix) != 0)
        groups -= ({ groups[i] });
  }

  ret = "";
  for (i = 0; i < sizeof(groups); i++)
  {
    text = _group_text(handler, groups[i], all_npcs, width);

    // a header for each game's groups
    if (all && me->query_coder() && strlen(text) && sscanf(groups[i], "/games/%s/%*s", game) == 2 &&
        game != last_game)
    {
      ret += _game_header(game, width);
      last_game = game;
    }
    ret += text;
  }

  if (!strlen(ret))
    ret = all ? _LANG_RANKING_ALL_EMPTY : _LANG_RANKING_EMPTY;
  else
  {
    ret = (all ? _LANG_RANKING_ALL_HEADER : _LANG_RANKING_HEADER) + ret;
    if (!all_npcs)
      ret += wrap(_LANG_RANKING_NPCS_HINT, width);
  }

  if (me->query_coder())
    ret += wrap(_LANG_RANKING_CODER_HINTS, width);

  write(ret);
  return 1;
}
