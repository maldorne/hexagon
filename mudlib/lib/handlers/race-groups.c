/*
 * Race groups handler.
 *
 * The roster of the clans, houses and tribes of every race that has them: who
 * belongs to which group, the rank each member holds, the war points of each
 * group, and who sponsors whom. A group object (/lib/race-group.c, inherited
 * by /games/<game>/obj/race-groups/*) holds only the rules of the group; all
 * that changes lives here and is saved.
 *
 * Every game has its own handler: /games/<game>/handlers/race-groups.c
 * inherits this one, points query_save_file at its own file and gives the
 * policy of each race (query_join_policies). Reach it with
 * handler("race-groups", ob), never by path.
 *
 * Everything is keyed by the group name (its query_name) and by lowercase
 * player names. A name is in at most one group, the one in the player's race
 * group slot. Nobody leaves a group alone: a rank with the right, or an admin,
 * exiles a member into the exiled group of the family, and the leader of the
 * group it came from (or an admin) brings them back.
 *
 * The functions that change the roster answer a string: "" when it was done,
 * the refusal to show otherwise.
 */

#include <mud/config.h>
#include <living/race-groups.h>
#include <living/titles.h>
#include <basic/gender.h>
#include <language.h>

inherit "/lib/core/object.c";

//   groups[id]       == ([ GROUP_MEMBERS : ([ name : member ]),
//                          GROUP_POINTS  : war points,
//                          GROUP_LEADER  : name of the computed leader,
//                          GROUP_FORCED  : name of the leader an admin forced ])
//   member           == ([ MEMBER_RANK, MEMBER_SINCE, MEMBER_LEVEL,
//                          MEMBER_GUILD, MEMBER_GUILD_LEVEL, MEMBER_GENDER ])
//                       and, in an exiled group, MEMBER_FROM / BY / WHEN / REASON
mapping groups;

//   sponsors[target name] == ({ ([ SPONSOR_BY, SPONSOR_GROUP, SPONSOR_WHEN ]) })
mapping sponsors;

// group name -> file, read from the group directories the first time it is
// needed; and when a victim of the war may be worth points again.
static mapping group_paths;
static mapping recent_deaths;

string query_save_file();
private void compute_leader(string id);
private void sync_title(string name);
void refresh_member(object pl);

void create()
{
  groups = ([ ]);
  sponsors = ([ ]);
  group_paths = nil;
  recent_deaths = ([ ]);
  ::create();

  if (strlen(query_save_file()))
    restore_object(query_save_file(), 1);

  if (!mappingp(groups))
    groups = ([ ]);
  if (!mappingp(sponsors))
    sponsors = ([ ]);
}

/** Where the roster is kept; a game's own handler names its file. */
string query_save_file() { return RACE_GROUPS_SAVE; }

/**
 * The join policy of each race of this game, by race id: JOIN_FREE or
 * JOIN_NOT_LEADER. A game's handler masks it; a race with no entry has no
 * group to choose.
 */
mapping query_join_policies() { return ([ ]); }

/**
 * Whether a character may be sponsored now: the game says where its
 * characters may still be given a group (the starting zone).
 */
int is_sponsorable(object target) { return 1; }

void setup()
{
  string name;
  int cnum;

  // Anticloning: only the master instance loaded through handler() may exist.
  if (sscanf(file_name(this_object()), "%s#%d", name, cnum) == 2)
    dest_me();
}

void save_handler()
{
  if (strlen(query_save_file()))
    save_object(query_save_file(), 1);
}

void dest_me()
{
  save_handler();
  ::dest_me();
}

// --- Group objects ---------------------------------------------------------

// Where this game keeps its group objects, then the shared ones.
private string * group_dirs()
{
  string game;

  game = game_name(this_object());

  if (strlen(game))
    return ({ "/games/" + game + "/" + RACE_GROUPS_GAME_DIR,
              RACE_GROUPS_LIB_DIR });

  return ({ RACE_GROUPS_LIB_DIR });
}

// The group files of a directory and of its subdirectories, one level down,
// as paths relative to it: a game keeps the groups of each race in a folder of
// their own.
private string * group_files(string dir)
{
  mixed * entries;
  string * files, * inner;
  string name;
  int i, j;

  entries = nil;
  catch(entries = get_dir(dir + "*", -1));
  if (!entries)
    return ({ });

  files = ({ });
  for (i = 0; i < sizeof(entries); i++)
  {
    name = entries[i][0];
    if (name == "." || name == "..")
      continue;

    if (entries[i][1] == -2)
    {
      inner = nil;
      catch(inner = get_dir(dir + name + "/*.c"));
      for (j = 0; inner && j < sizeof(inner); j++)
        files += ({ name + "/" + inner[j] });
    }
    else if (strlen(name) > 2 && name[strlen(name) - 2 ..] == ".c")
      files += ({ name });
  }

  return files;
}

private mapping group_map()
{
  string * dirs, * files;
  object ob;
  int i, j;

  if (group_paths)
    return group_paths;

  group_paths = ([ ]);
  dirs = group_dirs();

  for (i = 0; i < sizeof(dirs); i++)
  {
    files = group_files(dirs[i]);

    for (j = 0; j < sizeof(files); j++)
    {
      ob = nil;
      catch(ob = load_object(dirs[i] + files[j]));

      if (ob && stringp(ob->query_name()) && ob->query_ranks())
        group_paths[ob->query_name()] = dirs[i] + files[j];
    }
  }

  return group_paths;
}

