/*
 * By Radix - 1996 for FRMud
 * race_ob       - Race
 * guild_ob      - Guild
 * group_ob      - Clans (Special Interest Groups)
 * race_group_ob - Racial Groups (Dwarf Clans, Orc Tribes, Drow Houses, ...)
 * New CcMud:
 * job_ob        - Profession
 * deity_ob      - Religion
 * city_ob       - Citizenship
 * class_ob      - Class (generic guild)
 *
 * The file is no longer guild-race.c but has been renamed to groups_obs.c 
 * (I don't know who came up with putting a hyphen in a file name, as it makes things 
 * like guild-race::function() impossible. neverbot@Cc, 23/4/2003)
 *
 * Modified the old guild_joined to keep track of all guilds the player has belonged to.
 * neverbot 18/7/03
 *
 * Extracted everything related to the old commands (gr_commands) to create 
 * a new system of feats (feats.c), neverbot 11/10/08
 *
 * Added a new system of specialties for each of the social groups.
 * neverbot 20/10/2012
 *
 * Renamed as social.c, neverbot 10/2016
 */


#include <user/player.h>
#include <living/living.h>
#include <living/social.h>
#include <living/races.h>
#include <living/combat.h>
#include <living/race-groups.h>
#include <mud/secure.h>
#include <language.h>

inherit skills "/lib/living/skills";
inherit specs "/lib/living/specs";

// guild_joined[guild_ob] = ({ level, first time joined, last time left, })
mapping guild_joined;
// the jobs held, kind -> path, and every job ever joined, path ->
// ({ level, ({ ({ joined, left }), ... }) }) with left -1 while held
mapping jobs, jobs_joined;
// the played age, in seconds, at which a job of each kind was last joined
mapping job_join_ages;
// a save written before jobs by kind: the history of the one job held, read
// once by convert_legacy_job and then cleared
mapping job_joined;

int class_level;
int guild_level;
// the played age, in seconds, at which this living last joined a guild
int guild_join_age;

// we have too many global variables, so I put all the xx_ob in a single array
// neverbot 3/2002
string * social_object_list;

// lifetime totals of the worship (DEITY_TOT_* keys in <deities.h>), saved with
// the living; the deities handler only keeps a devotion that decays
mapping deity_totals;
// string race_ob, guild_ob;
// string group_ob, race_group_ob;
// string job_ob, deity_ob;

string * query_job_obs();
private int _join_job(string str, object job);

void create()
{
  social_object_list = allocate(NUM_SOCIAL_OBJECTS);
  deity_totals = ([ ]);
  guild_joined = ([ ]);
  jobs = ([ ]);
  jobs_joined = ([ ]);
  job_join_ages = ([ ]);
  guild_level = 0;
  class_level = 0;

  skills::create();
  specs::create();
}

string * query_social_object_list() { return social_object_list; }
void set_social_object_list(string * list)
{
  // allow the login process (and migrations) to change this
  if (!SECURE->valid_progname("/lib/core/login"))
    return;

  social_object_list = list;
}

// A refused social object path, written down for the coders. Nobody is told
// on the spot: whoever this_player() is may only have walked into the room
// that built this living.
private void _log_social_path(string str, string setter, string why)
{
  log_file("social_paths", "[" + ctime(time(), 4) + "] " + setter + "(\"" +
    str + "\") on " + file_name(this_object()) + " (" +
    this_object()->query_cap_name() + "): " + why + "\n");
}

// A social object is named by its full path, ".c" included: any other form
// is a bug in whoever passes it, so it is reported and refused.
private int _full_social_path(string str, string setter)
{
  if (strlen(str) > 2 && str[strlen(str) - 2 ..] == ".c")
    return TRUE;

  _log_social_path(str, setter, "not a path ending in \".c\"");
  return FALSE;
}

// Whether a path lies in the shared directory of a social object or in the
// same directory of the game the living belongs to.
private int _in_social_dirs(string str, string lib_dir, string game_subdir)
{
  string * dirs;
  string root;
  int i;

  root = game_root(this_object());
  // a player still logging in stands nowhere yet: the game is the path's own
  if (root == "/" && strlen(game_from_path(str)))
    root = "/games/" + game_from_path(str) + "/";

  dirs = ({ lib_dir, root + game_subdir });

  for (i = 0; i < sizeof(dirs); i++)
    if (extract(str, 0, strlen(dirs[i]) - 1) == dirs[i])
      return TRUE;

  return FALSE;
}

void social_commands()
{
  skills_commands();
  specs_commands();
}

string query_race_group_ob();

