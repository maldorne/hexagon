// racegroups -- admin tool for the race groups (clans, houses, tribes)
//
// The handler of the game of the room you stand in keeps the roster; this
// reads it and repairs it. Administrators also reach the subcommands through
// the player verb, 'racegroup set ...'.
//
//   racegroups                       every group of the game: leader, war points
//   racegroups show <group>          the members of one group
//   racegroups set <name> <group> [<rank>]  put a character in a group at a
//                                    rank (the top rank forces the leader)
//   racegroups free <group>          stop forcing the leader: the rule picks
//   racegroups points <group> <n>    set its war points; +n and -n add to them
//   racegroups reload                read the group files again

#include <mud/cmd.h>
#include <living/race-groups.h>

inherit CMD_BASE;

void setup()
{
  set_aliases(({ "racegroups", "gruposraciales" }));
  set_usage("racegroups [show <group> | set <name> <group> [<rank>] | free <group> | points <group> <n> | reload]");
  set_help(
    "Reads and repairs the race groups of the game you are in.\n" +
    "\n" +
    "  racegroups                  every group, its leader and its war points\n" +
    "  racegroups show <group>     the members of a group, with rank and level\n" +
    "  racegroups set <name> <group> [<rank>]\n" +
    "                              put a character in a group, at a rank; the\n" +
    "                              highest rank forces that character as leader\n" +
    "  racegroups free <group>     the leader is picked by the group's rule again\n" +
    "  racegroups points <group> <n>  set the war points; '+n' or '-n' adds\n" +
    "  racegroups reload           read the group files again\n" +
    "\n" +
    "The same subcommands work as 'racegroup set ...' for an administrator.\n");
}

private string list_groups(object handler_ob)
{
  string * ids;
  string text;
  object grp;
  int i;

  ids = handler_ob->query_all_group_ids();
  text = "";

  for (i = 0; i < sizeof(ids); i++)
  {
    grp = handler_ob->query_group(ids[i]);
    text += sprintf("  %-18s %-10s %-12s leader: %-12s points: %d\n",
                    ids[i], grp->query_family(),
                    grp->query_exiled() ? "exiled" :
                      (grp->query_joinable() ? "joinable" : "closed"),
                    strlen(handler_ob->query_leader(ids[i])) ?
                      handler_ob->query_leader(ids[i]) : "-",
                    handler_ob->query_points(ids[i]));
  }

  return strlen(text) ? text : "No race groups in this game.\n";
}

private string show_group(object handler_ob, string id)
{
  mapping members;
  string * names;
  string text;
  int i;

  if (!handler_ob->query_group(id))
    return "There is no such group.\n";

  members = handler_ob->query_members(id);
  names = map_indices(members);
  text = "";

  for (i = 0; i < sizeof(names); i++)
    text += sprintf("  %-14s %-14s level %-3d since %s%s\n", names[i],
                    members[names[i]][MEMBER_RANK], members[names[i]][MEMBER_LEVEL],
                    ctime(members[names[i]][MEMBER_SINCE], 4),
                    find_player(names[i]) ? "  (here)" : "");

  return strlen(text) ? text : "It has no members.\n";
}

/**
 * Runs one subcommand. Public so that the player verb can hand its
 * administration words over.
 */
int admin_cmd(string str, object me)
{
  object handler_ob;
  string * words;
  string out;

  if (!me->query_admin())
    return 0;

  handler_ob = handler(RACE_GROUPS_HANDLER, me);
  words = (str && strlen(str)) ? explode(str, " ") : ({ });
  out = "";

  if (!sizeof(words) || words[0] == "list")
    out = list_groups(handler_ob);
  else if (words[0] == "show" && sizeof(words) == 2)
    out = show_group(handler_ob, words[1]);
  else if (words[0] == "set" && (sizeof(words) == 3 || sizeof(words) == 4))
    out = handler_ob->set_member(me, words[1], words[2],
                                 sizeof(words) == 4 ? words[3] : "");
  else if (words[0] == "free" && sizeof(words) == 2)
    out = handler_ob->free_leader(me, words[1]);
  else if (words[0] == "points" && sizeof(words) == 3)
    out = handler_ob->set_points(me, words[1], words[2]);
  else if (words[0] == "reload")
  {
    handler_ob->reload_groups();
    out = "Group files will be read again.\n";
  }
  else
    out = query_usage() + "\n";

  tell_object(me, strlen(out) ? out : "Done.\n");
  return 1;
}

static int cmd(string str, object me, string verb)
{
  return admin_cmd(str, me);
}