/** Forgets the group files read, so the next question reads them again. */
void reload_groups() { group_paths = nil; }

/** The file of a group, nil when this game has none of that name. */
string query_group_path(string id) { return group_map()[id]; }

/** The object of a group, nil when this game has none of that name. */
object query_group(string id)
{
  string path;
  object ob;

  path = query_group_path(id);

  if (!path)
    return nil;

  catch(ob = load_object(path));
  return ob;
}

/** Every group of this game. */
string * query_all_group_ids() { return map_indices(group_map()); }

/** The groups a race may belong to, joinable or not. */
string * query_group_ids(string race)
{
  string * all, * out;
  object grp;
  int i;

  all = query_all_group_ids();
  out = ({ });

  for (i = 0; i < sizeof(all); i++)
  {
    grp = query_group(all[i]);

    if (grp && grp->query_legal_race(race))
      out += ({ all[i] });
  }

  return out;
}

/** The exiled group of a family, "" when it has none. */
string query_exiled_group(string family)
{
  string * all;
  object grp;
  int i;

  all = query_all_group_ids();

  for (i = 0; i < sizeof(all); i++)
  {
    grp = query_group(all[i]);

    if (grp && grp->query_exiled() && grp->query_family() == family)
      return all[i];
  }

  return "";
}

// --- Roster ----------------------------------------------------------------

private string name_of(object pl) { return lower_case(pl->query_name()); }

private int has_group(object pl)
{
  string path;

  path = pl->query_race_group_ob();
  return path && strlen(path);
}

private mapping group_record(string id)
{
  if (!mappingp(groups[id]))
    groups[id] = ([ GROUP_MEMBERS : ([ ]), GROUP_POINTS : 0,
                    GROUP_LEADER : "", GROUP_FORCED : "" ]);

  return groups[id];
}

/** The members of a group, ([ name : member ]). */
mapping query_members(string id) { return group_record(id)[GROUP_MEMBERS]; }

/** The group a player is on the roster of, "" when none. */
string query_member_group(string name)
{
  string * ids;
  int i;

  ids = map_indices(groups);

  for (i = 0; i < sizeof(ids); i++)
    if (mappingp(groups[ids[i]][GROUP_MEMBERS][name]))
      return ids[i];

  return "";
}

/** The roster entry of a player, nil when none. */
mapping query_member(string name)
{
  string id;

  id = query_member_group(name);
  return strlen(id) ? groups[id][GROUP_MEMBERS][name] : nil;
}

/** The rank id of a player, "" when none. */
string query_member_rank(string name)
{
  mapping member;

  member = query_member(name);
  return member ? member[MEMBER_RANK] : "";
}

/** The names of the members of a group that hold a rank above the lowest. */
string * query_rank_holders(string id)
{
  mapping members;
  string * names, * out;
  object grp;
  int i;

  grp = query_group(id);
  members = query_members(id);
  names = map_indices(members);
  out = ({ });

  for (i = 0; i < sizeof(names); i++)
    if (grp && members[names[i]][MEMBER_RANK] != grp->query_lowest_rank())
      out += ({ names[i] });

  return out;
}

/** The computed (or forced) leader of a group, "" when it has none. */
string query_leader(string id) { return group_record(id)[GROUP_LEADER]; }

// The facts of a living the roster keeps.
private mapping living_facts(object pl)
{
  string guild;

  guild = pl->query_guild_ob();

  return ([ MEMBER_LEVEL       : pl->query_class_level(),
            MEMBER_GUILD       : guild ? guild : "",
            MEMBER_GUILD_LEVEL : pl->query_guild_level(),
            MEMBER_GENDER      : pl->query_gender() ]);
}

// Writes the facts into an entry. Answers whether any of them changed.
private int update_facts(mapping member, object pl)
{
  mapping facts;
  string * keys;
  int i, changed;

  facts = living_facts(pl);
  keys = map_indices(facts);

  for (i = 0; i < sizeof(keys); i++)
    if (member[keys[i]] != facts[keys[i]])
    {
      member[keys[i]] = facts[keys[i]];
      changed = 1;
    }

  return changed;
}

// A new entry, at the lowest rank of its group.
private mapping new_member(string id, object pl)
{
  mapping member;

  member = ([ MEMBER_RANK  : query_group(id)->query_lowest_rank(),
              MEMBER_SINCE : time() ]);
  update_facts(member, pl);

  return member;
}

private void log_it(string text)
{
  log_file(LOG_RACE_GROUPS, "[" + ctime(time(), 4) + "] " + text + "\n");
}

private void tell_group(string id, string text)
{
  string * names;
  object pl;
  int i;

  names = map_indices(query_members(id));

  for (i = 0; i < sizeof(names); i++)
  {
    pl = find_player(names[i]);

    if (pl)
      tell_object(pl, text);
  }
}

private void tell_family(string family, string text)
{
  string * all;
  object grp;
  int i;

  all = query_all_group_ids();

  for (i = 0; i < sizeof(all); i++)
  {
    grp = query_group(all[i]);

    if (grp && grp->query_family() == family)
      tell_group(all[i], text);
  }
}

// The name a player is called by in a message, even when not here.
private string called(string name) { return capitalize(name); }

// The title id a rank carries, the one the game's titles handler declares.
private string rank_title_id(string id, string rank)
{
  string game;

  game = game_name(this_object());
  return (strlen(game) ? game + ":" : "") + id + "-" + rank;
}