void start_player()
{
  string * held;
  int i;

  if (social_object_list[GUILD_OB])
    catch(social_object_list[GUILD_OB]->start_player(this_object()));
  if (social_object_list[RACE_OB])
    catch(social_object_list[RACE_OB]->start_player(this_object()));
  if (social_object_list[GROUP_OB])
    catch(social_object_list[GROUP_OB]->start_player(this_object()));
  if (query_race_group_ob())
    catch(social_object_list[RACEG_OB]->start_player(this_object()));
  for (i = 0; i < sizeof(held = query_job_obs()); i++)
    catch(held[i]->start_player(this_object()));
  if (social_object_list[DEITY_OB])
    catch(social_object_list[DEITY_OB]->start_player(this_object()));
  if (social_object_list[CITY_OB])
    catch(social_object_list[CITY_OB]->start_player(this_object()));
  if (social_object_list[CLASS_OB])
    catch(social_object_list[CLASS_OB]->start_player(this_object()));

  // A body that wears a race knows its tongue and has one of them selected.
  if (social_object_list[RACE_OB])
  {
    this_object()->add_languages(
      social_object_list[RACE_OB]->query_initial_languages());

    if (!strlen(this_object()->query_current_language()) &&
        sizeof(this_object()->query_languages()))
      this_object()->set_language(this_object()->query_languages()[0]);
  }

  skills::start_skills();
}

// Re-assert the racial aliases on a living that already wears its race.
// Aliases are static, so anything rebuilt rather than created comes back
// without them.
void start_race()
{
  string * aliases;
  int i;

  if (!social_object_list[RACE_OB])
    return;

  // A body wears the placeholder race until it is given a real one; drop its
  // word unless that is genuinely the race.
  if (social_object_list[RACE_OB] != DEFAULT_RACE_OB)
  {
    aliases = DEFAULT_RACE_OB->query_race_aliases();
    for (i = 0; i < sizeof(aliases); i++)
      this_object()->remove_alias(aliases[i]);
  }

  aliases = social_object_list[RACE_OB]->query_race_aliases();
  for (i = 0; i < sizeof(aliases); i++)
    this_object()->add_alias(aliases[i]);
}

void set_race_ob(string str)
{
  string * old_aliases;
  string style;
  int i;

  if (undefinedp(str) || !strlen(str))
    str = DEFAULT_RACE_OB;

  // for any object, the valid directories are the common one, and the specific for its game
  if (!_in_social_dirs(str, DEFAULT_RACE_DIR, "obj/races/"))
  {
    _log_social_path(str, "set_race_ob", "not in a races directory");
    return;
  }

  if (!_full_social_path(str, "set_race_ob"))
    return;

  if (file_size(str) < 0)
  {
    tell_object(this_object(),"El intento de set_race_ob no ha funcionado. "+
      "Díselo a alguien que pueda arreglarlo.\n");
    return;
  }

  // Taniwha 1997, stop these accumulating on race change
  this_object()->adjust_bonus_str(-this_object()->query_bonus_str());
  this_object()->adjust_bonus_con(-this_object()->query_bonus_con());
  this_object()->adjust_bonus_dex(-this_object()->query_bonus_dex());
  this_object()->adjust_bonus_cha(-this_object()->query_bonus_cha());
  this_object()->adjust_bonus_wis(-this_object()->query_bonus_wis());
  this_object()->adjust_bonus_int(-this_object()->query_bonus_int());
  this_object()->adjust_bonus_per(-this_object()->query_bonus_per());
  this_object()->adjust_bonus_wil(-this_object()->query_bonus_wil());

  // Remove the old language if they have one. Flode - 150997
  if (social_object_list[RACE_OB])
  {
    this_object()->remove_languages(
      social_object_list[RACE_OB]->query_initial_languages(), 1);
      // Set one of the current languages, neverbot 02/2006
      if (sizeof(this_object()->query_languages()) > 0)
        this_object()->set_language(this_object()->query_languages()[0]);

      // the outgoing race's words, which the race itself lists
      old_aliases = social_object_list[RACE_OB]->query_race_aliases();
      for (i = 0; i < sizeof(old_aliases); i++)
        this_object()->remove_alias(old_aliases[i]);

      // the way of fighting of the outgoing race goes with it
      style = social_object_list[RACE_OB]->query_natural_style();
      if (strlen(style))
      {
        this_object()->remove_known_unarmed_style(style);
        this_object()->set_unarmed_combat_style(DEF_UNARMED_STYLE_NAME, 1);
      }
  }

  social_object_list[RACE_OB] = str;
  this_object()->add_languages(social_object_list[RACE_OB]->query_initial_languages());
  // Set one of the languages (the first one), neverbot 02/2006
  if (sizeof(social_object_list[RACE_OB]->query_initial_languages()) > 0)
    this_object()->set_language(social_object_list[RACE_OB]->query_initial_languages()[0]);

  this_object()->set_weight(social_object_list[RACE_OB]->query_race_weight());
  social_object_list[RACE_OB]->set_racial_bonuses(this_object());

  // Racial aliases go on here rather than in the race's start_player, because
  // overrides of that hook do not chain.
  // with lineages this would add an alias such as "Humano (Velan)"
  // this_object()->add_alias(lower_case(this_object()->query_race()));
  start_race();

  // a race whose creatures fight in their own way: they know that style at
  // their best and it is the one they use
  style = social_object_list[RACE_OB]->query_natural_style();
  if (strlen(style))
  {
    this_object()->add_known_unarmed_style(style, 100);
    this_object()->set_unarmed_combat_style(style, 1);
  }

  // if (this_object()->query_player())
  //  this_object()->add_alias("*"+lower_case(this_object()->query_race())+"*");

  this_object()->reset_hands();

  social_object_list[RACE_OB]->start_player(this_object());

} /* set_race_ob() */

