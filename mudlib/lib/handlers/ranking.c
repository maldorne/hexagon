/*
 * Ranking handler: the highest levels reached in every class, guild and job,
 * by players and by the NPCs that are one particular person alike, so anybody
 * can compare themselves with the rest of their group.
 *
 * For each group (the path of its class, guild or job object) it keeps the
 * names at each level, each under a key for who it is: a player's name, an
 * NPC's short with its colours, replaced whenever the NPC comes back into the
 * world. Only the RANKING_LEVELS highest levels are kept: whoever falls below
 * the lowest one kept drops out. Coders are left out, and so are test characters (a name starting
 * with RANKING_TEST_PREFIX) and the jobs players cannot take.
 *
 * Updated when a level changes and when a player logs in (RANKING_OB->update);
 * shown by the ranking command.
 *
 * prune() drops the entries of characters that no longer exist: a player whose
 * save is gone, an NPC whose template is gone, is no longer a named one or no
 * longer has that short or name, a source .c file that is gone, and the old "name:"
 * entries nobody (player or named template) answers to. The ranking command
 * runs it at most once every RANKING_PRUNE_EVERY seconds; 'ranking prune'
 * forces it.
 *
 * From the CcMud ranking (obj/handlers/ranking.c), neverbot 06/2010.
 */

#include <mud/config.h>
#include <user/player.h>

inherit "/lib/core/object.c";

#define RANKING_SAVE "/save/ranking"
// how many different levels of each group are kept
#define RANKING_LEVELS 11
// seconds between two prunes asked for by the ranking command
#define RANKING_PRUNE_EVERY 300
// players whose name starts with it are test characters, never ranked
#define RANKING_TEST_PREFIX "test"

// group path -> ([ level : ([ key : name ]) ]). The key says who it is (see
// _identity_key), so two with the same name do not collide.
mapping ranking;

// when the last prune ran
private int last_prune;

// ticks that must be left to weigh one more entry in a prune; below that the
// prune stops and goes on from a call_out
#define PRUNE_TICK_MARGIN 3000000

// state of a prune in progress: verdicts by game, key and name, the template
// names found per game, and the walks of a game's tree still under way
// (([ game : ({ directories left, names found so far }) ]))
private mapping prune_verdicts;
private mapping prune_game_names;
private mapping prune_name_walks;

// NPCs waiting to be weighed, all in one call_out (see queue_check)
static object * pending_checks;

// Names that were ranked by mistake before entries had a key, dropped when the
// old format is read.
private string * _stale_names()
{
  return ({ "Jabalí", "Lobo gris", "Pájaro", "Panadero", "Guardián",
            "Centinela", "Guardia", "Zorro", "Ciervo", "Viajera perdida",
            "Carcelero", "Guardián del tesoro", "Oso", "Bibliotecaria",
            "Banquero", "Tabernero", "Herrero", "Granjera", "Tendero",
            "Tendera" });
}

// Read the old format (level -> ({ names }) per group): the stale names and
// the groups outside any game (the mudlib's generic ones) go, the rest are kept under a "name:" key
// that the real one replaces when that character is next placed. Whether
// anything changed.
private int _migrate()
{
  string * groups, * names;
  mapping levels, kept;
  int * keys;
  int i, j, k, changed;

  groups = map_indices(ranking);
  for (i = 0; i < sizeof(groups); i++)
  {
    levels = ranking[groups[i]];

    // only the groups of a game are kept
    if (groups[i][0 .. 6] != "/games/")
    {
      map_delete(ranking, groups[i]);
      changed = 1;
      continue;
    }

    if (!mappingp(levels))
    {
      map_delete(ranking, groups[i]);
      changed = 1;
      continue;
    }

    keys = map_indices(levels);
    if (!sizeof(keys) || !pointerp(levels[keys[0]]))
      continue;

    changed = 1;
    kept = ([ ]);
    for (j = 0; j < sizeof(keys); j++)
    {
      names = levels[keys[j]] - _stale_names();
      if (!sizeof(names))
        continue;

      kept[keys[j]] = ([ ]);
      for (k = 0; k < sizeof(names); k++)
        kept[keys[j]]["name:" + names[k]] = names[k];
    }

    if (map_sizeof(kept))
      ranking[groups[i]] = kept;
    else
      map_delete(ranking, groups[i]);
  }

  return changed;
}