// The rank title the roster says a player holds is the one they carry; any
// other rank title is taken back. Nothing happens to somebody not in a place
// that tells their game.
private void sync_title(string name)
{
  object pl, titles, grp;
  string id, want, * held;
  mapping member;
  int i;

  pl = find_player(name);

  if (!pl || !environment(pl))
    return;

  titles = handler(TITLES_HANDLER, pl);
  id = query_member_group(name);
  want = "";

  if (strlen(id))
  {
    member = groups[id][GROUP_MEMBERS][name];
    grp = query_group(id);

    if (grp && grp->query_rank_index(member[MEMBER_RANK]) > 0)
      want = rank_title_id(id, member[MEMBER_RANK]);
  }

  held = pl->query_earned_titles();

  for (i = 0; i < sizeof(held); i++)
    if (held[i] != want && titles->query_title_from(held[i]) == TITLE_FROM_RACE_GROUP)
      titles->revoke(pl, held[i]);

  if (strlen(want) && !pl->has_title(want))
    titles->grant(pl, want);
}

// Puts the slot of an online player on the group the roster says, and their
// rank title with it.
private void settle_player(string name)
{
  object pl;
  string id, path;

  pl = find_player(name);

  if (!pl || !environment(pl))
    return;

  id = query_member_group(name);
  path = strlen(id) ? query_group_path(id) : nil;

  if (path && pl->query_race_group_ob() != path)
    pl->set_race_group_ob(path);

  sync_title(name);
}

/** Called after a player is placed in the game: slot and title follow the roster. */
void sync_player(string name) { settle_player(name); }

/**
 * Called by a group object when somebody carrying it starts to play. A player
 * the roster does not know is added at the lowest rank; one it knows in another
 * group (an exile that happened while away) is moved there once placed in the
 * world.
 */
void reconcile(object pl, object grp)
{
  string name, own;
  mapping members;

  if (!pl || !grp || !pl->query_player())
    return;

  name = name_of(pl);
  own = grp->query_name();

  if (!strlen(query_member_group(name)))
  {
    members = query_members(own);
    members[name] = new_member(own, pl);
    compute_leader(own);
    save_handler();
  }
  else
    refresh_member(pl);

  call_out("sync_player", 2, name);
}

/**
 * Brings the facts the roster keeps of a member up to date (level, guild,
 * gender), and picks the leader again when they changed.
 */
void refresh_member(object pl)
{
  string name, id;
  mapping member;

  if (!pl || !pl->query_player())
    return;

  name = name_of(pl);
  id = query_member_group(name);

  if (!strlen(id))
    return;

  member = groups[id][GROUP_MEMBERS][name];

  if (update_facts(member, pl))
  {
    compute_leader(id);
    save_handler();
  }
}

// --- The leader ------------------------------------------------------------

// Whether entry a is a better pick for leader than entry b: the higher level,
// and the one longest in the group on a tie.
private int outranks(mapping a, mapping b, string key)
{
  if (a[key] != b[key])
    return a[key] > b[key];

  return a[MEMBER_SINCE] < b[MEMBER_SINCE];
}

// The member of a group the leader rule picks, "" when nobody fits.
private string pick_leader(object grp, mapping members)
{
  string * names;
  string best, guild;
  int i, gender;

  names = map_indices(members);
  guild = grp->query_leader_guild();
  gender = grp->query_leader_gender();
  best = "";

  if (strlen(guild))
  {
    for (i = 0; i < sizeof(names); i++)
    {
      if (gender && members[names[i]][MEMBER_GENDER] != gender)
        continue;
      if (members[names[i]][MEMBER_GUILD] != guild)
        continue;
      if (!strlen(best) ||
          outranks(members[names[i]], members[best], MEMBER_GUILD_LEVEL))
        best = names[i];
    }

    if (strlen(best))
      return best;
  }

  for (i = 0; i < sizeof(names); i++)
  {
    if (gender && members[names[i]][MEMBER_GENDER] != gender)
      continue;
    if (!strlen(best) ||
        outranks(members[names[i]], members[best], MEMBER_LEVEL))
      best = names[i];
  }

  return best;
}

// Computes who leads a group from its roster and gives the top rank, and its
// title, to that member alone. The members online count with what they are
// now, the rest with what the roster last knew.
private void compute_leader(string id)
{
  object grp, pl;
  mapping rec, members;
  string * names;
  string best, old, top, low, text;
  int i;

  grp = query_group(id);

  if (!grp || !grp->query_has_leader())
    return;

  rec = group_record(id);
  members = rec[GROUP_MEMBERS];
  names = map_indices(members);
  top = grp->query_top_rank();
  low = grp->query_lowest_rank();

  for (i = 0; i < sizeof(names); i++)
  {
    pl = find_player(names[i]);

    if (pl)
      update_facts(members[names[i]], pl);
  }

  if (strlen(rec[GROUP_FORCED]) && mappingp(members[rec[GROUP_FORCED]]))
    best = rec[GROUP_FORCED];
  else
  {
    rec[GROUP_FORCED] = "";
    best = pick_leader(grp, members);
  }

  old = rec[GROUP_LEADER];

  // nobody but the leader holds the top rank
  for (i = 0; i < sizeof(names); i++)
  {
    if (names[i] == best)
      members[names[i]][MEMBER_RANK] = top;
    else if (members[names[i]][MEMBER_RANK] == top)
    {
      members[names[i]][MEMBER_RANK] = low;
      sync_title(names[i]);
    }
  }

  rec[GROUP_LEADER] = best;

  if (best != old)
  {
    if (strlen(best))
    {
      sync_title(best);
      text = sprintf(_LANG_RACE_GROUPS_NEW_LEADER, called(best),
                     grp->query_rank_title(top, members[best][MEMBER_GENDER]),
                     grp->query_short());
      tell_family(grp->query_family(), text);
      log_it("leader of " + id + ": " + old + " -> " + best);
    }
  }
}