void set_race(string str) { set_race_ob(DEFAULT_RACE_DIR + str + ".c"); }


string query_race_ob() { return social_object_list[RACE_OB]; }

// New system of subraces, neverbot 6/03
// The name of the base race of a lineage, or "" for a race that is none
string query_base_race_name()
{
  object ob;
  if (social_object_list[RACE_OB])
    if (ob = load_object(social_object_list[RACE_OB]->query_base_race()))
        return (string)ob->query_name();
  return "";
}

// The id of the base race of a lineage, or "" for a race that is none
string query_base_race_id()
{
  object ob;
  if (social_object_list[RACE_OB])
    if (ob = load_object(social_object_list[RACE_OB]->query_base_race()))
        return (string)ob->query_race_id();
  return "";
}

string query_base_race_ob()
{
  string str;
  if (social_object_list[RACE_OB])
    if (str = social_object_list[RACE_OB]->query_base_race())
        return str;
  return "";
}

// Change: now query_race_name returns the name of the race
// and query_race returns its short!! neverbot 6/03
string query_race_name()
{
  if (social_object_list[RACE_OB])
    return ((string)social_object_list[RACE_OB]->query_name());
  else
    return "Sin Raza";
}

// The id of the race, for code to compare: never translated
string query_race_id()
{
  if (social_object_list[RACE_OB])
    return (string)social_object_list[RACE_OB]->query_race_id();
  return "";
}

string query_race()
{ /* should return the name of our race */
  if (social_object_list[RACE_OB])
    return ((string)social_object_list[RACE_OB]->query_short());
  else
    return "Sin Raza";
} /* query_race() */

// *****************************************
//  New object for the Class, neverbot 6/03
// *****************************************

void set_class_ob(string str)
{
  if (!_full_social_path(str, "set_class_ob"))
    return;

  if (!load_object(str))
  {
    social_object_list[CLASS_OB] = nil;
    return;
  }

  social_object_list[CLASS_OB] = str;
  this_object()->set_xp(0);
  this_object()->set_extreme_str(0);
  class_level = 1;
}

void set_class(string str)
{
  set_class_ob("/lib/obj/classes/" + str + ".c");
}

string query_class_ob() { return social_object_list[CLASS_OB]; }

string query_class_name()
{
  if (social_object_list[CLASS_OB])
    return ((string)social_object_list[CLASS_OB]->query_name());
  else
    return ("Sin Clase");
}

// The id of the class, for code to compare: never translated
string query_class_id()
{
  if (social_object_list[CLASS_OB])
    return (string)social_object_list[CLASS_OB]->query_class_id();
  return "";
}

string query_class()
{
  if (social_object_list[CLASS_OB])
    return ((string)social_object_list[CLASS_OB]->query_short());
  else
    return ("Sin Clase");
}

// *****************************************

// guild_joined[guild_ob] = ({ level, first time joined, last time left, })

mapping query_guild_joined(){ return guild_joined; }

void set_guild_joined(mapping map)
{
  // allow the login process (and migrations) to change this
  if (!SECURE->valid_progname("/lib/core/login"))
    return;

  guild_joined = map;
}

// The seconds this living has been played, or 0 for one that does not count
// them (only a player does: query_time_on counts back from now).
private int _played_age()
{
  mixed time_on;

  time_on = this_object()->query_time_on();
  return intp(time_on) ? -time_on : 0;
}

void set_guild_ob(string str)
{
  mixed * values;
  string old_guild;
  int old_level;

  old_guild = social_object_list[GUILD_OB];
  old_level = this_object()->query_guild_level();

  // Save the data of the guild we leave
  if (old_guild && load_object(old_guild))
  {
    // Update the data of the previous guild
    values = guild_joined[old_guild];
    guild_joined[old_guild] = ({ old_level,
                                (sizeof(values)?values[1]:time()),
                                 time(),
                              });
  }

  // Leaving a guild
  if (!strlen(str))
  {
    // Remove the specialization, if any
    this_object()->reset_guild_spec();

    social_object_list[GUILD_OB] = nil;
    guild_level = 0;
    return;
  }

  if (!_full_social_path(str, "set_guild_ob"))
    return;

  if ( !load_object(str) || (!load_object(str)->query_legal_player(this_object()) ) )
    return;

  // Set the new guild
  social_object_list[GUILD_OB] = str;
  // when it was joined, in played time, which starts the wait before the next
  guild_join_age = _played_age();
  // this_object()->set_xp(0); // NO!, class and guild experience are the same

  // If it is one we have never been in
  if (undefinedp(guild_joined[str]))
  {
    guild_level = 1;
    guild_joined[str] = ({ 1, time(), -1, });
  }
  // We join a guild we had left
  else
  {
    values = guild_joined[str];
    guild_level = values[0];
  }

  // Remove the specialization, if any
  this_object()->reset_guild_spec();

  // Player initialization
  // This only happens the first time
  social_object_list[GUILD_OB]->join_player(this_object());
  // This, every time we log in
  social_object_list[GUILD_OB]->start_player(this_object());

  // what the new guild does not allow is taken off
  this_object()->unwear_illegal_armour();
  this_object()->unhold_illegal_arms();

  // its first level may carry a title
  this_object()->check_new_titles();
} /* set_guild_ob() */

