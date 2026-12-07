/*
 * bosses command: the bosses of your game (the NPCs with the boss component),
 * their level, how many times each has been defeated and how many players it
 * has killed,
 * from the bosses handler (/lib/handlers/bosses.c). With a name it shows that
 * boss's full name, its description and its record: who defeated it the first and the last time, the shortest
 * fight and the latest groups to take it on. Coders can force a prune with
 * 'bosses prune'.
 */

#include <mud/cmd.h>
#include <language.h>
#include <user/terminal.h>

inherit CMD_BASE;

// how many of the latest deaths a record shows
#define SHOWN_DEATHS 5
// the narrowest the name column of the list gets on a small terminal
#define MIN_NAME_WIDTH 10

void setup()
{
  set_aliases(_LANG_CMD_BOSSES_ALIAS);
  set_usage(_LANG_CMD_BOSSES_SYNTAX);
  set_help(_LANG_CMD_BOSSES_HELP);
}

// A fight's length as minutes and seconds.
private string _duration(int seconds)
{
  return sprintf("%d:%02d", seconds / 60, seconds % 60);
}

// The line of a death: when, who struck the blow, who fought, how long.
private string _death_line(mapping death)
{
  return sprintf(_LANG_BOSSES_DEATH_LINE, ctime(death["time"], 4),
                 strlen(death["killer"]) ? death["killer"] : _LANG_BOSSES_NOBODY,
                 query_multiple_short(death["group"]),
                 _duration(death["seconds"]));
}

/**
 * A table cell of `width` characters: padded with spaces (on the left when
 * `right` is set) or cut with an ellipsis when it does not fit. The width is
 * measured without the colour codes, which keep their colour when the text
 * fits; a text cut to fit loses them.
 */
private string _cell(string text, int width, int right)
{
  string plain;
  int len, i, chars;

  plain = (string)TERM_HANDLER->clean_string(text);
  len = strlen(plain, 1);
  if (len > width)
  {
    // keep width - 1 characters, never cutting one of several bytes in two
    for (i = 0, chars = 0; i < strlen(plain); i++)
      if ((plain[i] & 0xC0) != 0x80 && ++chars == width)
        break;
    return plain[0 .. i - 1] + "…";
  }

  if (right)
    return pad("", width - len) + text;
  return text + pad("", width - len);
}

/**
 * The name a boss is listed under, without colour codes: its short when it
 * is known (the list shows it with its colours), else its name.
 */
private string _shown_name(mapping boss)
{
  if (stringp(boss["short"]) && strlen(boss["short"]))
    return (string)TERM_HANDLER->clean_string(boss["short"]);
  return boss["name"];
}

// The list of the bosses of a game, as a table with column headings.
private string _list_text(object bosses_ob, string game)
{
  string * keys;
  string * levels, * deaths, * killed;
  mapping boss;
  string ret, head;
  int i, cols, name_w, level_w, deaths_w, killed_w, table_w;

  keys = bosses_ob->query_game_bosses(game);
  if (!sizeof(keys))
    return "";

  // the numeric columns are as wide as their heading or their widest figure
  levels = allocate(sizeof(keys));
  deaths = allocate(sizeof(keys));
  killed = allocate(sizeof(keys));
  name_w = strlen(_LANG_BOSSES_COL_NAME, 1);
  level_w = strlen(_LANG_BOSSES_COL_LEVEL, 1);
  deaths_w = strlen(_LANG_BOSSES_COL_DEFEATS, 1);
  killed_w = strlen(_LANG_BOSSES_COL_KILLED, 1);

  for (i = 0; i < sizeof(keys); i++)
  {
    boss = bosses_ob->query_boss(keys[i]);
    // a boss of no fixed level that has not been placed since levels were kept shows none
    levels[i] = bosses_ob->query_boss_level(keys[i]) ?
                "" + bosses_ob->query_boss_level(keys[i]) : "-";
    deaths[i] = "" + boss["deaths"];
    killed[i] = "" + boss["killed"];
    if (strlen(_shown_name(boss), 1) > name_w)
      name_w = strlen(_shown_name(boss), 1);
    if (strlen(levels[i]) > level_w)
      level_w = strlen(levels[i]);
    if (strlen(deaths[i]) > deaths_w)
      deaths_w = strlen(deaths[i]);
    if (strlen(killed[i]) > killed_w)
      killed_w = strlen(killed[i]);
  }

  // the name column takes what is left of the frame, never less than a
  // few characters (two spaces separate each column)
  cols = this_user()->query_cols();
  if (cols <= 0)
    cols = 80;
  table_w = cols - handler("frames")->query_frame_overhead(nil);
  if (name_w > table_w - level_w - deaths_w - killed_w - 6)
    name_w = table_w - level_w - deaths_w - killed_w - 6;
  if (name_w < MIN_NAME_WIDTH)
    name_w = MIN_NAME_WIDTH;

  head = _cell(_LANG_BOSSES_COL_NAME, name_w, 0) + "  " +
         _cell(_LANG_BOSSES_COL_LEVEL, level_w, 1) + "  " +
         _cell(_LANG_BOSSES_COL_DEFEATS, deaths_w, 1) + "  " +
         _cell(_LANG_BOSSES_COL_KILLED, killed_w, 1);
  ret = head + "\n" + pad("", strlen(head, 1), "-") + "\n";

  for (i = 0; i < sizeof(keys); i++)
  {
    boss = bosses_ob->query_boss(keys[i]);
    ret += _cell(stringp(boss["short"]) ? boss["short"] : boss["name"], name_w, 0) + "  " +
           _cell(levels[i], level_w, 1) + "  " +
           _cell(deaths[i], deaths_w, 1) + "  " +
           _cell(killed[i], killed_w, 1) + "\n";
  }

  return ret + "\n" + _LANG_BOSSES_LIST_HINT;
}