// --- Joining ---------------------------------------------------------------

private string race_of(object pl)
{
  string base;

  base = pl->query_base_race_id();
  return strlen(base) ? base : pl->query_race_id();
}

/** The policy of a race for new characters, 0 when it has none. */
int query_join_policy(string race)
{
  mapping policies;

  policies = query_join_policies();
  return policies[race] ? policies[race] : 0;
}

/** The war points of a group. */
int query_points(string id) { return group_record(id)[GROUP_POINTS]; }

// The sponsorships of a character that have not run out.
private mixed * live_sponsors(string name)
{
  mixed * list, * out;
  int i;

  list = sponsors[name];
  out = ({ });

  if (!pointerp(list))
    return out;

  for (i = 0; i < sizeof(list); i++)
    if (list[i][SPONSOR_WHEN] + SPONSOR_LASTS > time())
      out += ({ list[i] });

  return out;
}

/** Who sponsors a character, ({ ([ by, group, when ]) }). */
mixed * query_sponsors(string name) { return live_sponsors(lower_case(name)); }

/**
 * What a new character may take. The mapping goes from each joinable group of
 * their race to ({ allowed, note }): the note says who sponsors them into it
 * or why the group is not open.
 */
mapping query_join_options(object pl)
{
  mapping out, points;
  mixed * spons;
  string * ids, * open;
  object grp;
  int i, j, policy, most, same;

  out = ([ ]);

  if (!pl || has_group(pl) || strlen(query_member_group(name_of(pl))))
    return out;

  policy = query_join_policy(race_of(pl));

  if (!policy)
    return out;

  ids = query_all_group_ids();
  open = ({ });
  points = ([ ]);
  same = 1;

  for (i = 0; i < sizeof(ids); i++)
  {
    grp = query_group(ids[i]);

    if (!grp || !grp->query_joinable() || !grp->query_legal_player(pl))
      continue;

    if (grp->query_gender() && grp->query_gender() != pl->query_gender())
      continue;

    open += ({ ids[i] });
    points[ids[i]] = query_points(ids[i]);

    if (points[ids[i]] != points[open[0]])
      same = 0;
  }

  for (i = 0; i < sizeof(open); i++)
    if (!i || points[open[i]] > most)
      most = points[open[i]];

  for (i = 0; i < sizeof(open); i++)
  {
    grp = query_group(open[i]);

    if (policy == JOIN_NOT_LEADER && !same && points[open[i]] == most)
      out[open[i]] = ({ 0, sprintf(_LANG_RACE_GROUPS_OPT_LEADS, grp->query_short()) });
    else
      out[open[i]] = ({ 1, "" });
  }

  spons = live_sponsors(name_of(pl));

  for (i = 0; i < sizeof(spons); i++)
    for (j = 0; j < sizeof(open); j++)
      if (spons[i][SPONSOR_GROUP] == open[j])
        out[open[j]] = ({ 1, sprintf(_LANG_RACE_GROUPS_OPT_SPONSORED,
                                     called(spons[i][SPONSOR_BY])) });

  return out;
}

// Drops every sponsorship a name has given.
private void drop_sponsors_by(string name)
{
  string * targets;
  mixed * list, * keep;
  int i, j;

  targets = map_indices(sponsors);

  for (i = 0; i < sizeof(targets); i++)
  {
    list = sponsors[targets[i]];
    keep = ({ });

    for (j = 0; j < sizeof(list); j++)
      if (list[j][SPONSOR_BY] != name)
        keep += ({ list[j] });

    if (sizeof(keep))
      sponsors[targets[i]] = keep;
    else
      sponsors[targets[i]] = nil;
  }
}

/**
 * Gives a new character the group they chose, when the policy and their
 * sponsors allow it.
 */
string join(object pl, string id)
{
  mapping options;
  string name, path;
  object grp;

  if (!pl || !pl->query_player())
    return "";

  if (has_group(pl) || strlen(query_member_group(name_of(pl))))
    return _LANG_RACE_GROUPS_ALREADY_GROUP;

  options = query_join_options(pl);

  if (!pointerp(options[id]))
    return _LANG_RACE_GROUPS_NO_SUCH_GROUP;

  if (!options[id][0])
    return options[id][1];

  name = name_of(pl);
  grp = query_group(id);
  path = query_group_path(id);

  query_members(id)[name] = new_member(id, pl);
  sponsors[name] = nil;
  save_handler();

  pl->set_race_group_ob(path);
  compute_leader(id);
  sync_title(name);
  save_handler();

  log_it(called(name) + " joins " + id);
  tell_group(id, sprintf(_LANG_RACE_GROUPS_JOINED_ANNOUNCE, called(name),
                         grp->query_short()));

  return "";
}

// --- Sponsorship -----------------------------------------------------------

/**
 * A member vouches for a friend, a character that has no group yet, so they
 * may take the member's group whatever the policy. A member has one live
 * sponsorship at a time: a new one replaces the last.
 */