int query_guild_join_age() { return guild_join_age; }

// The seconds of play left before this living may join a guild again: joining
// one starts a wait of GUILD_JOIN_WAIT. Nothing to wait for somebody who never
// joined one, nor for a living that does not count its play (an NPC).
int query_guild_join_wait()
{
  int age, wait;

  if (!map_sizeof(guild_joined))
    return 0;

  age = _played_age();
  if (age <= 0)
    return 0;

  wait = guild_join_age + GUILD_JOIN_WAIT - age;
  return wait > 0 ? wait : 0;
}

void set_guild(string str)
{
  set_guild_ob("/lib/obj/guilds/" + str + ".c");
}

string query_guild_ob() { return social_object_list[GUILD_OB]; }

string query_guild_name()
{
  if (social_object_list[GUILD_OB])
    return ((string)social_object_list[GUILD_OB]->query_name());
  else
    return ("Sin Gremio");
}

string query_guild()
{
  if (social_object_list[GUILD_OB])
    return ((string)social_object_list[GUILD_OB]->query_short());
  else
    return ("Sin Gremio");
}

// This is for groups such as Blades of Balance, Silver Fists, Hellfire Cult.
// These groups should be highly elite and interacial/interguild.  Should
// have a special focus or meaning in their organization. - Radix 1996
void set_group_ob(string str)
{
  // string tmp;
  if (!strlen(str))
  {
    social_object_list[GROUP_OB] = nil;
    return;
  }

  // if (sscanf(str,"/%s", tmp) == 1)
  //   str = extract(str,1);

  if (!_in_social_dirs(str, "/lib/obj/groups/", "obj/groups/"))
  {
    write("Illegal path for set_group_ob.\n");
    return;
  }

  if (!_full_social_path(str, "set_group_ob"))
    return;

  if ( !load_object(str) || (!load_object(str)->query_legal_player(this_object()) ) )
    return;

  social_object_list[GROUP_OB] = str;
  social_object_list[GROUP_OB]->start_player(this_object());
  return;
} /* set_group_ob() */

//string query_group_ob() { return group_ob; }
string query_group_ob()
{
  if (social_object_list[GROUP_OB])
    if (file_size(social_object_list[GROUP_OB]) < 1)
      social_object_list[GROUP_OB] = nil;
  return social_object_list[GROUP_OB];
}

string query_group_name()
{
  if (social_object_list[GROUP_OB])
    return ((string)social_object_list[GROUP_OB]->query_short());
  else
    return ("Sin Grupo");
}

// This is for Dwarf clans, Drow houses, Orc tribes...
// Radix 1996
void set_race_group_ob(string str)
{
  // string tmp;
  if (!strlen(str))
  {
    social_object_list[RACEG_OB] = nil;
    return;
  }

  // if (sscanf(str,"/%s", tmp) == 1)
  //   str = extract(str,1);

  if (!_in_social_dirs(str, "/lib/obj/race-groups/", "obj/race-groups/"))
  {
    write("Illegal path in set_race_group_ob.\n");
    return;
  }

  if (!_full_social_path(str, "set_race_group_ob"))
    return;

  if ( !load_object(str) || (!load_object(str)->query_legal_player(this_object()) ) )
    return;

  social_object_list[RACEG_OB] = str;
  social_object_list[RACEG_OB]->start_player(this_object());
  return;
}

/**
 * The file of this living's race group. A group file moved inside the game
 * (a new folder for its race) is found again by its id, the file's name, and
 * the new path is kept.
 */
string query_race_group_ob()
{
  string path, id, * parts;

  path = social_object_list[RACEG_OB];
  if (!path || file_size(path) >= 0)
    return path;

  parts = explode(path, "/");
  id = parts[sizeof(parts) - 1];
  if (strlen(id) > 2 && id[strlen(id) - 2 ..] == ".c")
    id = id[0 .. strlen(id) - 3];

  path = handler(RACE_GROUPS_HANDLER, this_object())->query_group_path(id);
  if (path)
    social_object_list[RACEG_OB] = path;

  return social_object_list[RACEG_OB];
}

string query_race_group_name()
{
  if (query_race_group_ob())
    return ((string)social_object_list[RACEG_OB]->query_short());
  else
    return ("Sin Grupo Racial");
}

// Jobs: a living holds at most one of each kind (gathering, crafting,
// service, see JOB_KINDS in <living/social.h>). A job has levels but no
// experience: each level is given by a quest (REWARD_JOB_LEVEL).