// The record of one boss, under its full name and description when known.
private string _record_text(mapping boss, mapping info)
{
  string ret;
  mapping * recent;
  int i, first, width, cols;

  cols = this_user()->query_cols();
  if (cols <= 0)
    cols = 80;

  ret = "";
  if (info["short"] && TERM_HANDLER->clean_string(info["short"]) != boss["name"])
    ret += info["short"] + "\n";
  // a blank line between the name and the description
  if (strlen(ret) && info["long"])
    ret += "\n";
  if (info["long"])
    ret += wrap(info["long"], cols - handler("frames")->query_frame_overhead(nil));
  if (strlen(ret))
    ret += "\n";

  ret += sprintf(_LANG_BOSSES_RECORD_TOTALS, _LANG_BOSSES_TIMES(boss["deaths"]),
                _LANG_BOSSES_PLAYERS(boss["killed"]));

  if (!boss["deaths"])
    return ret + _LANG_BOSSES_UNDEFEATED;

  // labels padded to the longest one so the values line up
  width = strlen(_LANG_BOSSES_FIRST, 1);
  if (strlen(_LANG_BOSSES_LAST, 1) > width)
    width = strlen(_LANG_BOSSES_LAST, 1);
  if (strlen(_LANG_BOSSES_FASTEST, 1) > width)
    width = strlen(_LANG_BOSSES_FASTEST, 1);

  ret += _cell(_LANG_BOSSES_FIRST, width, 0) + _death_line(boss["first"]) + "\n";
  ret += _cell(_LANG_BOSSES_LAST, width, 0) + _death_line(boss["last"]) + "\n";
  ret += _cell(_LANG_BOSSES_FASTEST, width, 0) + _death_line(boss["fastest"]) + "\n";

  recent = boss["recent"];
  first = sizeof(recent) - SHOWN_DEATHS;
  if (first < 0)
    first = 0;

  ret += "\n" + _LANG_BOSSES_RECENT;
  for (i = sizeof(recent) - 1; i >= first; i--)
    ret += "  " + _death_line(recent[i]) + "\n";

  return ret;
}

static int cmd(string str, object me, string verb)
{
  object bosses_ob;
  mapping boss;
  string game, key, text;

  bosses_ob = handler("bosses", me);
  if (!bosses_ob)
  {
    notify_fail(_LANG_BOSSES_BROKEN);
    return 0;
  }

  if (str == _LANG_BOSSES_PRUNE && me->query_coder())
  {
    write(sprintf(_LANG_BOSSES_PRUNED, bosses_ob->prune()));
    return 1;
  }

  game = game_name(me);

  if (!strlen(str))
  {
    text = _list_text(bosses_ob, game);
    if (!strlen(text))
    {
      write(_LANG_BOSSES_NONE);
      return 1;
    }

    tell_object(me, handler("frames")->frame(text, _LANG_BOSSES_TITLE,
                                             this_user()->query_cols()));
    return 1;
  }

  key = bosses_ob->find_boss(game, str);
  if (!strlen(key))
  {
    write(_LANG_BOSSES_UNKNOWN);
    return 1;
  }

  boss = bosses_ob->query_boss(key);
  tell_object(me, handler("frames")->frame(_record_text(boss, bosses_ob->query_boss_info(key)), boss["name"],
                                           this_user()->query_cols()));
  return 1;
}