string sponsor(object actor, string target_name)
{
  object target, grp;
  string name, id, rank;

  name = name_of(actor);
  id = query_member_group(name);

  if (!strlen(id))
    return _LANG_RACE_GROUPS_NOT_MEMBER;

  grp = query_group(id);
  rank = query_member_rank(name);

  if (!grp->has_right(rank, RIGHT_SPONSOR) || !grp->query_joinable())
    return _LANG_RACE_GROUPS_NO_RIGHT;

  target = find_player(lower_case(target_name));

  if (!target)
    return sprintf(_LANG_RACE_GROUPS_NOT_ONLINE, called(target_name));

  if (target == actor)
    return _LANG_RACE_GROUPS_NO_RIGHT;

  if (has_group(target) || strlen(query_member_group(name_of(target))))
    return sprintf(_LANG_RACE_GROUPS_TARGET_HAS_GROUP, called(target_name));

  if (!grp->query_legal_player(target) ||
      (grp->query_gender() && grp->query_gender() != target->query_gender()))
    return sprintf(_LANG_RACE_GROUPS_WRONG_RACE, called(target_name));

  if (!is_sponsorable(target))
    return sprintf(_LANG_RACE_GROUPS_NOT_SPONSORABLE, called(target_name));

  drop_sponsors_by(name);

  if (!pointerp(sponsors[name_of(target)]))
    sponsors[name_of(target)] = ({ });

  sponsors[name_of(target)] += ({ ([ SPONSOR_BY    : name,
                                     SPONSOR_GROUP : id,
                                     SPONSOR_WHEN  : time() ]) });
  save_handler();

  log_it(called(name) + " sponsors " + called(name_of(target)) + " into " + id);
  tell_object(target, sprintf(_LANG_RACE_GROUPS_SPONSORED_ME, called(name),
                              grp->query_short()));
  tell_object(actor, sprintf(_LANG_RACE_GROUPS_SPONSORED, called(name_of(target)),
                             grp->query_short()));

  return "";
}

/**
 * The sponsorship a member has live: ({ target name, sponsorship }), nil when
 * they have none.
 */
mixed * query_sponsorship_of(string name)
{
  string * targets;
  mixed * list;
  int i, j;

  targets = map_indices(sponsors);

  for (i = 0; i < sizeof(targets); i++)
  {
    list = live_sponsors(targets[i]);

    for (j = 0; j < sizeof(list); j++)
      if (list[j][SPONSOR_BY] == name)
        return ({ targets[i], list[j] });
  }

  return nil;
}

/** Withdraws the sponsorship of a member (anybody's, for an admin). */
string revoke_sponsor(object actor, string target_name)
{
  mixed * list, * keep;
  string name, target;
  int i;

  name = name_of(actor);
  target = lower_case(target_name);
  list = live_sponsors(target);
  keep = ({ });

  for (i = 0; i < sizeof(list); i++)
    if (list[i][SPONSOR_BY] != name && !actor->query_admin())
      keep += ({ list[i] });

  if (sizeof(keep) == sizeof(list))
    return _LANG_RACE_GROUPS_NO_SPONSORSHIP;

  sponsors[target] = sizeof(keep) ? keep : nil;
  save_handler();

  return "";
}

// --- Ranks, exile ----------------------------------------------------------

// How many members hold a rank.
private int count_rank(string id, string rank)
{
  mapping members;
  string * names;
  int i, count;

  members = query_members(id);
  names = map_indices(members);

  for (i = 0; i < sizeof(names); i++)
    if (members[names[i]][MEMBER_RANK] == rank)
      count++;

  return count;
}

// Whether somebody may act on a member of their own group: admins always;
// anybody else needs the right with a rank above the target's.
private string check_actor(object actor, string target, string right)
{
  string aid, tid;
  object grp;

  if (actor->query_admin())
    return "";

  aid = query_member_group(name_of(actor));
  tid = query_member_group(target);

  if (!strlen(aid) || aid != tid)
    return sprintf(_LANG_RACE_GROUPS_NOT_SAME_GROUP, called(target));

  grp = query_group(aid);

  if (!grp->has_right(query_member_rank(name_of(actor)), right))
    return _LANG_RACE_GROUPS_NO_RIGHT;

  if (grp->query_rank_index(query_member_rank(name_of(actor))) <=
      grp->query_rank_index(query_member_rank(target)))
    return sprintf(_LANG_RACE_GROUPS_CANNOT_TOUCH, called(target));

  return "";
}

/**
 * Appoints a member to a rank. The one who appoints holds a rank the new one
 * names in promoted_by, and the rank has room and takes the member's gender.
 * The top rank is nobody's to give: only an admin forces a leader.
 */