// A save written before jobs by kind restores these as nil.
private void _init_jobs()
{
  if (!mappingp(jobs))
    jobs = ([ ]);
  if (!mappingp(jobs_joined))
    jobs_joined = ([ ]);
  if (!mappingp(job_join_ages))
    job_join_ages = ([ ]);
}

/**
 * The jobs held, kind -> job path.
 */
mapping query_jobs()
{
  _init_jobs();
  return ([ ]) + jobs;
}

/**
 * The job held of one kind.
 * @param  kind  JOB_KIND_GATHERING, JOB_KIND_CRAFTING or JOB_KIND_SERVICE
 * @return its path, nil when none
 */
string query_job(string kind)
{
  _init_jobs();
  return jobs[kind];
}

/**
 * The paths of the jobs held, in the order of JOB_KINDS.
 */
string * query_job_obs()
{
  string * kinds, * list;
  int i;

  _init_jobs();

  kinds = JOB_KINDS;
  list = ({ });
  for (i = 0; i < sizeof(kinds); i++)
    if (jobs[kinds[i]])
      list += ({ jobs[kinds[i]] });

  return list;
}

/**
 * Calls a hook on every job held, each in its own catch (on_kill, on_death,
 * player_quit, on_body_part_taken...).
 * @param  fun   the function of the job object
 * @param  args  what it is called with
 */
void call_job_hooks(string fun, mixed args...)
{
  string * held;
  int i;

  held = query_job_obs();
  for (i = 0; i < sizeof(held); i++)
    catch(call_other(held[i], fun, args...));
}

/**
 * Whether the living holds a job now.
 * @param  path  the job object, full path with .c
 */
int has_job(string path)
{
  _init_jobs();
  return stringp(path) && member_array(path, map_values(jobs)) != -1;
}

/**
 * Every job ever joined, held or left:
 * path -> ({ level, ({ ({ joined, left }), ... }) }), left -1 while held.
 */
mapping query_jobs_joined()
{
  _init_jobs();
  return jobs_joined;
}

void set_jobs_joined(mapping map)
{
  _init_jobs();
  // allow the login process (and migrations) to change this
  if (!SECURE->valid_progname("/lib/core/login"))
    return;

  jobs_joined = map;
}

void set_jobs(mapping map)
{
  _init_jobs();
  // allow the login process (and migrations) to change this
  if (!SECURE->valid_progname("/lib/core/login"))
    return;

  jobs = map;
}

/**
 * The level reached in a job, kept when it is left.
 * @param  path  the job object; none gives the highest level of the jobs held
 * @return 0 for a job never joined
 */
int query_job_level(varargs string path)
{
  string * held;
  int i, best;

  _init_jobs();

  if (path)
    return jobs_joined[path] ? jobs_joined[path][0] : 0;

  held = query_job_obs();
  best = 0;
  for (i = 0; i < sizeof(held); i++)
    if (jobs_joined[held[i]] && jobs_joined[held[i]][0] > best)
      best = jobs_joined[held[i]][0];

  return best;
}

/**
 * The names of the jobs held, as players read them, in the order of JOB_KINDS.
 */
string * query_job_names()
{
  string * held, * names;
  int i;

  held = query_job_obs();
  names = ({ });
  for (i = 0; i < sizeof(held); i++)
    names += ({ (string)held[i]->query_short() });

  return names;
}

/**
 * The name of one job held, or the words for none.
 * @param  path  the job object; none takes the first job held
 */
string query_job_name(varargs string path)
{
  string * held;

  if (!path)
  {
    held = query_job_obs();
    path = sizeof(held) ? held[0] : nil;
  }

  if (path && has_job(path))
    return (string)path->query_short();

  return _LANG_SOCIAL_NO_JOB;
}

/**
 * Leaves a job held. Its level stays in query_jobs_joined, so coming back
 * takes it up where it was.
 * @param  path  the job object
 * @return 1 when it was held
 */
int leave_job(string path)
{
  string kind;
  mixed * spans;

  _init_jobs();

  if (!has_job(path))
    return 0;

  kind = path->query_job_kind();
  if (jobs[kind] != path)
    kind = map_indices(jobs)[member_array(path, map_values(jobs))];

  jobs[kind] = nil;

  spans = jobs_joined[path][1];
  if (sizeof(spans) && spans[sizeof(spans) - 1][1] == -1)
    spans[sizeof(spans) - 1][1] = time();

  if (kind == JOB_KIND_SERVICE)
    this_object()->reset_job_spec();

  return 1;
}

/**
 * Joins a job, in the slot of its kind: the job held of that kind, if any, is
 * left. The first time it starts at level 1; a job left before comes back at
 * the level it had.
 * @param  str  the job object, full path with .c
 * @return 1 when the living holds it now
 */
int set_job_ob(string str)
{
  object job;

  _init_jobs();

  if (!strlen(str))
    return 0;

  // for any object, the valid directories are the common one, and the specific
  // for its game
  if (!_in_social_dirs(str, DEFAULT_JOB_DIR, "obj/jobs/"))
  {
    _log_social_path(str, "set_job_ob", "not in a jobs directory");
    return 0;
  }

  if (!_full_social_path(str, "set_job_ob"))
    return 0;

  job = load_object(str);
  if (!job || !job->query_legal_player(this_object()))
    return 0;

  return _join_job(str, job);
}