void create()
{
  ranking = ([ ]);
  pending_checks = ({ });
  ::create();
  restore_object(RANKING_SAVE, 1);
  if (!mappingp(ranking))
    ranking = ([ ]);
  if (_migrate())
    save_object(RANKING_SAVE, 1);
}

void setup()
{
  string name;
  int cnum;

  // Anticloning: only the master instance should exist.
  if (sscanf(file_name(this_object()), "%s#%d", name, cnum) == 2)
  {
    write("This object cannot be cloned.\n");
    dest_me();
    return;
  }

  reset_get();
  set_name("ranking handler");
  set_short("Ranking handler");
  set_long("This is the ranking handler!\n");
  add_alias("handler");
  add_plural("handlers");

  move("bing");
}

int move(mixed dest, varargs mixed messin, mixed messout)
{
  ::move(HANDLERS_HOME, messin, messout);
}

void save_handler()
{
  save_object(RANKING_SAVE, 1);
}

// The class somebody is ranked under: a game's own class with the same id
// stands for the mudlib's generic one, so the NPCs of a game built on the
// generic classes rank beside the players, who take the game's.
private string _class_group(object who)
{
  string path, game, file;
  object class_ob;

  path = who->query_class_ob();
  if (!path || !strlen(path) || path[0 .. 16] != "/lib/obj/classes/")
    return path;

  game = game_name(who);
  class_ob = load_object(path);
  if (!game || !strlen(game) || !class_ob)
    return path;

  file = handler("games")->query_class_file(game, class_ob->query_class_id());
  return strlen(file) ? file : path;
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

/**
 * A ranked name without its colour codes, to sort and compare it by.
 *
 * @param name a name as the ranking keeps it
 * @return the name with every %^CODE%^ taken out
 */
string query_plain_name(string name)
{
  string * parts;
  int i;

  if (!name)
    return "";

  // the text between two "%^" alternates with the codes, which are all
  // uppercase letters and underscores
  parts = explode("%^" + name + "%^", "%^");
  for (i = 0; i < sizeof(parts); i++)
    if (strlen(parts[i]) && upper_case(parts[i]) == parts[i] &&
        lower_case(parts[i]) != parts[i] && strsrch(parts[i], " ") == -1)
      parts[i] = "";

  return implode(parts, "");
}

// Take every entry with this key (or this displayed name) off a group's
// levels. Whether any was there.
private int _remove_entry(mapping levels, string key, string name)
{
  int * keys;
  string * entries;
  int i, j, found;

  keys = map_indices(levels);
  for (i = 0; i < sizeof(keys); i++)
  {
    entries = map_indices(levels[keys[i]]);
    for (j = 0; j < sizeof(entries); j++)
      if (entries[j] == key || (name &&
          lower_case(query_plain_name(levels[keys[i]][entries[j]])) ==
          lower_case(query_plain_name(name))))
      {
        map_delete(levels[keys[i]], entries[j]);
        found = 1;
      }

    if (!map_sizeof(levels[keys[i]]))
      map_delete(levels, keys[i]);
  }

  return found;
}

/**
 * Whether a group may be ranked: its object still exists, and when it is a
 * job, players may take it.
 */
private int _is_rankable_group(string group)
{
  object ob;

  if (!group || !strlen(group))
    return 0;
  if (file_size(group) < 0 &&
      file_size(group + ".c") < 0)
    return 0;

  catch(ob = load_object(group));
  if (!ob)
    return 0;

  return !ob->query_is_job() || ob->query_playable();
}

/** Whether a player name belongs to a test character. */
private int _is_test_name(string name)
{
  return strlen(name) >= strlen(RANKING_TEST_PREFIX) &&
    lower_case(name)[0 .. strlen(RANKING_TEST_PREFIX) - 1] == RANKING_TEST_PREFIX;
}

// Put somebody at their level of a group, keeping only the highest levels.
// Whether the group changed.
private int _place(string group, string key, string name, int level)
{
  mapping levels;
  int * keys;
  int changed;

  if (!group || !strlen(group) || level <= 0)
    return 0;

  if (!_is_rankable_group(group))
    return 0;

  levels = ranking[group];
  if (!levels)
  {
    levels = ([ ]);
    ranking[group] = levels;
  }

  // already there, at this level
  if (levels[level] && levels[level][key] == name)
    return 0;

  // off the level it held before, and off the entry that only knew its name
  changed = _remove_entry(levels, key, nil);
  changed += _remove_entry(levels, "name:" + name, nil);

  // a new level lower than all the ones kept, when they are all taken, is not
  // kept either
  keys = _levels_ascending(levels);
  if (!levels[level] && sizeof(keys) >= RANKING_LEVELS && level < keys[0])
    return changed;

  if (!levels[level])
    levels[level] = ([ ]);
  levels[level][key] = name;

  // the lowest levels go once there are more than RANKING_LEVELS of them
  keys = _levels_ascending(levels);
  while (sizeof(keys) > RANKING_LEVELS)
  {
    map_delete(levels, keys[0]);
    keys = keys[1 ..];
  }

  return 1;
}

// The key of an NPC: its template source in the form the game's templates are
// read by, so one NPC spawned once by its full file path and once by its
// relative source is still one entry.
private string _npc_key(string game, string source)
{
  string game_dir, relative;

  if (sscanf(source, "/games/%s/%s", game_dir, relative) == 2 &&
      game_dir == game)
  {
    if (strlen(relative) > 2 && relative[strlen(relative) - 2 ..] == ".c")
      relative = relative[.. strlen(relative) - 3];
    if (("/lib/handlers/bestiary")->query_template(game, relative))
      source = relative;
  }

  return "npc:" + source;
}

// What tells one ranked character from another: a player by name, an NPC by
// the template or file it comes from.
private string _identity_key(object who)
{
  mixed source, game;

  if (who->query_player())
    return "player:" + lower_case((string)who->query_name());

  // a plain monster has no npc source at all, only its file
  source = who->query_npc_source();
  if (!stringp(source) || !strlen(source))
    source = base_name(who);

  game = who->query_npc_game();
  if (!stringp(game) || !strlen(game))
    return "npc:" + source;

  return _npc_key(game, source);
}

/**
 * Weighs an NPC in the ranking a few seconds from now, once its setup and
 * template are done. Every NPC created asks; one call_out serves them all, so
 * an area loading hundreds of NPCs does not fill the driver's call_out table.
 *
 * @param npc  the NPC born or levelled
 */
void queue_check(object npc)
{
  pending_checks += ({ npc });
  if (find_call_out("flush_checks") == -1)
    call_out("flush_checks", 5);
}

/**
 * Weighs the NPCs queued by queue_check (those destructed meanwhile are
 * skipped). Public because the call_out dispatcher reaches it through
 * call_other.
 */
void flush_checks()
{
  object * npcs;
  int i;

  npcs = pending_checks - ({ nil });
  pending_checks = ({ });
  for (i = 0; i < sizeof(npcs); i++)
    catch(npcs[i]->check_ranking());
}

// Weigh somebody against the groups they belong to: their class, their guild
// and their job, each with its own level.
void update(object who)
{
  string name, key;
  mixed short_desc;
  string * held;
  int changed, i;

  if (!who || who->query_coder())
    return;

  // players always; NPCs only when they are somebody by name: a template one
  // with a proper name, a plain monster marked as the only one
  if (who->query_player())
  {
    if (who->query_property(GUEST_PROP) ||
        _is_test_name((string)who->query_name()))
      return;
  }
  else if (!who->has_proper_name() &&
           (stringp(who->query_npc_source()) || !who->query_only_one()))
    return;

  // an NPC shows as its short, colours, titles and all; a player by name
  short_desc = who->query_player() ? who->query_cap_name() : who->query_short();
  name = stringp(short_desc) ? short_desc : nil;
  if (!name || !strlen(name))
    return;

  key = _identity_key(who);

  changed = _place(_class_group(who), key, name,
                   (int)who->query_class_level());
  changed += _place(who->query_guild_ob(), key, name,
                    (int)who->query_guild_level());
  held = who->query_job_obs();
  for (i = 0; i < sizeof(held); i++)
    changed += _place(held[i], key, name, (int)who->query_job_level(held[i]));

  if (changed)
    save_handler();
}

// The ranking of one group, as level -> names, or nil when nobody is in it.
mapping query_group_ranking(string group)
{
  mapping levels, ret;
  int * keys;
  int i;

  levels = ranking[group];
  if (!levels)
    return nil;

  ret = ([ ]);
  keys = map_indices(levels);
  for (i = 0; i < sizeof(keys); i++)
    ret[keys[i]] = sort_array(map_values(levels[keys[i]]));

  return ret;
}

string * query_groups() { return map_indices(ranking); }

/**
 * The ranking of one group with who each name is: level -> ([ key : name ]),
 * the key starting with "player:" or "npc:".
 *
 * @param group the path of the class, guild or job object
 * @return nil when nobody is in it
 */
mapping query_group_entries(string group)
{
  mapping levels, ret;
  int * keys;
  int i;

  levels = ranking[group];
  if (!levels)
    return nil;

  ret = ([ ]);
  keys = map_indices(levels);
  for (i = 0; i < sizeof(keys); i++)
    ret[keys[i]] = ([ ]) + levels[keys[i]];

  return ret;
}

// Take a name off every group, for a character that is gone. Whether it was in
// any.
int remove_name(string name)
{
  string * groups;
  int i, found;

  groups = map_indices(ranking);
  for (i = 0; i < sizeof(groups); i++)
    found += _remove_entry(ranking[groups[i]], nil, name);

  if (found)
    save_handler();
  return found;
}

/**
 * A character that stops existing leaves every group of the ranking. Called
 * when the player retires.
 *
 * @param name name of the retired character
 */
void retire_user(string name)
{
  string * groups;
  string key;
  int i;

  if (!this_user() || (this_user()->player() &&
      this_user()->player()->query_name() != name && !this_user()->query_admin()))
    return;

  key = "player:" + lower_case(name);
  groups = map_indices(ranking);
  for (i = 0; i < sizeof(groups); i++)
  {
    _remove_entry(ranking[groups[i]], key, nil);

    if (!map_sizeof(ranking[groups[i]]))
      map_delete(ranking, groups[i]);
  }

  save_handler();
}

// The lowercase values of a template field that is one string or one per
// gender.
private string * _gender_values(mixed value)
{
  string * values;
  mixed * by_gender;
  int i;

  if (stringp(value))
    return ({ lower_case(value) });

  values = ({ });
  if (mappingp(value))
  {
    by_gender = map_values(value);
    for (i = 0; i < sizeof(by_gender); i++)
      if (stringp(by_gender[i]))
        values += ({ lower_case(by_gender[i]) });
  }

  return values;
}

// The lowercase names a template gives its NPC (one, or one per gender), only
// when it is a named one; an empty list otherwise.
private string * _template_names(mapping t)
{
  if (!mappingp(t) || !t["proper_name"])
    return ({ });

  return _gender_values(t["name"]);
}

// Every lowercase name given by the named templates of a game, found by
// walking its tree. Costly, so it is only asked for when a "name:" entry
// needs it, and done in slices: when the ticks run short the walk is kept in
// prune_name_walks and nil is returned, to go on in the next prune slice. Only
// a template whose text mentions "proper_name" is decoded.
private mapping _game_template_names(string game)
{
  mapping found;
  string * queue, * names, suffix, dir, source, data;
  mixed * entries;
  int i, j, len, left;

  if (!prune_name_walks)
    prune_name_walks = ([ ]);
  if (!prune_name_walks[game])
    prune_name_walks[game] = ({ ({ "/games/" + game + "/" }), ([ ]) });

  queue = prune_name_walks[game][0];
  found = prune_name_walks[game][1];
  suffix = "." + mud_language() + ".json";
  len = strlen(suffix);

  while (sizeof(queue))
  {
    left = eval_cost();
    if (left >= 0 && left < PRUNE_TICK_MARGIN)
    {
      prune_name_walks[game] = ({ queue, found });
      return nil;
    }

    dir = queue[0];
    queue = queue[1 ..];

    entries = get_dir(dir + "*", -1);
    for (i = 0; i < sizeof(entries); i++)
    {
      if (entries[i][1] == -2)
      {
        queue += ({ dir + entries[i][0] + "/" });
        continue;
      }

      if (strlen(entries[i][0]) <= len ||
          entries[i][0][strlen(entries[i][0]) - len ..] != suffix)
        continue;

      // decoding is the expensive part: skip templates of unnamed NPCs
      data = read_file(dir + entries[i][0]);
      if (!data || sscanf(data, "%*s\"proper_name\"") != 1)
        continue;

      source = dir + entries[i][0][0 .. strlen(entries[i][0]) - len - 1];
      names = _template_names(("/lib/handlers/bestiary")->query_template(game, source));
      for (j = 0; j < sizeof(names); j++)
        found[names[j]] = 1;
    }
  }

  map_delete(prune_name_walks, game);
  return found;
}

// Whether the NPC ranked under this source and displayed name still exists:
// by its template when it has one (still a named one with that name), else by
// its source file.
private int _npc_exists(string game, string source, string name)
{
  mapping t;

  t = ("/lib/handlers/bestiary")->query_template(game, source);
  if (t)
  {
    if (!sizeof(_template_names(t)))
      return 0;
    // ranked by its short; a template with no short shows its name
    return member_array(lower_case(name),
                        _gender_values(t["short"]) + _template_names(t)) != -1;
  }

  // no template: a legacy source file is enough while it is there
  return strlen(source) > 2 && source[strlen(source) - 2 ..] == ".c" &&
         file_size(source) >= 0;
}

// Whether the NPC ranked under this source still does the job: its template
// names it. A source with no template is left alone.
private int _npc_holds_job(string game, string source, string job)
{
  mapping t;
  mixed held;

  t = ("/lib/handlers/bestiary")->query_template(game, source);
  if (!mappingp(t))
    return 1;
  if (!mappingp(t["social_obs"]))
    return 0;

  held = t["social_obs"]["job"];
  if (stringp(held))
    return held == job;
  if (arrayp(held))
    return member_array(job, held) != -1;
  return 0;
}

private int _prune_pass();

/**
 * Takes out of every group the entries of characters that no longer exist (see
 * the header). Unless forced, it does nothing when it ran less than
 * RANKING_PRUNE_EVERY seconds ago. Checking an NPC decodes its template, so
 * the work is done in slices: when the ticks run short the verdicts reached so
 * far are kept and prune_step carries on from a call_out.
 *
 * @param force  prune even if it ran recently
 * @return how many entries were removed in this first slice
 */
int prune(varargs int force)
{
  if (!force && last_prune && time() - last_prune < RANKING_PRUNE_EVERY)
    return 0;
  last_prune = time();

  // a prune still going on restarts from scratch
  prune_game_names = ([ ]);
  prune_name_walks = ([ ]);
  prune_verdicts = ([ ]);
  return _prune_pass();
}

/**
 * Next slice of a prune that ran out of ticks. Public because the call_out
 * dispatcher reaches it through call_other.
 */
void prune_step()
{
  if (prune_verdicts)
    _prune_pass();
}

// One pass over every entry, using the verdicts already reached. Stops, saves
// and schedules prune_step when the ticks run short; otherwise drops the
// verdicts at the end. Returns how many entries it removed.
private int _prune_pass()
{
  mapping levels;
  string * groups, * entries;
  string game, key, name, source, who, normal;
  int * keys;
  int i, j, k, removed, keep, left, max_level;

  groups = map_indices(ranking);
  for (i = 0; i < sizeof(groups); i++)
  {
    if (sscanf(groups[i], "/games/%s/%*s", game) != 2)
      continue;

    // a guild, class or job that is gone, or a job players cannot take
    if (!_is_rankable_group(groups[i]))
    {
      for (j = 0, keys = map_indices(ranking[groups[i]]); j < sizeof(keys); j++)
        removed += map_sizeof(ranking[groups[i]][keys[j]]);
      map_delete(ranking, groups[i]);
      continue;
    }

    levels = ranking[groups[i]];
    keys = map_indices(levels);

    // a job ranks no higher than its last level
    max_level = 0;
    if (groups[i]->query_is_job())
      max_level = groups[i]->query_max_level();

    for (j = 0; j < sizeof(keys); j++)
    {
      if (max_level && keys[j] > max_level)
      {
        removed += map_sizeof(levels[keys[j]]);
        map_delete(levels, keys[j]);
        continue;
      }

      entries = map_indices(levels[keys[j]]);
      for (k = 0; k < sizeof(entries); k++)
      {
        key = entries[k];
        name = levels[keys[j]][key];

        // an NPC ranked by its full file path joins its template's entry
        if (sscanf(key, "npc:%s", source) &&
            (normal = _npc_key(game, source)) != key)
        {
          map_delete(levels[keys[j]], key);
          if (levels[keys[j]][normal])
            removed++;
          else
            levels[keys[j]][normal] = name;
          key = normal;
        }

        // an NPC that no longer does the job leaves the job's ranking
        if (max_level && sscanf(key, "npc:%s", source) &&
            !_npc_holds_job(game, source, groups[i]))
        {
          map_delete(levels[keys[j]], key);
          removed++;
          continue;
        }

        // one verdict per game, key and name
        who = game + "|" + key + "|" + name;
        if (prune_verdicts[who] == nil)
        {
          // out of ticks: keep what is done and go on later
          left = eval_cost();
          if (left >= 0 && left < PRUNE_TICK_MARGIN)
          {
            if (removed)
              save_handler();
            if (find_call_out("prune_step") == -1)
              call_out("prune_step", 0);
            return removed;
          }

          if (sscanf(key, "player:%s", source))
            keep = player_exists(source) && !_is_test_name(source);
          else if (sscanf(key, "npc:%s", source))
            keep = _npc_exists(game, source, name);
          else if (sscanf(key, "name:%s", source))
          {
            if (!prune_game_names[game])
            {
              prune_game_names[game] = _game_template_names(game);
              // the walk ran out of ticks: go on with it later
              if (!prune_game_names[game])
              {
                if (removed)
                  save_handler();
                if (find_call_out("prune_step") == -1)
                  call_out("prune_step", 0);
                return removed;
              }
            }
            keep = player_exists(lower_case(source)) ||
                   prune_game_names[game][lower_case(source)];
          }
          else
            keep = 1;
          prune_verdicts[who] = keep ? 1 : 0;
        }

        if (!prune_verdicts[who])
        {
          map_delete(levels[keys[j]], key);
          removed++;
        }
      }

      if (!map_sizeof(levels[keys[j]]))
        map_delete(levels, keys[j]);
    }

    if (!map_sizeof(levels))
      map_delete(ranking, groups[i]);
  }

  if (removed)
    save_handler();

  // finished
  prune_verdicts = nil;
  prune_game_names = nil;
  prune_name_walks = nil;
  return removed;
}

void dest_me()
{
  save_handler();
  ::dest_me();
}

mixed * stats()
{
  return ::stats() + ({ ({ "Groups", map_sizeof(ranking) }) });
}