string promote(object actor, string target_name, string rank)
{
  mapping def, member;
  object grp;
  string name, id, err;
  int rank_index;

  name = lower_case(target_name);
  id = query_member_group(name);

  if (!strlen(id))
    return sprintf(_LANG_RACE_GROUPS_NOT_ON_ROSTER, called(name));

  grp = query_group(id);
  member = groups[id][GROUP_MEMBERS][name];
  rank_index = grp->query_rank_index(rank);

  if (rank_index == -1)
    return sprintf(_LANG_RACE_GROUPS_NO_SUCH_RANK, rank);

  if (rank_index == 0)
    return sprintf(_LANG_RACE_GROUPS_USE_DEMOTE, called(name));

  if (member[MEMBER_RANK] == rank)
    return "";

  def = grp->query_rank(rank);

  if (!actor->query_admin())
  {
    if (rank == grp->query_top_rank())
      return _LANG_RACE_GROUPS_TOP_COMPUTED;

    err = check_actor(actor, name, RIGHT_PROMOTE);

    if (strlen(err))
      return err;

    if (member_array(query_member_rank(name_of(actor)), def[RANK_PROMOTED_BY]) == -1)
      return _LANG_RACE_GROUPS_NO_RIGHT;
  }

  if (def[RANK_GENDER] && def[RANK_GENDER] != member[MEMBER_GENDER])
    return sprintf(_LANG_RACE_GROUPS_WRONG_GENDER, called(name));

  if (rank == grp->query_top_rank())
  {
    group_record(id)[GROUP_FORCED] = name;
    compute_leader(id);
  }
  else
  {
    if (def[RANK_CAPACITY] && count_rank(id, rank) >= def[RANK_CAPACITY])
      return _LANG_RACE_GROUPS_RANK_FULL;

    member[MEMBER_RANK] = rank;

    // the leader keeps the top rank whatever is given to them
    compute_leader(id);
  }

  sync_title(name);
  save_handler();

  log_it(called(name_of(actor)) + " makes " + called(name) + " " + rank + " of " + id);

  if (find_player(name))
    tell_object(find_player(name),
                sprintf(_LANG_RACE_GROUPS_PROMOTED_ME,
                        grp->query_rank_title(rank, member[MEMBER_GENDER]),
                        grp->query_short()));

  return "";
}

/** Takes a member's rank away: they go back to the lowest. */
string demote(object actor, string target_name)
{
  mapping member;
  object grp;
  string name, id, err;

  name = lower_case(target_name);
  id = query_member_group(name);

  if (!strlen(id))
    return sprintf(_LANG_RACE_GROUPS_NOT_ON_ROSTER, called(name));

  grp = query_group(id);
  member = groups[id][GROUP_MEMBERS][name];

  if (member[MEMBER_RANK] == grp->query_lowest_rank())
    return sprintf(_LANG_RACE_GROUPS_NO_RANK, called(name));

  if (member[MEMBER_RANK] == grp->query_top_rank())
  {
    if (!actor->query_admin())
      return _LANG_RACE_GROUPS_TOP_COMPUTED;

    group_record(id)[GROUP_FORCED] = "";
    compute_leader(id);
    save_handler();
    return "";
  }

  if (!actor->query_admin())
  {
    err = check_actor(actor, name, RIGHT_PROMOTE);

    if (strlen(err))
      return err;

    if (member_array(query_member_rank(name_of(actor)),
          grp->query_rank(member[MEMBER_RANK])[RANK_PROMOTED_BY]) == -1)
      return _LANG_RACE_GROUPS_NO_RIGHT;
  }

  member[MEMBER_RANK] = grp->query_lowest_rank();
  sync_title(name);
  save_handler();

  log_it(called(name_of(actor)) + " demotes " + called(name) + " in " + id);

  if (find_player(name))
    tell_object(find_player(name),
                sprintf(_LANG_RACE_GROUPS_DEMOTED_ME, grp->query_short()));

  return "";
}

// Moves a member to another group at its lowest rank, taking the extra keys
// given, and puts everything that follows from it in order.
private void move_member(string name, string from, string to, mapping extra)
{
  mapping member;
  string * extra_keys;
  object pl;
  int i;

  member = groups[from][GROUP_MEMBERS][name];
  groups[from][GROUP_MEMBERS][name] = nil;

  if (group_record(from)[GROUP_FORCED] == name)
    group_record(from)[GROUP_FORCED] = "";

  member[MEMBER_RANK] = query_group(to)->query_lowest_rank();
  member[MEMBER_SINCE] = time();
  member[MEMBER_FROM] = nil;
  member[MEMBER_BY] = nil;
  member[MEMBER_WHEN] = nil;
  member[MEMBER_REASON] = nil;

  if (extra)
  {
    extra_keys = map_indices(extra);

    for (i = 0; i < sizeof(extra_keys); i++)
      member[extra_keys[i]] = extra[extra_keys[i]];
  }

  group_record(to)[GROUP_MEMBERS][name] = member;

  pl = find_player(name);

  if (pl)
    update_facts(member, pl);

  compute_leader(from);
  compute_leader(to);
  settle_player(name);
  save_handler();
}

/**
 * Casts a member out of their group into the exiled group of its family. A
 * rank with the right exiles members of lower rank in its own group; the
 * leader is exiled only by an admin.
 */
string exile(object actor, string target_name, string reason)
{
  object grp;
  string name, id, exiled, err;

  name = lower_case(target_name);
  id = query_member_group(name);

  if (!strlen(id))
    return sprintf(_LANG_RACE_GROUPS_NOT_ON_ROSTER, called(name));

  grp = query_group(id);

  if (grp->query_exiled())
    return sprintf(_LANG_RACE_GROUPS_ALREADY_EXILED, called(name));

  if (!reason || !strlen(reason))
    return _LANG_RACE_GROUPS_REASON_NEEDED;

  exiled = query_exiled_group(grp->query_family());

  if (!strlen(exiled))
    return _LANG_RACE_GROUPS_NO_EXILED_GROUP;

  err = check_actor(actor, name, RIGHT_EXILE);

  if (strlen(err))
    return err;

  drop_sponsors_by(name);
  move_member(name, id, exiled, ([ MEMBER_FROM   : id,
                                   MEMBER_BY     : name_of(actor),
                                   MEMBER_WHEN   : time(),
                                   MEMBER_REASON : reason ]));

  log_it(called(name_of(actor)) + " exiles " + called(name) + " from " + id +
         ": " + reason);

  if (find_player(name))
    tell_object(find_player(name),
                sprintf(_LANG_RACE_GROUPS_EXILED_ME, grp->query_short(), reason));

  return "";
}