// Places a job in the slot of its kind, once whoever asks has checked that
// the living may hold it.
private int _join_job(string str, object job)
{
  string kind;

  _init_jobs();

  if (has_job(str))
    return 1;

  kind = job->query_job_kind();
  if (jobs[kind])
    leave_job(jobs[kind]);

  jobs[kind] = str;
  // when it was joined, in played time, which starts the wait of this kind
  job_join_ages[kind] = _played_age();

  if (undefinedp(jobs_joined[str]))
    jobs_joined[str] = ({ 1, ({ ({ time(), -1 }) }) });
  else
    jobs_joined[str][1] += ({ ({ time(), -1 }) });

  // Player initialization
  // This only happens the first time
  job->join_player(this_object());
  // This, every time we log in
  job->start_player(this_object());

  // its first level may carry a title
  this_object()->check_new_titles();

  return 1;
}

/**
 * Moves a job saved before jobs by kind (one slot of the social object list,
 * its history in job_joined) into the jobs by kind, at level 1: levels are
 * given by quests now. The login migration and the restore of an NPC call it.
 */
void convert_legacy_job()
{
  string old;
  string * paths;
  int i;

  _init_jobs();

  old = social_object_list[JOB_OB];
  social_object_list[JOB_OB] = nil;

  // job_joined[path] = ({ level, first time joined, last time left })
  if (mappingp(job_joined))
  {
    paths = map_indices(job_joined);
    for (i = 0; i < sizeof(paths); i++)
      if (paths[i] != old && undefinedp(jobs_joined[paths[i]]) &&
          file_size(paths[i]) > 0 && sizeof(job_joined[paths[i]]) > 2)
        jobs_joined[paths[i]] = ({ 1, ({ ({ job_joined[paths[i]][1],
                                            job_joined[paths[i]][2] }) }) });
  }
  job_joined = nil;

  // it was held already: no directory or legality check, the game of the
  // living may not be known yet while it logs in
  if (stringp(old) && file_size(old) > 0 && load_object(old))
    _join_job(old, load_object(old));
}

/**
 * The seconds of play left before this living may join another job of a kind:
 * joining one starts a wait of JOB_JOIN_WAIT for that kind. Nothing to wait
 * for in a kind never joined, nor for a living that does not count its play.
 * @param  kind  the job kind
 */
int query_job_join_wait(string kind)
{
  int age, wait;

  _init_jobs();

  if (undefinedp(job_join_ages[kind]))
    return 0;

  age = _played_age();
  if (age <= 0)
    return 0;

  wait = job_join_ages[kind] + JOB_JOIN_WAIT - age;
  return wait > 0 ? wait : 0;
}

/**
 * Sets the level of a job held, within 1 and the top level of the job. A level
 * gained teaches the skills the job gives at it and may carry a title.
 * @param  path   the job object
 * @param  level  the new level
 * @return the level it has now, 0 when the job is not held
 */
int set_job_level(string path, int level)
{
  object ranking;
  int old, top;

  _init_jobs();

  if (!has_job(path))
    return 0;

  top = path->query_max_level();
  if (level > top)
    level = top;
  if (level < 1)
    level = 1;

  old = jobs_joined[path][0];
  if (level == old)
    return old;

  jobs_joined[path][0] = level;

  if (level > old)
  {
    tell_player(this_object(), _LANG_SOCIAL_JOB_LEVEL_UP);
    // the new level may teach a skill of the job
    catch(path->grant_job_skills(this_object()));
  }

  // the new level may carry a title with it
  this_object()->check_new_titles();

  // Log for players
  if (interactive(this_object()) && !this_object()->query_property(GUEST_PROP))
  {
    log_file(LOG_ADJUST_JOB_LEVEL, "[" + ctime(time(), 4) + "] " +
             this_object()->query_cap_name() + " " + path + " " + old +
             " -> " + level + "\n");

    // Rankings adjustment for players
    ranking = load_object(RANKING_OB);
    if (ranking)
      ranking->update(this_object());
  }

  return level;
}

/**
 * Moves the level of a job held up or down.
 * @param  path  the job object
 * @param  i     the change
 * @return the level it has now, 0 when the job is not held
 */
int adjust_job_level(string path, int i)
{
  _init_jobs();
  if (!has_job(path))
    return 0;

  return set_job_level(path, jobs_joined[path][0] + i);
}

/**
 * Whether a job this living has ever joined allows an effect: job skills and
 * spells stay usable after leaving the job.
 * @param  key  the spell's path (with .c) or the skill's id
 */
int query_job_allows(string key)
{
  string * paths;
  int i;

  _init_jobs();

  paths = map_indices(jobs_joined);
  for (i = 0; i < sizeof(paths); i++)
    if (load_object(paths[i]) && paths[i]->query_allows(key))
      return 1;

  return 0;
}