/**
 * Brings an exile back to the group they were cast out of, at its lowest rank:
 * the leader of that group, or an admin.
 */
string readmit(object actor, string target_name)
{
  mapping member;
  object grp;
  string name, id, from;

  name = lower_case(target_name);
  id = query_member_group(name);

  if (!strlen(id) || !query_group(id)->query_exiled())
    return sprintf(_LANG_RACE_GROUPS_NOT_EXILED, called(name));

  member = groups[id][GROUP_MEMBERS][name];
  from = member[MEMBER_FROM];
  grp = from ? query_group(from) : nil;

  if (!grp)
    return sprintf(_LANG_RACE_GROUPS_NOT_EXILED, called(name));

  if (!actor->query_admin())
  {
    if (query_member_group(name_of(actor)) != from ||
        !grp->has_right(query_member_rank(name_of(actor)), RIGHT_READMIT))
      return sprintf(_LANG_RACE_GROUPS_NOT_FROM_YOURS, called(name));
  }

  move_member(name, id, from, nil);

  log_it(called(name_of(actor)) + " readmits " + called(name) + " into " + from);

  if (find_player(name))
    tell_object(find_player(name),
                sprintf(_LANG_RACE_GROUPS_READMITTED_ME, grp->query_short()));

  return "";
}

/**
 * Takes an exile of the same family into a group that admits them (a rank
 * with RIGHT_ADMIT), if the gender fits and the lowest rank has room.
 */
string admit(object actor, string target_name, string to)
{
  mapping member, def;
  object grp;
  string name, id;

  name = lower_case(target_name);
  id = query_member_group(name);
  grp = query_group(to);

  if (!grp)
    return _LANG_RACE_GROUPS_NO_SUCH_GROUP;

  if (!strlen(id) || !query_group(id)->query_exiled() ||
      query_group(id)->query_family() != grp->query_family())
    return sprintf(_LANG_RACE_GROUPS_NOT_EXILED, called(name));

  if (!actor->query_admin())
  {
    if (query_member_group(name_of(actor)) != to ||
        !grp->has_right(query_member_rank(name_of(actor)), RIGHT_ADMIT))
      return _LANG_RACE_GROUPS_NO_RIGHT;
  }

  member = groups[id][GROUP_MEMBERS][name];

  if (grp->query_gender() && grp->query_gender() != member[MEMBER_GENDER])
    return sprintf(_LANG_RACE_GROUPS_WRONG_GENDER, called(name));

  def = grp->query_rank(grp->query_lowest_rank());

  if (def[RANK_CAPACITY] && count_rank(to, def[RANK_ID]) >= def[RANK_CAPACITY])
    return _LANG_RACE_GROUPS_RANK_FULL;

  move_member(name, id, to, nil);

  log_it(called(name_of(actor)) + " admits " + called(name) + " into " + to);

  if (find_player(name))
    tell_object(find_player(name),
                sprintf(_LANG_RACE_GROUPS_ADMITTED_ME, grp->query_short()));

  return "";
}

/**
 * An admin puts a character in a group (the first leaders, repairs) at a rank,
 * with no check of the policy, the race or the rank. The top rank forces the
 * leader.
 */
string set_member(object actor, string target_name, string id, string rank)
{
  object grp;
  string name, old;
  mapping member;

  if (!actor || !actor->query_admin())
    return _LANG_RACE_GROUPS_NO_RIGHT;

  name = lower_case(target_name);
  grp = query_group(id);

  if (!grp)
    return _LANG_RACE_GROUPS_NO_SUCH_GROUP;

  if (strlen(rank) && grp->query_rank_index(rank) == -1)
    return sprintf(_LANG_RACE_GROUPS_NO_SUCH_RANK, rank);

  old = query_member_group(name);

  if (!strlen(old) && (!find_player(name) || !environment(find_player(name))))
    return sprintf(_LANG_RACE_GROUPS_NOT_ONLINE, called(name));

  if (strlen(old) && old != id)
  {
    drop_sponsors_by(name);
    move_member(name, old, id, nil);
  }
  else if (!strlen(old))
  {
    member = ([ MEMBER_RANK : grp->query_lowest_rank(), MEMBER_SINCE : time(),
                MEMBER_LEVEL : 1, MEMBER_GUILD : "", MEMBER_GUILD_LEVEL : 0,
                MEMBER_GENDER : 0 ]);

    if (find_player(name))
      update_facts(member, find_player(name));

    query_members(id)[name] = member;
    compute_leader(id);
    settle_player(name);
  }

  if (strlen(rank))
  {
    if (rank == grp->query_top_rank())
    {
      group_record(id)[GROUP_FORCED] = name;
      compute_leader(id);
    }
    else
      query_members(id)[name][MEMBER_RANK] = rank;

    sync_title(name);
  }

  save_handler();
  log_it(called(name_of(actor)) + " sets " + called(name) + " in " + id + " " + rank);

  return "";
}

/**
 * Whoever the admin forced as leader stops being forced: the rule picks again.
 */
string free_leader(object actor, string id)
{
  if (!actor || !actor->query_admin())
    return _LANG_RACE_GROUPS_NO_RIGHT;

  if (!query_group(id))
    return _LANG_RACE_GROUPS_NO_SUCH_GROUP;

  group_record(id)[GROUP_FORCED] = "";
  compute_leader(id);
  save_handler();

  return "";
}