/**
 * The level an effect allowed only by jobs runs at: the highest level reached
 * in a job that allows it, held or left.
 * @param  key  the spell's path (with .c) or the skill's id
 * @return 0 when no job ever joined allows it
 */
int query_job_casting_level(string key)
{
  string * paths;
  int i, best;

  _init_jobs();

  paths = map_indices(jobs_joined);
  best = 0;
  for (i = 0; i < sizeof(paths); i++)
    if (jobs_joined[paths[i]][0] > best && load_object(paths[i]) &&
        paths[i]->query_allows(key))
      best = jobs_joined[paths[i]][0];

  return best;
}

/**
 * How high use may raise a percentage skill that is a job's: up to the cap
 * the jobs held that allow it give at their levels. A job skill that no job
 * held allows does not improve, unless the guild allows it too or it is
 * common.
 * @param  id  the skill id
 * @return -1 when jobs set no limit, else the cap (0 for none at all)
 */
int query_job_skill_cap(string id)
{
  string * paths;
  object skill;
  int i, cap, any;

  _init_jobs();

  if (!query_job_allows(id))
    return -1;

  // what the guild or a common skill allows improves as any other skill
  if (social_object_list[GUILD_OB] &&
      social_object_list[GUILD_OB]->query_allows(id))
    return -1;
  skill = nil;
  catch(skill = load_object(skill_path(id)));
  if (skill && skill->is_common_effect())
    return -1;

  paths = query_job_obs();
  cap = 0;
  any = 0;
  for (i = 0; i < sizeof(paths); i++)
  {
    if (!paths[i]->query_allows(id))
      continue;
    any = 1;
    if (paths[i]->query_job_skill_cap(id, jobs_joined[paths[i]][0]) > cap)
      cap = paths[i]->query_job_skill_cap(id, jobs_joined[paths[i]][0]);
  }

  return any ? cap : 0;
}

// For the deities. With a deity object we can do more
// interesting things with the worship of the gods
// neverbot 3/2002
void set_deity_ob(string str)
{
  // string tmp;
  if (!strlen(str))
  {
    social_object_list[DEITY_OB] = nil;
    return;
  }

  //  if (sscanf(str,"/%s", tmp) == 1)
  //  str = extract(str,1);

  // A deity is either one the mudlib ships or one of the game's own, the same
  // way a handler or a table resolves. The game is taken from the path being
  // set, not from the caller: it is the deity that says which game it belongs
  // to.
  if (str[0 .. strlen("/lib/obj/deities") - 1] != "/lib/obj/deities" &&
      !(strlen(game_from_path(str)) &&
        str == "/games/" + game_from_path(str) + "/obj/deities/" +
               explode(str, "/")[sizeof(explode(str, "/")) - 1]))
  {
    write("Illegal path in set_deity_ob.\n");
    return;
  }

  if (!_full_social_path(str, "set_deity_ob"))
    return;

  if ( !load_object(str) || (!load_object(str)->query_legal_player(this_object()) ) )
    return;

  social_object_list[DEITY_OB] = str;
  social_object_list[DEITY_OB]->start_player(this_object());
  return;
}

/** The lifetime worship totals, a copy. */
mapping query_deity_totals()
{
  if (!mappingp(deity_totals))
    deity_totals = ([ ]);
  return ([ ]) + deity_totals;
}

/** Adds to a lifetime worship total. */
void add_deity_total(string key, int amount)
{
  if (!mappingp(deity_totals))
    deity_totals = ([ ]);
  deity_totals[key] = (deity_totals[key] ? (int)deity_totals[key] : 0) + amount;
}

/** Sets a lifetime worship total. */
void set_deity_total(string key, int value)
{
  if (!mappingp(deity_totals))
    deity_totals = ([ ]);
  deity_totals[key] = value;
}

string query_deity_ob() { return social_object_list[DEITY_OB]; }

string query_deity_name()
{
  if (social_object_list[DEITY_OB])
   return ((string)social_object_list[DEITY_OB]->query_short());
  else
   return ("Sin Deidad");
}

string query_deity(){ return query_deity_name(); }

// For the citizenships.
// neverbot 4/2003
void set_city_ob(string str)
{
  // string tmp;
  if (!strlen(str))
  {
    social_object_list[CITY_OB] = nil;
    return;
  }

  // if (sscanf(str,"/%s", tmp) == 1)
  //  str = extract(str,1);

  // A citizenship object lives under an ".../obj/citizenships/" directory:
  // the shared /lib/obj/citizenships, or a game's own
  // /games/<game>/obj/citizenships. Accept any path with that segment rather
  // than a fixed prefix, so per-game citizenships validate too.
  if (strsrch(str, "/obj/citizenships/") < 0)
  {
    write("Illegal path in set_city_ob.\n");
    return;
  }

  if (!_full_social_path(str, "set_city_ob"))
    return;

  if ( !load_object(str) || (!load_object(str)->query_legal_player(this_object()) ) )
    return;

  social_object_list[CITY_OB] = str;
  social_object_list[CITY_OB]->start_player(this_object());
  return;
}