// --- War -------------------------------------------------------------------

/** The war points of every group of a family that takes part, ([ id : points ]). */
mapping query_family_points(string family)
{
  mapping out;
  string * all;
  object grp;
  int i;

  out = ([ ]);
  all = query_all_group_ids();

  for (i = 0; i < sizeof(all); i++)
  {
    grp = query_group(all[i]);

    if (grp && grp->query_war() && grp->query_family() == family)
      out[all[i]] = query_points(all[i]);
  }

  return out;
}

/** The group leading the war of a family, "" when none is ahead alone. */
string query_war_leader(string family)
{
  mapping points;
  string * ids;
  string best;
  int i, tie;

  points = query_family_points(family);
  ids = map_indices(points);
  best = "";

  for (i = 0; i < sizeof(ids); i++)
  {
    if (!strlen(best) || points[ids[i]] > points[best])
    {
      best = ids[i];
      tie = 0;
    }
    else if (points[ids[i]] == points[best])
      tie = 1;
  }

  return (tie || !strlen(best) || !points[best]) ? "" : best;
}

// The leading group of a family is never more than WAR_MAX_LEAD points ahead
// of the second, so the balance can always recover.
private void clip_family(string family)
{
  mapping points;
  string * ids;
  string top;
  int i, second;

  points = query_family_points(family);
  ids = map_indices(points);
  top = "";

  for (i = 0; i < sizeof(ids); i++)
    if (!strlen(top) || points[ids[i]] > points[top])
      top = ids[i];

  for (i = 0; i < sizeof(ids); i++)
    if (ids[i] != top && (!second || points[ids[i]] > second))
      second = points[ids[i]];

  if (strlen(top) && sizeof(ids) > 1 && points[top] > second + WAR_MAX_LEAD)
    group_record(top)[GROUP_POINTS] = second + WAR_MAX_LEAD;
}

// Tells a family when the lead of the war changes hands.
private void announce_lead(string family, string old)
{
  string now;

  now = query_war_leader(family);

  if (strlen(now) && now != old)
    tell_family(family, sprintf(_LANG_RACE_GROUPS_WAR_LEADER,
                                query_group(now)->query_short()));
}

/**
 * Counts a kill between players of two groups of a family: the killer's group
 * gets the points of the victim's rank. Nothing for a group that does not
 * fight, one's own group, or a victim who died to the war in the last half
 * hour or so.
 */
void record_war_kill(object victim, object killer)
{
  object vgrp, kgrp;
  string vname, kname, vid, kid, old;
  int points;

  if (!victim || !killer)
    return;

  vname = name_of(victim);
  kname = name_of(killer);
  vid = query_member_group(vname);
  kid = query_member_group(kname);

  if (!strlen(vid) || !strlen(kid) || vid == kid)
    return;

  vgrp = query_group(vid);
  kgrp = query_group(kid);

  if (!vgrp || !kgrp || !vgrp->query_war() || !kgrp->query_war() ||
      !strlen(vgrp->query_family()) ||
      vgrp->query_family() != kgrp->query_family())
    return;

  if (recent_deaths[vname] && recent_deaths[vname] > time())
    return;

  points = vgrp->query_rank(query_member_rank(vname))[RANK_KILL_POINTS];

  if (points < 1)
    return;

  old = query_war_leader(kgrp->query_family());
  group_record(kid)[GROUP_POINTS] += points;
  clip_family(kgrp->query_family());
  recent_deaths[vname] = time() + WAR_COOLDOWN_MIN +
                         random(WAR_COOLDOWN_MAX - WAR_COOLDOWN_MIN);
  save_handler();

  announce_lead(kgrp->query_family(), old);
  log_it(called(kname) + " (" + kid + ") kills " + called(vname) + " (" + vid +
         "): " + points + " points");
}

/**
 * Sets the war points of a group (an admin). A number with a sign adds to what
 * the group has.
 */
string set_points(object actor, string id, string amount)
{
  object grp;
  string old;
  int value;

  if (!actor || !actor->query_admin())
    return _LANG_RACE_GROUPS_NO_RIGHT;

  grp = query_group(id);

  if (!grp)
    return _LANG_RACE_GROUPS_NO_SUCH_GROUP;

  old = query_war_leader(grp->query_family());
  if (amount[0] == '+' || amount[0] == '-')
  {
    value = to_int(amount[1..]);

    if (amount[0] == '-')
      value = -value;

    value += query_points(id);
  }
  else
    value = to_int(amount);

  if (value < 0)
    value = 0;

  group_record(id)[GROUP_POINTS] = value;
  save_handler();

  announce_lead(grp->query_family(), old);
  log_it(called(name_of(actor)) + " sets the points of " + id + " to " + value);

  return "";
}

/** The war points of a group change by n. Immortals and this handler only. */
void adjust_points(string id, int n)
{
  if (previous_object() != this_object() &&
      (!this_player() || !this_player()->query_admin()))
    return;

  group_record(id)[GROUP_POINTS] += n;

  if (group_record(id)[GROUP_POINTS] < 0)
    group_record(id)[GROUP_POINTS] = 0;

  save_handler();
}

/** A character that stops existing leaves the roster and every sponsorship. */
void retire_user(string name)
{
  string id;

  id = query_member_group(name);

  if (strlen(id))
  {
    groups[id][GROUP_MEMBERS][name] = nil;
    compute_leader(id);
  }

  drop_sponsors_by(name);
  sponsors[name] = nil;
  save_handler();
}