string query_city_ob() { return social_object_list[CITY_OB]; }

string query_city_name()
{
  if (social_object_list[CITY_OB])
    return ((string)social_object_list[CITY_OB]->query_short());
  else
    return ("Sin Ciudadanía");
}
string query_city(){ return query_city_name(); }
string query_citizenship(){ return query_city_name(); }

int query_citizen()
{
  if (social_object_list[CITY_OB])
    return 1;
  return 0;
}

// this was in player.c, now here (useful for monster.c too), neverbot 6/03
int query_level(){ return class_level; }

int adjust_level(int i)
{
  object ranking;

  // Those over lvl 100 is either immortals or cheat.. Noone needa it anyway.
  // Baldrick.
  if ((class_level + i) > 100)
  {
    notify_fail(_LANG_SOCIAL_FORGET_ABOUT_IT);
    return 0;
  }

  // on_level_change must be called before the level is adjusted
  if (query_class_ob())
    query_class_ob()->on_level_change(this_object(), i);

  // message about level up (except the first one, which is automatic)
  if (interactive(this_object()) && (class_level >= 5) && (i > 0))
  {
    this_object()->user()->add_notification("player", _LANG_SOCIAL_LEVEL_UP);

    log_file(LOG_ADJUST_LEVEL, "[" + ctime(time(), 4) + "] " + 
             this_object()->query_cap_name() + " adjusted " + i + 
             " levels [" + query_class_ob() + "], up to level " + class_level + "\n");
  }

  class_level += i;

  // the new level may carry a title with it
  this_object()->check_new_titles();

  // adjust player rank
  if (interactive(this_object()) && !this_object()->query_property(GUEST_PROP))
  {
    ranking = load_object(RANKING_OB);

    if (ranking)
      ranking->update(this_object());
  }

  return class_level;
}

int query_class_level(){ return query_level(); }
int query_guild_level(){ return guild_level; }
// max level of all guilds he has been
int query_max_guild_level()
{
  string * list;
  int i, res;

  res = guild_level;
  list = keys(guild_joined);

  // guild_joined[guild_ob] = ({ level, first time joined, last time left, })
  for (i = 0; i < sizeof(list); i++)
    // the current guild will be stored with an old level
    if (list[i] != query_guild_ob())
      if (guild_joined[list[i]][0] > res)
        res = guild_joined[list[i]][0];

  return res;
}

int adjust_class_level(int i){ return adjust_level(i); }
int adjust_guild_level(int i)
{
  object ranking;

  /* Those over lvl 100 is either immortals or cheat.. Noone needa it anyway.
   * Baldrick.     */
  // and never past the top level of the guild itself
  if ((guild_level + i) > 100 ||
      (query_guild_ob() && (guild_level + i) > query_guild_ob()->query_max_level()))
  {
    notify_fail("Olvídalo.\n");
    return 0;
  }

  // on_level_change must be called before the level is adjusted
  if (query_guild_ob())
    query_guild_ob()->on_level_change(this_object(), i);

  // Level up message (except the first level up, which is automatic)
  if ((guild_level >= 1) && (i > 0))
    tell_player(this_object(), "¡Subes tu nivel de gremio!");

  guild_level += i;

  // the new level may teach a skill of the guild
  if (i > 0 && query_guild_ob())
    catch(query_guild_ob()->grant_guild_skills(this_object()));

  // the new level may carry a title with it
  this_object()->check_new_titles();

  // Log for players
  if (interactive(this_object()) && !this_object()->query_property(GUEST_PROP))
  {
    log_file(LOG_ADJUST_GUILD_LEVEL, "["+ctime(time(),4)+"] "+this_object()->query_cap_name() +
           " ajusto "+i+" niveles ["+query_guild_ob()+"], quedandose en "+guild_level+"\n");

      // Rankings adjustment for players
    ranking = load_object(RANKING_OB);

    if (ranking)
      ranking->update(this_object());
  }

  return guild_level;
}

// A helper for the level advance system
int query_class_xp_needed()
{
  if (social_object_list[CLASS_OB])
    return social_object_list[CLASS_OB]->query_next_level_xp(this_object());
  return 0;
}

int query_guild_xp_needed()
{
  if (social_object_list[GUILD_OB])
    return social_object_list[GUILD_OB]->query_next_level_xp(this_object());
  return 0;
}

// For the system of xp types, neverbot 07/04
mapping query_xp_types()
{
  if (social_object_list[CLASS_OB])
    return social_object_list[CLASS_OB]->query_xp_types();
  return ([ ]);
}

mixed * stats()
{
  mixed * ret;
  ret = ({
    ({"Social Object List", social_object_list, }),
    ({"Deity Totals", deity_totals, }),
    ({"Guild Joined", guild_joined, }),
    ({"Jobs", jobs, }),
    ({"Jobs Joined", jobs_joined, }),
    ({"Job Join Ages", job_join_ages, }),
    ({"Guild Level", guild_level, }),
    ({"Class Level", class_level, }),
  });
  return ret + skills::stats() + specs::stats();
}
